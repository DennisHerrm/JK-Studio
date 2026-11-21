// gpumap_win32.cpp - die Karte ueber Direct3D 11 zeichnen
//
// ACHTUNG: UNGEPRUEFT
// -------------------
// Diese Datei ist die einzige im GPU-Weg, die ich beim Schreiben weder
// uebersetzen noch ausfuehren konnte - auf dem Rechner, auf dem sie
// entstanden ist, gibt es kein Direct3D und keine Grafikkarte. Jede Zeile
// hier ist eine Vermutung, bis sie auf einem Windows-Rechner gelaufen ist.
//
// Deshalb ist sie so duenn wie moeglich gehalten. Alles, was sich pruefen
// laesst, steht woanders und ist dort abgesichert:
//
//   src/gpustate.cpp   Shaderzustand -> Zustand der Grafikkarte
//   src/gpushader.cpp  HLSL aus den Merkmalsbits
//   src/gpudraw.cpp    Reihenfolge und Zusammenfassen der Aufrufe
//   src/gpuconst.cpp   das Packen der Konstanten
//
// Diese Datei tut nur noch: Puffer anlegen, Shader uebersetzen, Zustaende
// setzen, DrawIndexed. Wenn das Bild falsch aussieht, liegt der Fehler mit
// hoher Wahrscheinlichkeit hier - die anderen vier sind geprueft.
//
// Wie abgenommen wird
// -------------------
// Als SCHALTER neben dem Rasterer, nicht als Ersatz. Nur so laesst sich im
// selben Bau umschalten und vergleichen. Ein GPU-Weg, der den Rasterer
// ersetzt, waere nicht abnehmbar: man saehe ein Bild und wuesste nicht, ob
// es richtig ist.

#include "gpumap.h"
#include "platform.h"
#include "bhed/fassung.h"
#include "bhed/messpunkt.h"
#include "bhed/diag.h"
#include "bhed/dxt.h"
#include "bhed/regelwerk.h"

#ifdef BHED_WITH_D3D11

#include <algorithm>
#include <set>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <d3d11.h>
#include <d3d11_1.h>
#include <dxgi1_4.h>
#include <psapi.h>
#include <d3dcompiler.h>
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include <d3d11shader.h>

#include <array>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "backend.h"
#include "bemalt.h"   // rc609 T1: was bemalt wurde (Leerlauf je Fenster)
#include "bhed/gpuconst.h"
#include "bhed/nachplatz.h"
#include "bhed/gpudraw.h"
#include "bhed/gpushader.h"
#include "bhed/cblagen_win32.h"
#include "bhed/gpucam.h"
#include "bhed/gpuskin.h"
#include "bhed/utf8pfad.h"

namespace bhed::gpu {

namespace {

void gibUmrissFrei();  // Umriss der Auswahl, weiter unten
void gibGeistFrei();   // Stufe 3: Ghosts im Model-Tab, weiter unten
void gibRasterFrei();  // MBRASTER: Bodenraster im Model-Tab, weiter unten
void gibFormenFrei();  // AP13K: Formen (Knochen, Griffe) und Durchsicht im Model-Tab, weiter unten
void gibBrechungFrei();  // KAMPF a3b: die Brechung des Machtstosses, weiter unten
bool umrissAnlegen();

// Ein uebersetztes Shaderpaar, nach Merkmalsbits abgelegt.
//
// Der Name aus shaderName() ist der Schluessel: gleiche Bits heissen
// derselbe Shader. Ohne das Wiederverwenden wuerden aus zwei Dutzend
// Zustaenden hunderte Uebersetzungen je Bild.
struct ShaderPaar {
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout* layout = nullptr;
};

std::map<std::string, ShaderPaar> g_shader;
// Schneller Weg (Code-Pruefung rc593): Merkmale + tcMod-Zahl -> Eintrag in
// g_shader. Der Name (eine Zeichenkette je Zeichenaufruf) wird nur noch beim
// ersten Mal gebaut. Die Zeiger bleiben gueltig, solange g_shader nicht
// geleert wird - dann wird auch dies geleert.
std::unordered_map<std::uint64_t, ShaderPaar*> g_shaderSchnell;
// --- Puffer je NETZ, nicht global ------------------------------------
//
// Es gibt zwei: die Karte (aendert sich nur beim Kartenwechsel) und das
// Effektnetz (aendert sich JEDES Bild). Mit einem gemeinsamen Puffer wuerde
// jedes Bild die Karte neu hochladen - 106318 Dreiecke, weil daneben ein
// paar hundert Teilchen stehen.
struct Netzpuffer {
    ID3D11Buffer* vb = nullptr;
    ID3D11Buffer* ib = nullptr;
    // In welchem Bild (neuesBild) das dynamische Netz zuletzt hochgeladen
    // wurde - im selben Bild ist sein Inhalt derselbe (Code-Pruefung rc593).
    std::uint64_t dynBild = ~std::uint64_t{0};
    std::size_t vbGroesse = 0;
    std::size_t ibGroesse = 0;
    // Die Schrittweite einer Ecke.
    //
    // `Ecke` ist eine lokale Struktur in `zeichneKarte`; wer den Puffer
    // sonst binden will, kaeme an ihre Groesse nicht heran und muesste sie
    // nachbauen - zwei Fassungen derselben Zahl, und die eine laeuft
    // irgendwann von der anderen weg. Der Puffer weiss es selbst.
    UINT schrittweite = 0;
    std::uint64_t verdecktStand = 0;   // setzeVerdeckteFlaechen: Stand im Indexpuffer der Karte
    // rc608 Teil 12: der Indexpuffer der Karte fuer die vorige Sichtmaske (setzeVerdeckteFlaechen) und welche Maske in
    // `ib` und `ibAlt` steht. Hauptbild und Himmelsportal (misc_skyportal) wechseln sich je Bild ab und haben je ihr
    // eigenes PVS; vorher wurde dabei zweimal je Bild der ganze Indexpuffer neu gefuellt und hochgeladen (Selbsttest
    // leistung, md_am_sith: rund ein Viertel der Prozessorzeit beim Abspielen). Leer und ...Da = true: alles sichtbar.
    ID3D11Buffer* ibAlt = nullptr;
    std::vector<char> ibMaske;
    std::vector<char> ibAltMaske;
    bool ibMaskeDa = false;
    bool ibAltDa = false;
    // rc608 Teil 13b: je Patch (BspMesh::patches) die Wahl, die gerade in `ib` bzw. `ibAlt` steht (patchLodWahl,
    // RB_SurfaceGrid); leer: die vollen Gitter wie in mesh.indexes.
    std::vector<std::uint32_t> patchStand;
    std::vector<std::uint32_t> patchStandAlt;
    // rc608 Teil 13c: die Abschnitte (mesh.runs) der Patches, einmal je Netz gesammelt
    std::vector<std::uint32_t> patchRuns;
    // --- Woher der Puffer stammt ------------------------------------------
    //
    // Die Groesse allein reicht NICHT als Kennzeichen. Das Netz wird neu
    // gebaut, wenn sich die Detailstufe aendert, wenn eine Tuer aufgeht,
    // wenn die Zeitleiste laeuft - und dabei kann es gleich gross bleiben
    // oder kleiner werden.
    //
    // Vorher wurde nur bei ZU KLEINEM Puffer neu uebertragen. Die Folge:
    // "wenn ich den Detailgrad auf 10 drehe verschwinden die Tueren" - im
    // Puffer standen noch die Ecken des alten Netzes, waehrend die Indizes
    // schon zum neuen gehoerten.
    //
    // Zeiger und Zahlen zusammen: derselbe Zeiger mit derselben Groesse ist
    // dasselbe Netz. Ein neu gebautes Netz liegt fast immer woanders, und
    // wenn nicht, unterscheiden sich die Zahlen.
    const void* quelleVerts = nullptr;
    const void* quelleIdx = nullptr;
    std::size_t nVerts = 0;
    std::size_t nIdx = 0;
    // Wieviele Bytes zuletzt drin standen - bei DYNAMIC wird ueberschrieben,
    // nicht neu angelegt.
    bool dynamisch = false;
    // Welche Stapel Autosprite sind (Summe der Nummern + Anzahl). Die
    // Shader kommen mit den Texturen, und die koennen NACH dem ersten
    // Hochladen kommen oder neu geladen werden - dann muss der Puffer neu.
    std::size_t spriteZeichen = 0;
    // REST3: die Flaechen, deren deformVertexes die CPU rechnet (spriteAufCpu, verformeTess). Ihre verformten Ecken stehen hinter
    // den nVerts Ecken des Netzes im Vertexpuffer (cpuEcken je Abschnitt ab cpuStart), ihre Indizes zeigen dorthin (cpuIdx: die
    // Indizes des Netzes mit diesen Abschnitten umgeschrieben). cpuStand: Zeit und Sicht des letzten Hochladens.
    struct CpuAbschnitt {
        std::uint32_t firstIndex = 0;
        std::uint32_t numIndexes = 0;
        std::uint32_t ersteEcke = 0;
        std::uint32_t eckenZahl = 0;
        std::uint32_t cpuStart = 0;
        std::uint32_t batch = 0;
        std::int32_t patch = -1;   // REST3b: ein Patch (mesh.patches) - tess je Bild wie RB_SurfaceGrid in seiner Detailstufe
        std::uint32_t run = 0;
    };
    std::vector<CpuAbschnitt> cpuAbschnitte;
    std::vector<char> cpuPatchRun;   // REST3b: je Abschnitt in mesh.runs - ein Patch auf dem CPU-Weg (nicht in patchRuns)
    std::size_t cpuEcken = 0;
    std::vector<std::uint32_t> cpuIdx;
    std::vector<float> cpuStand;
    // REST3b: die Bytes der CPU-Ecken zu cpuStand (cpuEcken * schrittweite), fuer den Gluehdurchgang (CpuInstanz)
    std::shared_ptr<const std::vector<std::uint8_t>> cpuDaten;
};
// Drei Plaetze: Karte, Effektnetz, Mover. Mover teilen sich einen Platz -
// sie werden nacheinander gezeichnet, und jeder bringt seine eigenen Ecken
// mit. Ein Platz je Mover waere bei zwoelf Modellen zwoelfmal derselbe
// Aufwand fuer Netze, die sich nie aendern.
// Platz 0 = Karte, Platz 1 = Effektnetz. Platz 2 wird NICHT mehr benutzt.
Netzpuffer g_netz[3];   // Karte, Effekte, Gras (rc604)

// --- Ein Puffer JE MOVER-NETZ ------------------------------------------
//
// Vorher teilten sich alle Mover einen Platz. Der wurde je Mover
// freigegeben und neu angelegt - zwoelfmal je Bild -, und dabei ging einer
// davon daneben:
//
//     GPU: 811 Aufrufe, 0 uebersprungen
//     GPU: Ecken fehlen - die beiden Bedingungen sind auseinandergelaufen
//
// Kein Stapel wurde ausgelassen, der ganze Mover fiel aus. Genau die halbe
// Tuer.
//
// Derselbe Aufbau wie bei den Figuren (g_figuren): Schluessel ist das Netz,
// angelegt beim ersten Mal, danach nur noch gebunden. Mover-Netze aendern
// sich nicht - nur ihre Stellung, und die steckt in der Matrix.
//
// Das ist nebenbei schneller: kein Neuanlegen je Bild.
std::map<const BspMesh*, Netzpuffer> g_moverNetze;
// REST3b: Instanzen eines Netzes teilen seinen Puffer (g_moverNetze), die CPU-Ecken (autosprite, verformeTess) haengen aber an
// der Stellung jeder Instanz (GlobalVectorToLocal). Je Instanz (Netz und Stellung) des Bildes stehen hier Sicht und Ecken aus
// zeichneKarte; zeichneGluehen schreibt sie vor dem Zeichnen jeder Instanz zurueck in den Puffer - im Spiel rechnet
// RB_DeformTessGeometry je Flaeche und Durchgang neu (RB_BeginSurface/RB_EndSurface, tr_shade.cpp), auch im Gluehdurchgang.
struct CpuInstanz {
    const BspMesh* mesh = nullptr;
    std::array<float, 16> welt{};
    std::uint64_t bild = 0;
    std::vector<float> stand;
    std::shared_ptr<const std::vector<std::uint8_t>> daten;
};
std::vector<CpuInstanz> g_cpuInstanzen;
int g_gluehCpuEigen = 0;   // Gluehaufrufe mit CPU-Ecken der eigenen Instanz (Selbsttest)
int g_gluehCpuFremd = 0;   // ... mit denen einer anderen Instanz
// rc608 Teil 13c: Stellung und Blickrichtung (Welt) des Movers, den zeichneMover gerade an zeichneKarte gibt - fuer das
// Patch-LOD (LodErrorForVolume rechnet lodOrigin mit backEnd.ori in die Welt). Nur waehrend dieses Aufrufs gesetzt.
struct MoverLod {
    const float* welt = nullptr;
    const float* vorn = nullptr;
};
const MoverLod* g_moverLod = nullptr;
ID3D11Buffer* g_cbBild = nullptr;
ID3D11Buffer* g_cbModell = nullptr;   // rc608: JeModell, siehe setzeModellLicht
ID3D11Buffer* g_cbStapel = nullptr;
// --- Umriss der Auswahl (rc597) ------------------------------------------
//
// shank: "wenn ich ein Schiff oder eine Figur auswaehle, dass es dann
// gehighlightet ist wie auf dem Bild (Unreal)". Die ausgewaehlten Teile
// werden ein zweites Mal gezeichnet, einfarbig in eine Maske, mit dem
// Tiefenpuffer der Ansicht (verdeckte Teile zaehlen nicht); ein Vollbild-
// Durchgang legt um den Rand der Maske eine Linie.
bool g_umriss = false;                       // Maskenmodus: alle Aufrufe weiss in die Maske
ID3D11Texture2D* g_maskeTex = nullptr;
ID3D11RenderTargetView* g_maskeRtv = nullptr;
ID3D11ShaderResourceView* g_maskeSrv = nullptr;
int g_maskeW = 0;
int g_maskeH = 0;
// rc608 Teil 9b: Die Maske teilt die Tiefe der Ansicht, hat also deren Proben; die Linie liest die aufgeloeste.
int g_maskeProben = 1;
ID3D11Texture2D* g_maskeAufTex = nullptr;
ID3D11PixelShader* g_umrissPs = nullptr;     // weiss
ID3D11PixelShader* g_umrissRandPs = nullptr; // die Linie
ID3D11DepthStencilState* g_dsUmriss = nullptr;
// rc610 R2a: der Umriss nur, wo die Auswahl im fertigen Bild zu sehen ist. Im Hauptbild schreibt jeder Aufruf, der Tiefe
// schreibt, in den Stencil, wem der Bildpunkt gehoert (0); die Aufrufe der gewaehlten Mover schreiben 1, sobald sie den
// Tiefentest bestehen (auch gemischte). Die Maske der Mover prueft dann Stencil == 1 - eine gleich hohe oder naehere
// Flaeche, die spaeter kommt (Lava ueber dem Schild der Plattform in md_am_sith), nimmt den Punkt wieder weg; Glas ohne
// depthWrite davor nicht. NRC prueft seine Auswahl ($CAM_HIGHLIGHT, renderstate.cpp:1820) nur mit GL_LEQUAL gegen die
// Tiefe - gleich hohe verdeckte Flaechen leuchten dort mit; das wird hier nicht uebernommen.
bool g_auswahlMarke = false;                 // die Aufrufe gehoeren zu einem gewaehlten Mover (Hauptbild)
bool g_umrissNurSichtbar = false;            // Maske der Mover: nur Punkte mit Stencil 1
ID3D11DepthStencilState* g_dsUmrissSichtbar = nullptr;
ID3D11Buffer* g_cbUmriss = nullptr;
bool g_umrissVersucht = false;
// Stufe 3: Ghosts und Silhouette im Model-Tab (ModellGeist, ModellAnsichtArt::silhouette). 0 aus, 1 nur Tiefe, 2 Farbe auf
// gleicher Tiefe (Stencil != Nummer des Ghosts, dann Nummer), 3 deckend einfarbig (Silhouette).
int g_geistModus = 0;
UINT g_geistNummer = 0;
ID3D11PixelShader* g_geistPs = nullptr;
ID3D11Buffer* g_cbGeist = nullptr;
ID3D11BlendState* g_geistOhneFarbe = nullptr;
ID3D11DepthStencilState* g_dsGeistTiefe = nullptr;
ID3D11DepthStencilState* g_dsGeistGleich = nullptr;
bool g_geistVersucht = false;
// Rauch dunkelt das Gluehen ab (rc597): alle Aufrufe schwarz mit ihrem Alpha.
bool g_verdunkeln = false;
ID3D11PixelShader* g_verdunkelnPs = nullptr;
int g_gluehenRauch = 0;
int g_gluehenMover = 0;   // rc602: Aufrufe der Brush-Entities/Kartenmodelle im Gluehen
// rc602: Leuchtstufen der Figuren im Gluehpuffer.
bool g_figurGluehenAn = false;      // zeichneFigur schreibt mit hinein
bool g_glowVollVorbelegt = false;   // Puffer in diesem Bild schon geloescht und belegt
int g_figurGluehen = 0;             // Aufrufe in diesem Bild
// --- Ein grosser Ring fuer die Stapelkonstanten (rc596) -------------------
//
// Bis rc595 wurde fuer jeden Stapel g_cbStapel mit WRITE_DISCARD neu
// abgebildet: der Treiber legt dafuer jedes Mal eine frische Kopie an
// (NVIDIA, "Constant Buffers without Constant Pain": Map(DISCARD) plus
// Bindung um ein Vielfaches teurer als der Zeichenaufruf selbst). Mit
// D3D11.1 geht es anders: ein grosser Puffer, fortlaufend beschrieben mit
// NO_OVERWRITE (nichts, was die Grafikkarte noch liest, wird ueberschrieben),
// und je Stapel nur ein Versatz (VSSetConstantBuffers1). DISCARD nur, wenn
// der Ring voll ist. Ohne D3D11.1 (oder ohne die beiden Merkmale) bleibt
// der alte Weg.
// rc604: die Werte einer Figurstufe in b3 (JeStufe), Lagen und Groesse seit P60 aus gpushader.h (kStufeFloats).
constexpr UINT kRingEintrag = 256;              // 16 Konstanten, die Teilung von *SetConstantBuffers1
// FIX3: eine Figurenstufe belegt im Ring so viele Eintraege, wie ihre kStufeFloats brauchen (72 float: zwei)
constexpr UINT kStufeRingEintraege = static_cast<UINT>((kStufeFloats * 4U + kRingEintrag - 1U) / kRingEintrag);
constexpr UINT kRingGroesse = 1024U * 1024U;    // 4096 Stapel bis zum naechsten DISCARD
ID3D11Buffer* g_cbRing = nullptr;
ID3D11DeviceContext1* g_ctx1 = nullptr;
UINT g_ringStand = kRingGroesse;                // voll: der erste Eintrag beginnt mit DISCARD
int g_ringGeht = -1;                            // -1 ungeprueft, 0 nein, 1 ja
ID3D11SamplerState* g_sampler = nullptr;
// --- Ein zweiter Abtaster fuer die Vollbild-Durchgaenge ----------------
//
// `g_sampler` steht auf WRAP. Das ist fuer Kartentexturen richtig - sie
// kacheln, und ohne Wiederholung waere jede Wand einmal texturiert und
// danach verschmiert.
//
// Fuer einen VOLLBILDdurchgang ist es falsch. Der Gluehdurchgang zeichnet
// fuenfmal weich und greift dabei um bis zu drei Bildpunkte ueber den Rand
// hinaus. Mit WRAP holt er sich dort die GEGENUEBERLIEGENDE Kante: shank
// steht vor einem Lavastrom am unteren Bildrand, und quer ueber den OBEREN
// Rand liegt ein leuchtender Streifen.
//
// CLAMP holt stattdessen den Randbildpunkt selbst - genau das, was ein
// Weichzeichner am Rand tun soll.
ID3D11SamplerState* g_samplerRand = nullptr;
// Endrunde rc608: die Lightmaps. R_LoadLightmaps legt sie ohne Mipmaps und mit GL_CLAMP an (tr_bsp.cpp:250-254 OpenJK),
// Upload32 gibt Bildern ohne Mipmaps GL_LINEAR und keine Anisotropie (tr_image.cpp:739-753) - nicht den Abtaster der
// Texturen (r_ext_texture_filter_anisotropic 16).
ID3D11SamplerState* g_samplerLm = nullptr;
// AP5: Modellfenster mit Texturfilter aus (ModView Texture_SetFilter: GL_NEAREST) - nur waehrend zeichneModellAnsicht gesetzt
ID3D11SamplerState* g_samplerPunkt = nullptr;
bool g_modellPunkt = false;
bool g_modellOpak = false;   // AP5: Alpha-Blending aus (ModView: glDisable(GL_BLEND))
std::map<std::uint32_t, ID3D11BlendState*> g_blend;
std::map<std::uint32_t, ID3D11DepthStencilState*> g_depth;
std::map<std::uint32_t, ID3D11RasterizerState*> g_raster;
// mb1a1: Rasterzusatz des Modellfensters (holeRaster): Drahtgitter, beidseitig.
constexpr std::uint32_t kRasterDraht = 1U << 30;
constexpr std::uint32_t kRasterBeidseitig = 1U << 29;
constexpr std::uint32_t kRasterVorzug = 1U << 28;   // Kanten ueber der Flaeche (F4): zur Kamera gezogen
std::uint32_t g_modellRaster = 0;

// --- Das Renderziel ---------------------------------------------------
//
// Der Rasterer schreibt in ein Bild im Arbeitsspeicher, das danach als
// Textur hochgeladen wird. Der GPU-Weg zeichnet stattdessen direkt in eine
// Textur - dieselbe, die ImGui dann anzeigt. Deshalb braucht er ein eigenes
// Ziel samt Tiefenpuffer.
ID3D11Texture2D* g_zielTex = nullptr;
ID3D11RenderTargetView* g_zielRtv = nullptr;
ID3D11ShaderResourceView* g_zielSrv = nullptr;
ID3D11Texture2D* g_tiefeTex = nullptr;
ID3D11Texture2D* g_tiefeLesen = nullptr;   // Kopie zum Zuruecklesen (tiefeAbbilden)
// Die Tiefe des VORIGEN Bildes der Ansicht (rc594, tiefeAbbilden mit
// vorigesBild): beim Bewegen der Kamera ist sie laengst fertig, und die
// Gizmos muessen nicht auf die Karte warten.
ID3D11Texture2D* g_tiefeVorig = nullptr;
bool g_tiefeVorigDa = false;
ID3D11DepthStencilView* g_tiefeDsv = nullptr;
int g_zielW = 0;
int g_zielH = 0;
// rc608 Teil 9b: r_ext_multisample. Mit mehr als einer Probe ist g_zielTex das Bild mit Proben (nur Renderziel) und
// g_zielSrv zeigt auf das aufgeloeste g_zielAufTex, wie glCopyTexSubImage aus dem Bildpuffer des Spiels.
// g_zielVeraendert: seit dem letzten Aufloesen bemalt. g_tiefeMsSrv liest die Tiefe mit Proben (tiefeEinzeln).
int g_msaaWunsch = 1;
int g_zielProben = 1;
ID3D11Texture2D* g_zielAufTex = nullptr;
bool g_zielVeraendert = false;
// Der Zielsatz, in dessen aufgeloestem Bild das Spielgamma schon steht (spielGammaAnwenden mit Mehrfachabtastung; -1: keiner).
// Wer danach noch in das Ziel mit Proben zeichnete, verloere das Gamma beim naechsten Aufloesen - loeseAuf meldet es.
int g_gammaAufSatz = -1;
ID3D11ShaderResourceView* g_tiefeMsSrv = nullptr;
// Der ANDERE Zielsatz (rc592, siehe waehleZiel): solange Satz 0 gewaehlt
// ist, liegt hier die Vorschau, sonst die Kartenansicht. Umgeschaltet wird
// durch Tauschen - alle Stellen, die g_ziel*/g_tiefe* benutzen, zeichnen
// damit unveraendert in den gewaehlten Satz.
//
// Seit rc593 drei Saetze: 0 Ansicht, 1 Kameravorschau, 2 Himmelsportal. Was
// gerade NICHT gewaehlt ist, liegt hier je Satz geparkt.
struct ZielFelder {
    ID3D11Texture2D* tex = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    ID3D11Texture2D* tiefeTex = nullptr;
    ID3D11Texture2D* tiefeLesen = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11Texture2D* aufTex = nullptr;
    ID3D11ShaderResourceView* tiefeMsSrv = nullptr;
    int w = 0;
    int h = 0;
    int proben = 1;
    bool veraendert = false;
};
// rc608 Teil 13b: wie oft ein Patch seine Spalten und Zeilen gewechselt hat (Selbsttest).
std::uint64_t g_patchLodAenderungen = 0;
std::uint64_t g_patchLodMover = 0;   // rc608 Teil 13c
// Satz 3 (rc593): das Spiegelbild einer Portalflaeche.
// Satz 4 (zeitleiste1): ein Bild des Filmstreifens der Zeitleiste.
// Satz 5 (rc608 Teil 11): das Spielbild des Karten-Editors (kZielKarteneditor).
// Satz 6 (rc608 Teil 13b): sein Himmelsportal (kZielKarteneditorPortal).
// Satz 7 (rc609 P): seine Spiegel- bzw. Portalsicht (kZielKarteneditorSpiegel).
constexpr int kZielSaetze = 8;
ZielFelder g_geparkt[kZielSaetze];
void gibZielFelderFrei(ZielFelder& z) {
    if (z.srv != nullptr) { z.srv->Release(); }
    if (z.rtv != nullptr) { z.rtv->Release(); }
    if (z.tex != nullptr) { z.tex->Release(); }
    if (z.dsv != nullptr) { z.dsv->Release(); }
    if (z.tiefeTex != nullptr) { z.tiefeTex->Release(); }
    if (z.tiefeLesen != nullptr) { z.tiefeLesen->Release(); }
    if (z.aufTex != nullptr) { z.aufTex->Release(); }
    if (z.tiefeMsSrv != nullptr) { z.tiefeMsSrv->Release(); }
    z = ZielFelder{};
}
int g_zielSatz = 0;
// Zaehlt die Bilder der Ansicht (neuesBild) - siehe Netzpuffer::dynBild.
std::uint64_t g_bildNummer = 1;
// Himmelsportal (rc593): >= 0 heisst, das Bild dieses Satzes steht zu Beginn im
// Ziel und die Karte zeichnet keinen Himmel.
int g_himmelPortalSatz = -1;
// Mit Mehrfachabtastung tauscht die Hauptszene ihr Ziel mit dem des Portalsatzes, statt dessen Bild zu kopieren (zeichneKarte,
// erster Durchgang) - danach steht das Portalbild nur noch im Ziel der Hauptszene. Gilt bis zum naechsten setzeHimmelPortal.
bool g_portalGetauscht = false;
// GL_State(0) und die Rechtecke innen an der Box: ohne Keule, auch im gespiegelten Bild.
std::uint32_t himmelMerkmale(std::uint32_t f) { return (f & ~static_cast<std::uint32_t>(kCullBack)) | kCullNone; }
// Die Himmelsbox: bhed/himmelbox.h. Eine Liste je Netz der Karte.
HimmelVorgabe g_himmelVorgabe;
HimmelBox g_himmelBox;
const void* g_himmelBoxNetz = nullptr;
std::size_t g_himmelBoxStand = 0U;
const TextureSet* g_himmelBoxBilder = nullptr;
std::vector<HimmelRechteck> g_himmelRechtecke;
ID3D11Buffer* g_himmelVb = nullptr;
ID3D11Buffer* g_himmelIb = nullptr;
std::size_t g_himmelPlaetze = 0U;
// Spiegel (rc593): >= 0 heisst, Portalflaechen bekommen das Bild dieses
// Satzes unter ihre Stufen gelegt.
int g_spiegelSatz = -1;
// Im Spiegel- oder Portaldurchgang (g_nebenSicht): die Schnittebene, beim
// Spiegel dazu die umgedrehte Wicklung (g_spiegelnd).
bool g_spiegelnd = false;
bool g_nebenSicht = false;
float g_clip[4] = {0.0F, 0.0F, 0.0F, 1.0F};

// Hochgeladene Karten-Texturen, nach Platz im Texturensatz.
//
// Ohne diesen Zwischenspeicher wuerde jede Textur JE BILD neu hochgeladen -
// bei 102 Texturen und 60 Bildern je Sekunde waere das mehr Arbeit als der
// Rasterer je hatte.
// TEMPO (12.11.2026): als Feld nach Platz (bhed/nachplatz.h) statt als Baum - holeBild und holeLightmap fragen je
// Zeichenaufruf zwei- bis dreimal nach ihrem Platz, im Baum waren das rund 10 bis 15 % des Hauptfadens im Spielbild.
NachPlatz<ID3D11ShaderResourceView*> g_bilder;
// Woraus jedes Bild hochgeladen wurde (Zeiger auf die Pixel, Breite, Hoehe).
// Zweite Sicherung neben vergissKarte(): passt die Quelle nicht mehr,
// wird neu hochgeladen statt das alte Bild zu zeigen.
struct BildQuelle {
    const void* px = nullptr;
    int w = 0;
    int h = 0;
    bool operator==(const BildQuelle& o) const { return px == o.px && w == o.w && h == o.h; }
};
NachPlatz<BildQuelle> g_bildQuelle;
NachPlatz<BildQuelle> g_lightmapQuelle;
int g_veraltet = 0;

// Die Lightmaps, getrennt.
//
// Sie liegen in `BspGeometry::lightmaps`, NICHT im Texturensatz - und genau
// diese Verwechslung war der erste Fehler des GPU-Wegs: `Batch::lightmap`
// wurde in `textures->byShader` nachgeschlagen. Das gab meist nichts, der
// Shader multiplizierte mit einer leeren Textur, und jede Flaeche MIT
// Lightmap kam schwarz heraus. Die Lava - ohne Lightmap - sah richtig aus.
//
// Ein Bild, auf dem genau ein Ding stimmt, ist der beste Hinweis: es zeigt,
// welche Eigenschaft die schwarzen Flaechen von der richtigen unterscheidet.
NachPlatz<ID3D11ShaderResourceView*> g_lightmaps;
// Der Inhaltsstand je hochgeladener Lightmap (BspGeometry::lightmapStand).
NachPlatz<std::uint32_t> g_lightmapStandGpu;

ID3D11Device* dev() {
    return static_cast<ID3D11Device*>(render::d3dDevice());
}
ID3D11DeviceContext* ctx() {
    return static_cast<ID3D11DeviceContext*>(render::d3dContext());
}

// --- Zeitmessung auf der Grafikkarte ----------------------------------
//
// Drei Saetze Abfragen im Ring. Geschrieben wird in `g_messJetzt`,
// abgeholt wird der AELTESTE - der ist dann zwei Bilder alt und mit
// grosser Wahrscheinlichkeit fertig. Ist er es nicht, wird nichts
// abgeholt und nichts gewartet.
//
// Warum nicht ein Satz? Weil GetData auf einen Wert aus DEMSELBEN Bild
// die CPU anhaelt, bis die Karte durch ist. Das misst dann das Warten
// und macht aus 300 fps 60.
//
// D3D11_ASYNC_GETDATA_DONOTFLUSH ist kein Beiwerk: ohne das Wort schiebt
// jede Abfrage den Befehlsstrom vorzeitig los.
constexpr int kMessTiefe = 5;
constexpr int kAbschnitte = static_cast<int>(Abschnitt::kAnzahl);

struct MessSatz {
    ID3D11Query* disjoint = nullptr;
    ID3D11Query* anfang[kAbschnitte] = {nullptr};
    ID3D11Query* ende[kAbschnitte] = {nullptr};
    // Welche Abschnitte in DIESEM Bild wirklich beide Marken bekommen
    // haben. Ein Abschnitt, der nur begonnen wurde, darf nicht abgeholt
    // werden - GetData auf eine Abfrage, die nie mit End() geschlossen
    // wurde, wird niemals fertig.
    bool vollstaendig[kAbschnitte] = {false};
    bool begonnen[kAbschnitte] = {false};
    bool offen = false;   // zwischen bildBeginnt und bildFertig
    bool abzuholen = false;
};

MessSatz g_mess[kMessTiefe];
int g_messJetzt = 0;
bool g_messGeht = false;      // Zeitmarken vom Geraet unterstuetzt?
bool g_messVersucht = false;
// -1 heisst "nicht gemessen". Das muss fuer JEDEN Abschnitt gelten.
//
// Vorher stand hier `float g_messWert[kAbschnitte] = {-1.0F};`. Das belegt
// nur Element 0 mit -1; die uebrigen sieben bekommen 0. In shanks
// rc530-Protokoll stand deshalb bei 0 Zeichenaufrufen:
//
//     Karte deckend   -1.000      <- ehrlich
//     Karte gemischt   0.000      <- gelogen, es wurde nie gemessen
//     ... sechs weitere 0.000
//
// Eine 0,000 ms liest sich wie "gemessen und schnell". Kein Uebersetzer
// meldet das, auch nicht mit -Wall -Wextra -Wmissing-field-initializers.
// `tools/lint_feldinit.py` prueft es jetzt.
//
// Dieselbe Lehre wie bei den Spaltenbreiten und bei den Protokolloechern:
// eine Zahl, die man nicht gesetzt hat, ist keine Zahl, die stimmt.
constexpr std::array<float, kAbschnitte> keineMessungen() {
    std::array<float, kAbschnitte> a{};
    for (float& w : a) { w = -1.0F; }
    return a;
}
std::array<float, kAbschnitte> g_messWert = keineMessungen();

void gibMessungenFrei() {
    for (MessSatz& m : g_mess) {
        if (m.disjoint != nullptr) { m.disjoint->Release(); m.disjoint = nullptr; }
        for (int i = 0; i < kAbschnitte; ++i) {
            if (m.anfang[i] != nullptr) { m.anfang[i]->Release(); m.anfang[i] = nullptr; }
            if (m.ende[i] != nullptr) { m.ende[i]->Release(); m.ende[i] = nullptr; }
            m.vollstaendig[i] = false;
            m.begonnen[i] = false;
        }
        m.offen = false;
        m.abzuholen = false;
    }
    g_messJetzt = 0;
    g_messGeht = false;
    g_messVersucht = false;
    for (float& w : g_messWert) { w = -1.0F; }
}

// Legt die Abfragen an, einmal. Schlaegt das fehl - Merkmalsstufe 9.x
// kennt keine Zeitmarken -, wird nicht erneut versucht und nicht gemessen.
bool messungBereit() {
    if (g_messVersucht) { return g_messGeht; }
    g_messVersucht = true;
    ID3D11Device* d = dev();
    if (d == nullptr) { return false; }
    for (MessSatz& m : g_mess) {
        D3D11_QUERY_DESC qd{};
        qd.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
        if (FAILED(d->CreateQuery(&qd, &m.disjoint))) {
            gibMessungenFrei();
            g_messVersucht = true;
            return false;
        }
        qd.Query = D3D11_QUERY_TIMESTAMP;
        for (int i = 0; i < kAbschnitte; ++i) {
            if (FAILED(d->CreateQuery(&qd, &m.anfang[i])) ||
                FAILED(d->CreateQuery(&qd, &m.ende[i]))) {
                gibMessungenFrei();
                g_messVersucht = true;
                return false;
            }
        }
    }
    g_messGeht = true;
    return true;
}

// Den aeltesten Satz abholen, wenn er fertig ist.
void holeMessung() {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr) { return; }
    MessSatz& m = g_mess[(g_messJetzt + 1) % kMessTiefe];
    if (!m.abzuholen) { return; }

    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj{};
    if (c->GetData(m.disjoint, &dj, sizeof(dj),
                   D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) {
        return;   // noch nicht fertig - naechstes Bild wieder
    }
    m.abzuholen = false;
    // Die Uhr wurde waehrenddessen verstellt (Energiesparen, ein anderer
    // Prozess). Die Werte dieses Bildes sind wertlos; die alten bleiben
    // stehen, statt dass eine Zahl springt.
    if (dj.Disjoint != 0 || dj.Frequency == 0) { return; }

    for (int i = 0; i < kAbschnitte; ++i) {
        if (!m.vollstaendig[i]) { continue; }
        UINT64 a = 0;
        UINT64 e = 0;
        if (c->GetData(m.anfang[i], &a, sizeof(a),
                       D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK ||
            c->GetData(m.ende[i], &e, sizeof(e),
                       D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) {
            continue;
        }
        if (e < a) { continue; }
        g_messWert[i] = static_cast<float>(
            (static_cast<double>(e - a) * 1000.0) /
            static_cast<double>(dj.Frequency));
    }
}

// Ein Shaderpaar besorgen - uebersetzen, falls es noch keins gibt.
//
// Fehler beim Uebersetzen geben nullptr zurueck und werden NICHT still
// verschluckt: ein Stapel, der ohne Shader gezeichnet wird, ist unsichtbar,
// und ein unsichtbarer Stapel sieht aus wie ein Loch in der Karte. Der
// Aufrufer soll das melden koennen.
// --- Shader mit Debugangaben uebersetzen -------------------------------
//
// RenderDoc kann einen Shader nur dann schrittweise verfolgen, wenn er die
// Namen der Konstanten und die Quellzeilen mitbekommen hat. Dafuer sind
// zwei Fahnen zustaendig (RenderDoc, "How do I debug a shader?"):
//
//   D3DCOMPILE_DEBUG              Namen und Quellzeilen bleiben drin
//   D3DCOMPILE_SKIP_OPTIMIZATION  ohne sie springt der Ablauf wild
//
// NICHT immer an: der Shader wird groesser und langsamer, und behaved soll
// im Alltag schnell sein. `BHED_D3D_SHADERDEBUG=1` schaltet sie ein, wenn
// jemand tatsaechlich eine Aufnahme macht.
// FIX5 P35: das Profil der Vertex-Shader von Karte und Figuren. Ihre tcMod-Kette, turb und deformVertexes sind mit precise
// geschrieben (Bit fuer Bit wie das Spiel). vs_4_x kennt kein precise je Anweisung, nur den Kopf ohne refactoringAllowed - der
// Treiber der Intel UHD Graphics hielt sich daran nicht (ctest turbgpu/defgpu: vs_4_0 bis 38000 von 131072 Werten daneben, WARP 0);
// vs_5_0 traegt [precise] an jeder Anweisung und rechnet auf beiden bitgleich. Ab Merkmalsstufe 11_0 also vs_5_0, darunter vs_4_0.
const char* kartenVsZiel(ID3D11Device* d) {
    return (d != nullptr && d->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0) ? "vs_5_0" : "vs_4_0";
}

UINT uebersetzFahnen() {
    static UINT wert = 0xFFFFFFFFU;
    if (wert == 0xFFFFFFFFU) {
        const char* e = std::getenv("BHED_D3D_SHADERDEBUG");
        wert = (e != nullptr && e[0] == '1')
                   ? (D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION)
                   : 0U;
    }
    return wert;
}

// --- Alle Shader laufen hier durch (rc596) -------------------------------
//
// Gemessen bei shank (Ruckler-Rekorder, md_am_sith, freies Fliegen): ein
// Bild brauchte 816 ms, fast alles in D3DCompile fuer den Lichtshader -
// er wurde erst uebersetzt, als das erste dynamische Licht ins Bild kam.
// Gezaehlt wird jeder angelegte Shader; der Selbsttest prueft, dass nach dem
// Laden der Karte keiner mehr dazukommt.
int g_shaderAngelegt = 0;

// --- Der Shader-Speicher auf der Platte ------------------------------------
//
// Uebersetzte Shader kommen nach %APPDATA%\behaved\shader, je einer als
// Datei. Der Name ist ein Pruefwert ueber alles, was das Ergebnis bestimmt:
// Quelltext, Einstieg, Ziel, Schalter und die Fassung von behaved (eine neue
// Fassung uebersetzt neu, falls sich am Shadertext etwas geaendert hat). Jede
// Datei traegt Laenge und Pruefsumme; passt etwas nicht, wird einfach
// uebersetzt. Ab dem zweiten Start entfaellt das Uebersetzen fast ganz.
std::uint64_t fnv(std::uint64_t h, const void* daten, std::size_t n) {
    const auto* b = static_cast<const unsigned char*>(daten);
    for (std::size_t i = 0; i < n; ++i) {
        h = (h ^ b[i]) * 1099511628211ULL;
    }
    return h;
}

std::string shaderOrdner() {
    static const std::string ordner = [] {
        std::string o = platform::settingsDirectory();
        if (o.empty()) {
            return std::string();
        }
        o += "\\shader";
        CreateDirectoryW(::bhed::utf8Pfad(o).wstring().c_str(), nullptr);
        return o;
    }();
    return ordner;
}

constexpr std::uint32_t kSpeicherMarke = 0x43534842U;   // "BHSC"

ID3DBlob* ausSpeicher(const std::string& pfad) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, ::bhed::utf8Pfad(pfad).wstring().c_str(), L"rb") != 0 || f == nullptr) {
        return nullptr;
    }
    std::uint32_t kopf[2] = {0, 0};
    std::uint64_t pruef = 0;
    ID3DBlob* blob = nullptr;
    if (std::fread(kopf, sizeof(kopf), 1, f) == 1 && std::fread(&pruef, sizeof(pruef), 1, f) == 1 &&
        kopf[0] == kSpeicherMarke && kopf[1] > 0U && kopf[1] < (16U << 20) &&
        SUCCEEDED(D3DCreateBlob(kopf[1], &blob)) && blob != nullptr) {
        if (std::fread(blob->GetBufferPointer(), 1, kopf[1], f) != kopf[1] ||
            fnv(1469598103934665603ULL, blob->GetBufferPointer(), kopf[1]) != pruef) {
            blob->Release();
            blob = nullptr;
        }
    }
    std::fclose(f);
    return blob;
}

void inSpeicher(const std::string& pfad, ID3DBlob* blob) {
    const std::string vorlaeufig = pfad + ".neu";
    FILE* f = nullptr;
    if (_wfopen_s(&f, ::bhed::utf8Pfad(vorlaeufig).wstring().c_str(), L"wb") != 0 || f == nullptr) {
        return;
    }
    const std::uint32_t kopf[2] = {kSpeicherMarke, static_cast<std::uint32_t>(blob->GetBufferSize())};
    const std::uint64_t pruef = fnv(1469598103934665603ULL, blob->GetBufferPointer(), blob->GetBufferSize());
    const bool ok = std::fwrite(kopf, sizeof(kopf), 1, f) == 1 && std::fwrite(&pruef, sizeof(pruef), 1, f) == 1 &&
                    std::fwrite(blob->GetBufferPointer(), 1, blob->GetBufferSize(), f) == blob->GetBufferSize();
    std::fclose(f);
    const std::wstring w = ::bhed::utf8Pfad(vorlaeufig).wstring();
    if (!ok || MoveFileExW(w.c_str(), ::bhed::utf8Pfad(pfad).wstring().c_str(), MOVEFILE_REPLACE_EXISTING) == 0) {
        DeleteFileW(w.c_str());
    }
}

HRESULT d3dUebersetzen(LPCVOID quelle, SIZE_T laenge, LPCSTR name, const D3D_SHADER_MACRO* defs,
                       ID3DInclude* include, LPCSTR einstieg, LPCSTR ziel, UINT fahnen1, UINT fahnen2,
                       ID3DBlob** code, ID3DBlob** fehler) {
    ++g_shaderAngelegt;
    std::string pfad;
    if (defs == nullptr && include == nullptr && !shaderOrdner().empty()) {
        std::uint64_t h = 1469598103934665603ULL;
        h = fnv(h, quelle, laenge);
        for (const char* t : {einstieg, ziel, static_cast<const char*>(kFassung)}) {
            if (t != nullptr) { h = fnv(h, t, std::strlen(t) + 1U); }
        }
        h = fnv(h, &fahnen1, sizeof(fahnen1));
        h = fnv(h, &fahnen2, sizeof(fahnen2));
        char z[24];
        std::snprintf(z, sizeof(z), "%016llx", static_cast<unsigned long long>(h));
        pfad = shaderOrdner() + "\\" + z + ".cso";
        if (ID3DBlob* gemerkt = ausSpeicher(pfad)) {
            *code = gemerkt;
            if (fehler != nullptr) { *fehler = nullptr; }
            return S_OK;
        }
    }
    diag::detail(std::string("Shader uebersetzt: ") + (name != nullptr ? name : "?") + " " + (ziel != nullptr ? ziel : ""));
    const HRESULT hr = D3DCompile(quelle, laenge, name, defs, include, einstieg, ziel, fahnen1, fahnen2, code, fehler);
    if (SUCCEEDED(hr) && !pfad.empty() && code != nullptr && *code != nullptr) {
        inSpeicher(pfad, *code);
    }
    return hr;
}

// --- Die Lagen im Stapelpuffer AUS DEM SHADER lesen ---------------------
//
// gpuconst.h rechnet die Lagen von Hand nach den HLSL-Packregeln aus. Einmal
// lag die Rechnung daneben: nach `float gDeform[4]` belegt das LETZTE
// Element nur .x seines Viererblocks, und `gDeformSpread` rutscht in .y
// dahinter - Lage 29, nicht 32. Der Shader las fuer den Ortsanteil der
// Welle eine Null, und der Lavafall in md_am_sith "pulsierte nur".
//
// Deshalb fragt der erste uebersetzte Vertexshader MIT Welle (nur dort ist
// der ganze Block in Gebrauch; sonst streicht der Uebersetzer ihn) den
// Uebersetzer selbst
// (D3DReflect) und vergleicht mit den Konstanten. Eine Abweichung steht im
// Protokoll, statt als falsches Bild aufzufallen.
void pruefeStapelLagen(ID3DBlob* vsBlob) {
    static bool geprueft = false;
    if (geprueft || vsBlob == nullptr) {
        return;
    }
    geprueft = true;
    struct Soll { const char* name; std::size_t at; };
    const Soll soll[] = {{"gTcM0", kTcM0At}, {"gTcO01", kTcO01At},
                         {"gRgb", kRgbAt}, {"gAlphaSchwelle", kAlphaAt},
                         {"gDeform", kDeformAt}, {"gDeformSpread", kDeformSpreadAt},
                         {"gWolkenHoehe", kWolkenAt}, {"gPortalWeite", kPortalWeiteAt},
                         {"gDeformArt", kDeformArtAt}, {"gDeformMove", kDeformMoveAt}, {"gBulge", kBulgeAt},
                         {"gDeformNormal", kDeformNormalAt},
                         {"gTcGenS", kTcGenSAt}, {"gTcGenT", kTcGenTAt}, {"gTcM1", kTcM1At},
                         {"gTcM2", kTcM2At}, {"gTcM3", kTcM3At}, {"gTcO23", kTcO23At}, {"gTcArt", kTcArtAt}};
    std::string z = "GPU-Stapelpuffer (aus dem Shader gelesen):";
    const bool gut = cbLagenPruefen(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), "JeStapel", soll, 0U, false, z);
    z += gut ? " - passt" : " - WEICHT AB";
    diag::detail(z);
    if (!gut) {
        diag::write(diag::Level::Error, z);
    }
}

// P60: dasselbe fuer den Stufenpuffer der Figuren (JeStufe, b3) - die Schreiber unten (stufenWerte, texModWerte,
// deformWerte, entityWerte, Auge und Achsen) nehmen die Lagen aus gpushader.h, der Figur-Vertex-Shader muss sie ebenso
// packen. Einmal beim ersten Figurenshader; eine Abweichung ist ein Fehler im Protokoll.
void pruefeStufenLagen(ID3DBlob* vsBlob) {
    static bool geprueft = false;
    if (geprueft || vsBlob == nullptr) {
        return;
    }
    geprueft = true;
    std::string z = "GPU-Stufenpuffer (aus dem Shader gelesen):";
    const bool gut = cbLagenPruefen(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), "JeStufe", kStufenLagen,
                                    kStufeFloats, true, z);
    z += gut ? " - passt" : " - WEICHT AB";
    diag::detail(z);
    if (!gut) {
        diag::write(diag::Level::Error, z);
    }
}

ShaderPaar* holeShader(std::uint32_t features, int numTexMods,
                       std::string* fehler) {
    const std::uint64_t schnell = static_cast<std::uint64_t>(features) |
                                  (static_cast<std::uint64_t>(static_cast<std::uint32_t>(numTexMods)) << 32);
    if (const auto sch = g_shaderSchnell.find(schnell); sch != g_shaderSchnell.end()) {
        return sch->second;
    }
    const std::string name = shaderName(features, numTexMods);
    const auto it = g_shader.find(name);
    if (it != g_shader.end()) {
        g_shaderSchnell[schnell] = &it->second;
        return &it->second;
    }
    // Einmal gescheitert, immer gescheitert: sonst lief D3DCompile fuer
    // jeden Zeichenaufruf dieser Art in jedem Bild neu (Code-Pruefung rc592).
    static std::set<std::string> kaputt;
    if (kaputt.count(name) != 0U) {
        if (fehler != nullptr) { *fehler = "Shader nicht uebersetzbar (" + name + ")"; }
        return nullptr;
    }
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }

    const std::string vsSrc = vertexShaderHlsl(features, numTexMods);
    const std::string psSrc = pixelShaderHlsl(features);

    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* err = nullptr;
    auto meldung = [&](const char* was) {
        if (fehler != nullptr) {
            *fehler = std::string(was) + " (" + name + ")";
            if (err != nullptr) {
                *fehler += ": ";
                *fehler += static_cast<const char*>(err->GetBufferPointer());
            }
        }
    };

    if (FAILED(d3dUebersetzen(vsSrc.data(), vsSrc.size(), name.c_str(), nullptr,
                          nullptr, "main", kartenVsZiel(d), uebersetzFahnen(), 0, &vsBlob, &err))) {
        meldung("Vertex-Shader nicht uebersetzbar");
        if (err != nullptr) { err->Release(); }
        kaputt.insert(name);
        return nullptr;
    }
    // Auch nach einem Erfolg kann err Warnungen tragen - freigeben.
    if (err != nullptr) { err->Release(); err = nullptr; }
    if ((features & kDeform) != 0U) {
        pruefeStapelLagen(vsBlob);
    }
    // DEF1 P46: die Wolkenstufe rechnet ihre tcMod-Kette im Pixel-Shader (wolkenPsZiel)
    const char* const psZiel = (features & kWolke) != 0U ? wolkenPsZiel(d->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0) : "ps_4_0";
    if (FAILED(d3dUebersetzen(psSrc.data(), psSrc.size(), name.c_str(), nullptr,
                          nullptr, "main", psZiel, uebersetzFahnen(), 0, &psBlob, &err))) {
        meldung("Pixel-Shader nicht uebersetzbar");
        kaputt.insert(name);
        if (err != nullptr) { err->Release(); }
        vsBlob->Release();
        return nullptr;
    }

    ShaderPaar p;
    d->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                          nullptr, &p.vs);
    d->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(),
                         nullptr, &p.ps);

    // Der Aufbau einer Ecke. Muss zu VSIn in gpushader.cpp passen - und zu
    // dem, was gleich in den Vertexpuffer geschrieben wird. Drei Stellen,
    // eine Wahrheit; wenn hier etwas verrutscht, sieht man verzerrte
    // Geometrie.
    const D3D11_INPUT_ELEMENT_DESC ein[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 32,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 40,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    // --- Die Zahl aus dem Feld nehmen, nicht danebenschreiben ------------
    //
    // Hier stand eine 5, waehrend das Feld sechs Eintraege hatte: ein
    // abgebrochener Lauf hatte `TEXCOORD 2` fuer die Autosprite-Mitte
    // ergaenzt. In rc457 habe ich das Feld aus `Ecke` wieder entfernt und
    // diesen Eintrag uebersehen - der Vertexshader kennt kein TEXCOORD2,
    // `CreateInputLayout` schlug fehl, `p.layout` blieb null, und JEDER
    // Zeichenaufruf wurde uebersprungen: "0 Aufrufe, 938 uebersprungen".
    //
    // Eine Zahl, die neben dem Feld steht, das sie zaehlt, laeuft irgendwann
    // davon. `std::size` kann das nicht.
    d->CreateInputLayout(ein, static_cast<UINT>(std::size(ein)),
                         vsBlob->GetBufferPointer(),
                         vsBlob->GetBufferSize(), &p.layout);

    vsBlob->Release();
    psBlob->Release();
    if (err != nullptr) { err->Release(); err = nullptr; }

    if (p.vs == nullptr || p.ps == nullptr || p.layout == nullptr) {
        meldung("Shader angelegt, aber unvollstaendig");
        if (p.vs != nullptr) { p.vs->Release(); }
        if (p.ps != nullptr) { p.ps->Release(); }
        if (p.layout != nullptr) { p.layout->Release(); }
        kaputt.insert(name);
        return nullptr;
    }
    g_shader[name] = p;
    ShaderPaar* neu = &g_shader[name];
    g_shaderSchnell[schnell] = neu;
    return neu;
}

// Die Mischformel als Zustand. Nach Blend abgelegt, damit jeder nur einmal
// angelegt wird.
// --- Tiefe und Keulen: berechnet, aber nie gesetzt ---------------------
//
// `PipelineState` traegt seit rc39x `depthWrite`, `depthTestEqual` und
// `depthTestOff`, und die Merkmalsbits `kCullNone`/`kCullBack` stehen
// ebenfalls fest. Angewandt wurde nichts davon: `g_depth` und `g_raster`
// wurden angelegt und beim Aufraeumen freigegeben, aber nie gefuellt und
// nie gesetzt. Direct3D nahm also durchweg seine Vorgaben -
// `DepthFunc = LESS`, `DepthWriteMask = ALL`, `CullMode = BACK`.
//
// Was daraus folgte:
//
//   * Gemischte Flaechen SCHRIEBEN Tiefe. Was hinter Glas oder Rauch
//     liegt, wurde danach verworfen.
//   * `depthFunc equal` - die uebliche Redewendung fuer eine zweite Stufe
//     auf derselben Flaeche - wurde als LESS gerechnet und verwarf alles.
//   * `cull twosided` (789 Vorkommen) und `cull back` galten nicht;
//     zweiseitige Flaechen zeigten nur eine Seite.
//
// Der Schluessel ist der Zustand selbst, nicht sein Name: gleiche
// Einstellungen teilen sich einen Zustand, und mehr als eine Handvoll
// verschiedene kommen nicht vor.
// --- Ein Schalter zum Halbieren des Suchraums --------------------------
//
// rc434 brachte zwei neue Zustandsarten auf einmal, und shanks Bild war
// danach falsch. Welche der beiden es war, liess sich von hier aus nicht
// entscheiden - und Raten hat in diesem Projekt jedes Mal eine Runde
// gekostet.
//
// Deshalb: EIN Bau, drei Laeufe.
//
//     BHED_D3D_STATES=0   keine der beiden (Stand vor rc434)
//     BHED_D3D_STATES=1   nur Tiefe
//     BHED_D3D_STATES=2   nur Keulen
//     (nicht gesetzt)     beide - die Vorgabe
//
// Die Zahl steht auch im Absturzbericht, damit ein Bild nicht ohne sie
// zurueckkommt.
int zustandsSchalter() {
    static int wert = -1;
    if (wert < 0) {
        const char* e = std::getenv("BHED_D3D_STATES");
        wert = (e != nullptr) ? std::atoi(e) : 3;
        if (wert < 0 || wert > 3) { wert = 3; }
    }
    return wert;
}

bool tiefeAn() { return (zustandsSchalter() & 1) != 0; }
bool keulenAn() { return (zustandsSchalter() & 2) != 0; }

ID3D11DepthStencilState* holeTiefe(const PipelineState& p) {
    // Der Schluessel muss die Mischart mitfuehren: sie entscheidet ueber das
    // Schreiben mit. Ohne sie teilten sich eine deckende und eine gemischte
    // Flaeche mit gleichem depthWrite einen Zustand.
    const std::uint32_t schluessel =
        (p.depthWrite ? 1U : 0U) | (p.depthTestEqual ? 2U : 0U) |
        (p.depthTestOff ? 4U : 0U) |
        ((p.blend == Blend::Opaque) ? 8U : 0U) |
        (g_auswahlMarke ? 16U : 0U);
    const auto it = g_depth.find(schluessel);
    if (it != g_depth.end()) {
        return it->second;
    }
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthEnable = TRUE;
    // --- DECKEND schreibt IMMER Tiefe ---------------------------------
    //
    // `PipelineState::depthWrite` kommt aus dem Shaderskript und steht dort
    // auf FALSE, solange das Wort `depthwrite` nicht ausdruecklich
    // dasteht - also bei fast jeder Flaeche der Karte.
    //
    // Die erste Fassung von rc434 nahm das Feld allein als Antwort. Damit
    // schrieb NICHTS mehr Tiefe, der Tiefenpuffer blieb auf eins, und alles
    // zeichnete uebereinander: shanks Bild zeigte die Lavalandschaft durch
    // das ganze Gebaeude hindurch.
    //
    // Der Rasterer stellt die Frage anders (mapview.cpp:3012):
    //
    //     if (p.blend == BlendMode::Opaque || p.depthWrite) { depth = z; }
    //
    // Deckend schreibt immer; gemischt nur mit ausdruecklichem
    // `depthwrite`. Genau so macht es die Engine - sie loescht die
    // Tiefenmaske fuer jede Stufe mit blendFunc, ausser das Wort stand da
    // (tr_shader.cpp:1444).
    const bool schreibt = (p.blend == Blend::Opaque) || p.depthWrite;
    dd.DepthWriteMask = schreibt ? D3D11_DEPTH_WRITE_MASK_ALL
                                 : D3D11_DEPTH_WRITE_MASK_ZERO;
    if (p.depthTestOff) {
        // `depthFunc disable` heisst in der Engine: immer zeichnen. Der
        // Test faellt weg, das Schreiben nicht zwangslaeufig.
        dd.DepthFunc = D3D11_COMPARISON_ALWAYS;
    } else if (p.depthTestEqual) {
        // `depthFunc equal`. NICHT D3D11_COMPARISON_EQUAL: die Tiefe wurde
        // im ersten Durchgang mit einer anderen Rechnung erzeugt, und ein
        // Vergleich auf Gleichheit bei Fliesskomma trifft dann fast nie.
        // Die Engine meint "auf der schon gezeichneten Flaeche liegend",
        // und das ist LESS_EQUAL - genau das, was der Rasterer als
        // `folgestufe` fuehrt (mapview.cpp:2639, `z > depth[at]` statt
        // `z >= depth[at]`).
        dd.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    } else {
        // Der Rasterer hat als Vorgabe LEqual (mapview.cpp:1051), nicht
        // Less. Bei zwei Flaechen auf derselben Tiefe gewinnt damit die
        // spaeter gezeichnete - das ist gewollt und die Voraussetzung
        // dafuer, dass Zusatzstufen ueberhaupt sichtbar werden koennen.
        dd.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    }
    // rc610 R2a (siehe g_auswahlMarke): wer Tiefe schreibt, schreibt den Stencil-Bezug (0, beim gewaehlten Mover 1); ein
    // gewaehlter Mover schreibt ihn auch ohne Tiefe. Gemischte Flaechen der anderen lassen ihn stehen.
    dd.StencilEnable = (schreibt || g_auswahlMarke) ? TRUE : FALSE;
    dd.StencilReadMask = 0xFF;
    dd.StencilWriteMask = 0x01;
    dd.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
    dd.FrontFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
    dd.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
    dd.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
    dd.BackFace = dd.FrontFace;
    ID3D11DepthStencilState* st = nullptr;
    if (FAILED(d->CreateDepthStencilState(&dd, &st))) {
        return nullptr;
    }
    g_depth[schluessel] = st;
    return st;
}

ID3D11RasterizerState* holeRaster(std::uint32_t features) {
    // Die Keulbits UND polygonOffset - alles andere aendert den
    // Rasterzustand nicht.
    // Im Spiegel ist die Wicklung umgedreht (rc593) - eigener Schluessel.
    const std::uint32_t schluessel =
        (features & (kCullNone | kCullBack | kPolygonOffset)) | (g_spiegelnd ? (1U << 31) : 0U) | g_modellRaster;
    const auto it = g_raster.find(schluessel);
    if (it != g_raster.end()) {
        return it->second;
    }
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = (schluessel & kRasterDraht) != 0U ? D3D11_FILL_WIREFRAME : D3D11_FILL_SOLID;   // mb1a1
    if ((schluessel & (kCullNone | kRasterBeidseitig)) != 0U) {
        rd.CullMode = D3D11_CULL_NONE;
    } else if ((schluessel & kCullBack) != 0U) {
        // `cull back` der Engine wirft die VORDERE Seite weg.
        //
        // Das ist keine Verwechslung: in Quake-III-Shadern heisst
        // `cull back` "die Rueckseite ist die sichtbare", also wird die
        // Vorderseite verworfen (tr_shade.c, GL_CULL mit CT_BACK_SIDED ->
        // glCullFace(GL_FRONT)).
        rd.CullMode = D3D11_CULL_FRONT;
    } else {
        rd.CullMode = D3D11_CULL_BACK;
    }
    // Die Ecken kommen im Uhrzeigersinn aus dem BSP - im Spiegelbild
    // erscheinen sie gegen den Uhrzeigersinn.
    rd.FrontCounterClockwise = g_spiegelnd ? TRUE : FALSE;
    rd.DepthClipEnable = TRUE;
    // --- polygonOffset ------------------------------------------------
    //
    // 173 Vorkommen in den Shadern: Brandspuren, Schilder, Blut - alles,
    // was FLACH AUF einer Wand liegt. Ohne Vorsprung kaempfen die beiden
    // Flaechen um dieselbe Tiefe und flimmern gegeneinander.
    //
    // `kPolygonOffset` war gesetzt, gepackt und in den Shadernamen
    // aufgenommen - angewandt wurde es NIRGENDS. Weder im Shader noch im
    // Rasterzustand; `D3D11_RASTERIZER_DESC rd{}` setzt DepthBias auf null,
    // und dabei blieb es.
    //
    // Die Engine ruft `qglPolygonOffset(r_offsetFactor, r_offsetUnits)` mit
    // Faktor -1 und 2 Einheiten (tr_shade.c, r_offsetfactor/-units). In
    // Direct3D sind das dieselben zwei Zahlen, nur mit umgekehrtem
    // Vorzeichen: hier zieht ein NEGATIVER Wert zur Kamera.
    //
    // `SlopeScaledDepthBias` ist der wichtigere der beiden - er waechst mit
    // der Schraege der Flaeche. Genau darum geht es auch dem Rasterer: "in
    // der Ferne muss der Vorsprung groesser sein als in der Naehe"
    // (mapview.cpp:2101).
    if ((schluessel & (kPolygonOffset | kRasterVorzug)) != 0U) {
        rd.DepthBias = -2;
        rd.SlopeScaledDepthBias = -1.0F;
        rd.DepthBiasClamp = 0.0F;
    }
    ID3D11RasterizerState* st = nullptr;
    if (FAILED(d->CreateRasterizerState(&rd, &st))) {
        return nullptr;
    }
    g_raster[schluessel] = st;
    return st;
}

// Ein Faktor aus dem Shaderskript in den von Direct3D.
//
// Direct3D kann JEDES dieser Paare unmittelbar - anders als der Rasterer,
// der nur fuenf Schubladen hat. Deshalb gibt es hier keinen "unbekannten"
// Fall mehr, sondern die Faktoren selbst.
D3D11_BLEND ausFaktor(BlendFactor f) {
    switch (f) {
        case BlendFactor::One:              return D3D11_BLEND_ONE;
        case BlendFactor::Zero:             return D3D11_BLEND_ZERO;
        case BlendFactor::SrcColor:         return D3D11_BLEND_SRC_COLOR;
        case BlendFactor::OneMinusSrcColor: return D3D11_BLEND_INV_SRC_COLOR;
        case BlendFactor::SrcAlpha:         return D3D11_BLEND_SRC_ALPHA;
        case BlendFactor::OneMinusSrcAlpha: return D3D11_BLEND_INV_SRC_ALPHA;
        case BlendFactor::DstColor:         return D3D11_BLEND_DEST_COLOR;
        case BlendFactor::OneMinusDstColor: return D3D11_BLEND_INV_DEST_COLOR;
        case BlendFactor::DstAlpha:         return D3D11_BLEND_DEST_ALPHA;
        case BlendFactor::OneMinusDstAlpha: return D3D11_BLEND_INV_DEST_ALPHA;
        // Siehe shaderscript.h: wie SrcAlpha behandelt, kommt in den sechs
        // pk3 kein einziges Mal vor.
        case BlendFactor::SrcAlphaSaturate: return D3D11_BLEND_SRC_ALPHA;
    }
    return D3D11_BLEND_ONE;
}

ID3D11BlendState* holeBlend(Blend b, BlendFactor src = BlendFactor::One,
                            BlendFactor dst = BlendFactor::Zero) {
    // Der Schluessel muss die Faktoren mitfuehren: zwei verschiedene
    // unbekannte Paare sind zwei verschiedene Zustaende.
    const auto schluessel =
        static_cast<std::uint32_t>(b) |
        (static_cast<std::uint32_t>(src) << 8) |
        (static_cast<std::uint32_t>(dst) << 16);
    const auto it = g_blend.find(schluessel);
    if (it != g_blend.end()) {
        return it->second;
    }
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }
    D3D11_BLEND_DESC bd{};
    D3D11_RENDER_TARGET_BLEND_DESC& rt = bd.RenderTarget[0];
    // --- Nur Farbe schreiben, den Alphakanal stehen lassen ---------------
    //
    // Das Bild wird geloescht mit Alpha 1, und dabei muss es bleiben: Es
    // wird mit ImGui::Image ueber das Fenster gelegt, und ImGui mischt mit
    // dem Alphakanal. Vorher schrieb jede gemischte Flaeche ihr eigenes
    // Alpha hinein (SrcBlendAlpha ONE, DestBlendAlpha ZERO). Die Hologramme
    // ueber dem Holotisch in md_am_sith haben am Rand fast Alpha 0 - dort
    // schien der Fensterhintergrund als dunkles Quadrat durch. Mit Gluehen
    // an fiel es nicht auf, weil das Auflegen (glowcomp) Alpha 1 schreibt.
    //
    // Der Rasterer rechnet ausdruecklich so: "Der Zielalphakanal ist bei
    // uns immer voll (der Bildspeicher ist deckend), deshalb DstAlpha = 1"
    // (mapview.cpp). In der Engine ist es genauso egal - der Alphakanal des
    // Bildspeichers wird nicht angezeigt.
    rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED |
                               D3D11_COLOR_WRITE_ENABLE_GREEN |
                               D3D11_COLOR_WRITE_ENABLE_BLUE;
    rt.BlendOp = D3D11_BLEND_OP_ADD;
    rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    rt.SrcBlendAlpha = D3D11_BLEND_ONE;
    rt.DestBlendAlpha = D3D11_BLEND_ZERO;
    switch (b) {
        case Blend::Opaque:
            rt.BlendEnable = FALSE;
            rt.SrcBlend = D3D11_BLEND_ONE;
            rt.DestBlend = D3D11_BLEND_ZERO;
            break;
        case Blend::Add:
            rt.BlendEnable = TRUE;
            rt.SrcBlend = D3D11_BLEND_ONE;
            rt.DestBlend = D3D11_BLEND_ONE;
            break;
        case Blend::AlphaBlend:
            rt.BlendEnable = TRUE;
            rt.SrcBlend = D3D11_BLEND_SRC_ALPHA;
            rt.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
            break;
        case Blend::Filter:
            rt.BlendEnable = TRUE;
            rt.SrcBlend = D3D11_BLEND_DEST_COLOR;
            rt.DestBlend = D3D11_BLEND_ZERO;
            break;
        case Blend::AddAlpha:
            rt.BlendEnable = TRUE;
            rt.SrcBlend = D3D11_BLEND_SRC_ALPHA;
            rt.DestBlend = D3D11_BLEND_ONE;
            break;
        case Blend::InvSrcColor:
            rt.BlendEnable = TRUE;
            rt.SrcBlend = D3D11_BLEND_ZERO;
            rt.DestBlend = D3D11_BLEND_INV_SRC_COLOR;
            break;
        case Blend::OneSrcAlpha:
            rt.BlendEnable = TRUE;
            rt.SrcBlend = D3D11_BLEND_ONE;
            rt.DestBlend = D3D11_BLEND_SRC_ALPHA;
            break;
        case Blend::Unbekannt:
            // --- NICHT mehr deckend --------------------------------------
            //
            // Hier stand: "Bewusst DECKEND und nicht irgendwas. Ein
            // unbekannter Fall soll auffallen, und deckend faellt am
            // staerksten auf."
            //
            // Der Gedanke war richtig, die Folgerung nicht. `shaderscript`
            // haelt ausdruecklich fest: "Die Vorgabe ist DURCHSCHEINEND,
            // nicht deckend. Wer ein blendFunc schreibt, will mischen ...
            // sie deckend zu zeichnen ist der sichtbarste Fehler." Der
            // Rasterer folgt dem und mischt. Der GPU-Weg tat das Gegenteil.
            //
            // Und "auffallen" war gar nicht noetig: Direct3D kann das Paar
            // unmittelbar einstellen. `ausFaktoren` meldet weiter
            // `Unbekannt` - fuer die Diagnose und die Gruppierung -, aber
            // gezeichnet wird mit den ECHTEN Faktoren.
            //
            // Gefunden an textures/plasma_mustafar/lava, zweite Stufe:
            //     blendFunc GL_DST_COLOR GL_SRC_ALPHA
            // Deckend gezeichnet ueberdeckte sie die leuchtende erste Stufe
            // mit einer flachen Kopie. Das war die zu dunkle Lava und der
            // falsche Wasserfall.
            rt.BlendEnable = TRUE;
            rt.SrcBlend = ausFaktor(src);
            rt.DestBlend = ausFaktor(dst);
            break;
    }
    ID3D11BlendState* s = nullptr;
    if (FAILED(d->CreateBlendState(&bd, &s))) {
        return nullptr;
    }
    g_blend[schluessel] = s;
    return s;
}

// Ein Bild MIT seiner Bildpyramide hochladen.
//
// Hier stand "Direct3D rechnet seine eigenen, sobald es sie braucht" - das
// tut es nicht: mit MipLevels = 1 gibt es genau eine Stufe, und alles in der
// Ferne flimmerte, weil der Sampler zwischen weit auseinanderliegenden
// Bildpunkten sprang. Die Engine laedt jede Textur mit Pyramide
// (R_MipMap, tr_image.cpp:466), und genau die rechnet Tex::buildMips nach.
// Fehlt sie (Figurenbilder), wird sie hier auf einer Kopie gebaut.
BilderDxt g_bilderDxt;   // MR6: Selbsttest (bilderDxt)

// --- MR8 Punkt 2: ein fertiges Bild nur einmal auf der Grafikkarte -----------------------------------
//
// Unter den Regeln von Jedi Academy / Jedi Outcast zeigten Vorschau, Spielbild des Karten-Editors (gpu-Szene 1) und das
// Echtzeit-Licht (Bildlager, Fassung "wie im Spiel") dieselben Bilder - jede Ansicht mit eigener Textur, Byte fuer Byte
// gleich. Jetzt teilen sie eine: gesucht wird nach den FERTIGEN Stufen (nach DXT5-Rundlauf bzw. Pyramide), mit zwei
// 64-Bit-Pruefwerten (XXH64 mit zwei Startwerten, wie die Figurenbilder seit rc603) ueber Groesse, Stufenzahl und alle
// Bytes. Am Bild aendert sich nichts: dieselben Bytes, dasselbe Format (RGBA8, unveraenderlich), dieselben Stufen. Die Liste
// haelt eine Referenz je Bild; wer ein Bild bekommt, haelt eine eigene und gibt sie wie bisher mit Release frei. Bilder, die
// nur noch die Liste haelt, gehen beim Aufraeumen (alle 64 neuen Bilder, beim Kartenwechsel, mit bilderTeilen).
std::uint64_t xxh64(const std::uint8_t* p, std::size_t n, std::uint64_t saat);
struct TeilSchluessel {
    std::uint64_t a = 0;
    std::uint64_t b = 0;
    int w = 0;
    int h = 0;
    int stufen = 0;
    bool operator==(const TeilSchluessel& o) const { return a == o.a && b == o.b && w == o.w && h == o.h && stufen == o.stufen; }
};
struct TeilHash {
    std::size_t operator()(const TeilSchluessel& k) const { return static_cast<std::size_t>(k.a ^ (k.b * 31U)); }
};
struct TeilEintrag {
    ID3D11ShaderResourceView* srv = nullptr;
    long long bytes = 0;
};
std::unordered_map<TeilSchluessel, TeilEintrag, TeilHash> g_geteilt;
unsigned g_geteiltGeraet = 0;
int g_geteiltSeitAufraeumen = 0;
BilderTeilen g_teilen;

void geteilteAufraeumen() {
    for (auto it = g_geteilt.begin(); it != g_geteilt.end();) {
        it->second.srv->AddRef();
        if (it->second.srv->Release() == 1U) {   // nur noch die Liste
            it->second.srv->Release();
            it = g_geteilt.erase(it);
        } else {
            ++it;
        }
    }
}

void geteilteFreigeben() {
    for (auto& [k, e] : g_geteilt) {
        (void)k;
        e.srv->Release();
    }
    g_geteilt.clear();
}

ID3D11ShaderResourceView* stufenGeteilt(const std::uint8_t* const* px, const int* breiten, const int* hoehen, int anzahl) {
    ID3D11Device* d = dev();
    if (d == nullptr || anzahl <= 0 || breiten[0] <= 0 || hoehen[0] <= 0) { return nullptr; }
    if (g_geteiltGeraet != render::texturStand()) {   // neues Geraet: die alten Bilder taugen dort nicht
        geteilteFreigeben();
        g_geteiltGeraet = render::texturStand();
    }
    TeilSchluessel k;
    k.w = breiten[0];
    k.h = hoehen[0];
    k.stufen = anzahl;
    k.a = 0x803ULL;
    k.b = 0xB5ED0803ULL;
    long long bytes = 0;
    for (int i = 0; i < anzahl; ++i) {
        const std::size_t n = static_cast<std::size_t>(breiten[i]) * static_cast<std::size_t>(hoehen[i]) * 4U;
        k.a = xxh64(px[i], n, k.a);
        k.b = xxh64(px[i], n, k.b);
        bytes += static_cast<long long>(n);
    }
    const auto gleich = g_geteilt.find(k);
    if (gleich != g_geteilt.end()) {
        gleich->second.srv->AddRef();
        ++g_teilen.geteilt;
        g_teilen.geteiltBytes += bytes;
        return gleich->second.srv;
    }
    std::vector<D3D11_SUBRESOURCE_DATA> sd(static_cast<std::size_t>(anzahl));
    for (int i = 0; i < anzahl; ++i) {
        sd[static_cast<std::size_t>(i)].pSysMem = px[i];
        sd[static_cast<std::size_t>(i)].SysMemPitch = static_cast<UINT>(breiten[i]) * 4U;
    }
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(breiten[0]);
    td.Height = static_cast<UINT>(hoehen[0]);
    td.MipLevels = static_cast<UINT>(anzahl);
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(d->CreateTexture2D(&td, sd.data(), &tex)) || tex == nullptr) { return nullptr; }
    ID3D11ShaderResourceView* srv = nullptr;
    ::bhed::render::sichtAnlegen(d, tex, nullptr, &srv);
    tex->Release();
    if (srv == nullptr) { return nullptr; }
    srv->AddRef();   // die Liste
    g_geteilt[k] = TeilEintrag{srv, bytes};
    ++g_teilen.angelegt;
    g_teilen.angelegtBytes += bytes;
    if (++g_geteiltSeitAufraeumen >= 64) {
        g_geteiltSeitAufraeumen = 0;
        geteilteAufraeumen();
    }
    return srv;
}

ID3D11ShaderResourceView* ladeMitStufen(const TextureSet::Tex& quelle) {
    ID3D11Device* d = dev();
    if (d == nullptr || quelle.width <= 0 || quelle.height <= 0 || quelle.rgba.empty()) {
        return nullptr;
    }
    const TextureSet::Tex* t = &quelle;
    TextureSet::Tex kopie;
    // MR4 Punkt 7: Jedi Academy und Jedi Outcast laden jede Mip-Stufe als DXT5 hoch (Upload32, rd-vanilla/tr_image.cpp:629-689;
    // r_ext_compress_textures 1 ab Werk, tr_init.cpp:296-388 "using GL_EXT_texture_compression_s3tc" im Protokoll des Originals),
    // ausser Bildern von Shadern mit noTC und den Lightmaps (r_ext_compress_lightmaps 0). Movie Duels: r_ext_compress_textures 0.
    // Die Pyramide entsteht vorher aus dem unkomprimierten Bild (R_MipMap auf data, dann qglTexImage2D je Stufe).
    // MR6 P20: lightmapStufe heisst nur "der Shader hat auch eine Stufe map $lightmap" - das Bild der anderen Stufe ist ein
    // normales Bild mit allowTC (R_FindImageFile aus ParseStage, tr_shader.cpp). Die Lightmaps selbst kommen nie hier vorbei
    // (holeLightmap). Vorher blieben damit fast alle Weltflaechen einer Raven-Karte unkomprimiert.
    const bool dxt = !regelwerkMovieDuels() && !quelle.keinTc;
    ++g_bilderDxt.bilder;
    g_bilderDxt.komprimiert += dxt ? 1 : 0;
    if (quelle.lightmapStufe && !quelle.keinTc) {
        ++g_bilderDxt.lightmapStufe;
        g_bilderDxt.lightmapStufeKomprimiert += dxt ? 1 : 0;
    }
    if (dxt || (!quelle.keinMip && quelle.mips.empty() && (quelle.width > 1 || quelle.height > 1))) {
        kopie.width = quelle.width;
        kopie.height = quelle.height;
        kopie.rgba = quelle.rgba;
        kopie.mips = quelle.mips;
        kopie.keinMip = quelle.keinMip;   // MR8 Punkt 1: ohne Mipmaps nur Stufe 0
        kopie.stufenWieUpload32(dxt);
        t = &kopie;
    }
    const int stufen = 1 + static_cast<int>(t->mips.size());
    std::vector<const std::uint8_t*> px(static_cast<std::size_t>(stufen));
    std::vector<int> br(static_cast<std::size_t>(stufen));
    std::vector<int> ho(static_cast<std::size_t>(stufen));
    for (int s = 0; s < stufen; ++s) {
        px[static_cast<std::size_t>(s)] = t->levelData(s, br[static_cast<std::size_t>(s)], ho[static_cast<std::size_t>(s)]);
    }
    return stufenGeteilt(px.data(), br.data(), ho.data(), stufen);   // MR8 Punkt 2
}

// Eine Textur des Satzes hochladen, falls noch nicht geschehen - mit
// Bildpyramide, siehe ladeMitStufen.
ID3D11ShaderResourceView* holeBild(const TextureSet* textures, int platz) {
    if (textures == nullptr || platz < 0 ||
        static_cast<std::size_t>(platz) >= textures->byShader.size()) {
        return nullptr;
    }
    const TextureSet::Tex& t = textures->byShader[static_cast<std::size_t>(platz)];
    const BildQuelle quelle{t.rgba.data(), t.width, t.height};
    const auto it = g_bilder.find(platz);
    if (it != g_bilder.end()) {
        if (g_bildQuelle[platz] == quelle) {
            return it->second;
        }
        ++g_veraltet;
        if (it->second != nullptr) { it->second->Release(); }
        g_bilder.erase(it);
    }
    ID3D11ShaderResourceView* srv = ladeMitStufen(t);
    if (srv == nullptr) {
        return nullptr;
    }
    g_bilder[platz] = srv;
    g_bildQuelle[platz] = quelle;
    return srv;
}

// Eine Lightmap hochladen. 128x128, DREI Bytes je Bildpunkt.
//
// Direct3D kennt kein R8G8B8, deshalb wird auf vier Bytes aufgefuellt. Wer
// die drei Bytes direkt als Zeilenschritt uebergibt, bekommt ein Bild, das
// sich je Zeile weiter verschiebt - schraege Streifen statt Licht.
ID3D11ShaderResourceView* holeLightmap(const BspGeometry* geo, int platz) {
    if (geo == nullptr || platz < 0 ||
        static_cast<std::size_t>(platz) >= geo->lightmaps.size()) {
        return nullptr;
    }
    const std::vector<std::uint8_t>& src =
        geo->lightmaps[static_cast<std::size_t>(platz)];
    const BildQuelle quelle{src.data(), geo->lightmapW(static_cast<std::size_t>(platz)),
                            geo->lightmapH(static_cast<std::size_t>(platz))};
    // Der Stand zaehlt jede Aenderung des INHALTS (schaltbare Lichter, rc593)
    // - die Adresse bleibt dabei dieselbe.
    const std::uint32_t stand = (static_cast<std::size_t>(platz) < geo->lightmapStand.size())
                                    ? geo->lightmapStand[static_cast<std::size_t>(platz)]
                                    : 0U;
    const auto it = g_lightmaps.find(platz);
    if (it != g_lightmaps.end()) {
        if (g_lightmapQuelle[platz] == quelle && g_lightmapStandGpu[platz] == stand) {
            return it->second;
        }
        ++g_veraltet;
        if (it->second != nullptr) { it->second->Release(); }
        g_lightmaps.erase(it);
    }
    // Die aus der .bsp sind 128x128, externe haben ihre eigene Groesse
    // (BspGeometry::lightmapBreite, ladeExterneLightmaps).
    const int n = geo->lightmapW(static_cast<std::size_t>(platz));
    const int nh = geo->lightmapH(static_cast<std::size_t>(platz));
    if (src.size() < static_cast<std::size_t>(n) * static_cast<std::size_t>(nh) * 3U) {
        return nullptr;
    }
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }
    std::vector<std::uint8_t> vier(static_cast<std::size_t>(n) * static_cast<std::size_t>(nh) * 4U, 255U);
    // REST7: das Alpha externer Lightmaps (BspGeometry::lightmapAlpha), sonst 255
    const std::vector<std::uint8_t>* alpha =
        static_cast<std::size_t>(platz) < geo->lightmapAlpha.size() ? &geo->lightmapAlpha[static_cast<std::size_t>(platz)] : nullptr;
    if (alpha != nullptr && alpha->size() != static_cast<std::size_t>(n) * static_cast<std::size_t>(nh)) { alpha = nullptr; }
    for (std::size_t i = 0; i < static_cast<std::size_t>(n) * static_cast<std::size_t>(nh); ++i) {
        vier[i * 4U + 0] = src[i * 3U + 0];
        vier[i * 4U + 1] = src[i * 3U + 1];
        vier[i * 4U + 2] = src[i * 3U + 2];
        if (alpha != nullptr) { vier[i * 4U + 3] = (*alpha)[i]; }
    }
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(n);
    td.Height = static_cast<UINT>(nh);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = vier.data();
    sd.SysMemPitch = static_cast<UINT>(n) * 4U;
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(d->CreateTexture2D(&td, &sd, &tex)) || tex == nullptr) {
        return nullptr;
    }
    ID3D11ShaderResourceView* srv = nullptr;
    ::bhed::render::sichtAnlegen(d, tex, nullptr, &srv);
    tex->Release();
    g_lightmaps[platz] = srv;
    g_lightmapStandGpu[platz] = stand;
    g_lightmapQuelle[platz] = quelle;
    return srv;
}

// Die sechs Himmelsseiten als Texturfeld.
//
// Alle sechs muessen dieselbe Groesse haben - ein Feld hat EINE Groesse. Die
// Seiten kommen aus dem Texturensatz und sind dort ueblicherweise gleich
// gross; ist eine anders, wird der Himmel weggelassen statt verzerrt.
// --- Figuren ---------------------------------------------------------
//
// Der Eckenpuffer haengt am MODELL, nicht an der Figur: zwei Sturmtruppler
// teilen sich ein Modell und unterscheiden sich nur in den Knochenmatrizen.
// Ein Puffer je Figur waere bei 27 Figuren siebenundzwanzigmal dieselben
// Ecken.
struct FigurTeil {
    std::size_t surface = 0;
    std::uint32_t firstIndex = 0;
    std::uint32_t numIndexes = 0;
    bool kappe = false;   // nur mit App::showCaps zu sehen
};
struct FigurPuffer {
    ID3D11Buffer* vb = nullptr;
    ID3D11Buffer* ib = nullptr;
    std::vector<FigurTeil> teile;
    // Wovon der Puffer gebaut wurde - siehe figurSignatur.
    std::uint64_t signatur = 0;
};
// rc610 R1: Schluessel ist die Adresse der Wache im Modell (GlmModel::wache). Verschwindet das Modell oder bekommt es
// neuen Inhalt, meldet die Wache es (glmWegMelden), und der Puffer geht mit (figurPufferWeg). Bis rc609 blieben die
// Puffer jedes je gezeichneten Modells bis zum Beenden (allekarten: 18 Figurenpuffer nach der Rueckkehr auf academy1).
std::map<const void*, FigurPuffer> g_figuren;
std::map<const void*, ID3D11ShaderResourceView*> g_figurBilder;
// Zu jedem Bild: die Adresse der Bildpunkte, aus denen es hochgeladen wurde.
std::map<const void*, const void*> g_figurBildDaten;
// REST Punkt 1 (Painting): Bilder, die der Model-Tab bemalt, liegen in einer eigenen, beschreibbaren Textur
// (D3D11_USAGE_DEFAULT, nicht geteilt) samt ihrer Pyramide auf der CPU (Stufe 1 aufwaerts, wie Tex::buildMips) - ein
// Tupfer laedt nur das geaenderte Rechteck je Stufe hoch (figurBildBereich), statt das ganze Bild samt Pyramide neu.
std::map<const void*, std::vector<TextureSet::Tex::Mip>> g_figurBildPyramide;
// rc603: zaehlt jedes Entfernen aus g_figurBilder - wer sich ein Bild merkt
// (StufenFlaeche), prueft damit, ob es noch lebt.
unsigned g_figurBilderGeneration = 1;

// --- rc603: Figurenbilder nach INHALT teilen ---------------------------------
//
// Gemessen im Szenenlauf (perf_lauf.sh, md_am_sith, intro2_sith / Flug /
// intro2_sith) mit den Figurstufen: 5900 Figurenbilder hochgeladen, 1,56 s im
// Hauptfaden (je Bild die Pyramide auf der CPU gebaut, ladeMitStufen). Jede
// Figur traegt eigene KOPIEN ihrer Bilder (texturesFor kopiert aus
// App::texCache in bySurface; die Stufenbilder teilen sich die Figuren seit
// rc603 ueber ModelTextures::FigurStufe::pixel), und der Schluessel hier ist
// die Adresse - 20 Kampfdroiden luden jedes Bild zwanzigmal, und jedes neue
// Oeffnen des Skripts noch einmal. Gleiche Bildpunkte geben dieselbe Textur
// samt Pyramide (ladeMitStufen rechnet sie aus den Bildpunkten allein) -
// also wird nach dem Inhalt gesucht: zwei 64-Bit-Pruefwerte (XXH64 mit zwei
// Startwerten) ueber Breite, Hoehe und Bildpunkte, je Adresse einmal
// gerechnet. Ein Bild mit eigener Pyramide (mips nicht leer) bleibt beim
// alten Weg. Das Bild aendert sich dadurch nicht (Selbsttest
// figurStufenAlleSchritte: geteilt und ungeteilt Bildpunkt fuer Bildpunkt
// gleich, mit und ohne Figurstufen).
struct BildInhalt {
    std::uint64_t a = 0;
    std::uint64_t b = 0;
    int w = 0;
    int h = 0;
    bool operator==(const BildInhalt& o) const { return a == o.a && b == o.b && w == o.w && h == o.h; }
};
struct BildInhaltHash {
    std::size_t operator()(const BildInhalt& k) const { return static_cast<std::size_t>(k.a ^ (k.b * 31U)); }
};
std::unordered_map<BildInhalt, ID3D11ShaderResourceView*, BildInhaltHash> g_figurBildInhalt;
// reste2 Punkt 2: der Schluessel der Figurenbilder ist die Adresse der TexWache im Bild (TextureSet::Tex);
// verschwindet das Bild oder bekommt es neuen Inhalt, meldet die Wache es (texWegMelden), und der Eintrag
// geht samt Grafikbild. Je Adresse der Inhalt, aus dem sie geteilt wurde, und je Inhalt die Zahl der
// Adressen - ein Inhalt geht mit der letzten. Bis rc606 blieben die Eintraege alter Haeute stehen.
std::map<const void*, BildInhalt> g_figurBildSchluessel;
std::unordered_map<BildInhalt, int, BildInhaltHash> g_figurBildInhaltZahl;
std::thread::id g_figurBildFaden;   // nur der Faden der Grafik raeumt (andere Faeden laden nie hoch)
bool g_figurBilderTeilen = true;
int g_figurBilderHochgeladen = 0;   // wirklich hochgeladen (ladeMitStufen)
int g_figurBilderGeteilt = 0;       // statt hochzuladen geteilt

// XXH64 (Yann Collet, xxhash.h: XXH64_round, XXH64_mergeRound, XXH64_avalanche).
std::uint64_t xxRotl(std::uint64_t x, int r) { return (x << r) | (x >> (64 - r)); }
std::uint64_t xxRunde(std::uint64_t acc, std::uint64_t ein) {
    acc += ein * 0xC2B2AE3D27D4EB4FULL;
    acc = xxRotl(acc, 31);
    return acc * 0x9E3779B185EBCA87ULL;
}
std::uint64_t xxMische(std::uint64_t acc, std::uint64_t wert) {
    acc ^= xxRunde(0, wert);
    return acc * 0x9E3779B185EBCA87ULL + 0x85EBCA77C2B2AE63ULL;
}
std::uint64_t xxh64(const std::uint8_t* p, std::size_t n, std::uint64_t saat) {
    constexpr std::uint64_t P1 = 0x9E3779B185EBCA87ULL;
    constexpr std::uint64_t P2 = 0xC2B2AE3D27D4EB4FULL;
    constexpr std::uint64_t P3 = 0x165667B19E3779F9ULL;
    constexpr std::uint64_t P4 = 0x85EBCA77C2B2AE63ULL;
    constexpr std::uint64_t P5 = 0x27D4EB2F165667C5ULL;
    const std::uint8_t* const ende = p + n;
    auto lies64 = [](const std::uint8_t* q) {
        std::uint64_t v = 0;
        std::memcpy(&v, q, 8);
        return v;
    };
    std::uint64_t h = 0;
    if (n >= 32) {
        std::uint64_t v1 = saat + P1 + P2;
        std::uint64_t v2 = saat + P2;
        std::uint64_t v3 = saat;
        std::uint64_t v4 = saat - P1;
        const std::uint8_t* const grenze = ende - 32;
        do {
            v1 = xxRunde(v1, lies64(p));
            v2 = xxRunde(v2, lies64(p + 8));
            v3 = xxRunde(v3, lies64(p + 16));
            v4 = xxRunde(v4, lies64(p + 24));
            p += 32;
        } while (p <= grenze);
        h = xxRotl(v1, 1) + xxRotl(v2, 7) + xxRotl(v3, 12) + xxRotl(v4, 18);
        h = xxMische(h, v1);
        h = xxMische(h, v2);
        h = xxMische(h, v3);
        h = xxMische(h, v4);
    } else {
        h = saat + P5;
    }
    h += static_cast<std::uint64_t>(n);
    while (p + 8 <= ende) {
        h ^= xxRunde(0, lies64(p));
        h = xxRotl(h, 27) * P1 + P4;
        p += 8;
    }
    if (p + 4 <= ende) {
        std::uint32_t v = 0;
        std::memcpy(&v, p, 4);
        h ^= static_cast<std::uint64_t>(v) * P1;
        h = xxRotl(h, 23) * P2 + P3;
        p += 4;
    }
    while (p < ende) {
        h ^= static_cast<std::uint64_t>(*p) * P5;
        h = xxRotl(h, 11) * P1;
        ++p;
    }
    h ^= h >> 33;
    h *= P2;
    h ^= h >> 29;
    h *= P3;
    h ^= h >> 32;
    return h;
}
BildInhalt inhaltVon(const TextureSet::Tex& t) {
    BildInhalt k;
    k.w = t.width;
    k.h = t.height;
    k.a = xxh64(t.rgba.data(), t.rgba.size(), 0x603ULL);
    k.b = xxh64(t.rgba.data(), t.rgba.size(), 0xB5ED0603ULL);
    return k;
}

// --- Der Schluessel ist eine ADRESSE - der Inhalt kann wechseln ------------
//
// Das Modellfenster haelt EIN GlmModel (App::model) und laedt neue Modelle
// in dasselbe Objekt; eine andere Haut schaltet Flaechen an und aus. Mit der
// Adresse allein bekam das zweite Modell den Puffer des ersten. Deshalb
// wird mitgemerkt, woraus gebaut wurde: Flaechenzahl, Ecken, Indizes,
// sichtbar/Kappe und die Adresse der Eckdaten (die wechselt bei jedem Laden).
std::uint64_t figurSignatur(const GlmModel& model) {
    std::uint64_t h = 1469598103934665603ULL;
    const auto misch = [&](std::uint64_t v) {
        h ^= v;
        h *= 1099511628211ULL;
    };
    misch(model.surfaces.size());
    for (const GlmSurface& sf : model.surfaces) {
        misch(sf.verts.size());
        misch(sf.indexes.size());
        misch(sf.isVisible(true) ? 1U : 0U);
        misch(sf.isVisible(false) ? 2U : 0U);
        misch(reinterpret_cast<std::uintptr_t>(sf.verts.data()));
    }
    return h;
}
// Wie viele Figurenflaechen im letzten Bild kein Bild hatten.
//
// Sie werden uebersprungen - ein Loch in der Figur. Bis rc452 sah man
// nirgends, dass es eines gab.
int g_figurFlaechenOhneBild = 0;

// --- Auffaellige Kartenstapel des letzten Bildes -----------------------
//
// Der Bericht sagte bis rc456 viel ueber die Figuren und nichts ueber die
// Karte. Die schwarzen Vierecke auf dem Hologrammtisch waren aber
// KARTENflaechen - drei Runden lang habe ich bei den Figuren gesucht, weil
// dort die Liste war.
//
// Gesammelt wird nur, was auffaellt: autosprite, gluehend, oder eine
// Mischart ausserhalb der sieben bekannten. Alles andere fuellt den Bericht
// nur.
// (Shadernummer, Art) -> Anzahl; die Namen werden einmal je neuem Schluessel
// gemerkt (Code-Pruefung rc593: vorher eine Zeichenkette je Zeichenaufruf).
std::map<std::pair<int, int>, int> g_auffaellig;
std::map<int, std::string> g_auffaelligName;

// --- Jedem Direct3D-Gegenstand einen Namen geben -----------------------
//
// Die Debugschicht und RenderDoc nennen einen unbenannten Gegenstand
// `<unnamed>`. Genau daran hat rc450 eine Runde gekostet: die Meldung
//
//     DrawIndexed: Index buffer has not enough space!
//
// sagte nicht, WELCHER Indexpuffer - Karte, Effekte, Mover oder Figur, und
// die vier haben verschiedene. Ich habe daraufhin `setzeSchritt` an jede
// Meldung gehaengt; das war richtig, aber es beantwortet nur die Frage
// "wann", nicht "welcher".
//
// `WKPDID_D3DDebugObjectName` ist der dafuer vorgesehene Weg (Microsoft,
// "Object Naming"). Der Name kostet nichts, wenn die Debugschicht aus ist,
// und er steht danach in JEDER Meldung und in jeder RenderDoc-Aufnahme.
// `d3dcommon.h` ERKLAERT WKPDID_D3DDebugObjectName nur; die Definition
// liegt in `dxguid.lib`. MinGW hat sie in seinen Bibliotheken und band
// klaglos - MSVC nicht:
//
//     error LNK2019: nicht aufgeloestes externes Symbol
//                    "WKPDID_D3DDebugObjectName"
//
// Mein Pruefzug bindet mit MinGW; dass es dort geht, sagt also nichts
// darueber, ob es bei shank geht. Das ist eine Luecke im Pruefzug und
// steht in DEBUGGEN.md.
//
// Statt eine weitere Bibliothek zu binden, steht der Wert hier. Er ist
// aus `d3dcommon.h:934` der Werkzeugkette abgeschrieben, nicht aus dem
// Gedaechtnis:
//
//     DEFINE_GUID(WKPDID_D3DDebugObjectName, 0x429b8c22, 0x9188, 0x4b0c,
//                 0x87, 0x42, 0xac, 0xb0, 0xbf, 0x85, 0xc2, 0x00);
const GUID kNameGuid = {
    0x429b8c22, 0x9188, 0x4b0c,
    {0x87, 0x42, 0xac, 0xb0, 0xbf, 0x85, 0xc2, 0x00}};

void benenne(ID3D11DeviceChild* g, const char* name) {
    if (g == nullptr || name == nullptr) {
        return;
    }
    g->SetPrivateData(kNameGuid, static_cast<UINT>(std::strlen(name)), name);
}
ID3D11Buffer* g_cbFigur = nullptr;
// rc602 kartenpruefung: die Shaderstufe einer Figurenflaeche (JeStufe, b3):
// gStufe, gStufeFarbe, gAuge, drei Achsen - 6 float4.
ID3D11Buffer* g_cbStufe = nullptr;

// --- Der zuletzt geschriebene Inhalt von JeBild -----------------------
//
// `b0` ist EIN Puffer fuer alle Aufrufe eines Bildes, und Map mit
// WRITE_DISCARD verwirft immer den ganzen Inhalt. Wer nur die Matrix
// austauschen will, muss den Rest kennen - also merken wir ihn uns.
//
// Gebraucht wird das, weil `zeichneMover` die Moverstellung IN die
// Kameramatrix rechnet (rc421). Danach steht in gViewProj
// `Kamera x Moverstellung`, und die Figuren bekamen die Stellung des
// zuletzt gezeichneten Movers zusaetzlich aufgerechnet.
//
// Genau das Bild: richtig texturiert, richtig animiert, in plausiblen
// Abstaenden zueinander - aber alle zusammen an der falschen Stelle
// ausserhalb der Karte.
float g_bildDaten[44] = {0.0F};
bool g_bildDatenDa = false;
ShaderPaar g_figurShader;
bool g_figurShaderVersucht = false;
// --- rc603: der schnelle Stufenweg -------------------------------------------
//
// rc602 nahm die Figurstufen wieder heraus: "+5-7 ms je Bild in md_am_sith".
// Nachgemessen im Selbsttest figurleistung (dasselbe Bild immer wieder, das
// dichteste von intro2_sith: 2054 Figurenaufrufe mit Stufen, 570 ohne): die
// CPU-Zeit der Figuren stieg von 0,95 auf 1,98 ms, mit der D3D-Debugschicht
// (im Selbsttest an) von 3,0 auf 12,8 ms. Je Stufenaufruf liefen
// batchStateFor/pipelineFor, zwei Nachschlagen in holeTexBild, Map/Unmap von
// b3 und das Binden von drei Bildern.
//
// Die AUFRUFE muessen bleiben. Der Entwurf "eine Flaeche ein Aufruf" (alle
// Stufen im Pixelshader gemischt, auf jeder Karte nachgemessen) zeichnet
// nicht dasselbe Bild: wo zwei Dreiecke derselben Flaeche auf gleicher Tiefe
// liegen, mischt das Spiel jede Folgestufe fuer JEDES von ihnen
// (RB_IterateStagesGeneric zeichnet Stufe fuer Stufe das ganze tess, mit
// GL_LEQUAL), ein Aufruf je Flaeche nur fuer das letzte. Nachgewiesen an
// allen 12 Figurenarten mit Shaderstufen in md_am_sith: 29 Bildpunkte anders
// (bis 61 Stufen), mit GL_LESS statt GL_LEQUAL andere Werte an genau diesen
// Stellen.
//
// Deshalb hier dieselben Aufrufe in derselben Reihenfolge mit denselben
// Zustaenden, Werten und Bildern wie rc602 - nur das, was sich an einer
// Flaeche nicht aendert, einmal abgeleitet (StufenFlaeche), die Werte aller
// Stufen einer Flaeche mit EINEM Map in den Ring (g_cbRing, NO_OVERWRITE) und
// je Aufruf nur der Versatz (VSSetConstantBuffers1), das Bild und der Aufruf.
// figurStufenBezugsweg(true) zeichnet zum Vergleich wie rc602 (Selbsttest:
// Bildpunkt fuer Bildpunkt gleich, jede Figurenart der Karte).
struct StufenFlaeche {
    std::vector<const void*> pruef;   // bilder.data() je Stufe - neu geladen = neu ableiten
    bool geht = true;                 // false: Bilder einer Stufe mit verschiedenem Zustand - Bezugsweg
    struct Stufe {
        ID3D11BlendState* bs = nullptr;
        ID3D11DepthStencilState* ds = nullptr;   // nur mit tiefeAn()
        // Nur mit keulenAn(); holeRaster haengt am Spiegel (g_spiegelnd, die
        // Wicklung ist dort umgedreht) - je Lage eins, beim ersten Gebrauch.
        std::uint32_t features = 0;
        ID3D11RasterizerState* rs[2] = {nullptr, nullptr};
        bool glow = false;
        bool zeitabh = false;   // rgbGen/alphaGen wave: die Werte je Bild
        float sd[8] = {};       // stufenWerte (ohne wave)
        // Gemerkt je Bildnummer (animMap): Bild (Tex), Bildpunkte, Generation, Ansicht.
        std::vector<const void*> bildTex;
        std::vector<const void*> bildDaten;
        std::vector<unsigned> bildGen;
        std::vector<ID3D11ShaderResourceView*> bildSrv;
    };
    std::vector<Stufe> stufen;
};
// Haengt an ModelTextures::zeichenSpeicher (lebt mit den Texturen). Die
// D3D-Zustaende stammen aus holeBlend/holeTiefe/holeRaster und leben bis
// shutdown - danach gilt der Speicher nicht mehr (g_geraetGeneration).
struct StufenSpeicher {
    unsigned geraet = 0;
    std::vector<StufenFlaeche> flaechen;   // Index wie ModelTextures::stufen
};
unsigned g_geraetGeneration = 1;
// Die Klingen: eigener kleiner Shader, ein Eckenpuffer, der mitwaechst.
ShaderPaar g_klingeShader;
bool g_klingeShaderVersucht = false;
ID3D11Buffer* g_klingeVb = nullptr;
std::size_t g_klingeVbEcken = 0;
// Die Ersatzfarbe fuer Flaechen ohne Bild im Modellfenster.
ID3D11ShaderResourceView* g_ersatzBild = nullptr;
// Das Modellfenster: eigenes Ziel, eigene Tiefe, eigener Hintergrund.
ID3D11Texture2D* g_modellTex = nullptr;
ID3D11RenderTargetView* g_modellRtv = nullptr;
bool g_menueZielAktiv = false;   // Menue-Editor M2: zeichneMenueFigur hat sein Ziel gebunden
// dessen Tiefe und Groesse (zeichneMenueKlingen). Die Tiefe ist nur geliehen, solange die Klingen zeichnen:
// sie gehoert dem Ziel (gibMenueZielFrei), hier wird nichts freigegeben.
struct MenueTiefeGeliehen {
    ID3D11DepthStencilView* dsv = nullptr;
};
MenueTiefeGeliehen g_menueTiefe;
int g_menueW = 0, g_menueH = 0;
ID3D11ShaderResourceView* g_modellSrv = nullptr;
ID3D11Texture2D* g_modellTiefeTex = nullptr;
ID3D11DepthStencilView* g_modellDsv = nullptr;
int g_modellW = 0;
int g_modellH = 0;
ID3D11VertexShader* g_modellHgVs = nullptr;
ID3D11PixelShader* g_modellHgPs = nullptr;
bool g_modellHgVersucht = false;
// mb1a1: mehrere Modellziele (vier Ansichten, Foto). Die Felder oben sind das
// gewaehlte Ziel; die anderen ruhen hier (modellZielWaehlen tauscht).
struct ModellZielSatz {
    ID3D11Texture2D* tex = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    ID3D11Texture2D* tiefeTex = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    int w = 0;
    int h = 0;
};
std::array<ModellZielSatz, kModellZiele> g_modellSaetze{};
int g_modellAktiv = 0;
// modell1: die Zeitmarken des Modellfensters. Es liegt ausserhalb der
// Kartenbilder (deren Ring fuehren bildBeginnt/bildFertig), darum eigene
// Abfragen: je Neuzeichnen ein Satz aus Takt, Anfang und Ende, vier im Ring;
// abgeholt wird nur, was fertig ist (DONOTFLUSH, siehe holeMessung).
struct ModellMessSatz {
    ID3D11Query* takt = nullptr;
    ID3D11Query* anfang = nullptr;
    ID3D11Query* ende = nullptr;
    bool offen = false;
};
std::array<ModellMessSatz, 4> g_modellMess{};
std::size_t g_modellMessJetzt = 0;
float g_modellGpuMs = -1.0F;

void gibModellFrei() {
    for (ModellMessSatz& m : g_modellMess) {
        if (m.takt != nullptr) { m.takt->Release(); m.takt = nullptr; }
        if (m.anfang != nullptr) { m.anfang->Release(); m.anfang = nullptr; }
        if (m.ende != nullptr) { m.ende->Release(); m.ende = nullptr; }
        m.offen = false;
    }
    g_modellGpuMs = -1.0F;
    if (g_modellSrv != nullptr) { g_modellSrv->Release(); g_modellSrv = nullptr; }
    if (g_modellRtv != nullptr) { g_modellRtv->Release(); g_modellRtv = nullptr; }
    if (g_modellTex != nullptr) { g_modellTex->Release(); g_modellTex = nullptr; }
    if (g_modellDsv != nullptr) { g_modellDsv->Release(); g_modellDsv = nullptr; }
    if (g_modellTiefeTex != nullptr) { g_modellTiefeTex->Release(); g_modellTiefeTex = nullptr; }
    g_modellW = 0;
    g_modellH = 0;
    for (ModellZielSatz& z : g_modellSaetze) {
        if (z.srv != nullptr) { z.srv->Release(); }
        if (z.rtv != nullptr) { z.rtv->Release(); }
        if (z.tex != nullptr) { z.tex->Release(); }
        if (z.dsv != nullptr) { z.dsv->Release(); }
        if (z.tiefeTex != nullptr) { z.tiefeTex->Release(); }
        z = ModellZielSatz{};
    }
    g_modellAktiv = 0;
}

void gibKlingenFrei() {
    if (g_klingeShader.vs != nullptr) { g_klingeShader.vs->Release(); }
    if (g_klingeShader.ps != nullptr) { g_klingeShader.ps->Release(); }
    if (g_klingeShader.layout != nullptr) { g_klingeShader.layout->Release(); }
    g_klingeShader = ShaderPaar{};
    g_klingeShaderVersucht = false;
    if (g_klingeVb != nullptr) { g_klingeVb->Release(); g_klingeVb = nullptr; }
    g_klingeVbEcken = 0;
    if (g_ersatzBild != nullptr) { g_ersatzBild->Release(); g_ersatzBild = nullptr; }
    if (g_modellHgVs != nullptr) { g_modellHgVs->Release(); g_modellHgVs = nullptr; }
    if (g_modellHgPs != nullptr) { g_modellHgPs->Release(); g_modellHgPs = nullptr; }
    g_modellHgVersucht = false;
}

// --- Das Gluehen ------------------------------------------------------
//
// Drei Puffer: einer in voller Groesse (dort wird gezeichnet und spaeter
// aufgelegt) und zwei kleine, zwischen denen das Weichzeichnen hin und her
// laeuft. Zwei kleine, weil ein Durchgang nicht aus derselben Textur lesen
// und in sie schreiben kann.
ID3D11Texture2D* g_glowVollTex = nullptr;
ID3D11RenderTargetView* g_glowVollRtv = nullptr;
ID3D11ShaderResourceView* g_glowVollSrv = nullptr;
ID3D11Texture2D* g_glowTex[2] = {nullptr, nullptr};
ID3D11RenderTargetView* g_glowRtv[2] = {nullptr, nullptr};
ID3D11ShaderResourceView* g_glowSrv[2] = {nullptr, nullptr};
ID3D11Buffer* g_cbGlow = nullptr;
ID3D11VertexShader* g_vollbildVs = nullptr;
ID3D11PixelShader* g_glowBlurPs = nullptr;
ID3D11PixelShader* g_glowCompPs = nullptr;
bool g_glowShaderVersucht = false;
int g_glowW = 0;
int g_glowH = 0;
// Die Groesse, mit der der volle Gluehpuffer angelegt wurde. Sie haengt am
// Renderziel, nicht an der Gluehgroesse - und die beiden aendern sich
// unabhaengig voneinander.
int g_glowVollW = 0;
int g_glowVollH = 0;
// rc608 Teil 9b: Mit den Proben des Ziels (er teilt dessen Tiefe) ist der volle Puffer nur Renderziel; das
// Weichzeichnen liest seine aufgeloeste Kopie g_glowVollAufTex (g_glowVollSrv).
int g_glowVollProben = 1;
ID3D11Texture2D* g_glowVollAufTex = nullptr;
// rc610 R3: die kleinen Puffer fuer das Gluehen des Echtzeit-Lichts im Karten-Editor (gluehenWeichzeichnen) - eigene, weil
// bereiteGluehpuffer die der Vorschau mit deren Zielgroesse neu anlegt.
ID3D11Texture2D* g_glowFremdTex[2] = {nullptr, nullptr};
ID3D11RenderTargetView* g_glowFremdRtv[2] = {nullptr, nullptr};
ID3D11ShaderResourceView* g_glowFremdSrv[2] = {nullptr, nullptr};
int g_glowFremdW = 0;
int g_glowFremdH = 0;

// Je Himmel die sechs Plaetze, aus denen er gebaut wurde - als INHALT, nicht
// als Zeiger auf den Vektor: nach einem Kartenwechsel kann der neue Vektor
// an derselben Adresse liegen, und der alte Himmel blieb stehen.
//
// Mehrere, nicht nur einer (rc594): md_jt hat zwei Himmel-Shader, und mit
// nur einem Platz wurde jedes Bild zweimal eine Textur aus sechs Seiten
// angelegt und weggeworfen - gemessen 602 Mal in 301 Bildern, ein Viertel
// der Bildzeit.
struct HimmelEintrag {
    std::vector<int> quelle;
    ID3D11ShaderResourceView* srv = nullptr;
};
std::vector<HimmelEintrag> g_himmelListe;
void vergissHimmel() {
    for (HimmelEintrag& e : g_himmelListe) {
        if (e.srv != nullptr) { e.srv->Release(); }
    }
    g_himmelListe.clear();
}

ID3D11ShaderResourceView* holeHimmel(const TextureSet* textures,
                                     const std::vector<int>* faces) {
    if (textures == nullptr || faces == nullptr || faces->size() != 6U) {
        return nullptr;
    }
    for (const HimmelEintrag& e : g_himmelListe) {
        if (e.quelle == *faces) {
            return e.srv;
        }
    }
    // Hier stand (schon in rc567) ein Block, der bei JEDEM Himmelswechsel
    // alle Figurenpuffer, den Figuren-Shader und die Gluehen-Ziele freigab -
    // offenbar ein verrutschtes Stueck aus shutdown(). Mit zwei Himmel-
    // Shadern in einer Karte geschah das in jedem Bild. Die Karte vergisst
    // jetzt vergissKarte(); Figuren haengen nicht an der Karte.
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }
    int w = 0;
    int h = 0;
    for (int i = 0; i < 6; ++i) {
        const int platz = (*faces)[static_cast<std::size_t>(i)];
        if (platz < 0 ||
            static_cast<std::size_t>(platz) >= textures->byShader.size()) {
            return nullptr;
        }
        const TextureSet::Tex& t =
            textures->byShader[static_cast<std::size_t>(platz)];
        if (t.width <= 0 || t.height <= 0 || t.rgba.empty()) {
            return nullptr;
        }
        if (i == 0) {
            w = t.width;
            h = t.height;
        } else if (t.width != w || t.height != h) {
            // Verschiedene Groessen. Lieber gar kein Himmel als ein
            // verzerrter - ein fehlender faellt auf, ein verzerrter wird
            // fuer Absicht gehalten.
            return nullptr;
        }
    }
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(w);
    td.Height = static_cast<UINT>(h);
    td.MipLevels = 1;
    td.ArraySize = 6;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    // MR6 P21: ParseSkyParms laedt die sechs Seiten mit allowTC = !shader.noTC (rd-vanilla tr_shader.cpp:1970) - unter Jedi
    // Academy und Jedi Outcast also als DXT5 wie jedes andere Bild (ladeMitStufen); keinTc tragen die Seiten vom Himmelsshader.
    std::array<std::vector<std::uint8_t>, 6> dxtSeiten;
    D3D11_SUBRESOURCE_DATA sd[6]{};
    for (int i = 0; i < 6; ++i) {
        const TextureSet::Tex& t = textures->byShader[
            static_cast<std::size_t>((*faces)[static_cast<std::size_t>(i)])];
        sd[i].pSysMem = t.rgba.data();
        sd[i].SysMemPitch = static_cast<UINT>(w) * 4U;
        g_bilderDxt.himmelSeiten += t.keinTc ? 0 : 1;
        if (!regelwerkMovieDuels() && !t.keinTc) {
            ++g_bilderDxt.himmelKomprimiert;
            std::vector<std::uint8_t>& kopie = dxtSeiten[static_cast<std::size_t>(i)];
            kopie = t.rgba;
            dxt::dxt5Rundlauf(kopie.data(), w, h);
            sd[i].pSysMem = kopie.data();
        }
    }
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(d->CreateTexture2D(&td, sd, &tex)) || tex == nullptr) {
        return nullptr;
    }
    ID3D11ShaderResourceView* srv = nullptr;
    ::bhed::render::sichtAnlegen(d, tex, nullptr, &srv);
    tex->Release();
    if (srv == nullptr) {
        return nullptr;
    }
    g_himmelListe.push_back({*faces, srv});
    return srv;
}

// rc602: Hat das Modell ueberhaupt etwas zu zeichnen? Ein Anbau ohne
// sichtbare Flaeche (md_am_sith: ein Anbau einer der Kartenfiguren, seit die
// Figuren vom Kartenstart dazukommen) zeichnet im Spiel einfach nichts - der
// Schatten- und der Nebeldurchgang meldeten dafuer "Modell ohne sichtbare
// Flaechen" als Fehler des ganzen Bildes.
bool hatSichtbareFlaechen(const GlmModel& model) {
    for (const GlmSurface& sf : model.surfaces) {
        if (sf.isVisible(true) && !sf.indexes.empty()) { return true; }
    }
    return false;
}

// rc610 R1: glmWegMelden - ein Modell verschwindet oder bekommt neuen Inhalt.
void figurPufferWeg(const void* wache) {
    if (std::this_thread::get_id() != g_figurBildFaden) { return; }
    const auto it = g_figuren.find(wache);
    if (it == g_figuren.end()) { return; }
    if (it->second.vb != nullptr) { it->second.vb->Release(); }
    if (it->second.ib != nullptr) { it->second.ib->Release(); }
    g_figuren.erase(it);
}

// Die Ecken eines Modells hochladen - einmal je Modell.
FigurPuffer* holeFigurPuffer(const GlmModel& model, std::string* fehler) {
    if (glmWegMelden == nullptr) {   // rc610 R1: ab dem ersten Puffer hoert gpumap zu
        glmWegMelden = &figurPufferWeg;
        g_figurBildFaden = std::this_thread::get_id();
    }
    const void* schluessel = &model.wache;
    const std::uint64_t sig = figurSignatur(model);
    const auto it = g_figuren.find(schluessel);
    if (it != g_figuren.end()) {
        if (it->second.signatur == sig) {
            return &it->second;
        }
        // Ein anderes Modell (oder eine andere Haut) an derselben Adresse.
        if (it->second.vb != nullptr) { it->second.vb->Release(); }
        if (it->second.ib != nullptr) { it->second.ib->Release(); }
        g_figuren.erase(it);
    }
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }
    FigurPuffer fp;
    std::vector<SkinVertex> ecken;
    std::vector<std::uint32_t> indizes;
    for (std::size_t i = 0; i < model.surfaces.size(); ++i) {
        const GlmSurface& sf = model.surfaces[i];
        // MIT den Kappen in den Puffer - ob sie gezeichnet werden, sagt
        // jedes Bild neu (showCaps); der Puffer haengt am Modell.
        if (!sf.isVisible(true) || sf.indexes.empty()) {
            continue;
        }
        FigurTeil t;
        t.surface = i;
        t.kappe = !sf.isVisible(false);
        t.firstIndex = static_cast<std::uint32_t>(indizes.size());
        t.numIndexes = static_cast<std::uint32_t>(sf.indexes.size());
        // Die Indizes sind je Flaeche ab null gezaehlt - beim Zusammenlegen
        // muss der Versatz dazu. Wer das vergisst, bekommt eine Figur, bei
        // der jede Flaeche die Ecken der ersten benutzt.
        const auto basis = static_cast<std::uint32_t>(ecken.size());
        for (const auto idx : sf.indexes) {
            indizes.push_back(basis + static_cast<std::uint32_t>(idx));
        }
        packeEcken(sf, ecken);
        fp.teile.push_back(t);
    }
    if (ecken.empty() || indizes.empty()) {
        if (fehler != nullptr) { *fehler = "Modell ohne sichtbare Flaechen"; }
        return nullptr;
    }
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = static_cast<UINT>(ecken.size() * sizeof(SkinVertex));
    bd.Usage = D3D11_USAGE_IMMUTABLE;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = ecken.data();
    if (FAILED(d->CreateBuffer(&bd, &sd, &fp.vb))) {
        if (fehler != nullptr) { *fehler = "Figur-Vertexpuffer nicht anlegbar"; }
        return nullptr;
    }
    bd.ByteWidth = static_cast<UINT>(indizes.size() * sizeof(std::uint32_t));
    bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    sd.pSysMem = indizes.data();
    if (FAILED(d->CreateBuffer(&bd, &sd, &fp.ib))) {
        fp.vb->Release();
        if (fehler != nullptr) { *fehler = "Figur-Indexpuffer nicht anlegbar"; }
        return nullptr;
    }
    fp.signatur = sig;
    g_figuren[schluessel] = fp;
    return &g_figuren[schluessel];
}

// Eine Figurentextur hochladen. Der Schluessel ist die Adresse des
// Texturensatzeintrags - je Modell und Flaeche eine.
ID3D11ShaderResourceView* holeTexBild(const TextureSet::Tex* t);

ID3D11ShaderResourceView* holeFigurBild(const ModelTextures* textures,
                                        std::size_t surface) {
    if (textures == nullptr || surface >= textures->bySurface.size()) {
        return nullptr;
    }
    const TextureSet::Tex& t = textures->bySurface[surface];
    if (t.width <= 0 || t.height <= 0 || t.rgba.empty()) {
        return nullptr;
    }
    return holeTexBild(&t);
}

// Ein Bildpunkt in der Ersatzfarbe des alten Modellbetrachters
// (renderModel: 226, 220, 208) - fuer Flaechen ohne Textur.
ID3D11ShaderResourceView* holeErsatzBild() {
    if (g_ersatzBild != nullptr) {
        return g_ersatzBild;
    }
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }
    const std::uint8_t punkt[4] = {226U, 220U, 208U, 255U};
    D3D11_TEXTURE2D_DESC td{};
    td.Width = 1;
    td.Height = 1;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = punkt;
    sd.SysMemPitch = 4;
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(d->CreateTexture2D(&td, &sd, &tex)) || tex == nullptr) {
        return nullptr;
    }
    ::bhed::render::sichtAnlegen(d, tex, nullptr, &g_ersatzBild);
    tex->Release();
    return g_ersatzBild;
}

// reste2 Punkt 2: einen Eintrag samt Grafikbild loesen; der geteilte Inhalt geht mit seiner letzten Adresse.
void figurBildLoesen(const void* schluessel) {
    const auto it = g_figurBilder.find(schluessel);
    if (it == g_figurBilder.end()) { return; }
    if (it->second != nullptr) { it->second->Release(); }
    g_figurBilder.erase(it);
    g_figurBildDaten.erase(schluessel);
    g_figurBildPyramide.erase(schluessel);
    if (const auto s = g_figurBildSchluessel.find(schluessel); s != g_figurBildSchluessel.end()) {
        if (const auto z = g_figurBildInhaltZahl.find(s->second); z != g_figurBildInhaltZahl.end() && --z->second <= 0) {
            if (const auto c = g_figurBildInhalt.find(s->second); c != g_figurBildInhalt.end()) {
                if (c->second != nullptr) { c->second->Release(); }
                g_figurBildInhalt.erase(c);
            }
            g_figurBildInhaltZahl.erase(z);
        }
        g_figurBildSchluessel.erase(s);
    }
    ++g_figurBilderGeneration;
}

// texWegMelden: ein Bild verschwindet oder bekommt neuen Inhalt
void figurBildWeg(const void* wache) {
    if (std::this_thread::get_id() != g_figurBildFaden) { return; }
    figurBildLoesen(wache);
}

void figurBilderAllesLoesen() {
    for (auto& [k, s2] : g_figurBilder) { if (s2 != nullptr) { s2->Release(); } }
    g_figurBilder.clear();
    g_figurBildDaten.clear();
    g_figurBildPyramide.clear();
    for (auto& [k, s2] : g_figurBildInhalt) { if (s2 != nullptr) { s2->Release(); } }
    g_figurBildInhalt.clear();
    g_figurBildSchluessel.clear();
    g_figurBildInhaltZahl.clear();
    ++g_figurBilderGeneration;
}

// Ein einzelnes Bild aus einem TextureSet::Tex - fuer die Klingen. Derselbe
// Zwischenspeicher wie die Figurenbilder (Schluessel: die Adresse seiner Wache).
ID3D11ShaderResourceView* holeTexBild(const TextureSet::Tex* t) {
    if (t == nullptr || t->width <= 0 || t->height <= 0 || t->rgba.empty()) {
        return nullptr;
    }
    if (texWegMelden == nullptr) {   // reste2 Punkt 2: ab dem ersten Bild hoert gpumap zu
        texWegMelden = &figurBildWeg;
        g_figurBildFaden = std::this_thread::get_id();
    }
    const void* schluessel = &t->wache;
    const auto it = g_figurBilder.find(schluessel);
    if (it != g_figurBilder.end()) {
        // Dieselbe Adresse, aber neue Bildpunkte (neu geladen, andere
        // Haut)? Dann neu hochladen - siehe figurSignatur.
        const auto d2 = g_figurBildDaten.find(schluessel);
        if (d2 != g_figurBildDaten.end() && d2->second == t->rgba.data()) {
            return it->second;
        }
        figurBildLoesen(schluessel);
    }
    // rc603: nach dem Inhalt teilen (BildInhalt). Die Liste nach Inhalt haelt
    // eine Referenz, jeder Adresseintrag eine eigene.
    ID3D11ShaderResourceView* srv = nullptr;
    if (g_figurBilderTeilen && t->mips.empty()) {
        const BildInhalt k = inhaltVon(*t);
        const auto gleich = g_figurBildInhalt.find(k);
        if (gleich != g_figurBildInhalt.end()) {
            srv = gleich->second;
            srv->AddRef();
            ++g_figurBilderGeteilt;
        } else {
            srv = ladeMitStufen(*t);
            if (srv == nullptr) {
                return nullptr;
            }
            ++g_figurBilderHochgeladen;
            srv->AddRef();
            g_figurBildInhalt[k] = srv;
        }
        g_figurBildSchluessel[schluessel] = k;
        ++g_figurBildInhaltZahl[k];
    } else {
        srv = ladeMitStufen(*t);
        if (srv == nullptr) {
            return nullptr;
        }
        ++g_figurBilderHochgeladen;
    }
    g_figurBilder[schluessel] = srv;
    g_figurBildDaten[schluessel] = t->rgba.data();
    return srv;
}

// REST Punkt 1: ein Rechteck einer Stufe aus der vorigen neu rechnen - dieselbe Rechnung wie Tex::buildMips (je vier
// Nachbarn, ungerade Kanten abgerundet, am Rand geklemmt), nur fuer die Zielpunkte im Rechteck. Das Rechteck wird zu dem
// der Zielstufe (eingeschlossen).
void stufeBereich(const std::uint8_t* src, int sw, int sh, TextureSet::Tex::Mip& m, int& x0, int& y0, int& x1, int& y1) {
    std::vector<std::uint8_t>& ziel = m.rgba.schreiben();   // TEMPO Teil 2
    x0 = std::min(x0 / 2, m.width - 1);
    y0 = std::min(y0 / 2, m.height - 1);
    x1 = std::min(x1 / 2, m.width - 1);
    y1 = std::min(y1 / 2, m.height - 1);
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            unsigned sum[4] = {0, 0, 0, 0};
            unsigned n = 0;
            for (int oy = 0; oy < 2; ++oy) {
                const int py = std::min(y * 2 + oy, sh - 1);
                for (int ox = 0; ox < 2; ++ox) {
                    const int px = std::min(x * 2 + ox, sw - 1);
                    const std::size_t at = (static_cast<std::size_t>(py) * static_cast<std::size_t>(sw) + static_cast<std::size_t>(px)) * 4U;
                    for (std::size_t k = 0; k < 4U; ++k) { sum[k] += src[at + k]; }
                    ++n;
                }
            }
            const std::size_t dst = (static_cast<std::size_t>(y) * static_cast<std::size_t>(m.width) + static_cast<std::size_t>(x)) * 4U;
            for (std::size_t k = 0; k < 4U; ++k) { ziel[dst + k] = static_cast<std::uint8_t>(sum[k] / n); }
        }
    }
}

// Die beschreibbare Textur eines bemalten Bilds anlegen (ganz, mit Pyramide) - einmal je Bild, danach nur Rechtecke
bool figurBildEigenAnlegen(const TextureSet::Tex* t, const void* schluessel) {
    ID3D11Device* d = dev();
    TextureSet::Tex kopie;
    kopie.width = t->width;
    kopie.height = t->height;
    kopie.rgba = t->rgba;
    kopie.buildMips();
    const UINT stufen = 1U + static_cast<UINT>(kopie.mips.size());
    std::vector<D3D11_SUBRESOURCE_DATA> sd(stufen);
    for (UINT st = 0; st < stufen; ++st) {
        int w = 0;
        int h = 0;
        sd[st].pSysMem = kopie.levelData(static_cast<int>(st), w, h);
        sd[st].SysMemPitch = static_cast<UINT>(w) * 4U;
    }
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(t->width);
    td.Height = static_cast<UINT>(t->height);
    td.MipLevels = stufen;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(d->CreateTexture2D(&td, sd.data(), &tex)) || tex == nullptr) { return false; }
    ID3D11ShaderResourceView* srv = nullptr;
    ::bhed::render::sichtAnlegen(d, tex, nullptr, &srv);
    tex->Release();
    if (srv == nullptr) { return false; }
    g_figurBilder[schluessel] = srv;
    g_figurBildDaten[schluessel] = t->rgba.data();
    g_figurBildPyramide[schluessel] = std::move(kopie.mips);
    ++g_figurBilderHochgeladen;
    return true;
}

}  // namespace

// REST Punkt 1: siehe g_figurBildPyramide. Das erste Mal (oder wenn das Bild geteilt, neu geladen oder anders gross ist)
// die eigene Textur ganz, danach je Stufe nur das Rechteck (UpdateSubresource mit Box). Bildpunkte gleich dem ganzen
// Hochladen: Stufe 0 sind die Bildpunkte selbst, die Stufen darueber dieselbe Rechnung wie Tex::buildMips.
bool figurBildBereich(const TextureSet::Tex* t, int x0, int y0, int x1, int y1) {
    ID3D11DeviceContext* c = ctx();
    if (dev() == nullptr || c == nullptr || t == nullptr || t->width <= 0 || t->height <= 0 || !t->mips.empty() ||
        t->rgba.size() != static_cast<std::size_t>(t->width) * static_cast<std::size_t>(t->height) * 4U) {
        return false;
    }
    if (texWegMelden == nullptr) {   // wie holeTexBild: ab dem ersten Bild hoert gpumap zu
        texWegMelden = &figurBildWeg;
        g_figurBildFaden = std::this_thread::get_id();
    }
    if (std::this_thread::get_id() != g_figurBildFaden) { return false; }
    const void* schluessel = &t->wache;
    const auto it = g_figurBilder.find(schluessel);
    const auto py = g_figurBildPyramide.find(schluessel);
    const auto da = g_figurBildDaten.find(schluessel);
    const bool eigen = it != g_figurBilder.end() && it->second != nullptr && py != g_figurBildPyramide.end() && da != g_figurBildDaten.end() &&
                       da->second == t->rgba.data() &&
                       (py->second.empty() ? t->width * t->height == 1 : py->second.front().width == std::max(1, t->width / 2) && py->second.front().height == std::max(1, t->height / 2));
    if (!eigen) {
        figurBildLoesen(schluessel);
        return figurBildEigenAnlegen(t, schluessel);
    }
    x0 = std::clamp(x0, 0, t->width - 1);
    y0 = std::clamp(y0, 0, t->height - 1);
    x1 = std::clamp(x1, 0, t->width - 1);
    y1 = std::clamp(y1, 0, t->height - 1);
    if (x1 < x0 || y1 < y0) { return true; }
    ID3D11Resource* res = nullptr;
    it->second->GetResource(&res);
    if (res == nullptr) { return false; }
    const auto hoch = [&](UINT stufe, const std::uint8_t* px, int w, int a0, int b0, int a1, int b1) {
        const D3D11_BOX box{static_cast<UINT>(a0), static_cast<UINT>(b0), 0U, static_cast<UINT>(a1 + 1), static_cast<UINT>(b1 + 1), 1U};
        const std::size_t zeile = static_cast<std::size_t>(w) * 4U;
        c->UpdateSubresource(res, stufe, &box, px + static_cast<std::size_t>(b0) * zeile + static_cast<std::size_t>(a0) * 4U, static_cast<UINT>(zeile), 0U);
    };
    hoch(0U, t->rgba.data(), t->width, x0, y0, x1, y1);
    const std::uint8_t* src = t->rgba.data();
    int sw = t->width;
    int sh = t->height;
    UINT stufe = 1U;
    for (TextureSet::Tex::Mip& m : py->second) {
        stufeBereich(src, sw, sh, m, x0, y0, x1, y1);
        hoch(stufe++, m.rgba.data(), m.width, x0, y0, x1, y1);
        src = m.rgba.data();
        sw = m.width;
        sh = m.height;
    }
    res->Release();
    return true;
}

// Selbsttest (REST Punkt 1): Stufe `stufe` der Grafikkarten-Textur eines Figurenbilds zuruecklesen (Kopie in eine
// Staging-Textur). false, wenn das Bild nicht hochgeladen ist.
namespace {

// Stufe `stufe` der Textur hinter `srv` zuruecklesen (RGBA8).
bool leseSicht(ID3D11ShaderResourceView* srv, int stufe, std::vector<std::uint8_t>& rgba, int& breite, int& hoehe) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || srv == nullptr) { return false; }
    ID3D11Resource* res = nullptr;
    srv->GetResource(&res);
    if (res == nullptr) { return false; }
    ID3D11Texture2D* quelle = nullptr;
    const HRESULT hq = res->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&quelle));
    res->Release();
    if (FAILED(hq) || quelle == nullptr) { return false; }
    D3D11_TEXTURE2D_DESC td{};
    quelle->GetDesc(&td);
    if (stufe < 0 || static_cast<UINT>(stufe) >= td.MipLevels) {
        quelle->Release();
        return false;
    }
    breite = std::max(1, static_cast<int>(td.Width) >> stufe);
    hoehe = std::max(1, static_cast<int>(td.Height) >> stufe);
    D3D11_TEXTURE2D_DESC sd{};
    sd.Width = static_cast<UINT>(breite);
    sd.Height = static_cast<UINT>(hoehe);
    sd.MipLevels = 1;
    sd.ArraySize = 1;
    sd.Format = td.Format;
    sd.SampleDesc.Count = 1;
    sd.Usage = D3D11_USAGE_STAGING;
    sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* staging = nullptr;
    if (FAILED(d->CreateTexture2D(&sd, nullptr, &staging)) || staging == nullptr) {
        quelle->Release();
        return false;
    }
    c->CopySubresourceRegion(staging, 0, 0, 0, 0, quelle, static_cast<UINT>(stufe), nullptr);
    quelle->Release();
    D3D11_MAPPED_SUBRESOURCE map{};
    bool ok = false;
    if (SUCCEEDED(c->Map(staging, 0, D3D11_MAP_READ, 0, &map))) {
        rgba.resize(static_cast<std::size_t>(breite) * static_cast<std::size_t>(hoehe) * 4U);
        for (int y = 0; y < hoehe; ++y) {
            std::memcpy(&rgba[static_cast<std::size_t>(y) * static_cast<std::size_t>(breite) * 4U],
                        static_cast<const std::uint8_t*>(map.pData) + static_cast<std::size_t>(y) * map.RowPitch, static_cast<std::size_t>(breite) * 4U);
        }
        c->Unmap(staging, 0);
        ok = true;
    }
    staging->Release();
    return ok;
}

}  // namespace

bool leseFigurBild(const TextureSet::Tex* t, int stufe, std::vector<std::uint8_t>& rgba, int& breite, int& hoehe) {
    if (t == nullptr) { return false; }
    const auto it = g_figurBilder.find(&t->wache);
    return it != g_figurBilder.end() && leseSicht(it->second, stufe, rgba, breite, hoehe);
}

void* stufenBildGeteilt(const unsigned char* const* stufen, const int* breiten, const int* hoehen, int anzahl) {
    return stufenGeteilt(stufen, breiten, hoehen, anzahl);
}

BilderTeilen bilderTeilen() {
    geteilteAufraeumen();
    BilderTeilen b = g_teilen;
    for (const auto& [k, e] : g_geteilt) {
        (void)k;
        ++b.lebend;
        b.lebendBytes += e.bytes;
    }
    return b;
}

bool leseKartenBild(const TextureSet* textures, int platz, int stufe, std::vector<std::uint8_t>& rgba, int& breite, int& hoehe, int* stufen) {
    ID3D11ShaderResourceView* srv = holeBild(textures, platz);
    if (srv == nullptr) { return false; }
    if (stufen != nullptr) {
        ID3D11Resource* res = nullptr;
        srv->GetResource(&res);
        ID3D11Texture2D* tex = nullptr;
        if (res != nullptr && SUCCEEDED(res->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&tex))) && tex != nullptr) {
            D3D11_TEXTURE2D_DESC td{};
            tex->GetDesc(&td);
            *stufen = static_cast<int>(td.MipLevels);
            tex->Release();
        }
        if (res != nullptr) { res->Release(); }
    }
    return leseSicht(srv, stufe, rgba, breite, hoehe);
}

namespace {

// Der Figuren-Shader. Nur EINER - er hat keine Merkmalsvarianten.
ShaderPaar* holeFigurShader(std::string* fehler) {
    if (g_figurShader.vs != nullptr) {
        return &g_figurShader;
    }
    if (g_figurShaderVersucht) {
        // Nicht bei jedem Bild neu versuchen: ein Shader, der sich einmal
        // nicht uebersetzen laesst, tut es auch beim zweiten Mal nicht - und
        // D3DCompile kostet Millisekunden.
        if (fehler != nullptr) { *fehler = "Figuren-Shader nicht uebersetzbar"; }
        return nullptr;
    }
    g_figurShaderVersucht = true;
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }
    const std::string vsSrc = figurVertexShaderHlsl(kNichts);
    // --- kRohEcke fuer Figuren -------------------------------------------
    //
    // Der Rasterer rechnet fuer eine Figur schlicht `Textur x shade`
    // (mapview.cpp:3382) - OHNE `opt.brightness`. Die Helligkeit gilt der
    // Karte, nicht den Figuren.
    //
    // Der Pixelshader mit `kNichts` multipliziert dagegen mit
    // `gHelligkeit`, bei shanks Einstellung also mit zwei. Die Schattierung
    // laeuft von 0,22 bis 1,0; alles ueber 0,5 wird damit auf Weiss
    // geklemmt, und ein Battledroid ist zur Haelfte reinweiss. rc454 hat
    // die Beleuchtung eingebaut und trotzdem nichts geaendert - weil sie
    // hinter dem Faktor zwei verschwand.
    //
    // `kRohEcke` heisst genau das: diese Eckenfarbe ist fertig und darf
    // nicht aufgehellt werden. Sie war fuer die rohen Effektfarben gedacht
    // (rc433) und passt hier ohne Zusatz.
    const std::string psSrc = pixelShaderHlsl(kRohEcke);
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* err = nullptr;
    if (FAILED(d3dUebersetzen(vsSrc.data(), vsSrc.size(), "figur", nullptr,
                          nullptr, "main", kartenVsZiel(d), uebersetzFahnen(), 0, &vsBlob, &err))) {
        if (fehler != nullptr && err != nullptr) {
            *fehler = std::string("Figuren-Vertex-Shader: ") +
                      static_cast<const char*>(err->GetBufferPointer());
        }
        if (err != nullptr) { err->Release(); }
        return nullptr;
    }
    pruefeStufenLagen(vsBlob);   // P60
    if (FAILED(d3dUebersetzen(psSrc.data(), psSrc.size(), "figur", nullptr,
                          nullptr, "main", "ps_4_0", uebersetzFahnen(), 0, &psBlob, &err))) {
        if (fehler != nullptr && err != nullptr) {
            *fehler = std::string("Figuren-Pixel-Shader: ") +
                      static_cast<const char*>(err->GetBufferPointer());
        }
        if (err != nullptr) { err->Release(); }
        vsBlob->Release();
        return nullptr;
    }
    d->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                          nullptr, &g_figurShader.vs);
    d->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(),
                         nullptr, &g_figurShader.ps);
    // Muss zu SkinVertex passen (bhed/gpuskin.h) - dort wird sizeof geprueft.
    const D3D11_INPUT_ELEMENT_DESC ein[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDINDICES", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 32,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDWEIGHT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 48,
         D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    // Auch hier die Zahl aus dem Feld - siehe die Erklaerung beim
    // Kartenlayout.
    d->CreateInputLayout(ein, static_cast<UINT>(std::size(ein)),
                         vsBlob->GetBufferPointer(),
                         vsBlob->GetBufferSize(), &g_figurShader.layout);
    vsBlob->Release();
    psBlob->Release();
    if (g_figurShader.vs == nullptr || g_figurShader.layout == nullptr) {
        if (fehler != nullptr) { *fehler = "Figuren-Shader unvollstaendig"; }
        return nullptr;
    }
    return &g_figurShader;
}

// NEBEL3 Punkt 2: der Figuren-Shader mit dem Nebel in den Stufen - nur fuer Figuren, die ihn brauchen (zeichneFigurIn); dieselbe
// Eingabe wie g_figurShader (dessen Layout gilt).
ShaderPaar g_figurNebelShader;
bool g_figurNebelVersucht = false;
ShaderPaar* holeFigurNebelShader() {
    if (g_figurNebelShader.vs != nullptr && g_figurNebelShader.ps != nullptr) { return &g_figurNebelShader; }
    if (g_figurNebelVersucht) { return nullptr; }
    g_figurNebelVersucht = true;
    ID3D11Device* d = dev();
    if (d == nullptr) {
        g_figurNebelVersucht = false;
        return nullptr;
    }
    const std::string vsSrc = figurVertexShaderHlsl(kGlNebel | kNebelEcke);
    const std::string psSrc = pixelShaderHlsl(kRohEcke | kGlNebel | kNebelEcke);
    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* err = nullptr;
    if (FAILED(d3dUebersetzen(vsSrc.data(), vsSrc.size(), "figurnebel", nullptr, nullptr, "main", kartenVsZiel(d), uebersetzFahnen(), 0, &vsBlob, &err))) {
        if (err != nullptr) {
            diag::info(std::string("Figuren-Vertex-Shader mit Nebel: ") + static_cast<const char*>(err->GetBufferPointer()));
            err->Release();
        }
        return nullptr;
    }
    if (err != nullptr) {
        err->Release();
        err = nullptr;
    }
    if (FAILED(d3dUebersetzen(psSrc.data(), psSrc.size(), "figurnebel", nullptr, nullptr, "main", "ps_4_0", uebersetzFahnen(), 0, &psBlob, &err))) {
        if (err != nullptr) {
            diag::info(std::string("Figuren-Pixel-Shader mit Nebel: ") + static_cast<const char*>(err->GetBufferPointer()));
            err->Release();
        }
        vsBlob->Release();
        return nullptr;
    }
    if (err != nullptr) { err->Release(); }
    d->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_figurNebelShader.vs);
    d->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_figurNebelShader.ps);
    vsBlob->Release();
    psBlob->Release();
    if (g_figurNebelShader.vs == nullptr || g_figurNebelShader.ps == nullptr) { return nullptr; }
    return &g_figurNebelShader;
}

// Die drei Gluehpuffer anlegen.
// Der Abtaster der Vollbilder: linear, am Rand geklemmt statt umlaufend
bool randAbtasterAnlegen(ID3D11Device* d) {
    if (g_samplerRand == nullptr) {
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        d->CreateSamplerState(&sd, &g_samplerRand);
    }
    return g_samplerRand != nullptr;
}

// Ein Gluehpuffer ohne Mehrfachabtastung: Renderziel und Eingang
bool gluehTexturAnlegen(ID3D11Device* d, int w, int h, ID3D11Texture2D** tex, ID3D11RenderTargetView** rtv, ID3D11ShaderResourceView** srv) {
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(w);
    td.Height = static_cast<UINT>(h);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(d->CreateTexture2D(&td, nullptr, tex))) {
        return false;
    }
    return SUCCEEDED(d->CreateRenderTargetView(*tex, nullptr, rtv)) &&
           SUCCEEDED(::bhed::render::sichtAnlegen(d, *tex, nullptr, srv));
}

// Die Konstanten der Vollbild-Durchgaenge (zwei float4)
bool gluehKonstantenAnlegen(ID3D11Device* d) {
    if (g_cbGlow != nullptr) {
        return true;
    }
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = 8U * 4U;   // zwei float4
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    return SUCCEEDED(d->CreateBuffer(&bd, nullptr, &g_cbGlow));
}

bool bereiteGluehpuffer(int breite, int hoehe) {
    ID3D11Device* d = dev();
    if (d == nullptr || breite <= 0 || hoehe <= 0) {
        return false;
    }
    // Der volle Puffer haengt an der Zielgroesse, die kleinen an breite/hoehe.
    // --- Auch die ZIELgroesse zaehlt --------------------------------------
    //
    // Der volle Gluehpuffer wird mit `g_zielW/g_zielH` angelegt, geprueft
    // wurde aber nur `breite/hoehe`. Beim Bewegen der Kamera aendert sich
    // die Zielgroesse (App::mapScale), die Gluehgroesse bleibt gleich - der
    // Puffer blieb also alt.
    //
    // Direct3D verlangt, dass Renderziel und Tiefenpuffer dieselbe Groesse
    // haben. Passt es nicht, wird der Durchgang verworfen - stillschweigend.
    // Gemeldet als: "wenn ich die Kamera bewege verschwinden die Tueren bis
    // ich wieder stehe".
    const bool passt = (g_glowVollRtv != nullptr && g_glowW == breite &&
                        g_glowH == hoehe && g_glowVollW == g_zielW &&
                        g_glowVollH == g_zielH && g_glowVollProben == g_zielProben);
    if (passt) {
        return true;
    }
    if (g_glowVollSrv != nullptr) { g_glowVollSrv->Release(); g_glowVollSrv = nullptr; }
    if (g_glowVollRtv != nullptr) { g_glowVollRtv->Release(); g_glowVollRtv = nullptr; }
    if (g_glowVollTex != nullptr) { g_glowVollTex->Release(); g_glowVollTex = nullptr; }
    if (g_glowVollAufTex != nullptr) { g_glowVollAufTex->Release(); g_glowVollAufTex = nullptr; }
    for (int i = 0; i < 2; ++i) {
        if (g_glowSrv[i] != nullptr) { g_glowSrv[i]->Release(); g_glowSrv[i] = nullptr; }
        if (g_glowRtv[i] != nullptr) { g_glowRtv[i]->Release(); g_glowRtv[i] = nullptr; }
        if (g_glowTex[i] != nullptr) { g_glowTex[i]->Release(); g_glowTex[i] = nullptr; }
    }
    if (g_zielProben > 1) {
        D3D11_TEXTURE2D_DESC td{};
        td.Width = static_cast<UINT>(g_zielW);
        td.Height = static_cast<UINT>(g_zielH);
        td.MipLevels = 1;
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = static_cast<UINT>(g_zielProben);
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET;
        D3D11_TEXTURE2D_DESC ad = td;
        ad.SampleDesc.Count = 1;
        ad.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(d->CreateTexture2D(&td, nullptr, &g_glowVollTex)) ||
            FAILED(d->CreateRenderTargetView(g_glowVollTex, nullptr, &g_glowVollRtv)) ||
            FAILED(d->CreateTexture2D(&ad, nullptr, &g_glowVollAufTex)) ||
            FAILED(::bhed::render::sichtAnlegen(d, g_glowVollAufTex, nullptr, &g_glowVollSrv))) {
            return false;
        }
    } else if (!gluehTexturAnlegen(d, g_zielW, g_zielH, &g_glowVollTex, &g_glowVollRtv, &g_glowVollSrv)) {
        return false;
    }
    for (int i = 0; i < 2; ++i) {
        if (!gluehTexturAnlegen(d, breite, hoehe, &g_glowTex[i], &g_glowRtv[i],
                                &g_glowSrv[i])) {
            return false;
        }
    }
    if (!gluehKonstantenAnlegen(d)) {
        return false;
    }
    g_glowW = breite;
    g_glowH = hoehe;
    g_glowVollW = g_zielW;
    g_glowVollH = g_zielH;
    g_glowVollProben = g_zielProben;
    return true;
}

// Die Aufrufe einer Liste absetzen - gemeinsam von Haupt- und
// Gluehdurchgang benutzt, damit beide dieselbe Bindung machen.
// --- Die Zeichenliste je Netz einmal je Bild (Code-Pruefung rc593) ---------
//
// buildDrawCalls lief je Netz und Bild bis zu fuenfmal (Deckend, Gemischt,
// Licht, Nebel, Gluehen) und in jedem Nebenbild noch einmal - jedes Mal mit
// batchStateFor fuer jeden Stapel und einer stabilen Sortierung. Das Ergebnis
// haengt nur am Netz und an den Texturen (Merkmale, Mischart), nicht an der
// Zeit: die zeitabhaengigen WERTE packt erst zeichneAufrufe.
struct ListenSchluessel {
    const BspMesh* netz = nullptr;
    const std::uint32_t* idx = nullptr;
    std::size_t stapel = 0;
    const TextureSet* tex = nullptr;
    std::size_t texZahl = 0;
    bool operator<(const ListenSchluessel& o) const {
        return std::tie(netz, idx, stapel, tex, texZahl) < std::tie(o.netz, o.idx, o.stapel, o.tex, o.texZahl);
    }
};
std::map<ListenSchluessel, std::vector<DrawCall>> g_listen;
std::uint64_t g_listenBild = 0;

// Im Maskenmodus (Umriss der Auswahl): weiss, deckend, Tiefe pruefen ohne zu
// schreiben - Form und Keulen bleiben, wie der Aufruf sie gesetzt hat.
void verdunkelnUeberschreiben(ID3D11DeviceContext* c) {
    if (!g_verdunkeln || g_verdunkelnPs == nullptr) {
        return;
    }
    c->PSSetShader(g_verdunkelnPs, nullptr, 0);
    if (ID3D11BlendState* bs = holeBlend(Blend::AlphaBlend)) {
        const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
        c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
    }
    if (g_dsUmriss != nullptr) { c->OMSetDepthStencilState(g_dsUmriss, 0); }
}

void geistUeberschreiben(ID3D11DeviceContext* c) {
    if (g_geistModus == 0 || g_geistPs == nullptr) { return; }
    c->PSSetShader(g_geistPs, nullptr, 0);
    c->PSSetConstantBuffers(7, 1, &g_cbGeist);
    const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
    if (g_geistModus == 1) {
        c->OMSetBlendState(g_geistOhneFarbe, faktor, 0xFFFFFFFFU);
        c->OMSetDepthStencilState(g_dsGeistTiefe, 0);
    } else if (g_geistModus == 2) {
        if (ID3D11BlendState* bs = holeBlend(Blend::AlphaBlend)) { c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU); }
        c->OMSetDepthStencilState(g_dsGeistGleich, g_geistNummer);
    } else {
        if (ID3D11BlendState* bs = holeBlend(Blend::Opaque)) { c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU); }
        c->OMSetDepthStencilState(g_dsGeistTiefe, 0);
    }
}

void umrissUeberschreiben(ID3D11DeviceContext* c) {
    if (g_modellOpak) {   // AP5: im Modellfenster alles deckend (vor Ghosts und Silhouette, die ihren eigenen Zustand setzen)
        if (ID3D11BlendState* bs = holeBlend(Blend::Opaque)) {
            const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
            c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
        }
    }
    verdunkelnUeberschreiben(c);
    geistUeberschreiben(c);
    if (!g_umriss || g_umrissPs == nullptr) {
        return;
    }
    c->PSSetShader(g_umrissPs, nullptr, 0);
    if (ID3D11BlendState* bs = holeBlend(Blend::Opaque)) {
        const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
        c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
    }
    if (g_umrissNurSichtbar && g_dsUmrissSichtbar != nullptr) {
        c->OMSetDepthStencilState(g_dsUmrissSichtbar, 1);   // rc610 R2a: nur, wo der Mover im Bild ist
    } else if (g_dsUmriss != nullptr) {
        c->OMSetDepthStencilState(g_dsUmriss, 0);
    }
}

// Die Stapelkonstanten in den Ring schreiben und mit Versatz binden
// (rc596, siehe g_cbRing). false: geht hier nicht, der Aufrufer nimmt den
// alten Weg ueber g_cbStapel.
// rc603: die Pruefung, ob der Ring geht, fuer alle Nutzer (Stapel, Figurstufen).
bool ringBereit(ID3D11DeviceContext* c) {
    if (g_ringGeht == 0) {
        return false;
    }
    if (g_ringGeht < 0) {
        g_ringGeht = 0;
        ID3D11Device* d = dev();
        D3D11_FEATURE_DATA_D3D11_OPTIONS opt{};
        if (d == nullptr ||
            FAILED(d->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS, &opt, sizeof(opt))) ||
            opt.ConstantBufferOffsetting == FALSE || opt.MapNoOverwriteOnDynamicConstantBuffer == FALSE) {
            return false;
        }
        if (FAILED(c->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&g_ctx1))) ||
            g_ctx1 == nullptr) {
            return false;
        }
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = kRingGroesse;
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(d->CreateBuffer(&bd, nullptr, &g_cbRing)) || g_cbRing == nullptr) {
            g_ctx1->Release();
            g_ctx1 = nullptr;
            return false;
        }
        g_ringStand = kRingGroesse;
        g_ringGeht = 1;
    }
    return true;
}

// rc603: `eintraege` aufeinanderfolgende Eintraege im Ring abbilden (ein Map
// fuer alle Stufen einer Figurenflaeche); erste = erste Konstante des ersten
// Eintrags. Danach ringFertig. nullptr: geht nicht (der alte Weg).
float* ringReservieren(ID3D11DeviceContext* c, UINT eintraege, UINT& erste) {
    if (!ringBereit(c) || eintraege == 0 || eintraege * kRingEintrag > kRingGroesse) {
        return nullptr;
    }
    D3D11_MAP art = D3D11_MAP_WRITE_NO_OVERWRITE;
    if (g_ringStand + eintraege * kRingEintrag > kRingGroesse) {
        art = D3D11_MAP_WRITE_DISCARD;
        g_ringStand = 0;
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g_cbRing, 0, art, 0, &m))) {
        return nullptr;
    }
    erste = g_ringStand / 16U;
    float* ziel = reinterpret_cast<float*>(static_cast<unsigned char*>(m.pData) + g_ringStand);
    g_ringStand += eintraege * kRingEintrag;
    return ziel;
}
void ringFertig(ID3D11DeviceContext* c) { c->Unmap(g_cbRing, 0); }

bool stapelKonstantenImRing(ID3D11DeviceContext* c, const BatchState& stand, float zeit) {
    if (!ringBereit(c)) {
        return false;
    }
    D3D11_MAP art = D3D11_MAP_WRITE_NO_OVERWRITE;
    if (g_ringStand + kRingEintrag > kRingGroesse) {
        art = D3D11_MAP_WRITE_DISCARD;
        g_ringStand = 0;
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g_cbRing, 0, art, 0, &m))) {
        return false;
    }
    auto* ziel = reinterpret_cast<float*>(static_cast<unsigned char*>(m.pData) + g_ringStand);
    packeKonstanten(stand, ziel, zeit);
    c->Unmap(g_cbRing, 0);
    const UINT erste = g_ringStand / 16U;   // in Konstanten zu 16 Bytes
    const UINT anzahl = kRingEintrag / 16U;
    g_ctx1->VSSetConstantBuffers1(1, 1, &g_cbRing, &erste, &anzahl);
    g_ctx1->PSSetConstantBuffers1(1, 1, &g_cbRing, &erste, &anzahl);
    g_ringStand += kRingEintrag;
    return true;
}

const std::vector<DrawCall>& zeichenliste(const BspMesh& mesh, const TextureSet* textures, float zeitSekunden) {
    if (g_listenBild != g_bildNummer) {
        g_listen.clear();
        g_listenBild = g_bildNummer;
    }
    const ListenSchluessel k{&mesh, mesh.indexes.data(), mesh.batches.size(), textures,
                             textures != nullptr ? textures->byShader.size() : 0U};
    auto it = g_listen.find(k);
    if (it == g_listen.end()) {
        it = g_listen.emplace(k, buildDrawCalls(mesh, textures, zeitSekunden)).first;
    }
    return it->second;
}

// --- NEBEL2 Punkt B und C: der Nebel in den Stufen (gpumap.h NebelStufen) ---------------------------------------------
const NebelStufen* g_nebelStufen = nullptr;
ID3D11Buffer* g_cbNebelStufe = nullptr;   // JeNebel (b6) fuer die Stufen, 80 Bytes wie gpushader.cpp kNebelPuffer
bool istKartenNetz(const BspMesh& mesh, const BspGeometry* geo);   // unten
// logtestExp2 (tr_shade.cpp:1798 OpenJK, MD9 gleich): sqrt(-log(1/255)) in double, als float
const float kLogtestExp2 = static_cast<float>(std::sqrt(-std::log(1.0 / 255.0)));

// Die Abschnitte eines Aufrufs mit gleichem Nebel (fogNum der Flaeche; Netze ohne Abschnitte: der Nebel am Ursprung), in der
// Reihenfolge des Netzes zusammengefasst
template <class F>
void nebelAbschnitte(const DrawCall& call, const BspMesh& mesh, const BspGeometry* geo, bool kartenNetz, int objektNebel, F&& fn) {
    const BspMesh::Batch& bt = mesh.batches[call.batch];
    if (bt.numRuns == 0U || geo == nullptr) {
        fn(objektNebel, call.firstIndex, call.numIndexes);
        return;
    }
    const std::uint32_t ende = std::min<std::uint32_t>(bt.firstRun + bt.numRuns, static_cast<std::uint32_t>(mesh.runs.size()));
    int offen = -2;
    std::uint32_t anfang = 0;
    std::uint32_t zahl = 0;
    for (std::uint32_t r = bt.firstRun; r < ende; ++r) {
        const BspMesh::Run& run = mesh.runs[r];
        // NEBEL3 Punkt 3: das Effektnetz traegt den Nebel je Abschnitt selbst (Run::nebel, R_SpriteFogNum)
        const int fog = run.nebel != BspMesh::kNebelWieFlaeche ? run.nebel
                        : (kartenNetz && run.surface < geo->surfaces.size()) ? geo->surfaces[run.surface].fog : objektNebel;
        if (fog == offen && run.firstIndex == anfang + zahl) {
            zahl += run.numIndexes;
            continue;
        }
        if (offen != -2 && zahl != 0U) { fn(offen, anfang, zahl); }
        offen = fog;
        anfang = run.firstIndex;
        zahl = run.numIndexes;
    }
    if (offen != -2 && zahl != 0U) { fn(offen, anfang, zahl); }
}

// JeNebel fuer einen Abschnitt im Nebel `fog`: Punkt B (GL-Nebel nur im globalen Nebel, Farbe nach mGLFogColorOverride der Stufe),
// Punkt C (adjustColorsForFog: RB_CalcFogTexCoords im Raum des Netzes - ein Mover wie zeichneNebel). false ohne Puffer.
// NEBEL3 Punkt 2: `art` die Farbe des GL-Nebels der Stufe, `anpassung` ihr adjustColorsForFog - packeNebelStufe nimmt beides vom Bild
bool packeNebelWerte(ID3D11DeviceContext* c, const NebelStufen& ns, GlNebelFarbe art, NebelAnpassung anpassung, std::uint32_t bits, int fog) {
    if (g_cbNebelStufe == nullptr) {
        ID3D11Device* d = dev();
        if (d == nullptr) { return false; }
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = 96U;   // NEBEL3 Punkt 5: JeNebel mit gNebelLin
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(d->CreateBuffer(&bd, nullptr, &g_cbNebelStufe)) || g_cbNebelStufe == nullptr) { return false; }
    }
    float f[24] = {};
    const std::vector<NebelGpu>& liste = *ns.nebel;
    if (fog >= 0 && static_cast<std::size_t>(fog) < liste.size() && liste[static_cast<std::size_t>(fog)].gueltig) {
        const NebelGpu& n = liste[static_cast<std::size_t>(fog)];
        if ((bits & kGlNebel) != 0U && fog == ns.global) {
            for (int k = 0; k < 3; ++k) {
                f[12 + k] = art == GlNebelFarbe::Nebel ? n.farbe[k] : art == GlNebelFarbe::Weiss ? 1.0F : 0.0F;
            }
            f[15] = kLogtestExp2 / n.tiefe;   // GL_FOG_DENSITY (tr_shade.cpp:1850)
            glNebelLinear(ns.rangedFog, n.tiefe, ns.distanceCull, f + 20);   // NEBEL3 Punkt 5: linFogStart - GL_LINEAR (tr_shade.cpp:1813-1845)
        }
        if ((bits & kNebelEcke) != 0U) {
            for (int k = 0; k < 3; ++k) { f[k] = n.farbe[k]; }
            f[3] = n.tcScale;
            float ebene[4] = {n.ebene[0], n.ebene[1], n.ebene[2], n.ebene[3]};
            float vorn[3] = {ns.vorn[0], ns.vorn[1], ns.vorn[2]};
            float kt = ns.kamera[0] * ns.vorn[0] + ns.kamera[1] * ns.vorn[1] + ns.kamera[2] * ns.vorn[2];
            const float augeT = ns.kamera[0] * n.ebene[0] + ns.kamera[1] * n.ebene[1] + ns.kamera[2] * n.ebene[2] + n.ebene[3];
            if (g_moverLod != nullptr && g_moverLod->welt != nullptr) {
                // wie zeichneNebel: Abstand = dot(v, A^T vorn) - dot(kamera - T, vorn), Tiefe = dot(v, A^T n) + (dot(T, n) + w)
                const float* w = g_moverLod->welt;
                for (int k = 0; k < 3; ++k) {
                    vorn[k] = w[0 * 4 + k] * ns.vorn[0] + w[1 * 4 + k] * ns.vorn[1] + w[2 * 4 + k] * ns.vorn[2];
                    ebene[k] = w[0 * 4 + k] * n.ebene[0] + w[1 * 4 + k] * n.ebene[1] + w[2 * 4 + k] * n.ebene[2];
                }
                ebene[3] = w[3] * n.ebene[0] + w[7] * n.ebene[1] + w[11] * n.ebene[2] + n.ebene[3];
                kt = (ns.kamera[0] - w[3]) * ns.vorn[0] + (ns.kamera[1] - w[7]) * ns.vorn[1] + (ns.kamera[2] - w[11]) * ns.vorn[2];
            }
            for (int k = 0; k < 4; ++k) { f[4 + k] = ebene[k]; }
            f[8] = n.hatFlaeche ? 1.0F : 0.0F;
            f[9] = augeT;
            f[11] = static_cast<float>(static_cast<int>(anpassung));   // 1 Farbe, 2 Alpha, 3 beides
            for (int k = 0; k < 3; ++k) { f[16 + k] = vorn[k]; }
            f[19] = kt;
        }
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g_cbNebelStufe, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return false; }
    std::memcpy(m.pData, f, sizeof(f));
    c->Unmap(g_cbNebelStufe, 0);
    c->VSSetConstantBuffers(6, 1, &g_cbNebelStufe);
    c->PSSetConstantBuffers(6, 1, &g_cbNebelStufe);
    return true;
}

bool packeNebelStufe(ID3D11DeviceContext* c, const NebelStufen& ns, const TextureSet::Tex& tx, std::uint32_t bits, int fog) {
    return packeNebelWerte(c, ns, ns.gluehen ? tx.glNebelGlueh : tx.glNebel, tx.nebelAnpassung, bits, fog);
}

int zeichneAufrufe(const std::vector<DrawCall>& calls, const BspMesh& mesh,
                   const TextureSet* textures, const BspGeometry* geo,
                   float zeitSekunden, std::string* fehler) {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr) {
        return 0;
    }
    if (g_samplerLm == nullptr && dev() != nullptr) {
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;   // eine Stufe: bilinear wie GL_LINEAR
        sd.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;      // GL_CLAMP, mit clampToEdge GL_CLAMP_TO_EDGE (R_CreateImage)
        sd.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxAnisotropy = 1;
        sd.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        dev()->CreateSamplerState(&sd, &g_samplerLm);
    }
    c->PSSetSamplers(2, 1, &g_samplerLm);
    int abgesetzt = 0;
    const PipelineState* letzter = nullptr;
    // Was zuletzt im Stapelpuffer und an den Bildplaetzen stand (rc594).
    // Aufeinanderfolgende Aufrufe desselben Stapels haben dieselben
    // Konstanten und dieselben Bilder; den Puffer dann nicht noch einmal
    // abzubilden und zu fuellen spart je Aufruf ein Map/Unmap - in kor1 ein
    // guter Teil der Zeit im Treiber. Die Grafikkarte sieht dieselben Werte.
    bool cbDa = false;
    int cbPlatz = 0;
    float cbZeit = 0.0F;
    BatchState cbStand;
    bool cbWeltDiffus = false;
    ID3D11ShaderResourceView* srvDa[4] = {nullptr, nullptr, nullptr, nullptr};
    UINT srvZahl = 0;
    // NEBEL2 Punkt B/C: Nebel in den Stufen nur, wenn die Karte Nebel hat (ohne bleibt alles wie vorher, Bit fuer Bit)
    const NebelStufen* ns = (g_nebelStufen != nullptr && !g_umriss && g_nebelStufen->nebel != nullptr && !g_nebelStufen->nebel->empty() &&
                             textures != nullptr) ? g_nebelStufen : nullptr;
    const bool nebelKartenNetz = ns != nullptr && (g_moverLod == nullptr || istKartenNetz(mesh, geo));   // wie zeichneNebel
    std::uint32_t letzteNebelBits = 0U;
    for (const DrawCall& call : calls) {
        // --- Auffaelliges vermerken ---------------------------------
        //
        // Der Shadername kommt aus der Kartengeometrie, nicht aus dem
        // erzeugten Shader: `fx_tc_rw1` sagt, WIE gezeichnet wird,
        // `textures/plasma_mustafar/holo1` sagt, WAS.
        if (geo != nullptr && call.batch < mesh.batches.size()) {
            const int si = mesh.batches[call.batch].shader;
            if (si >= 0 && static_cast<std::size_t>(si) < geo->shaders.size()) {
                const std::uint32_t f = call.state.features;
                const bool sprite = (f & kAutosprite) != 0U;
                const bool gluehend = (f & kGlow) != 0U;
                const bool unbekannt = call.state.blend == Blend::Unbekannt;
                if ((sprite || gluehend || unbekannt) && g_auffaelligName.find(si) == g_auffaelligName.end()) {
                    g_auffaelligName.emplace(si, geo->shaders[static_cast<std::size_t>(si)].name);
                }
                if (sprite) { ++g_auffaellig[{si, 0}]; }
                if (gluehend) { ++g_auffaellig[{si, 1}]; }
                if (unbekannt) { ++g_auffaellig[{si, 2}]; }
            }
        }
        // Im Spiegeldurchgang (rc593) die Spiegelflaechen selbst nicht: sie
        // liegen auf der Spiegelebene, bleiben unter der Spiegelung stehen und
        // deckten das ganze Spiegelbild zu.
        if (g_nebenSicht && textures != nullptr) {
            const int pz = (call.bild >= 0) ? call.bild : mesh.batches[call.batch].shader;
            if (pz >= 0 && static_cast<std::size_t>(pz) < textures->byShader.size() &&
                textures->byShader[static_cast<std::size_t>(pz)].istPortal) {
                continue;
            }
        }
        // Himmelsportal (rc593): RDF_SKYBOXPORTAL im Spiel, die Hauptszene zeichnet keinen Himmel und keine Wolken.
        if (g_himmelPortalSatz >= 0 && (call.state.features & (kSky | kWolke)) != 0U) { continue; }
        // --- NEBEL2 Punkt B/C: welche Nebelrechnung diese Stufe braucht -----------------------------------------------------------
        // B: r_drawfog 2 und ein Abschnitt im globalen Nebel - eine Stufe eines Shaders mit fogPass (deckende Grundstufe: bis
        // SS_SEE_THROUGH, GeneratePermanentShader); C: eine gemischte Stufe eines gemischten Shaders mit adjustColorsForFog und ein
        // Abschnitt in irgendeinem Nebel. Der Himmel nie (RB_StageIteratorSky).
        std::uint32_t nebelBits = 0U;
        const TextureSet::Tex* nebelTex = nullptr;
        if (ns != nullptr && (call.state.features & (kSky | kWolke)) == 0U) {
            const int pz = (call.bild >= 0) ? call.bild : mesh.batches[call.batch].shader;
            if (pz >= 0 && static_cast<std::size_t>(pz) < textures->byShader.size()) { nebelTex = &textures->byShader[static_cast<std::size_t>(pz)]; }
            const bool gl = nebelTex != nullptr && call.grundDeckend && ns->drawfog == 2 && ns->global >= 0;
            const bool ecke = nebelTex != nullptr && !call.grundDeckend && nebelTex->nebelAnpassung != NebelAnpassung::Keine;
            if (gl || ecke) {
                nebelAbschnitte(call, mesh, geo, nebelKartenNetz, ns->objektNebel, [&](int fog, std::uint32_t, std::uint32_t) {
                    const bool da = fog >= 0 && static_cast<std::size_t>(fog) < ns->nebel->size() && (*ns->nebel)[static_cast<std::size_t>(fog)].gueltig;
                    if (gl && da && fog == ns->global) { nebelBits |= kGlNebel; }
                    if (ecke && da) { nebelBits |= kNebelEcke; }
                });
            }
        }
        const std::uint32_t merkmale = call.state.features | nebelBits;
        std::string sfehler;
        ShaderPaar* sp = holeShader(merkmale, call.state.numTexMods,
                                    &sfehler);
        if (sp == nullptr) {
            if (fehler != nullptr && fehler->empty()) { *fehler = sfehler; }
            continue;
        }
        if (letzter == nullptr || !letzter->gleichWie(call.state) || nebelBits != letzteNebelBits) {
            letzteNebelBits = nebelBits;
            c->VSSetShader(sp->vs, nullptr, 0);
            c->PSSetShader(sp->ps, nullptr, 0);
            c->IASetInputLayout(sp->layout);
            ID3D11BlendState* bs = holeBlend(call.state.blend,
                                             call.state.srcFactor,
                                             call.state.dstFactor);
            if (bs != nullptr) {
                const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
                c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
            }
            if (tiefeAn()) {
                ID3D11DepthStencilState* ds = holeTiefe(call.state);
                if (ds != nullptr) { c->OMSetDepthStencilState(ds, g_auswahlMarke ? 1U : 0U); }
            }
            if (keulenAn()) {
                ID3D11RasterizerState* rs = holeRaster(call.state.features);
                if (rs != nullptr) { c->RSSetState(rs); }
            }
            letzter = &call.state;
            umrissUeberschreiben(c);
        }
        // --- Die Konstanten gehoeren zum AUFRUF, nicht zum Stapel -------
        //
        // `call.bild` zeigt bei einer Zusatzstufe auf ihren eigenen Platz;
        // hier stand `mesh.batches[call.batch].shader`, also immer der der
        // Grundstufe. Die Zusatzstufe haette damit ihr eigenes BILD
        // bekommen, aber die tcMod-Werte, die Alphaschwelle und die
        // rgbGen-Farbe der Grundstufe - ein Leuchten, das mit der falschen
        // Geschwindigkeit scrollt und in der falschen Farbe.
        //
        // Der Rasterer macht es genauso: `texId = jobs[jobIdx].stage`, wenn
        // eine Stufe vorliegt (mapview.cpp:1396).
        const int platz = (call.bild >= 0) ? call.bild
                                           : mesh.batches[call.batch].shader;
        // --- Die Zeit DIESES Stapels, nicht die absolute ----------------
        //
        // Ein Effekt mit `setShaderTime` bringt seinen eigenen Ursprung mit
        // (BspMesh::Batch::shaderTime). Alles Zeitabhaengige haengt daran:
        // die Bildfolge, rgbGen wave, deformVertexes wave und die
        // tcMod-Kette. Die Engine rechnet gegen tess.shaderTime, nicht
        // gegen refdef.floatTime; der Rasterer ebenso (mapview.cpp:1394).
        //
        // Der GPU-Weg reichte die absolute Zeit durch. Fuer die Karte ist
        // das dasselbe - dort ist shaderTime null -, fuer alles mit eigenem
        // Ursprung nicht: es lief mit falschem Versatz.
        const float stapelZeit =
            zeitSekunden - mesh.batches[call.batch].shaderTime;
        if (!cbDa || platz != cbPlatz || stapelZeit != cbZeit || call.weltDiffus != cbWeltDiffus) {
            cbStand = batchStateFor(textures, platz, stapelZeit);
            if (call.weltDiffus) { weltDiffusSetzen(cbStand); }   // REST6, wie buildDrawCalls
            if (!stapelKonstantenImRing(c, cbStand, stapelZeit)) {
                D3D11_MAPPED_SUBRESOURCE m{};
                if (SUCCEEDED(c->Map(g_cbStapel, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
                    auto* f2 = static_cast<float*>(m.pData);
                    packeKonstanten(cbStand, f2, stapelZeit);
                    c->Unmap(g_cbStapel, 0);
                }
                c->VSSetConstantBuffers(1, 1, &g_cbStapel);
                c->PSSetConstantBuffers(1, 1, &g_cbStapel);
            }
            cbDa = true;
            cbPlatz = platz;
            cbZeit = stapelZeit;
            cbWeltDiffus = call.weltDiffus;
        }
        const BatchState& bs2 = cbStand;
        // animMap: das Bild der Zeit, wie im Rasterer (animBildFuer). Die
        // Bilder der Folge tragen dieselben Eigenschaften wie die Stufe,
        // die Konstanten oben bleiben also richtig.
        ID3D11ShaderResourceView* bild =
            holeBild(textures, animBildFuer(textures, call.bild, stapelZeit));
        if (bild == nullptr) {
            continue;
        }
        ID3D11ShaderResourceView* lm =
            (call.lightmap >= 0) ? holeLightmap(geo, call.lightmap) : nullptr;
        // REST3c: eine weitere $lightmap-Stufe liest die Lightmap (kLightmapBild); ohne Lightmap zeichnet sie tr.whiteImage
        // (ParseStage: shader.lightmapIndex < 0) - das weisse Ersatzbild der Stufe
        if (lm == nullptr && (call.state.features & kLightmapBild) != 0U) { lm = bild; }
        ID3D11ShaderResourceView* himmel = nullptr;
        if ((call.state.features & kSky) != 0U) {
            himmel = holeHimmel(textures, bs2.skyFaces);
        }
        // --- Spiegel (rc593): erst das Spiegelbild, Pixel fuer Pixel ------
        //
        // R_MirrorViewBySurface zeichnet die gespiegelte Szene VOR der
        // Hauptszene in denselben Bereich; die Stufen der Portalflaeche
        // mischen sich dann darueber (meist GL_ONE GL_ONE_MINUS_SRC_ALPHA
        // mit alphaGen portal), und die Lightmapstufe multipliziert alles.
        //
        // Unser Grundstufe ist Textur x Lightmap in EINEM deckenden Zug.
        // Gleichwertig: erst Spiegelbild x Lightmap deckend (kSpiegelBild,
        // derselbe Lichtweg), dann die Grundstufe mit ONE/ONE_MINUS_SRC_ALPHA
        // darueber - (Textur + Spiegel*(1-a)) x Lightmap.
        bool ueberSpiegel = false;
        if (!g_umriss && g_spiegelSatz >= 0 && !call.zusatzstufe && textures != nullptr && platz >= 0 &&
            static_cast<std::size_t>(platz) < textures->byShader.size() &&
            textures->byShader[static_cast<std::size_t>(platz)].istPortal) {
            std::string sf2;
            ShaderPaar* spSpiegel = holeShader(call.state.features | kSpiegelBild, call.state.numTexMods, &sf2);
            auto* spiegelBild = static_cast<ID3D11ShaderResourceView*>(zielTexturSatz(g_spiegelSatz));
            if (spSpiegel != nullptr && spiegelBild != nullptr) {
                c->VSSetShader(spSpiegel->vs, nullptr, 0);
                c->PSSetShader(spSpiegel->ps, nullptr, 0);
                c->IASetInputLayout(spSpiegel->layout);
                if (ID3D11BlendState* bsd = holeBlend(Blend::Opaque)) {
                    const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
                    c->OMSetBlendState(bsd, faktor, 0xFFFFFFFFU);
                }
                if (tiefeAn()) {
                    PipelineState pd = call.state;
                    pd.blend = Blend::Opaque;
                    pd.depthWrite = true;
                    pd.depthTestEqual = false;
                    pd.depthTestOff = false;
                    if (ID3D11DepthStencilState* dsd = holeTiefe(pd)) { c->OMSetDepthStencilState(dsd, g_auswahlMarke ? 1U : 0U); }
                }
                ID3D11ShaderResourceView* vier[4] = {bild, lm, nullptr, spiegelBild};
                c->PSSetShaderResources(0, 4, vier);
                srvZahl = 0;   // die naechsten Bilder wieder ganz setzen
                c->DrawIndexed(call.numIndexes, call.firstIndex, 0);
                ++abgesetzt;
                ueberSpiegel = true;
                // Den Zustand der eigentlichen Stufe wieder setzen - eine
                // deckende Grundstufe mischt sich jetzt darueber.
                c->VSSetShader(sp->vs, nullptr, 0);
                c->PSSetShader(sp->ps, nullptr, 0);
                c->IASetInputLayout(sp->layout);
                ID3D11BlendState* bsz = (call.state.blend == Blend::Opaque)
                                            ? holeBlend(Blend::Unbekannt, BlendFactor::One, BlendFactor::OneMinusSrcAlpha)
                                            : holeBlend(call.state.blend, call.state.srcFactor, call.state.dstFactor);
                if (bsz != nullptr) {
                    const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
                    c->OMSetBlendState(bsz, faktor, 0xFFFFFFFFU);
                }
                if (tiefeAn()) {
                    if (ID3D11DepthStencilState* dsz = holeTiefe(call.state)) { c->OMSetDepthStencilState(dsz, g_auswahlMarke ? 1U : 0U); }
                }
            }
        }
        ID3D11ShaderResourceView* srvs[4] = {bild, lm, himmel, nullptr};
        const UINT zahl = 3U;
        if (zahl != srvZahl || srvs[0] != srvDa[0] || srvs[1] != srvDa[1] || srvs[2] != srvDa[2] ||
            srvs[3] != srvDa[3]) {
            c->PSSetShaderResources(0, zahl, srvs);
            for (int k = 0; k < 4; ++k) { srvDa[k] = srvs[k]; }
            srvZahl = zahl;
        }
        if (nebelBits != 0U && nebelTex != nullptr) {
            // NEBEL2: je Abschnitt gleichen Nebels die Nebelwerte (ausserhalb des globalen bzw. ohne Nebel: 0 = ohne)
            bool gezeichnet = false;
            nebelAbschnitte(call, mesh, geo, nebelKartenNetz, ns->objektNebel, [&](int fog, std::uint32_t anfang, std::uint32_t zahl2) {
                if (packeNebelStufe(c, *ns, *nebelTex, nebelBits, fog)) {
                    c->DrawIndexed(zahl2, anfang, 0);
                    gezeichnet = true;
                }
            });
            if (gezeichnet) { ++abgesetzt; }   // ein Aufruf der Liste, auch in mehreren Abschnitten
        } else {
            c->DrawIndexed(call.numIndexes, call.firstIndex, 0);
            ++abgesetzt;
        }
        if (ueberSpiegel) {
            // Die naechste Flaeche bekommt ihren Zustand wieder ganz neu.
            letzter = nullptr;
        }
    }
    return abgesetzt;
}

// Auf den Vollbild-Weg umschalten: ein Dreieck ohne Puffer.
bool wechsleAufVollbild() {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr) {
        return false;
    }
    if (g_vollbildVs == nullptr && !g_glowShaderVersucht) {
        g_glowShaderVersucht = true;
        // --- Die eigene Ressource freigeben, nicht auf die Nachbarn
        //     verlassen ---------------------------------------------------
        //
        // Die Bedingung darueber prueft `g_vollbildVs`. Angelegt werden hier
        // aber DREI Shader. Dass die anderen beiden dabei nicht lecken,
        // haengt allein daran, dass sie immer zusammen geloescht werden -
        // eine Zusicherung an einer ganz anderen Stelle.
        //
        // Genau dieses Muster ist hier schon dreimal auseinandergelaufen
        // (`brauchtEcken`/`vbZuKlein`, die doppelte Anzeige, zwei Fassungen
        // der Figurenknochen). `tools/lint_d3dbesitz.py` hat es beim ersten
        // Lauf gemeldet.
        //
        // Zwei Zeilen, und die Aussage gilt hier statt anderswo.
        if (g_glowBlurPs != nullptr) {
            g_glowBlurPs->Release();
            g_glowBlurPs = nullptr;
        }
        if (g_glowCompPs != nullptr) {
            g_glowCompPs->Release();
            g_glowCompPs = nullptr;
        }
        const std::string vs = vollbildVertexShaderHlsl();
        const std::string b = glowBlurPixelShaderHlsl();
        const std::string k = glowCompositePixelShaderHlsl();
        ID3DBlob* blob = nullptr;
        ID3DBlob* err = nullptr;
        if (SUCCEEDED(d3dUebersetzen(vs.data(), vs.size(), "vollbild", nullptr,
                                 nullptr, "main", "vs_4_0", uebersetzFahnen(), 0, &blob,
                                 &err))) {
            d->CreateVertexShader(blob->GetBufferPointer(),
                                  blob->GetBufferSize(), nullptr,
                                  &g_vollbildVs);
            blob->Release();
        }
        if (SUCCEEDED(d3dUebersetzen(b.data(), b.size(), "glowblur", nullptr,
                                 nullptr, "main", "ps_4_0", uebersetzFahnen(), 0, &blob,
                                 &err))) {
            d->CreatePixelShader(blob->GetBufferPointer(),
                                 blob->GetBufferSize(), nullptr,
                                 &g_glowBlurPs);
            blob->Release();
        }
        if (SUCCEEDED(d3dUebersetzen(k.data(), k.size(), "glowcomp", nullptr,
                                 nullptr, "main", "ps_4_0", uebersetzFahnen(), 0, &blob,
                                 &err))) {
            d->CreatePixelShader(blob->GetBufferPointer(),
                                 blob->GetBufferSize(), nullptr,
                                 &g_glowCompPs);
            blob->Release();
        }
        if (err != nullptr) { err->Release(); }
    }
    if (g_vollbildVs == nullptr || g_glowBlurPs == nullptr || g_glowCompPs == nullptr) {
        return false;
    }
    // Kein Vertexpuffer und kein Eingabelayout - die Ecken kommen aus
    // SV_VertexID. Beides muss ABGEMELDET werden, sonst haelt Direct3D das
    // alte Layout fuer gueltig und meldet einen Fehler, den man nur im
    // Debug-Ausgabefenster sieht.
    ID3D11Buffer* keiner = nullptr;
    const UINT null1 = 0;
    c->IASetVertexBuffers(0, 1, &keiner, &null1, &null1);
    c->IASetInputLayout(nullptr);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(g_vollbildVs, nullptr, 0);
    // Ein Vollbilddreieck hat keine sinnvolle Tiefe und keine Rueckseite.
    // Ohne diese beiden Zeilen erbte es den Zustand des zuletzt
    // gezeichneten Stapels - und ein Gluehdurchgang, der gegen die Tiefe
    // der Szene testet, bleibt schwarz.
    {
        // Beim Vollbild AUCH DANN setzen, wenn der Schalter aus ist: ohne
        // Tiefenzustand erbt das Vollbilddreieck den der Szene und der
        // Gluehdurchgang bliebe schwarz. Vor rc434 stand hier die Vorgabe
        // von Direct3D, und die reichte - jetzt nicht mehr.
        PipelineState voll;
        voll.blend = Blend::Add;      // also NICHT deckend: schreibt nicht
        voll.depthWrite = false;
        voll.depthTestOff = true;
        ID3D11DepthStencilState* ds = holeTiefe(voll);
        if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
        if (keulenAn()) {
            ID3D11RasterizerState* rs = holeRaster(kCullNone);
            if (rs != nullptr) { c->RSSetState(rs); }
        }
    }
    ID3D11BlendState* bs = holeBlend(Blend::Opaque);
    if (bs != nullptr) {
        const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
        c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
    }
    return true;
}

// qb x qh: die Groesse der Quelle - der Abstand zaehlt in ihren Bildpunkten (im ersten Durchgang die des vollen Puffers).
void setzeGlowKonstanten(float abstand, float gewicht, bool weich, int qb, int qh) {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr || g_cbGlow == nullptr) {
        return;
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(c->Map(g_cbGlow, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        auto* f = static_cast<float*>(m.pData);
        f[0] = (qb > 0) ? 1.0F / static_cast<float>(qb) : 0.0F;
        f[1] = (qh > 0) ? 1.0F / static_cast<float>(qh) : 0.0F;
        f[2] = abstand;
        f[3] = gewicht;
        f[4] = weich ? 1.0F : 0.0F;
        f[5] = 0.0F;
        f[6] = 0.0F;
        f[7] = 0.0F;
        c->Unmap(g_cbGlow, 0);
    }
    c->PSSetConstantBuffers(3, 1, &g_cbGlow);
}

// Einen Durchgang ueber das ganze Bild.
void blitte(ID3D11ShaderResourceView* quelle, ID3D11RenderTargetView* ziel,
            int breite, int hoehe, ID3D11PixelShader* ps) {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr || ziel == nullptr) {
        return;
    }
    // Die Quelle ABMELDEN, bevor sie als Ziel gebunden wird - sonst haelt
    // Direct3D die Bindung fuer ungueltig und zeichnet still nichts.
    ID3D11ShaderResourceView* nichts[2] = {nullptr, nullptr};
    c->PSSetShaderResources(0, 2, nichts);
    ::bhed::render::zielSetzen(c, 1, &ziel, nullptr);
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(breite);
    vp.Height = static_cast<float>(hoehe);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    c->PSSetShader(ps, nullptr, 0);
    ID3D11ShaderResourceView* srvs[2] = {quelle, nullptr};
    c->PSSetShaderResources(0, 2, srvs);
    // Der KLEMMENDE Abtaster: siehe g_samplerRand. Mit WRAP holt sich der
    // Weichzeichner am Rand die gegenueberliegende Kante.
    c->PSSetSamplers(0, 1, (g_samplerRand != nullptr) ? &g_samplerRand
                                                      : &g_sampler);
    c->Draw(3, 0);
}

}  // namespace

namespace {
// Die groesste Probenzahl bis `n`, die Bild, Tiefe samt Stencil und die Maske des Umrisses koennen (8, 4, 2, 1).
int moeglicheProben(ID3D11Device* d, int n) {
    for (; n > 1; n /= 2) {
        UINT bild = 0;
        UINT tiefe = 0;
        UINT maske = 0;
        const UINT p = static_cast<UINT>(n);
        if (SUCCEEDED(d->CheckMultisampleQualityLevels(DXGI_FORMAT_R8G8B8A8_UNORM, p, &bild)) && bild > 0 &&
            SUCCEEDED(d->CheckMultisampleQualityLevels(DXGI_FORMAT_D32_FLOAT_S8X24_UINT, p, &tiefe)) && tiefe > 0 &&
            SUCCEEDED(d->CheckMultisampleQualityLevels(DXGI_FORMAT_R8_UNORM, p, &maske)) && maske > 0) {
            return n;
        }
    }
    return 1;
}

// Das Bild mit Proben in das aufgeloeste (nur mit MSAA, nur wenn seitdem bemalt).
void loeseAuf(ID3D11Texture2D* auf, ID3D11Texture2D* mitProben, bool& veraendert) {
    ID3D11DeviceContext* c = ctx();
    if (!veraendert || auf == nullptr || mitProben == nullptr || c == nullptr) { return; }
    ::bhed::render::aufloesen(c, auf, 0, mitProben, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    veraendert = false;
}
void zielAufloesen() {
    if (g_zielVeraendert && g_gammaAufSatz >= 0 && g_gammaAufSatz == g_zielSatz) {
        g_gammaAufSatz = -1;
        static bool gemeldet = false;
        if (!gemeldet) {
            gemeldet = true;
            diag::error("gpumap: nach dem Spielgamma wurde noch in das Ziel mit Proben gezeichnet - das aufgeloeste Bild verliert das Gamma");
        }
    }
    loeseAuf(g_zielAufTex, g_zielTex, g_zielVeraendert);
}

// --- Die Tiefe mit Proben lesbar machen (tiefeProbePixelShaderHlsl) ------
ID3D11PixelShader* g_tiefeEinzelPs = nullptr;
bool g_tiefeEinzelVersucht = false;
ID3D11Texture2D* g_tiefeEinzelTex = nullptr;
ID3D11RenderTargetView* g_tiefeEinzelRtv = nullptr;
bool g_tiefeEinzelFrisch = false;   // in diesem Bild schon geschrieben (tiefeAbbilden -> tiefeFreigeben)

ID3DBlob* uebersetze(const std::string& src, const char* profil, const char* name, std::string* fehler);

// Probe 0 jedes Bildpunkts in g_tiefeEinzelTex (R32_FLOAT). Danach ist wieder das Ziel gebunden.
bool tiefeEinzeln() {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || g_tiefeMsSrv == nullptr) { return false; }
    if (g_tiefeEinzelPs == nullptr && !g_tiefeEinzelVersucht) {
        g_tiefeEinzelVersucht = true;
        std::string fehler;
        if (ID3DBlob* blob = uebersetze(tiefeProbePixelShaderHlsl(), "ps_4_1", "tiefeprobe", &fehler)) {
            if (FAILED(d->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, &g_tiefeEinzelPs))) {
                g_tiefeEinzelPs = nullptr;
            }
            blob->Release();
        }
    }
    if (g_tiefeEinzelPs == nullptr) { return false; }
    D3D11_TEXTURE2D_DESC ed{};
    if (g_tiefeEinzelTex != nullptr) { g_tiefeEinzelTex->GetDesc(&ed); }
    if (g_tiefeEinzelTex == nullptr || static_cast<int>(ed.Width) != g_zielW || static_cast<int>(ed.Height) != g_zielH) {
        if (g_tiefeEinzelRtv != nullptr) { g_tiefeEinzelRtv->Release(); g_tiefeEinzelRtv = nullptr; }
        if (g_tiefeEinzelTex != nullptr) { g_tiefeEinzelTex->Release(); g_tiefeEinzelTex = nullptr; }
        ed = D3D11_TEXTURE2D_DESC{};
        ed.Width = static_cast<UINT>(g_zielW);
        ed.Height = static_cast<UINT>(g_zielH);
        ed.MipLevels = 1;
        ed.ArraySize = 1;
        ed.Format = DXGI_FORMAT_R32_FLOAT;
        ed.SampleDesc.Count = 1;
        ed.Usage = D3D11_USAGE_DEFAULT;
        ed.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(d->CreateTexture2D(&ed, nullptr, &g_tiefeEinzelTex)) ||
            FAILED(d->CreateRenderTargetView(g_tiefeEinzelTex, nullptr, &g_tiefeEinzelRtv))) {
            return false;
        }
    }
    if (!wechsleAufVollbild()) { return false; }
    ::bhed::render::zielSetzen(c, 1, &g_tiefeEinzelRtv, nullptr);
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    c->PSSetShader(g_tiefeEinzelPs, nullptr, 0);
    c->PSSetShaderResources(0, 1, &g_tiefeMsSrv);
    c->Draw(3, 0);
    ID3D11ShaderResourceView* nichts = nullptr;
    c->PSSetShaderResources(0, 1, &nichts);
    ::bhed::render::zielSetzen(c, 1, &g_zielRtv, g_tiefeDsv);
    return true;
}

// Die Tiefe, die sich in einen Lesepuffer kopieren laesst: ohne Proben der Tiefenpuffer selbst.
ID3D11Texture2D* lesbareTiefe() {
    if (g_zielProben <= 1) { return g_tiefeTex; }
    if (!g_tiefeEinzelFrisch && !tiefeEinzeln()) { return nullptr; }
    g_tiefeEinzelFrisch = true;
    return g_tiefeEinzelTex;
}
}  // namespace

void setzeMultisample(int proben) { g_msaaWunsch = std::clamp(proben, 1, 8); }
int zielProben() { return g_zielProben; }

bool bereiteZiel(int breite, int hoehe) {
    ID3D11Device* d = dev();
    if (d == nullptr || breite <= 0 || hoehe <= 0) {
        return false;
    }
    const int proben = moeglicheProben(d, g_msaaWunsch);
    if (g_gammaAufSatz == g_zielSatz) { g_gammaAufSatz = -1; }   // ein neues Bild dieses Satzes beginnt
    if (g_zielRtv != nullptr && g_zielW == breite && g_zielH == hoehe && g_zielProben == proben) {
        return true;
    }
    // Nur die Groesse hat sich geaendert - die Mover-Netze bleiben gueltig.
    // (Beim Kartenwechsel raeumt shutdown() auf; ein neues Netz an alter
    // Adresse faellt ueber `anderesNetz` auf.)
    if (g_zielSrv != nullptr) { g_zielSrv->Release(); g_zielSrv = nullptr; }
    if (g_zielRtv != nullptr) { g_zielRtv->Release(); g_zielRtv = nullptr; }
    if (g_zielTex != nullptr) { g_zielTex->Release(); g_zielTex = nullptr; }
    if (g_zielAufTex != nullptr) { g_zielAufTex->Release(); g_zielAufTex = nullptr; }
    if (g_tiefeMsSrv != nullptr) { g_tiefeMsSrv->Release(); g_tiefeMsSrv = nullptr; }
    if (g_tiefeDsv != nullptr) { g_tiefeDsv->Release(); g_tiefeDsv = nullptr; }
    if (g_tiefeTex != nullptr) { g_tiefeTex->Release(); g_tiefeTex = nullptr; }
    if (g_tiefeLesen != nullptr) { g_tiefeLesen->Release(); g_tiefeLesen = nullptr; }
    g_zielW = 0;
    g_zielH = 0;
    g_zielProben = 1;
    g_zielVeraendert = false;

    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(breite);
    td.Height = static_cast<UINT>(hoehe);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = static_cast<UINT>(proben);
    td.Usage = D3D11_USAGE_DEFAULT;
    // Mit Proben ist das Bild nur Ziel; gelesen wird das aufgeloeste.
    td.BindFlags = proben > 1 ? D3D11_BIND_RENDER_TARGET : (D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE);
    if (FAILED(d->CreateTexture2D(&td, nullptr, &g_zielTex)) || FAILED(d->CreateRenderTargetView(g_zielTex, nullptr, &g_zielRtv))) {
        return false;
    }
    ID3D11Texture2D* lesbar = g_zielTex;
    if (proben > 1) {
        D3D11_TEXTURE2D_DESC ad = td;
        ad.SampleDesc.Count = 1;
        // auch Ziel: das Spielgamma zeichnet gleich in das aufgeloeste Bild (spielGammaAnwenden)
        ad.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        if (FAILED(d->CreateTexture2D(&ad, nullptr, &g_zielAufTex))) {
            return false;
        }
        lesbar = g_zielAufTex;
    }
    if (FAILED(::bhed::render::sichtAnlegen(d, lesbar, nullptr, &g_zielSrv))) {
        return false;
    }
    D3D11_TEXTURE2D_DESC dd = td;
    // Tiefe weiter als 32-Bit-Fliesskomma, dazu acht Bit Stencil fuer die
    // Schattenvolumen (cg_shadows 2, tr_shadows.cpp). D24S8 haette die
    // Tiefe auf 24 Bit gekuerzt - in grossen Karten flimmert das.
    // Mit Proben typlos, damit tiefeEinzeln sie lesen kann.
    dd.Format = proben > 1 ? DXGI_FORMAT_R32G8X24_TYPELESS : DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    dd.BindFlags = proben > 1 ? (D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE) : D3D11_BIND_DEPTH_STENCIL;
    if (FAILED(d->CreateTexture2D(&dd, nullptr, &g_tiefeTex))) {
        return false;
    }
    D3D11_DEPTH_STENCIL_VIEW_DESC dsv{};
    dsv.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    dsv.ViewDimension = proben > 1 ? D3D11_DSV_DIMENSION_TEXTURE2DMS : D3D11_DSV_DIMENSION_TEXTURE2D;
    if (FAILED(d->CreateDepthStencilView(g_tiefeTex, &dsv, &g_tiefeDsv))) {
        return false;
    }
    if (proben > 1) {
        D3D11_SHADER_RESOURCE_VIEW_DESC sv{};
        sv.Format = DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
        // Ohne (Featurestufe 10.0) bleiben die Gizmos ohne Tiefe, das Bild ist dasselbe.
        if (FAILED(::bhed::render::sichtAnlegen(d, g_tiefeTex, &sv, &g_tiefeMsSrv))) { g_tiefeMsSrv = nullptr; }
    }
    g_zielW = breite;
    g_zielH = hoehe;
    g_zielProben = proben;
    return true;
}

void* zielTextur() {
    zielAufloesen();
    return g_zielSrv;
}

void neuesBild() { ++g_bildNummer; }

float g_hintergrund[4] = {0.0F, 0.0F, 0.0F, 1.0F};
void setzeHintergrund(float r, float g, float b) {
    g_hintergrund[0] = r;
    g_hintergrund[1] = g;
    g_hintergrund[2] = b;
}

void waehleZiel(int satz) {
    if (satz == g_zielSatz || satz < 0 || satz >= kZielSaetze) {
        return;
    }
    ZielFelder& alt = g_geparkt[g_zielSatz];
    alt.tex = g_zielTex;
    alt.rtv = g_zielRtv;
    alt.srv = g_zielSrv;
    alt.tiefeTex = g_tiefeTex;
    alt.tiefeLesen = g_tiefeLesen;
    alt.dsv = g_tiefeDsv;
    alt.aufTex = g_zielAufTex;
    alt.tiefeMsSrv = g_tiefeMsSrv;
    alt.w = g_zielW;
    alt.h = g_zielH;
    alt.proben = g_zielProben;
    alt.veraendert = g_zielVeraendert;
    ZielFelder& neu = g_geparkt[satz];
    g_zielTex = neu.tex;
    g_zielRtv = neu.rtv;
    g_zielSrv = neu.srv;
    g_tiefeTex = neu.tiefeTex;
    g_tiefeLesen = neu.tiefeLesen;
    g_tiefeDsv = neu.dsv;
    g_zielAufTex = neu.aufTex;
    g_tiefeMsSrv = neu.tiefeMsSrv;
    g_zielW = neu.w;
    g_zielH = neu.h;
    g_zielProben = neu.proben;
    g_zielVeraendert = neu.veraendert;
    neu = ZielFelder{};
    g_zielSatz = satz;
}

void* zielTexturSatz(int satz) {
    if (satz == g_zielSatz) { return zielTextur(); }
    if (satz < 0 || satz >= kZielSaetze) { return nullptr; }
    ZielFelder& z = g_geparkt[satz];
    loeseAuf(z.aufTex, z.tex, z.veraendert);
    return z.srv;
}

void setzeSpiegelBild(int satz) {
    g_spiegelSatz = (satz >= 0 && satz < kZielSaetze) ? satz : -1;
    if (g_spiegelSatz < 0) {
        if (ID3D11DeviceContext* c = ctx()) {
            ID3D11ShaderResourceView* nichts = nullptr;
            c->PSSetShaderResources(3, 1, &nichts);
        }
    }
}

void setzeSpiegelung(bool an, const float ebene[4], bool umkehren) {
    g_nebenSicht = an;
    g_spiegelnd = an && umkehren;
    for (int k = 0; k < 4; ++k) {
        g_clip[k] = (an && ebene != nullptr) ? ebene[k] : ((k == 3) ? 1.0F : 0.0F);
    }
}

void setzeHimmelSicht(const HimmelVorgabe& v) { g_himmelVorgabe = v; }

const std::vector<HimmelRechteck>& himmelRechteckeZuletzt() { return g_himmelRechtecke; }

void setzeHimmelPortal(int satz) {
    g_himmelPortalSatz = (satz >= 0 && satz < kZielSaetze) ? satz : -1;
    g_portalGetauscht = false;
    if (g_himmelPortalSatz < 0) {
        // Das Portalbild nicht gebunden lassen - der Satz wird im naechsten
        // Bild wieder Ziel, und ein Ziel, das zugleich Eingang ist, meldet
        // die Debugschicht.
        if (ID3D11DeviceContext* c = ctx()) {
            ID3D11ShaderResourceView* nichts = nullptr;
            c->PSSetShaderResources(3, 1, &nichts);
        }
    }
}

int shaderAngelegt() { return g_shaderAngelegt; }

// Der gerade abgebildete Lesepuffer (tiefeAbbilden bis tiefeFreigeben).
ID3D11Texture2D* g_tiefeOffen = nullptr;   // geliehen: zeigt auf g_tiefeLesen oder g_tiefeVorig

bool tiefeAbbilden(TiefenSicht& sicht, int breite, int hoehe, bool vorigesBild) {
    sicht = TiefenSicht{};
    if (g_tiefeOffen != nullptr) {
        tiefeFreigeben();
    }
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || g_tiefeTex == nullptr || breite <= 0 || hoehe <= 0) {
        return false;
    }
    D3D11_TEXTURE2D_DESC td{};
    g_tiefeTex->GetDesc(&td);
    if (static_cast<int>(td.Width) != breite || static_cast<int>(td.Height) != hoehe) {
        return false;
    }
    // Lesbar ohne Proben: der Tiefenpuffer selbst, mit Proben die Probe 0 als R32_FLOAT (lesbareTiefe).
    D3D11_TEXTURE2D_DESC ld = td;
    if (g_zielProben > 1) {
        ld.Format = DXGI_FORMAT_R32_FLOAT;
        ld.SampleDesc.Count = 1;
        ld.SampleDesc.Quality = 0;
    }
    ld.Usage = D3D11_USAGE_STAGING;
    ld.BindFlags = 0;
    ld.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ld.MiscFlags = 0;
    if (g_tiefeLesen != nullptr) {
        D3D11_TEXTURE2D_DESC alt{};
        g_tiefeLesen->GetDesc(&alt);
        if (alt.Width != ld.Width || alt.Height != ld.Height || alt.Format != ld.Format) {
            g_tiefeLesen->Release();
            g_tiefeLesen = nullptr;
        }
    }
    if (g_tiefeLesen == nullptr) {
        if (FAILED(d->CreateTexture2D(&ld, nullptr, &g_tiefeLesen))) {
            g_tiefeLesen = nullptr;
            return false;
        }
    }
    // Die Kopie fuer das naechste Bild, in der Groesse dieses Ziels.
    if (g_tiefeVorig != nullptr) {
        D3D11_TEXTURE2D_DESC vd{};
        g_tiefeVorig->GetDesc(&vd);
        if (vd.Width != ld.Width || vd.Height != ld.Height || vd.Format != ld.Format) {
            g_tiefeVorig->Release();
            g_tiefeVorig = nullptr;
            g_tiefeVorigDa = false;
        }
    }
    if (g_tiefeVorig == nullptr && FAILED(d->CreateTexture2D(&ld, nullptr, &g_tiefeVorig))) {
        g_tiefeVorig = nullptr;
        g_tiefeVorigDa = false;
    }
    // --- Welches Bild? ---------------------------------------------------
    //
    // Das aktuelle zu lesen heisst warten, bis die Grafikkarte das ganze
    // Bild gezeichnet hat - beim Fliegen ueber die Karte war das die
    // Haelfte der Bildzeit. Bewegt sich die Kamera, nimmt der Aufrufer die
    // Tiefe des vorigen Bildes (ein Bild alt, laengst fertig); steht sie,
    // wird wie bisher das aktuelle gelesen - nach dem Anhalten zeichnet die
    // Ansicht ohnehin ein Bild nach, und das ist dann genau.
    ID3D11Texture2D* quelle = g_tiefeLesen;
    const bool vorig = vorigesBild && g_tiefeVorigDa && g_tiefeVorig != nullptr;
    if (vorig) {
        quelle = g_tiefeVorig;
    } else {
        ID3D11Texture2D* tiefe = lesbareTiefe();
        if (tiefe == nullptr) { return false; }
        ::bhed::render::kopieren(c, g_tiefeLesen, tiefe);
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(quelle, 0, D3D11_MAP_READ, 0, &m))) {
        return false;
    }
    // Nicht mehr alles umkopieren (rc594): 3,3 Millionen Tiefenwerte, also
    // 26 MB aus dem Lesepuffer der Grafikkarte, je Bild - auf Intel-Grafik
    // langsamer Speicher. Der Aufrufer liest nur die Punkte, auf die eine
    // Gizmo-Linie faellt, direkt aus dem abgebildeten Puffer.
    //
    // D32_FLOAT_S8X24: je Bildpunkt die Tiefe als float, dahinter 32 Bit
    // mit dem Stencil - also jeder zweite float.
    sicht.daten = static_cast<const unsigned char*>(m.pData);
    sicht.zeile = m.RowPitch;
    sicht.punkt = (ld.Format == DXGI_FORMAT_D32_FLOAT_S8X24_UINT) ? 8U : 4U;
    sicht.breite = breite;
    sicht.hoehe = hoehe;
    g_tiefeOffen = quelle;
    return true;
}

void tiefeFreigeben() {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr || g_tiefeOffen == nullptr) {
        g_tiefeOffen = nullptr;
        return;
    }
    c->Unmap(g_tiefeOffen, 0);
    g_tiefeOffen = nullptr;
    // Fuer das naechste Bild: die Tiefe dieses Bildes, ohne darauf zu warten.
    if (g_tiefeVorig != nullptr && g_tiefeTex != nullptr) {
        D3D11_TEXTURE2D_DESC vd{};
        D3D11_TEXTURE2D_DESC td{};
        g_tiefeVorig->GetDesc(&vd);
        g_tiefeTex->GetDesc(&td);
        const DXGI_FORMAT lesbar = g_zielProben > 1 ? DXGI_FORMAT_R32_FLOAT : DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
        if (vd.Width == td.Width && vd.Height == td.Height && vd.Format == lesbar) {
            if (ID3D11Texture2D* tiefe = lesbareTiefe()) {
                ::bhed::render::kopieren(c, g_tiefeVorig, tiefe);
                g_tiefeVorigDa = true;
            }
        }
    }
    g_tiefeEinzelFrisch = false;
}

bool leseFarbe(std::vector<std::uint8_t>& rgba, int& breite, int& hoehe) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || g_zielTex == nullptr) {
        return false;
    }
    // Mit Proben das aufgeloeste Bild, wie es die Ansicht zeigt.
    zielAufloesen();
    ID3D11Texture2D* bild = g_zielProben > 1 ? g_zielAufTex : g_zielTex;
    if (bild == nullptr) { return false; }
    D3D11_TEXTURE2D_DESC td{};
    bild->GetDesc(&td);
    D3D11_TEXTURE2D_DESC ld = td;
    ld.Usage = D3D11_USAGE_STAGING;
    ld.BindFlags = 0;
    ld.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ld.MiscFlags = 0;
    ID3D11Texture2D* lesen = nullptr;
    if (FAILED(d->CreateTexture2D(&ld, nullptr, &lesen)) || lesen == nullptr) {
        return false;
    }
    ::bhed::render::kopieren(c, lesen, bild);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(lesen, 0, D3D11_MAP_READ, 0, &m))) {
        lesen->Release();
        return false;
    }
    breite = static_cast<int>(td.Width);
    hoehe = static_cast<int>(td.Height);
    const std::size_t zeile = static_cast<std::size_t>(breite) * 4U;
    rgba.resize(zeile * static_cast<std::size_t>(hoehe));
    for (int y = 0; y < hoehe; ++y) {
        std::memcpy(rgba.data() + static_cast<std::size_t>(y) * zeile,
                    static_cast<const unsigned char*>(m.pData) + static_cast<std::size_t>(y) * m.RowPitch, zeile);
    }
    c->Unmap(lesen, 0);
    lesen->Release();
    return true;
}

bool leseUmrissMaske(std::vector<std::uint8_t>& maske, int& breite, int& hoehe) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    ID3D11Texture2D* bild = g_maskeAufTex != nullptr ? g_maskeAufTex : g_maskeTex;
    if (d == nullptr || c == nullptr || bild == nullptr) { return false; }
    D3D11_TEXTURE2D_DESC td{};
    bild->GetDesc(&td);
    D3D11_TEXTURE2D_DESC ld = td;
    ld.Usage = D3D11_USAGE_STAGING;
    ld.BindFlags = 0;
    ld.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ld.MiscFlags = 0;
    ID3D11Texture2D* lesen = nullptr;
    if (FAILED(d->CreateTexture2D(&ld, nullptr, &lesen)) || lesen == nullptr) { return false; }
    ::bhed::render::kopieren(c, lesen, bild);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(lesen, 0, D3D11_MAP_READ, 0, &m))) {
        lesen->Release();
        return false;
    }
    breite = static_cast<int>(td.Width);
    hoehe = static_cast<int>(td.Height);
    maske.resize(static_cast<std::size_t>(breite) * static_cast<std::size_t>(hoehe));
    for (int y = 0; y < hoehe; ++y) {
        std::memcpy(maske.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(breite),
                    static_cast<const unsigned char*>(m.pData) + static_cast<std::size_t>(y) * m.RowPitch, static_cast<std::size_t>(breite));
    }
    c->Unmap(lesen, 0);
    lesen->Release();
    return true;
}

int g_moverSpriteAufrufe = 0;   // rc605: autosprite an Movern/Modellen
int moverSpriteAufrufe() { return g_moverSpriteAufrufe; }
long long g_spriteCpuEcken = 0;   // REST3: von der CPU verformte Ecken (verformeTess) seit dem Start
long long spriteCpuEcken() { return g_spriteCpuEcken; }
long long g_spritePatchEcken = 0;   // REST3b: von der CPU verformte Ecken von Patches (RB_SurfaceGrid-tess) seit dem Start
long long spritePatchEcken() { return g_spritePatchEcken; }
// REST3: die letzte Sicht, mit der verformeTess an einem Mover rechnete, samt Stellung und Weltachsen (Selbsttest)
struct SpriteSichtProbe {
    bool da = false;
    float welt[16]{};
    float weltAchsen[9]{};
    SpriteSicht sicht;
};
SpriteSichtProbe g_spriteProbe;
float g_spriteProbeWelt[9]{};
bool spriteSichtProbe(float welt[16], float weltAchsen[9], float sicht[12]) {
    if (!g_spriteProbe.da) { return false; }
    std::copy(g_spriteProbe.welt, g_spriteProbe.welt + 16, welt);
    std::copy(g_spriteProbe.weltAchsen, g_spriteProbe.weltAchsen + 9, weltAchsen);
    const SpriteSicht& v = g_spriteProbe.sicht;
    for (int k = 0; k < 3; ++k) {
        sicht[k] = v.links[k];
        sicht[3 + k] = v.hoch[k];
        sicht[6 + k] = v.vorn[k];
        sicht[9 + k] = v.vornWelt[k];
    }
    return true;
}
bool g_moverSpriteAchsenAus = false;
void moverSpriteAchsenAus(bool aus) { g_moverSpriteAchsenAus = aus; }
// REST3c: die Blickrichtung, mit der zeichneNebel zuletzt den Nebel der Karte rechnete (gVorn im Puffer JeBild, Selbsttest)
float g_nebelVornProbe[3]{};
void nebelVornProbe(float vorn[3]) { std::copy(g_nebelVornProbe, g_nebelVornProbe + 3, vorn); }
// --- rc608: Licht der Entity fuer ein .md3 ------------------------------------
//
// R_SetupEntityLighting: ent->lightDir[i] = DotProduct(lightDir, ent->e.axis[i]). Die Achsen
// tragen den Massstab (ScaleModelAxis), die Normalen nicht: modelscale 1.85 macht das gerichtete
// Licht 1,85 mal so stark. Die Spalten von `welt` sind genau diese Achsen.
// Ohne Licht (der Umriss, ohne Karte): weiss, wie vorher die Ecken.
bool netzHatModellLicht(const BspMesh& mesh) {
    return !mesh.batches.empty() && mesh.batches.front().modellLicht;
}

void setzeModellLicht(const GridLight* licht, const float* welt) {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr) { return; }
    if (g_cbModell == nullptr) {
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = 12U * sizeof(float);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(dev()->CreateBuffer(&bd, nullptr, &g_cbModell))) { return; }
    }
    float d[12] = {255.0F, 255.0F, 255.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F};
    if (licht != nullptr && licht->ok) {
        for (int k = 0; k < 3; ++k) {
            d[k] = licht->ambient[k];
            d[4 + k] = licht->directed[k];
            d[8 + k] = licht->dir[0] * welt[k] + licht->dir[1] * welt[4 + k] + licht->dir[2] * welt[8 + k];
        }
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(c->Map(g_cbModell, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        std::memcpy(m.pData, d, sizeof(d));
        c->Unmap(g_cbModell, 0);
    }
    c->VSSetConstantBuffers(7, 1, &g_cbModell);
}

int zeichneMover(const BspMesh& mesh, const TextureSet* textures,
                 const BspGeometry* geo, const float* viewProj,
                 const float* welt, const float* kameraPos,
                 const float* vorn, const float* rechts, const float* hoch,
                 float fokus, float zeitSekunden, float helligkeit,
                 float grundlicht, std::string* fehler,
                 int* uebersprungenAus, Lage lage, const GridLight* modellLicht) {
    if (netzHatModellLicht(mesh)) {
        setzeModellLicht(modellLicht, welt);
    }
    // Netzplatz 2: Mover teilen ihn sich. Sie werden nacheinander
    // gezeichnet, und ihre Netze aendern sich nicht - nur die Stellung, und
    // die steht in der Matrix.
    //
    // Der Netzwechsel je Mover kostet dadurch ein Neuanlegen des Puffers.
    // Das ist der Preis dafuer, nicht zwoelf Plaetze zu verwalten; Tueren
    // sind klein, und es sind ein Dutzend, nicht tausend.
    // --- Die Kameraachsen MUESSEN mit ------------------------------------
    //
    // `JeBild` ist EIN Puffer fuer alle Aufrufe eines Bildes. Wer hier
    // nullptr durchreicht, schreibt Nullen hinein - und der Gluehdurchgang
    // danach zeichnet den Himmel mit Nullachsen.
    //
    // Das Ergebnis war der Himmelsfaecher aus rc402, diesmal ueber die ganze
    // Karte gelegt: rote Strahlen aus einem Punkt. Ein Mover braucht die
    // Achsen selbst nicht, aber er darf sie nicht LOESCHEN.
    // Die Stellung VOR dem Zeichnen in die Kameramatrix rechnen. Der Shader
    // kennt dadurch nur eine Matrix, und der Stapelpuffer bleibt bei 60
    // float - siehe die Notiz in gpucam.h.
    float mvp[16];
    multipliziere(viewProj, welt, mvp);
    // rc608 Teil 13c: fuer das Patch-LOD die Stellung und die Blickrichtung in der Welt (vorn kann unten in den Raum des
    // Modells gedreht werden); gilt nur fuer diesen Aufruf.
    const MoverLod lod{welt, vorn};
    g_moverLod = &lod;
    struct LodWeg {
        ~LodWeg() { g_moverLod = nullptr; }
    } lodWeg;
    // --- rc605: autosprite/autosprite2 an einer Entity --------------------
    //
    // AutospriteDeform / Autosprite2Deform (code/rd-vanilla/tr_shade_calc.cpp:
    // 358-405 / 427-447 MD) bauen die Vierecke in tess.xyz, also im Raum des
    // Modells. Fuer jede Entity ausser der Welt nehmen sie die Blickachsen mit
    // GlobalVectorToLocal (:343-347): out[k] = DotProduct(in, backEnd.ori.axis[k])
    // - die Achsen der Entity, wie R_RotateForEntity sie kopiert, bei
    // nonNormalizedAxes (Emittermodelle: mit radius skaliert, CEmitter::Draw
    // FxPrimitives.cpp:1387-1395 MD; Kartenmodelle mit modelscale) OHNE
    // Ausgleich. Die Spalten von `welt` sind genau diese Achsen. REST3:
    // verformeTess (zeichneKarte) nimmt sie als Sicht - also hier die Achsen
    // im Raum des Modells; die Normale des Plaettchens kommt aus der Welt
    // (g_moverLod->vorn, RB_AddQuadStampExt).
    if (vorn != nullptr && rechts != nullptr && hoch != nullptr && textures != nullptr) {
        bool sprite = false;
        for (const BspMesh::Batch& b : mesh.batches) {
            if (b.shader < 0 || static_cast<std::size_t>(b.shader) >= textures->byShader.size()) { continue; }
            const TextureSet::Tex& t = textures->byShader[static_cast<std::size_t>(b.shader)];
            sprite = sprite || spriteAufCpu(t.deform2);   // REST3: dieselbe Frage wie zeichneKarte
        }
        if (sprite) {
            ++g_moverSpriteAufrufe;
            for (int k = 0; k < 3; ++k) {
                g_spriteProbeWelt[k] = vorn[k];
                g_spriteProbeWelt[3 + k] = rechts[k];
                g_spriteProbeWelt[6 + k] = hoch[k];
            }
            if (!g_moverSpriteAchsenAus) {
                float vL[3];
                float rL[3];
                float hL[3];
                for (int k = 0; k < 3; ++k) {
                    vL[k] = vorn[0] * welt[k] + vorn[1] * welt[4 + k] + vorn[2] * welt[8 + k];
                    rL[k] = rechts[0] * welt[k] + rechts[1] * welt[4 + k] + rechts[2] * welt[8 + k];
                    hL[k] = hoch[0] * welt[k] + hoch[1] * welt[4 + k] + hoch[2] * welt[8 + k];
                }
                // REST3c: zeichneKarte merkt sich ihre Werte als Bilddaten (g_bildDaten), und zeichneNebel und zeichneFigur lesen
                // daraus die Achsen der Kamera. Die Sicht im Raum des Modells gilt nur fuer diesen Aufruf - danach wieder die der
                // Kamera (der Nebel rechnet mit backEnd.viewParms.ori.axis[0], RB_CalcFogTexCoords tr_shade_calc.cpp MD).
                const int n = zeichneKarte(mesh, textures, geo, mvp, kameraPos, zeitSekunden, helligkeit, grundlicht, 2,
                                           vL, rL, hL, fokus, fehler, uebersprungenAus, lage);
                std::copy(vorn, vorn + 3, g_bildDaten + 28);
                std::copy(rechts, rechts + 3, g_bildDaten + 32);
                std::copy(hoch, hoch + 3, g_bildDaten + 36);
                return n;
            }
        }
    }
    return zeichneKarte(mesh, textures, geo, mvp, kameraPos,
                        zeitSekunden, helligkeit, grundlicht, 2,
                        vorn, rechts, hoch, fokus, fehler, uebersprungenAus,
                        lage);
}

int gluehenRauchAufrufe() { return g_gluehenRauch; }

ID3D11RenderTargetView* g_nebelZiel = nullptr;   // geliehen (REST3c: der volle Gluehpuffer, siehe vor zeichneNebel)
bool g_nebelNurGlueh = false;
// REST3c: die Nebel fuer den naechsten zeichneGluehen (RB_FogPass im Gluehdurchgang, siehe g_nebelZiel)
const std::vector<NebelGpu>* g_gluehNebel = nullptr;
float g_gluehNebelAuge[3]{};
int g_gluehenNebel = 0;
// NEBEL2 Punkt B/C (gpumap.h)
void setzeNebelStufen(const NebelStufen* n) { g_nebelStufen = n; }
const NebelStufen* nebelStufen() { return g_nebelStufen; }

void gluehenNebel(const std::vector<NebelGpu>* nebel, const float auge[3]) {
    g_gluehNebel = nebel;
    for (int k = 0; k < 3; ++k) { g_gluehNebelAuge[k] = auge != nullptr ? auge[k] : 0.0F; }
}
int gluehenNebelAufrufe() { return g_gluehenNebel; }

// rc602 kartenpruefung: Effektteilchen im Gluehen (noch nicht - roter Test).
const BspMesh* g_gluehEffekte = nullptr;
int g_gluehenEffekte = 0;
void gluehenEffekte(const BspMesh* effekte) { g_gluehEffekte = effekte; }
// rc602 kartenpruefung: Leuchtklingen im Gluehen (roter Test: noch nicht).
const std::vector<KlingenQuad>* g_gluehKlingen = nullptr;
int g_gluehenKlingen = 0;
void gluehenKlingen(const std::vector<KlingenQuad>* klingen) { g_gluehKlingen = klingen; }
int gluehenKlingenAufrufe() { return g_gluehenKlingen; }
int zeichneKlingenIn(const std::vector<KlingenQuad>& quads, const float* viewProj, std::string* fehler,
                     ID3D11RenderTargetView* ziel);
// rc602 kartenpruefung: Shaderstufen der Figuren (roter Test: noch keine).
int g_figurStufenAufrufe = 0;
int figurStufenAufrufe() { return g_figurStufenAufrufe; }
int g_figurNebelStufen = 0;   // NEBEL3 Punkt 2: Stufen (und Flaechen ohne Stufen) mit dem Figuren-Shader mit Nebel, je Hauptbild
int figurNebelStufen() { return g_figurNebelStufen; }
bool figurNebelBereit() { return holeFigurNebelShader() != nullptr; }
bool g_figurStufenAus = false;
void figurStufenAus(bool aus) { g_figurStufenAus = aus; }
int g_figurTexModAufrufe = 0;   // rc604 fix604b (B4)
int figurTexModAufrufe() { return g_figurTexModAufrufe; }
bool g_figurTexModAus = false;
void figurTexModAus(bool aus) { g_figurTexModAus = aus; }
int g_figurDeformAufrufe = 0;   // rc604: deformVertexes an Figuren
int figurDeformAufrufe() { return g_figurDeformAufrufe; }
bool g_figurDeformAus = false;
void figurDeformAus(bool aus) { g_figurDeformAus = aus; }
// rc603: der schnelle Stufenweg (StufenFlaeche) - Aufrufe des letzten
// Hauptbildes; figurStufenBezugsweg(true) zeichnet wie rc602 (Selbsttest).
int g_figurStufenSchnell = 0;
int figurStufenSchnellAufrufe() { return g_figurStufenSchnell; }
bool g_figurStufenBezug = false;
void figurStufenBezugsweg(bool bezug) { g_figurStufenBezug = bezug; }
// rc603 Durchsicht: die Achsen je Figurenaufruf (Selbsttest, siehe gpumap.h).
std::vector<FigurAchsenEintrag>* g_figurAchsenProbe = nullptr;
void figurAchsenProbe(std::vector<FigurAchsenEintrag>* ziel) { g_figurAchsenProbe = ziel; }
// rc603: Figurenbilder teilen an/aus (Selbsttest) - verwirft alle
// hochgeladenen Figurenbilder, das naechste Bild laedt neu.
void figurBilderTeilen(bool an) {
    figurBilderAllesLoesen();
    g_figurBilderTeilen = an;
}
void figurBilderZahlen(int& hochgeladen, int& geteilt) {
    hochgeladen = g_figurBilderHochgeladen;
    geteilt = g_figurBilderGeteilt;
}
int gluehenEffektAufrufe() { return g_gluehenEffekte; }

int zeichneGluehen(const BspMesh& mesh, const TextureSet* textures,
                   const BspGeometry* geo, const float* viewProj,
                   float zeitSekunden, int breite, int hoehe, bool weich,
                   std::string* fehler, const BspMesh* rauch) {
    return zeichneGluehen(mesh, textures, geo, viewProj, zeitSekunden, breite, hoehe, weich, fehler, rauch,
                          std::vector<GluehQuelle>{});
}

int gluehenMoverAufrufe() { return g_gluehenMover; }

void gluehenCpuInstanzen(int& eigen, int& fremd) {
    eigen = g_gluehCpuEigen;
    fremd = g_gluehCpuFremd;
}

int gluehenFigurAufrufe() { return g_figurGluehen; }

void gluehenFigurenBeginnen(bool an, int breite, int hoehe) {
    g_figurStufenAufrufe = 0;   // rc602: je Hauptbild
    g_figurNebelStufen = 0;     // NEBEL3 Punkt 2
    g_figurTexModAufrufe = 0;   // rc604 fix604b (B4)
    g_figurDeformAufrufe = 0;   // rc604
    g_figurStufenSchnell = 0;   // rc603
    g_figurGluehenAn = false;
    g_glowVollVorbelegt = false;
    g_figurGluehen = 0;
    ID3D11DeviceContext* c = ctx();
    if (!an || c == nullptr || g_zielRtv == nullptr || !bereiteGluehpuffer(breite, hoehe) ||
        g_glowVollRtv == nullptr) {
        return;
    }
    const float leer[4] = {0.0F, 0.0F, 0.0F, 1.0F};
    ::bhed::render::leeren(c, g_glowVollRtv, leer);
    g_figurGluehenAn = true;
    g_glowVollVorbelegt = true;
}

void gluehenFigurenEnde() { g_figurGluehenAn = false; }

// --- Durchgang 2: fuenfmal weichzeichnen, der erste verkleinert --------
//
// RB_BlurGlowTexture: r_DynamicGlowPasses 5, Abstand 0,1 und je Durchgang + r_DynamicGlowDelta 0,8, ungerundet
// mit GL_LINEAR, Gewicht r_DynamicGlowIntensity 1,13 / 4 (im Spiel abgefragt: alles Vorgabe). Der erste Durchgang
// zeichnet in r_DynamicGlowWidth x Height und liest den vollen Puffer (vollW x vollH) je Zielpunkt an vier Stellen,
// 0,1 Bildpunkte der Quelle um die Mitte. Es gibt kein Kastenmittel: Das Gluehen ist so schmal und so hell wie im Spiel.
// rc610 R3: gemeinsam fuer die Vorschau (zeichneGluehen) und das Echtzeit-Licht des Karten-Editors (gluehenWeichzeichnen).
// Gibt zurueck, welcher der beiden kleinen Puffer das Ergebnis traegt. Der Vollbild-Shader muss gesetzt sein.
namespace {
int weichzeichnen(ID3D11ShaderResourceView* voll, int vollW, int vollH, ID3D11RenderTargetView* const* rtv,
                  ID3D11ShaderResourceView* const* srv, int breite, int hoehe, bool weich) {
    float abstand = 0.1F;
    setzeGlowKonstanten(abstand, 1.13F * 0.25F, weich, vollW, vollH);
    blitte(voll, rtv[0], breite, hoehe, g_glowBlurPs);
    int quelle = 0;
    for (int p = 1; p < 5; ++p) {
        abstand += 0.8F;
        setzeGlowKonstanten(abstand, 1.13F * 0.25F, weich, breite, hoehe);
        blitte(srv[quelle], rtv[1 - quelle], breite, hoehe, g_glowBlurPs);
        quelle = 1 - quelle;
    }
    return quelle;
}
}  // namespace

void* gluehenWeichzeichnen(void* vollSrv, int vollW, int vollH, int breite, int hoehe, bool weich) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || vollSrv == nullptr || vollW <= 0 || vollH <= 0 || breite <= 0 || hoehe <= 0) {
        return nullptr;
    }
    if (g_glowFremdRtv[0] == nullptr || g_glowFremdW != breite || g_glowFremdH != hoehe) {
        for (int i = 0; i < 2; ++i) {
            if (g_glowFremdSrv[i] != nullptr) { g_glowFremdSrv[i]->Release(); g_glowFremdSrv[i] = nullptr; }
            if (g_glowFremdRtv[i] != nullptr) { g_glowFremdRtv[i]->Release(); g_glowFremdRtv[i] = nullptr; }
            if (g_glowFremdTex[i] != nullptr) { g_glowFremdTex[i]->Release(); g_glowFremdTex[i] = nullptr; }
        }
        g_glowFremdW = 0;
        g_glowFremdH = 0;
        for (int i = 0; i < 2; ++i) {
            if (!gluehTexturAnlegen(d, breite, hoehe, &g_glowFremdTex[i], &g_glowFremdRtv[i], &g_glowFremdSrv[i])) {
                return nullptr;
            }
        }
        g_glowFremdW = breite;
        g_glowFremdH = hoehe;
    }
    if (!gluehKonstantenAnlegen(d) || !randAbtasterAnlegen(d) || !wechsleAufVollbild()) {
        return nullptr;
    }
    const int quelle = weichzeichnen(static_cast<ID3D11ShaderResourceView*>(vollSrv), vollW, vollH, g_glowFremdRtv, g_glowFremdSrv,
                                     breite, hoehe, weich);
    // Eingang und Ziel abmelden: der Aufrufer liest das Ergebnis und setzt sein eigenes Ziel
    ID3D11ShaderResourceView* nichts[2] = {nullptr, nullptr};
    c->PSSetShaderResources(0, 2, nichts);
    ::bhed::render::zielSetzen(c, 0, nullptr, nullptr);
    return g_glowFremdSrv[quelle];
}

int zeichneGluehen(const BspMesh& mesh, const TextureSet* textures,
                   const BspGeometry* geo, const float* viewProj,
                   float zeitSekunden, int breite, int hoehe, bool weich,
                   std::string* fehler, const BspMesh* rauch,
                   const std::vector<GluehQuelle>& weitere) {
    // rc608 Teil 12: Effekte und Klingen gelten nur fuer DIESEN Aufruf. Die Vorschau setzt sie je Bild davor;
    // `klingen` liegt dort auf dem Stapel. Das Spielbild des Karten-Editors (app_karte_spielbild.cpp, Teil 11)
    // ruft ohne sie - und las die Zeiger des letzten Vorschaubilds: Absturz (Selbsttest leistung, erst eine Szene
    // mit Klingen in der Vorschau, dann "Built map as in the game"), und die Effektteilchen der Mission lagen im
    // Gluehen der Editor-Karte.
    const BspMesh* const gluehEffekte = std::exchange(g_gluehEffekte, nullptr);
    const std::vector<KlingenQuad>* const gluehKlingen = std::exchange(g_gluehKlingen, nullptr);
    const std::vector<NebelGpu>* const gluehNebel = std::exchange(g_gluehNebel, nullptr);
    // NEBEL2 Punkt B/C: die Stufen im Gluehdurchgang mit g_bRenderGlowingObjects - der GL-Nebel beginnt schwarz (tr_shade.cpp:1852-1856)
    NebelStufen gluehStufen;
    const NebelStufen* const stufenVorher = g_nebelStufen;
    if (stufenVorher != nullptr) {
        gluehStufen = *stufenVorher;
        gluehStufen.gluehen = true;
        g_nebelStufen = &gluehStufen;
    }
    struct StufenZurueck {
        const NebelStufen* vorher;
        ~StufenZurueck() { g_nebelStufen = vorher; }
    } stufenZurueck{stufenVorher};
    g_gluehenNebel = 0;
    g_gluehenRauch = 0;
    g_gluehenMover = 0;
    g_gluehCpuEigen = 0;
    g_gluehCpuFremd = 0;
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || g_zielRtv == nullptr ||
        breite <= 0 || hoehe <= 0) {
        if (fehler != nullptr) { *fehler = "kein Geraet oder kein Ziel"; }
        return 0;
    }

    // Nur die leuchtenden Stapel - aus der geprueften Liste gefiltert
    // (gpudraw.cpp), damit die Reihenfolge dieselbe bleibt.
    const std::vector<DrawCall>& alle = zeichenliste(mesh, textures, zeitSekunden);
    const std::vector<DrawCall> gluehend = nurGluehende(alle);
    // rc602: die leuchtenden Stapel der Brush-Entities und Kartenmodelle.
    // Nur Netze, deren Puffer zeichneMover in diesem Bild angelegt hat.
    struct WeitereGluehend {
        const GluehQuelle* quelle;
        Netzpuffer* np;
        std::vector<DrawCall> calls;
    };
    std::vector<WeitereGluehend> weitereGluehend;
    for (const GluehQuelle& q : weitere) {
        if (q.mesh == nullptr || q.mesh->indexes.empty()) { continue; }
        const auto it = g_moverNetze.find(q.mesh);
        if (it == g_moverNetze.end() || it->second.vb == nullptr || it->second.ib == nullptr ||
            it->second.schrittweite == 0) {
            continue;
        }
        std::vector<DrawCall> calls = nurGluehende(zeichenliste(*q.mesh, textures, zeitSekunden));
        if (!calls.empty()) { weitereGluehend.push_back({&q, &it->second, std::move(calls)}); }
    }
    // --- Die Puffer HIER binden ---------------------------------------
    //
    // `zeichneAufrufe` bindet sie nicht selbst; das tat bisher allein
    // `zeichneKarte` (IASetVertexBuffers/IASetIndexBuffer). Der
    // Gluehdurchgang rief `zeichneAufrufe` mit den Zeichenaufrufen der
    // KARTE, waehrend noch die Puffer der zuletzt gezeichneten FIGUR
    // gebunden waren - ein Modellindexpuffer mit ein paar tausend
    // Eintraegen gegen Kartenindizes bis in die Hunderttausende.
    //
    // Genau davon spricht die Meldung der Debugschicht:
    //   "DrawIndexed: Index buffer has not enough space!"
    //
    // Die Reihenfolge im Bild ist Karte, Effekte, Mover, Figuren, Gluehen -
    // die Figuren kommen also unmittelbar davor, jedes Mal.
    // rc602: was die Figuren schon in den Puffer geschrieben haben.
    const bool vorbelegt = g_glowVollVorbelegt && g_glowVollRtv != nullptr;
    const int figurAufrufe = vorbelegt ? g_figurGluehen : 0;
    g_glowVollVorbelegt = false;
    g_figurGluehenAn = false;
    // rc602 kartenpruefung: die leuchtenden Effektteilchen (Durchgang 1c).
    std::vector<DrawCall> effektGlueh;
    if (gluehEffekte != nullptr && !gluehEffekte->indexes.empty()) {
        for (const DrawCall& call : zeichenliste(*gluehEffekte, textures, zeitSekunden)) {
            if ((call.state.features & kGlow) != 0U) { effektGlueh.push_back(call); }
        }
    }
    g_gluehenEffekte = 0;
    // rc602 kartenpruefung: die Leuchtklingen (Durchgang 1d).
    std::vector<KlingenQuad> klingenGlueh;
    if (gluehKlingen != nullptr) {
        for (const KlingenQuad& q : *gluehKlingen) {
            if (q.gluehen) { klingenGlueh.push_back(q); }
        }
    }
    g_gluehenKlingen = 0;
    if (gluehend.empty() && weitereGluehend.empty() && figurAufrufe == 0 && effektGlueh.empty() &&
        klingenGlueh.empty()) {
        // Kein Fehler: viele Karten haben keine leuchtenden Flaechen.
        return 0;
    }
    setzeSchritt("Gluehen: Puffer");
    // Wie bei den Figuren: nach den Movern steht in gViewProj
    // `Kamera x Moverstellung`. Der Gluehdurchgang zeichnet Kartenstapel und
    // braucht die reine Kamera.
    if (g_bildDatenDa && g_cbBild != nullptr && viewProj != nullptr) {
        std::memcpy(g_bildDaten, viewProj, 16U * sizeof(float));
        D3D11_MAPPED_SUBRESOURCE mb{};
        if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &mb))) {
            std::memcpy(mb.pData, g_bildDaten, sizeof(g_bildDaten));
            c->Unmap(g_cbBild, 0);
        }
    }
    if (!bereiteGluehpuffer(breite, hoehe)) {
        if (fehler != nullptr) { *fehler = "Gluehpuffer nicht anlegbar"; }
        return 0;
    }

    // --- Durchgang 1: die leuchtenden Stapel in den kleinen Puffer --------
    //
    // Mit der TIEFE der Hauptszene, aber ohne hineinzuschreiben: eine
    // leuchtende Flaeche hinter einer Wand darf nicht leuchten. Der Rasterer
    // macht es genauso (applyGlow uebernimmt die Tiefe des ersten
    // Durchgangs).
    //
    // Der Tiefenpuffer hat die Groesse des ZIELS, der Gluehpuffer ist
    // kleiner - beide zusammen gehen deshalb nicht. Also wird in voller
    // Groesse gezeichnet und danach verkleinert, wie beim Rasterer.
    const float leer[4] = {0.0F, 0.0F, 0.0F, 1.0F};
    ::bhed::render::zielSetzen(c, 1, &g_glowVollRtv, g_tiefeDsv);
    if (!vorbelegt) {
        ::bhed::render::leeren(c, g_glowVollRtv, leer);
    }
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    // Die Puffer der KARTE binden, bevor Kartenaufrufe abgesetzt werden.
    // Ohne diese drei Zeilen galt, was der letzte Zeichner gebunden hatte -
    // bei der ueblichen Reihenfolge also die Figur davor.
    if (!gluehend.empty()) {
        setzeSchritt("Gluehen: Puffer binden");
        Netzpuffer& np = g_netz[0];
        if (np.vb == nullptr || np.ib == nullptr || np.schrittweite == 0) {
            if (fehler != nullptr) {
                *fehler = "Gluehen: die Karte hat keine Puffer";
            }
            return 0;
        }
        const UINT schritt = np.schrittweite;
        const UINT versatz = 0;
        c->IASetVertexBuffers(0, 1, &np.vb, &schritt, &versatz);
        c->IASetIndexBuffer(np.ib, DXGI_FORMAT_R32_UINT, 0);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    }
    setzeSchritt("Gluehen: zeichnen");
    // Der WIEDERHOLENDE Sampler wie im Kartendurchgang. Vorher galt, was
    // zuletzt gebunden war - nach den Klingen (Wetter, Flares) der
    // klemmende, und gluehende Laufschriften verschmierten am Rand
    // (Code-Pruefung rc592).
    c->PSSetSamplers(0, 1, &g_sampler);
    int n = gluehend.empty() ? 0 : zeichneAufrufe(gluehend, mesh, textures, geo, zeitSekunden, fehler);
    n += figurAufrufe;
    // REST3c: nach den glow-Stufen jeder Flaeche ihr Nebel (RB_FogPass am Ende von RB_StageIteratorGeneric), in den Gluehpuffer
    const auto nebelImGluehen = [&](const BspMesh& m, const float* welt, int objektNebel) {
        if (gluehNebel == nullptr || gluehNebel->empty()) { return; }
        g_nebelZiel = g_glowVollRtv;
        g_nebelNurGlueh = true;
        std::string fn;
        g_gluehenNebel += zeichneNebel(m, textures, geo, viewProj, zeitSekunden, g_gluehNebelAuge, *gluehNebel, {}, &fn, welt, objektNebel);
        g_nebelZiel = nullptr;
        g_nebelNurGlueh = false;
        c->PSSetSamplers(0, 1, &g_sampler);
    };
    if (!gluehend.empty()) { nebelImGluehen(mesh, nullptr, -1); }
    // --- Durchgang 1a (rc602): die Brush-Entities und Kartenmodelle --------
    //
    // Dieselbe Tiefe, derselbe Puffer - im Spiel landen sie in derselben
    // Liste wie die Welt (RB_RenderDrawSurfList). Je Quelle die Kamera mal
    // ihre Stellung in den Bildpuffer, wie zeichneMover es tut; danach die
    // reine Kamera zurueck, falls der Rauch noch kommt.
    if (!weitereGluehend.empty()) {
        setzeSchritt("Gluehen: Mover");
        for (const WeitereGluehend& wg : weitereGluehend) {
            if (g_bildDatenDa && g_cbBild != nullptr && viewProj != nullptr) {
                float daten[sizeof(g_bildDaten) / sizeof(float)];
                std::memcpy(daten, g_bildDaten, sizeof(daten));
                multipliziere(viewProj, wg.quelle->welt, daten);
                D3D11_MAPPED_SUBRESOURCE mb{};
                if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &mb))) {
                    std::memcpy(mb.pData, daten, sizeof(daten));
                    c->Unmap(g_cbBild, 0);
                }
            }
            if (netzHatModellLicht(*wg.quelle->mesh)) {
                setzeModellLicht(&wg.quelle->modellLicht, wg.quelle->welt);
            }
            const UINT schritt = wg.np->schrittweite;
            const UINT versatz = 0;
            if (wg.np->cpuEcken > 0U) {
                // REST3b: die CPU-Ecken dieser Instanz (zeichneKarte hat zuletzt die einer anderen hochgeladen)
                std::array<float, 16> w{};
                std::copy(wg.quelle->welt, wg.quelle->welt + 16, w.begin());
                const auto ci = std::find_if(g_cpuInstanzen.begin(), g_cpuInstanzen.end(), [&](const CpuInstanz& i) {
                    return i.mesh == wg.quelle->mesh && i.welt == w && i.bild == g_bildNummer;
                });
                const std::size_t vorn = wg.np->nVerts * schritt;
                const std::size_t laenge = wg.np->cpuEcken * schritt;
                if (ci != g_cpuInstanzen.end() && ci->daten && ci->daten->size() == laenge && ci->stand != wg.np->cpuStand) {
                    D3D11_BOX box{};
                    box.left = static_cast<UINT>(vorn);
                    box.right = static_cast<UINT>(vorn + laenge);
                    box.bottom = 1;
                    box.back = 1;
                    c->UpdateSubresource(wg.np->vb, 0, &box, ci->daten->data(), 0, 0);
                    wg.np->cpuStand = ci->stand;
                    wg.np->cpuDaten = ci->daten;
                }
                if (ci != g_cpuInstanzen.end() && ci->stand == wg.np->cpuStand) {
                    ++g_gluehCpuEigen;
                } else {
                    ++g_gluehCpuFremd;
                }
            }
            c->IASetVertexBuffers(0, 1, &wg.np->vb, &schritt, &versatz);
            c->IASetIndexBuffer(wg.np->ib, DXGI_FORMAT_R32_UINT, 0);
            c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            std::string fm;
            const int nm = zeichneAufrufe(wg.calls, *wg.quelle->mesh, textures, geo, zeitSekunden, &fm);
            nebelImGluehen(*wg.quelle->mesh, wg.quelle->welt, wg.quelle->nebel);
            g_gluehenMover += nm;
            n += nm;
            if (fehler != nullptr && fehler->empty()) { *fehler = fm; }
        }
        if (g_bildDatenDa && g_cbBild != nullptr) {
            D3D11_MAPPED_SUBRESOURCE mb{};
            if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &mb))) {
                std::memcpy(mb.pData, g_bildDaten, sizeof(g_bildDaten));
                c->Unmap(g_cbBild, 0);
            }
        }
    }
    // --- Durchgang 1c (rc602 kartenpruefung): Effektteilchen mit glow ------
    //
    // Feuer (gfx/effects/fire2-4), Funken (gfx/misc/spark) und Co. tragen
    // "glow" in ihrer Stufe. Ihre Polygone landen im Spiel wie jede Flaeche in
    // der Liste, die RB_DrawSurfs mit g_bRenderGlowingObjects noch einmal
    // zeichnet (tr_backend.cpp) - mit der Mischart der Stufe, der Tiefe der
    // Szene, ohne Tiefe zu schreiben. Vorher gingen nur Welt, Mover und
    // Figuren ins Gluehen. Das Effektnetz liegt (wie beim Rauch unten) in
    // g_netz[1], in Weltkoordinaten - die reine Kamera gilt.
    if (!effektGlueh.empty()) {
        Netzpuffer& np = g_netz[1];
        if (np.vb != nullptr && np.ib != nullptr && np.schrittweite != 0) {
            const std::vector<DrawCall>& glueh = effektGlueh;
            {
                setzeSchritt("Gluehen: Effekte");
                const UINT schritt = np.schrittweite;
                const UINT versatz = 0;
                c->IASetVertexBuffers(0, 1, &np.vb, &schritt, &versatz);
                c->IASetIndexBuffer(np.ib, DXGI_FORMAT_R32_UINT, 0);
                c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
                std::string ef;
                g_gluehenEffekte = zeichneAufrufe(glueh, *gluehEffekte, textures, geo, zeitSekunden, &ef);
                n += g_gluehenEffekte;
                if (fehler != nullptr && fehler->empty()) { *fehler = ef; }
            }
        }
    }
    if (n == 0 && klingenGlueh.empty()) {
        return 0;
    }
    // --- Durchgang 1b: Rauch davor dunkelt das Gluehen ab (rc597) ---------
    //
    // shank: "wenn ich durch den rauch auf den Vulkan schaue soll der so
    // pixelig sein?" - mit Gluehen aus sah es richtig aus. Der Rauch schreibt
    // keine Tiefe; das Gluehen der Lava dahinter kam deshalb ungedaempft und
    // als weichgezeichnete 320x240-Kopie UEBER den Rauch. Jetzt nimmt jedes
    // durchscheinende Teilchen dem Gluehen so viel, wie es dem Bild nimmt.
    if (rauch != nullptr && !rauch->indexes.empty() && umrissAnlegen() && g_verdunkelnPs != nullptr) {
        Netzpuffer& np = g_netz[1];
        if (np.vb != nullptr && np.ib != nullptr && np.schrittweite != 0) {
            std::vector<DrawCall> dunkel;
            for (const DrawCall& call : zeichenliste(*rauch, textures, zeitSekunden)) {
                if (call.state.dstFactor == BlendFactor::OneMinusSrcAlpha && (call.state.features & kGlow) == 0U) {
                    dunkel.push_back(call);
                }
            }
            if (!dunkel.empty()) {
                setzeSchritt("Gluehen: Rauch");
                const UINT schritt = np.schrittweite;
                const UINT versatz = 0;
                c->IASetVertexBuffers(0, 1, &np.vb, &schritt, &versatz);
                c->IASetIndexBuffer(np.ib, DXGI_FORMAT_R32_UINT, 0);
                g_verdunkeln = true;
                std::string rf;
                g_gluehenRauch = zeichneAufrufe(dunkel, *rauch, textures, geo, zeitSekunden, &rf);
                g_verdunkeln = false;
            }
        }
    }

    // --- Durchgang 1d (rc602 kartenpruefung): die Leuchtklingen -----------
    //
    // Die Leuchtklinge eines Lichtschwerts (gfx/effects/sabers/<farbe>_glow,
    // ebenso sabers_ep3/..., sabers_tfa/... der Mod) traegt in ihrer Stufe
    // "glow" - im Spiel geht sie wie jede solche Flaeche in den Gluehpuffer
    // (RB_DrawSurfs mit g_bRenderGlowingObjects): der Schein um die Klinge.
    // Additiv, mit der Tiefe der Szene, ohne sie zu schreiben - wie
    // zeichneKlingen, nur in den Gluehpuffer.
    if (!klingenGlueh.empty()) {
        std::string kf;
        g_gluehenKlingen = zeichneKlingenIn(klingenGlueh, viewProj, &kf, g_glowVollRtv);
        n += g_gluehenKlingen;
        if (fehler != nullptr && fehler->empty()) { *fehler = kf; }
    }
    if (n == 0) {
        return 0;
    }
    // --- Durchgang 2: weichzeichnen (weichzeichnen) -----------------------
    setzeSchritt("Gluehen: weichzeichnen");
    if (!wechsleAufVollbild()) {
        if (fehler != nullptr) { *fehler = "Vollbild-Shader fehlt"; }
        return 0;
    }
    // Mit r_ext_multisample liest glCopyTexSubImage den aufgeloesten Bildpuffer (RB_BlurGlowTexture).
    if (g_glowVollAufTex != nullptr) {
        ::bhed::render::zielSetzen(c, 0, nullptr, nullptr);
        ::bhed::render::aufloesen(c, g_glowVollAufTex, 0, g_glowVollTex, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    }
    const int quelle = weichzeichnen(g_glowVollSrv, g_glowVollW, g_glowVollH, g_glowRtv, g_glowSrv, breite, hoehe, weich);

    // --- Durchgang 3: auflegen -------------------------------------------
    //
    // Liest die Szene und schreibt sie - deshalb ueber den zweiten
    // Vollpuffer, nicht am Ziel vorbei. Eine Textur gleichzeitig zu lesen
    // und zu beschreiben ist bei Direct3D nicht erlaubt, und der Treiber
    // meldet es als stille Nichtbindung: das Bild bliebe schwarz.
    //
    // Mit Mehrfachabtastung (rc612) geht es gleich ins Ziel: gelesen wird dort die AUFGELOESTE Szene (g_zielSrv zeigt auf
    // g_zielAufTex), das Ziel ist eine andere Textur. Das Vollbilddreieck schreibt ohne Mischen und ohne Tiefe jede Probe
    // jedes Bildpunkts - dasselbe, was die Kopie aus dem zweiten Vollpuffer uebertrug, nur ohne sie (1920x1440 mit 8 Proben:
    // 0,19 ms unter Direct3D 11, 0,29 ms unter Direct3D 12, je Gluehdurchgang; mit Himmelsportal zwei je Bild).
    const bool insZiel = g_zielAufTex != nullptr && g_zielRtv != nullptr;
    setzeSchritt("Gluehen: auflegen");
    setzeGlowKonstanten(0.0F, 1.0F, weich, g_glowW, g_glowH);
    // --- Erst das Ziel setzen, DANN die Eingaenge -------------------------
    //
    // Eine Textur darf bei Direct3D nicht gleichzeitig Eingang und Ausgang
    // sein. Bindet man die Eingaenge zuerst, setzt die Laufzeit sie beim
    // OMSetRenderTargets stillschweigend auf NULL - der Durchgang liest dann
    // nichts, ohne dass irgendwo ein Fehler steht.
    //
    // Hier war es zufaellig unkritisch (Ziel und Eingang sind verschiedene
    // Texturen), aber die Reihenfolge Ziel-vor-Eingang ist die richtige und
    // haelt auch, wenn sich das einmal aendert.
    zielAufloesen();
    ::bhed::render::zielSetzen(c, 1, insZiel ? &g_zielRtv : &g_glowVollRtv, nullptr);
    ID3D11ShaderResourceView* zwei[2] = {g_glowSrv[quelle], g_zielSrv};
    c->PSSetShaderResources(0, 2, zwei);
    // Auch beim Auflegen klemmen - es liest dieselben Vollbildtexturen.
    c->PSSetSamplers(0, 1, (g_samplerRand != nullptr) ? &g_samplerRand
                                                      : &g_sampler);
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    c->RSSetViewports(1, &vp);
    c->PSSetShader(g_glowCompPs, nullptr, 0);
    c->Draw(3, 0);
    // Abmelden VOR dem Kopieren: g_zielSrv zeigt auf g_zielTex, und das ist
    // gleich das Ziel der Kopie. Eine Textur, die noch als Eingang gebunden
    // ist, waehrend sie beschrieben wird, ist genau die Gefahrenstelle aus
    // der Direct3D-Dokumentation.
    ID3D11ShaderResourceView* nichts[3] = {nullptr, nullptr, nullptr};
    c->PSSetShaderResources(0, 3, nichts);
    ::bhed::render::zielSetzen(c, 0, nullptr, nullptr);
    if (!insZiel) { ::bhed::render::kopieren(c, g_zielTex, g_glowVollTex); }
    g_zielVeraendert = true;
    return n;
}

// --- Dynamisches Licht und Blobschatten ------------------------------------
namespace {

ID3DBlob* uebersetze(const std::string& src, const char* profil, const char* name,
                     std::string* fehler);

ID3D11VertexShader* g_lichtVs = nullptr;
ID3D11PixelShader* g_lichtPs = nullptr;
ID3D11PixelShader* g_schattenPs = nullptr;
ID3D11InputLayout* g_lichtLayout = nullptr;
ID3D11Buffer* g_cbLicht = nullptr;
bool g_lichtVersucht = false;

// Aufbau von JeLicht (gpushader.cpp, kLichtKonstanten): nur float4-Felder,
// also keine Packluecken.
constexpr int kMaxLichter = 32;   // MAX_DLIGHTS (tr_local.h)
constexpr int kMaxSchatten = 32;
constexpr std::size_t kLichtOrtAt = 4U;
constexpr std::size_t kLichtFarbeAt = kLichtOrtAt + 4U * kMaxLichter;
constexpr std::size_t kSchattenOrtAt = kLichtFarbeAt + 4U * kMaxLichter;
constexpr std::size_t kSchattenNormaleAt = kSchattenOrtAt + 4U * kMaxSchatten;
constexpr std::size_t kLichtFloats = kSchattenNormaleAt + 4U * kMaxSchatten;

// Aus code/game/surfaceflags.h - wie in bspgeo.cpp abgeschrieben.
constexpr std::uint32_t kSurfSkyFlag = 0x00002000U;
constexpr std::uint32_t kSurfNoImpact = 0x00080000U;
constexpr std::uint32_t kSurfNoMarks = 0x00100000U;
constexpr std::uint32_t kSurfNoDlight = 0x00800000U;

// Der Huellkasten je Stapel - einmal je Netz. Ohne ihn bekaeme jeder
// deckende Stapel der Karte einen zweiten Aufruf, auch wenn kein Licht in
// seiner Naehe ist.
struct StapelKasten {
    float mins[3]{};
    float maxs[3]{};
};
// Je Netz (Karte und jeder Mover) eigene Kaesten - sonst baute jeder
// Mover den Speicher der Karte neu.
struct KastenSatz {
    std::vector<StapelKasten> kaesten;
    const void* verts = nullptr;
    const void* idx = nullptr;
    std::size_t batches = 0;
};
std::map<const BspMesh*, KastenSatz> g_kastenSaetze;
// Nach Adresse abgelegt - mit den Netzen vergessen, sonst waechst es mit
// jedem Szenenaufbau, und ein neues Netz an alter Adresse bekaeme alte
// Kaesten (Code-Pruefung rc592).
void vergissKastenSaetze() { g_kastenSaetze.clear(); }

const std::vector<StapelKasten>& stapelKaesten(const BspMesh& mesh) {
    KastenSatz& satz = g_kastenSaetze[&mesh];
    if (satz.verts == mesh.verts.data() && satz.idx == mesh.indexes.data() &&
        satz.batches == mesh.batches.size()) {
        return satz.kaesten;
    }
    std::vector<StapelKasten>& kaesten = satz.kaesten;
    kaesten.assign(mesh.batches.size(), StapelKasten{});
    for (std::size_t b = 0; b < mesh.batches.size(); ++b) {
        const BspMesh::Batch& bt = mesh.batches[b];
        StapelKasten& k = kaesten[b];
        for (int a = 0; a < 3; ++a) {
            k.mins[a] = 1.0e30F;
            k.maxs[a] = -1.0e30F;
        }
        const std::size_t ende = std::min<std::size_t>(
            static_cast<std::size_t>(bt.firstIndex) + bt.numIndexes, mesh.indexes.size());
        for (std::size_t i = bt.firstIndex; i < ende; ++i) {
            const std::uint32_t v = mesh.indexes[i];
            if (v >= mesh.verts.size()) {
                continue;
            }
            for (int a = 0; a < 3; ++a) {
                k.mins[a] = std::min(k.mins[a], mesh.verts[v].xyz[a]);
                k.maxs[a] = std::max(k.maxs[a], mesh.verts[v].xyz[a]);
            }
        }
    }
    satz.verts = mesh.verts.data();
    satz.idx = mesh.indexes.data();
    satz.batches = mesh.batches.size();
    return kaesten;
}

// Die Umkehrung einer 4x4-Matrix (Zeilen zuerst), Gauss-Jordan. Fuer die
// Stellung eines Movers: die Engine rechnet die Lichter in den Raum des
// Modells um (R_TransformDlights, `dl->transformed`), statt die Ecken in
// die Welt zu bringen.
bool invertiere4x4(const float* m, float* aus) {
    double a[4][8];
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            a[r][c] = m[r * 4 + c];
            a[r][c + 4] = (r == c) ? 1.0 : 0.0;
        }
    }
    for (int c = 0; c < 4; ++c) {
        int best = c;
        for (int r = c + 1; r < 4; ++r) {
            if (std::fabs(a[r][c]) > std::fabs(a[best][c])) { best = r; }
        }
        if (std::fabs(a[best][c]) < 1.0e-12) {
            return false;
        }
        if (best != c) {
            for (int k = 0; k < 8; ++k) { std::swap(a[c][k], a[best][k]); }
        }
        const double p = a[c][c];
        for (int k = 0; k < 8; ++k) { a[c][k] /= p; }
        for (int r = 0; r < 4; ++r) {
            if (r == c) { continue; }
            const double f = a[r][c];
            for (int k = 0; k < 8; ++k) { a[r][k] -= f * a[c][k]; }
        }
    }
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) { aus[r * 4 + c] = static_cast<float>(a[r][c + 4]); }
    }
    return true;
}

void punktMal(const float* m, const float p[3], float aus[3]) {
    for (int r = 0; r < 3; ++r) {
        aus[r] = m[r * 4 + 0] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
    }
}

// Zeigen die Stapel eines Netzes auf Flaechen der Karte? Nur dann kennen
// ihre Abschnitte (`runs`) einen Nebel aus dsurface_t, und nur Brush-Modelle
// bekommen in der Engine das projizierte Licht. Kartenmodelle (md3) haengen
// ihre Bilder hinten an den Texturensatz an - ihre Stapelnummern liegen
// jenseits der Shader der Karte.
bool istKartenNetz(const BspMesh& mesh, const BspGeometry* geo) {
    if (geo == nullptr || mesh.batches.empty() || mesh.runs.empty()) {
        return false;
    }
    for (const BspMesh::Batch& bt : mesh.batches) {
        if (bt.numRuns == 0U || bt.firstRun >= mesh.runs.size()) {
            continue;
        }
        const std::uint32_t sf = mesh.runs[bt.firstRun].surface;
        return sf < geo->surfaces.size() && geo->surfaces[sf].shader == bt.shader;
    }
    return false;
}

// Beruehrt der Wuerfel um `ort` mit halber Kantenlaenge `r` den Kasten?
bool kastenNahe(const StapelKasten& k, const float ort[3], float r) {
    for (int a = 0; a < 3; ++a) {
        if (ort[a] + r < k.mins[a] || ort[a] - r > k.maxs[a]) {
            return false;
        }
    }
    return true;
}

bool holeLichtShader(std::string* fehler) {
    if (g_lichtVs != nullptr && g_lichtPs != nullptr && g_schattenPs != nullptr &&
        g_lichtLayout != nullptr) {
        return true;
    }
    if (g_lichtVersucht) {
        if (fehler != nullptr) { *fehler = "Licht-Shader nicht uebersetzbar"; }
        return false;
    }
    g_lichtVersucht = true;
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return false;
    }
    ID3DBlob* vs = uebersetze(lichtVertexShaderHlsl(), "vs_4_0", "licht", fehler);
    if (vs == nullptr) {
        return false;
    }
    ID3DBlob* ps = uebersetze(lichtPixelShaderHlsl(), "ps_4_0", "licht", fehler);
    ID3DBlob* ps2 = uebersetze(schattenPixelShaderHlsl(), "ps_4_0", "schatten", fehler);
    if (ps == nullptr || ps2 == nullptr) {
        vs->Release();
        if (ps != nullptr) { ps->Release(); }
        if (ps2 != nullptr) { ps2->Release(); }
        return false;
    }
    d->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &g_lichtVs);
    d->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &g_lichtPs);
    d->CreatePixelShader(ps2->GetBufferPointer(), ps2->GetBufferSize(), nullptr,
                         &g_schattenPs);
    // Dieselbe Ecke wie in holeShader (zeichneKarte, `Ecke`, 44 Byte).
    const D3D11_INPUT_ELEMENT_DESC ein[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 40, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    d->CreateInputLayout(ein, static_cast<UINT>(std::size(ein)), vs->GetBufferPointer(),
                         vs->GetBufferSize(), &g_lichtLayout);
    vs->Release();
    ps->Release();
    ps2->Release();
    if (g_lichtVs == nullptr || g_lichtPs == nullptr || g_schattenPs == nullptr ||
        g_lichtLayout == nullptr) {
        if (fehler != nullptr) { *fehler = "Licht-Shader unvollstaendig"; }
        return false;
    }
    return true;
}

void gibLichtFrei() {
    if (g_lichtVs != nullptr) { g_lichtVs->Release(); g_lichtVs = nullptr; }
    if (g_lichtPs != nullptr) { g_lichtPs->Release(); g_lichtPs = nullptr; }
    if (g_schattenPs != nullptr) { g_schattenPs->Release(); g_schattenPs = nullptr; }
    if (g_lichtLayout != nullptr) { g_lichtLayout->Release(); g_lichtLayout = nullptr; }
    if (g_cbLicht != nullptr) { g_cbLicht->Release(); g_cbLicht = nullptr; }
    g_lichtVersucht = false;
}

}  // namespace

int zeichneLichtUndSchatten(const BspMesh& mesh, const TextureSet* textures,
                            const BspGeometry* geo, const float* viewProj,
                            float zeitSekunden,
                            const std::vector<WeltLicht>& lichter,
                            const std::vector<BlobSchatten>& schatten,
                            const TextureSet::Tex* dlichtBild,
                            const TextureSet::Tex* schattenBild,
                            std::string* fehler, const float* welt) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || g_zielRtv == nullptr || g_tiefeDsv == nullptr ||
        viewProj == nullptr || mesh.batches.empty()) {
        return 0;
    }
    // --- Ein Mover: Lichter in seinen Raum, keine Abziehbilder ------------
    //
    // CG_ImpactMark legt Flecken nur auf die Welt (R_MarkFragments laeuft
    // ueber tr.world->nodes). Das projizierte Licht bekommen Brush-Modelle
    // dagegen wie die Welt - mit den Lichtern im Raum des Modells.
    std::vector<WeltLicht> lokal;
    const std::vector<WeltLicht>* lichtListe = &lichter;
    static const std::vector<BlobSchatten> kKeineSchatten;
    const std::vector<BlobSchatten>* schattenListe = &schatten;
    float mvp[16];
    const float* matrix = viewProj;
    if (welt != nullptr) {
        if (!istKartenNetz(mesh, geo)) {
            return 0;
        }
        float inv[16];
        if (!invertiere4x4(welt, inv)) {
            return 0;
        }
        // Der Massstab des Movers (Kartenmodelle mit modelscale) - der
        // Radius schrumpft im Modellraum mit.
        const float s = std::sqrt(welt[0] * welt[0] + welt[4] * welt[4] + welt[8] * welt[8]);
        for (const WeltLicht& l : lichter) {
            WeltLicht w = l;
            punktMal(inv, l.ort, w.ort);
            w.radius = (s > 1.0e-6F) ? l.radius / s : l.radius;
            lokal.push_back(w);
        }
        lichtListe = &lokal;
        schattenListe = &kKeineSchatten;
        multipliziere(viewProj, welt, mvp);
        matrix = mvp;
    }
    ID3D11ShaderResourceView* dlSrv =
        lichtListe->empty() ? nullptr : holeTexBild(dlichtBild);
    ID3D11ShaderResourceView* scSrv =
        schattenListe->empty() ? nullptr : holeTexBild(schattenBild);
    if (dlSrv == nullptr && scSrv == nullptr) {
        return 0;
    }
    setzeSchritt("Licht: Shader");
    if (!holeLichtShader(fehler)) {
        return 0;
    }
    if (g_cbLicht == nullptr) {
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = static_cast<UINT>(kLichtFloats * sizeof(float));
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(d->CreateBuffer(&bd, nullptr, &g_cbLicht))) {
            if (fehler != nullptr) { *fehler = "Lichtpuffer nicht anlegbar"; }
            return 0;
        }
    }
    Netzpuffer* npp = &g_netz[0];
    if (welt != nullptr) {
        const auto it = g_moverNetze.find(&mesh);
        if (it == g_moverNetze.end()) {
            return 0;
        }
        npp = &it->second;
    }
    Netzpuffer& np = *npp;
    if (np.vb == nullptr || np.ib == nullptr || np.schrittweite == 0) {
        return 0;
    }
    // Wie beim Gluehen: nach den Movern und Figuren steht in gViewProj
    // nicht mehr die reine Kamera. Fuer einen Mover die Kamera mal seine
    // Stellung - g_bildDaten selbst behaelt die reine Kamera.
    if (g_bildDatenDa && g_cbBild != nullptr) {
        std::memcpy(g_bildDaten, viewProj, 16U * sizeof(float));
        float daten[40];
        std::memcpy(daten, g_bildDaten, sizeof(daten));
        std::memcpy(daten, matrix, 16U * sizeof(float));
        D3D11_MAPPED_SUBRESOURCE mb{};
        if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &mb))) {
            std::memcpy(mb.pData, daten, sizeof(daten));
            c->Unmap(g_cbBild, 0);
        }
    }
    setzeSchritt("Licht: binden");
    ::bhed::render::zielSetzen(c, 1, &g_zielRtv, g_tiefeDsv);
    g_zielVeraendert = true;
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    const UINT schritt = np.schrittweite;
    const UINT versatz = 0;
    c->IASetVertexBuffers(0, 1, &np.vb, &schritt, &versatz);
    c->IASetIndexBuffer(np.ib, DXGI_FORMAT_R32_UINT, 0);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->IASetInputLayout(g_lichtLayout);
    c->VSSetShader(g_lichtVs, nullptr, 0);
    c->VSSetConstantBuffers(0, 1, &g_cbBild);
    c->PSSetConstantBuffers(4, 1, &g_cbLicht);
    ID3D11SamplerState* sampler[2] = {g_sampler, g_samplerRand};
    c->PSSetSamplers(0, 2, sampler);
    // Auf der gezeichneten Flaeche, ohne zu schreiben - GLS_DEPTHFUNC_EQUAL
    // in der Engine, LESS_EQUAL hier aus demselben Grund wie bei
    // `depthFunc equal` (holeTiefe).
    PipelineState tiefe;
    tiefe.blend = Blend::Add;
    tiefe.depthWrite = false;
    tiefe.depthTestEqual = true;
    ID3D11DepthStencilState* ds = holeTiefe(tiefe);
    if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
    ID3D11BlendState* mitBild = holeBlend(Blend::Add);
    ID3D11BlendState* ohneBild =
        holeBlend(Blend::Unbekannt, BlendFactor::DstColor, BlendFactor::One);
    ID3D11BlendState* abdunkeln =
        holeBlend(Blend::Unbekannt, BlendFactor::Zero, BlendFactor::SrcColor);
    const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};

    setzeSchritt("Licht: Zeichenliste");
    const std::vector<DrawCall>& calls = zeichenliste(mesh, textures, zeitSekunden);
    const std::vector<StapelKasten>& kaesten = stapelKaesten(mesh);
    std::vector<int> lichtNr;
    std::vector<int> schattenNr;
    int abgesetzt = 0;
    setzeSchritt("Licht: zeichnen");
    for (const DrawCall& call : calls) {
        // Nur die Grundstufe deckender Flaechen: sort <= SS_OPAQUE in der
        // Engine. Bewegte Ecken (deformVertexes, autosprite) lagen im
        // ersten Durchgang woanders, als dieser Shader sie hinlegen wuerde.
        if (call.zusatzstufe || call.state.blend != Blend::Opaque ||
            (call.state.features & (kSky | kBewegteEcken)) != 0U ||
            call.batch >= mesh.batches.size() || call.batch >= kaesten.size()) {
            continue;
        }
        const BspMesh::Batch& bt = mesh.batches[call.batch];
        std::uint32_t flaggen = 0;
        if (geo != nullptr && bt.shader >= 0 &&
            static_cast<std::size_t>(bt.shader) < geo->shaders.size()) {
            flaggen = geo->shaders[static_cast<std::size_t>(bt.shader)].surfaceFlags;
        }
        if ((flaggen & kSurfSkyFlag) != 0U) {
            continue;
        }
        const StapelKasten& k = kaesten[call.batch];
        lichtNr.clear();
        schattenNr.clear();
        if (dlSrv != nullptr && (flaggen & kSurfNoDlight) == 0U) {
            for (std::size_t i = 0; i < lichtListe->size() &&
                                    lichtNr.size() < static_cast<std::size_t>(kMaxLichter);
                 ++i) {
                if ((*lichtListe)[i].radius > 0.0F &&
                    kastenNahe(k, (*lichtListe)[i].ort, (*lichtListe)[i].radius)) {
                    lichtNr.push_back(static_cast<int>(i));
                }
            }
        }
        if (scSrv != nullptr && (flaggen & (kSurfNoImpact | kSurfNoMarks)) == 0U) {
            for (std::size_t i = 0; i < schattenListe->size() &&
                                    schattenNr.size() < static_cast<std::size_t>(kMaxSchatten);
                 ++i) {
                // Quadrat +-radius in der Ebene, 32 darueber und 20 darunter.
                if (kastenNahe(k, (*schattenListe)[i].ort, (*schattenListe)[i].radius + 32.0F)) {
                    schattenNr.push_back(static_cast<int>(i));
                }
            }
        }
        if (lichtNr.empty() && schattenNr.empty()) {
            continue;
        }
        const float stapelZeit = zeitSekunden - bt.shaderTime;
        const BatchState bs2 = batchStateFor(textures, call.bild, stapelZeit);
        ID3D11ShaderResourceView* bild =
            holeBild(textures, animBildFuer(textures, call.bild, stapelZeit));
        if (bild == nullptr) {
            continue;
        }
        // Das Bild der Grundstufe nimmt die Engine nur ohne tcMod und ohne
        // tcGen environment (dStage, ProjectDlightTexture2) - sonst mischt
        // sie das Licht ohne Bild auf den Bildspeicher.
        const bool mitTextur = bs2.numTexMods == 0 && bs2.texGen != TexGen::Environment;
        const float schwelle = ((call.state.features & kAlphaTest) != 0U)
                                   ? std::max(call.state.alphaSchwelle, 1.0e-4F)
                                   : 0.0F;
        c->RSSetState(holeRaster(call.state.features));
        auto packe = [&](bool licht) {
            D3D11_MAPPED_SUBRESOURCE m{};
            if (FAILED(c->Map(g_cbLicht, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
                return false;
            }
            auto* f = static_cast<float*>(m.pData);
            std::memset(f, 0, kLichtFloats * sizeof(float));
            f[0] = licht ? static_cast<float>(lichtNr.size()) : 0.0F;
            f[1] = licht ? 0.0F : static_cast<float>(schattenNr.size());
            f[2] = schwelle;
            f[3] = (licht && mitTextur) ? 1.0F : 0.0F;
            if (licht) {
                // OHNE den Helligkeitsregler. Der steht fuer
                // r_mapOverBrightBits - das Verschieben der Lightmaps beim
                // Laden (R_ColorShiftLightingBytes). Das dynamische Licht
                // kommt daran nicht vorbei: es ist dl->color * modulate,
                // und mit r_overBrightBits 0 (Vorgabe, auch in der
                // jaconfig.cfg der Mod) hebt keine Gammarampe den
                // Bildspeicher nachtraeglich an. Mit dem Faktor 2 war der
                // Lichtkreis eines Schwertes eine grelle Scheibe.
                for (std::size_t j = 0; j < lichtNr.size(); ++j) {
                    const WeltLicht& l = (*lichtListe)[static_cast<std::size_t>(lichtNr[j])];
                    float* o = f + kLichtOrtAt + 4U * j;
                    float* fa = f + kLichtFarbeAt + 4U * j;
                    o[0] = l.ort[0]; o[1] = l.ort[1]; o[2] = l.ort[2]; o[3] = l.radius;
                    fa[0] = l.farbe[0]; fa[1] = l.farbe[1]; fa[2] = l.farbe[2];
                }
            } else {
                for (std::size_t j = 0; j < schattenNr.size(); ++j) {
                    const BlobSchatten& s = (*schattenListe)[static_cast<std::size_t>(schattenNr[j])];
                    float* o = f + kSchattenOrtAt + 4U * j;
                    float* n = f + kSchattenNormaleAt + 4U * j;
                    o[0] = s.ort[0]; o[1] = s.ort[1]; o[2] = s.ort[2]; o[3] = s.radius;
                    n[0] = s.normale[0]; n[1] = s.normale[1]; n[2] = s.normale[2];
                    n[3] = s.alpha;
                }
            }
            c->Unmap(g_cbLicht, 0);
            return true;
        };
        // Erst das Licht (Teil des Shaders der Flaeche), dann der Schatten
        // (ein Abziehbild der Sortierstufe decal - kommt spaeter).
        if (!lichtNr.empty() && packe(true)) {
            c->OMSetBlendState(mitTextur ? mitBild : ohneBild, faktor, 0xFFFFFFFFU);
            c->PSSetShader(g_lichtPs, nullptr, 0);
            ID3D11ShaderResourceView* srvs[2] = {bild, dlSrv};
            c->PSSetShaderResources(0, 2, srvs);
            c->DrawIndexed(call.numIndexes, call.firstIndex, 0);
            ++abgesetzt;
        }
        if (!schattenNr.empty() && packe(false)) {
            c->OMSetBlendState(abdunkeln, faktor, 0xFFFFFFFFU);
            c->PSSetShader(g_schattenPs, nullptr, 0);
            ID3D11ShaderResourceView* srvs[2] = {bild, scSrv};
            c->PSSetShaderResources(0, 2, srvs);
            c->DrawIndexed(call.numIndexes, call.firstIndex, 0);
            ++abgesetzt;
        }
    }
    ID3D11ShaderResourceView* nichts[2] = {nullptr, nullptr};
    c->PSSetShaderResources(0, 2, nichts);
    return abgesetzt;
}

// MERGE2: Ursprung und Massstab der Entity in die Figurstufe (b3) - gEntSkala.xyz (kStufeEntSkalaAt, MERGE3: FIX4 hat gStufeTurbQ4
// aufgeloest) die Massstaebe von axis[0..2], gAchse0..2.w der Ursprung. `skala` nullptr: keine Angabe, sie bleiben 0, und der
// Shader nimmt die Weltmatrix des Aufrufs (Spalte i = axis[i]).
void entityWerte(const float* skala, const float* ursprung, float* sd) {
    if (skala == nullptr) { return; }
    for (std::size_t a2 = 0; a2 < 3; ++a2) { sd[kStufeEntSkalaAt + a2] = skala[a2]; }
    for (std::size_t a2 = 0; a2 < 3; ++a2) { sd[kStufeAchse0At + 3U + a2 * 4U] = ursprung[a2]; }
}

int zeichneFigurIn(const GlmModel& model, const ModelTextures* textures,
                   const std::vector<BoneMatrix>& knochen, const float* welt,
                   const float* viewProj, std::string* fehler,
                   const FigurLicht* licht, bool kappen, bool ersatzBild);

int zeichneFigur(const GlmModel& model, const ModelTextures* textures,
                 const std::vector<BoneMatrix>& knochen, const float* welt,
                 const float* viewProj, std::string* fehler,
                 const FigurLicht* licht, bool kappen) {
    return zeichneFigurIn(model, textures, knochen, welt, viewProj, fehler,
                          licht, kappen, false);
}

int zeichneFigurIn(const GlmModel& model, const ModelTextures* textures,
                   const std::vector<BoneMatrix>& knochen, const float* welt,
                   const float* viewProj, std::string* fehler,
                   const FigurLicht* licht, bool kappen, bool ersatzBild) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || welt == nullptr || viewProj == nullptr ||
        (g_zielRtv == nullptr && g_modellRtv == nullptr && !g_menueZielAktiv)) {
        if (fehler != nullptr) { *fehler = "kein Geraet oder kein Ziel"; }
        return 0;
    }

    // --- Der Eckenpuffer haengt am MODELL, nicht an der Figur ------------
    //
    // Zwei Sturmtruppler teilen sich ein Modell und damit einen Puffer -
    // sie unterscheiden sich nur in den Knochenmatrizen. Ein Puffer je
    // Figur waere bei 27 Figuren siebenundzwanzigmal dieselben Ecken.
    setzeSchritt("Figur: Puffer");
    FigurPuffer* fp = holeFigurPuffer(model, fehler);
    if (fp == nullptr) {
        return 0;
    }

    // --- Der Knochenpuffer haengt an der FIGUR ---------------------------
    if (g_cbFigur == nullptr) {
        D3D11_BUFFER_DESC bd{};
        // 384 float4 Knochen + eine 4x4-Matrix + drei float4 Licht.
        bd.ByteWidth = (static_cast<UINT>(kMaxKnochen) * 12U + 16U + 12U) * 4U;
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(d->CreateBuffer(&bd, nullptr, &g_cbFigur))) {
            if (fehler != nullptr) { *fehler = "Knochenpuffer nicht anlegbar"; }
            return 0;
        }
    }
    {
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(c->Map(g_cbFigur, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            auto* f = static_cast<float*>(m.pData);
            packeKnochen(knochen, f);
            std::memcpy(f + static_cast<std::size_t>(kMaxKnochen) * 12U, welt,
                        16U * sizeof(float));
            float* l = f + static_cast<std::size_t>(kMaxKnochen) * 12U + 16U;
            for (int k = 0; k < 12; ++k) { l[k] = 0.0F; }
            if (licht != nullptr && licht->gitter) {
                for (int k = 0; k < 3; ++k) {
                    l[k] = licht->umgebung[k];
                    l[4 + k] = licht->gerichtet[k];
                    l[8 + k] = licht->richtung[k];
                }
                l[11] = 1.0F;
            }
            c->Unmap(g_cbFigur, 0);
        }
    }

    setzeSchritt("Figur: Shader");
    std::string sfehler;
    ShaderPaar* sp = holeFigurShader(&sfehler);
    if (sp == nullptr) {
        if (fehler != nullptr) { *fehler = sfehler; }
        return 0;
    }

    const UINT schritt = sizeof(SkinVertex);
    const UINT versatz = 0;
    c->IASetVertexBuffers(0, 1, &fp->vb, &schritt, &versatz);
    c->IASetIndexBuffer(fp->ib, DXGI_FORMAT_R32_UINT, 0);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    // NEBEL3 Punkt 2: die Figur in einem Nebel (FigurLicht::nebel, R_GComputeFogNum). Im globalen Nebel mit r_drawfog 2 gilt der
    // GL-Nebel fuer jede Stufe eines Shaders mit fogPass, die Farbe nach mGLFogColorOverride der Stufe (RB_IterateStagesGeneric,
    // tr_shade.cpp:1798-1864 und :1928-1943 OpenJK; kein RB_FogPass, :2150); die gemischten Stufen eines gemischten Shaders
    // rechnen adjustColorsForFog (ComputeColors :1628-1650). Beides im Figuren-Shader mit Nebel - nur fuer Figuren im globalen
    // Nebel mit r_drawfog 2; sonst alles wie vorher. (adjustColorsForFog gilt im Spiel in JEDEM Nebel. Unter r_drawfog 1 und im
    // Nebelpinsel liegt hier aber der Nebeldurchgang der Karte NACH den Figuren und daempft eine gemischte Figur vor einer Wand
    // schon - beides zusammen waere dunkler als vorher. Offen, siehe NOTIZEN_nebel3_1811.md.)
    const NebelStufen* fns =
        (licht != nullptr && licht->nebel >= 0 && g_nebelStufen != nullptr && !g_umriss && g_nebelStufen->nebel != nullptr &&
         static_cast<std::size_t>(licht->nebel) < g_nebelStufen->nebel->size() &&
         (*g_nebelStufen->nebel)[static_cast<std::size_t>(licht->nebel)].gueltig)
            ? g_nebelStufen
            : nullptr;
    const int figNebel = fns != nullptr ? licht->nebel : -1;
    const bool figGl = fns != nullptr && fns->drawfog == 2 && figNebel == fns->global;
    ShaderPaar* spNebel = figGl ? holeFigurNebelShader() : nullptr;
    const bool mitNebel = spNebel != nullptr;
    c->IASetInputLayout(sp->layout);
    c->VSSetShader(mitNebel ? spNebel->vs : sp->vs, nullptr, 0);
    c->PSSetShader(mitNebel ? spNebel->ps : sp->ps, nullptr, 0);
    umrissUeberschreiben(c);
    // --- Die REINE Kameramatrix wiederherstellen -------------------------
    //
    // Nach den Movern steht in gViewProj `Kamera x Moverstellung`. Figuren
    // bringen ihre Stellung selbst mit (gFigurWelt) und brauchen die reine
    // Kamera - sonst stehen sie um Drehpunkt und Versatz des letzten Movers
    // verschoben.
    if (g_bildDatenDa && g_cbBild != nullptr) {
        std::memcpy(g_bildDaten, viewProj, 16U * sizeof(float));
        D3D11_MAPPED_SUBRESOURCE mb{};
        if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &mb))) {
            std::memcpy(mb.pData, g_bildDaten, sizeof(g_bildDaten));
            c->Unmap(g_cbBild, 0);
        }
    }
    c->VSSetConstantBuffers(0, 1, &g_cbBild);
    c->PSSetConstantBuffers(0, 1, &g_cbBild);
    c->VSSetConstantBuffers(2, 1, &g_cbFigur);
    // rc602 kartenpruefung: b3, die Stufe - Vorgabe alles 0 (der alte Weg).
    float stufenDaten[kStufeFloats] = {};
    float achsen[3][3];
    // MERGE2 / P61: Massstab und Ursprung der Entity fuer entityWerte (nullptr: keine Angabe)
    float weltSkala[3] = {};
    float weltUrsprung[3] = {};
    const float* entSkala = (licht != nullptr && licht->entSkala[0] > 0.0F) ? licht->entSkala : nullptr;
    const float* entUrsprung = licht != nullptr ? licht->entUrsprung : nullptr;
    if (licht != nullptr && licht->achsenGesetzt) {
        std::memcpy(achsen, licht->achsen, sizeof(achsen));
    } else {
        // Ohne Angabe: die Spalten von welt (G2_GenerateWorldMatrix - so bei
        // Gegenstaenden, die eine eigene Entity sind), normiert. Griffe in der
        // Hand bringen die Achsen ihrer Figur mit (rc603 Durchsicht).
        // P61: traegt welt die Ghoul2-Wurzel (Gegenstaende, Geschuetze, Abwuerfe ueber g2WurzelWelt), sind Spalte 0 und 1
        // axis[1] und -axis[0]; Achsen, Massstab und Ursprung kommen dann als Angabe wie bei einer Figur (gEntSkala), sonst
        // teilte der Ersatzweg des Shaders durch |Spalte 0| = |axis[1]| statt |axis[0]| und drehte tcGen environment um die Wurzel.
        const bool mitWurzel = licht != nullptr && licht->weltMitWurzel;
        entityAusWelt(welt, mitWurzel, achsen, weltSkala, weltUrsprung);
        if (mitWurzel && entSkala == nullptr) {
            entSkala = weltSkala;
            entUrsprung = weltUrsprung;
        }
    }
    if (g_figurAchsenProbe != nullptr) {   // rc603 Durchsicht, Selbsttest
        FigurAchsenEintrag e;
        e.model = &model;
        e.besitzer = licht != nullptr ? licht->besitzer : -1;
        if (textures != nullptr) {
            for (const auto& liste : textures->stufen) {
                for (const ModelTextures::FigurStufe& fs : liste) { e.umgebung = e.umgebung || fs.art.umgebung; }
            }
        }
        std::memcpy(e.achsen, achsen, sizeof(achsen));
        std::memcpy(e.welt, welt, sizeof(e.welt));   // P61
        e.entSkala = entSkala != nullptr;
        if (entSkala != nullptr) { std::memcpy(e.skala, entSkala, sizeof(e.skala)); }
        g_figurAchsenProbe->push_back(e);
    }
    auto schreibeStufe = [&](const float* daten) {
        if (g_cbStufe == nullptr) {
            D3D11_BUFFER_DESC bd{};
            bd.ByteWidth = static_cast<UINT>(kStufeFloats * 4U);   // rc604 fix604b (B4): + tcMod; rc604: + deformVertexes
            bd.Usage = D3D11_USAGE_DYNAMIC;
            bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
            if (FAILED(d->CreateBuffer(&bd, nullptr, &g_cbStufe))) { return false; }
        }
        D3D11_MAPPED_SUBRESOURCE ms{};
        if (FAILED(c->Map(g_cbStufe, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) { return false; }
        std::memcpy(ms.pData, daten, kStufeFloats * sizeof(float));
        c->Unmap(g_cbStufe, 0);
        c->VSSetConstantBuffers(3, 1, &g_cbStufe);
        return true;
    };
    (void)schreibeStufe(stufenDaten);
    float letzteDaten[kStufeFloats] = {};
    const PipelineState* letzteStufe = nullptr;
    PipelineState stufenZustand;
    // rc603: der schnelle Stufenweg (StufenFlaeche). Er bindet b3 als Versatz
    // im Ring (VSSetConstantBuffers1); b3Zurueck bindet wieder g_cbStufe,
    // bevor etwas zeichnet, das b3 ueber g_cbStufe/letzteDaten fuehrt.
    bool b3ImRing = false;
    auto b3Zurueck = [&]() {
        if (b3ImRing) {
            c->VSSetConstantBuffers(3, 1, &g_cbStufe);
            b3ImRing = false;
        }
    };
    // Die zuletzt vom schnellen Weg gesetzten Zustaende (aktGueltig = false:
    // jemand anders hat seither gesetzt).
    bool aktGueltig = false;
    ID3D11BlendState* aktBs = nullptr;
    ID3D11DepthStencilState* aktDs = nullptr;
    ID3D11RasterizerState* aktRs = nullptr;
    // Das Ziel fuer die glow-Stufen, einmal je Figur erfragt (wie im
    // Bezugsweg je Stufe: nur im Hauptbild auch in den Gluehpuffer).
    bool glowGefragt = false;
    ID3D11RenderTargetView* glowRtv = nullptr;
    ID3D11DepthStencilView* glowDsv = nullptr;
    StufenSpeicher* stufenSpeicher = nullptr;
    if (!g_figurStufenAus && !g_figurStufenBezug && textures != nullptr && !textures->stufen.empty()) {
        if (!textures->zeichenSpeicher) { textures->zeichenSpeicher = std::make_shared<StufenSpeicher>(); }
        stufenSpeicher = static_cast<StufenSpeicher*>(textures->zeichenSpeicher.get());
        if (stufenSpeicher->geraet != g_geraetGeneration ||
            stufenSpeicher->flaechen.size() != textures->stufen.size()) {
            stufenSpeicher->geraet = g_geraetGeneration;
            stufenSpeicher->flaechen.assign(textures->stufen.size(), StufenFlaeche{});
        }
    }
    // --- Auch b1, den Stapelpuffer ---------------------------------------
    //
    // Er wurde hier NICHT gebunden. Der Pixel-Shader liest daraus Farbe
    // (gRgb) und Alphaschwelle - und dort standen noch die Werte des
    // letzten Movers. Je nachdem, was zuletzt drin stand, wurde die Figur
    // unsichtbar.
    //
    // Genau das Bild: 378 Zeichenaufrufe fuer Figuren, 0 uebersprungen, und
    // trotzdem keine Figur zu sehen. Nicht der Aufruf war das Problem,
    // sondern der Zustand beim Zeichnen.
    //
    // Vorgabewerte hineinschreiben: weisse Farbe, keine Alphaschwelle, keine
    // Texturverschiebung. Figuren haben keine Shaderstufen wie Kartenflaechen.
    if (g_cbStapel != nullptr) {
        D3D11_MAPPED_SUBRESOURCE m2{};
        if (SUCCEEDED(c->Map(g_cbStapel, 0, D3D11_MAP_WRITE_DISCARD, 0,
                             &m2))) {
            BatchState leer;
            packeKonstanten(leer, static_cast<float*>(m2.pData), 0.0F);
            c->Unmap(g_cbStapel, 0);
        }
        c->VSSetConstantBuffers(1, 1, &g_cbStapel);
        c->PSSetConstantBuffers(1, 1, &g_cbStapel);
    }
    c->PSSetSamplers(0, 1, g_modellPunkt && g_samplerPunkt != nullptr ? &g_samplerPunkt : &g_sampler);   // AP5: Texturfilter aus
    // --- Tiefe und Keulen ausdruecklich setzen -------------------------
    //
    // Seit rc434 setzt `zeichneAufrufe` diese Zustaende je Stapel. Sie
    // BLEIBEN stehen. Wer nach einer gemischten Kartenflaeche zeichnet,
    // ohne sie zu setzen, erbt "keine Tiefe schreiben" - und die Figuren
    // waeren untereinander in beliebiger Reihenfolge sichtbar.
    //
    // Dieselbe Fehlerklasse wie `JeBild` in rc429: ein Zustand fuer
    // mehrere Aufrufe.
    {
        PipelineState fig;   // Vorgabe: deckend, schreibt Tiefe
        if (tiefeAn()) {
            ID3D11DepthStencilState* ds = holeTiefe(fig);
            if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
        }
        if (keulenAn()) {
            ID3D11RasterizerState* rs = holeRaster(kNichts);
            if (rs != nullptr) { c->RSSetState(rs); }
        }
    }
    // Figuren sind deckend. Der Rasterer zeichnet sie ebenso - wer hier
    // die Mischart des letzten Kartenstapels stehen laesst, bekommt
    // durchsichtige Figuren, und zwar je nach Kamera verschieden.
    setzeSchritt("Figur: zeichnen");
    int abgesetzt = 0;
    const PipelineState* letzter = nullptr;
    PipelineState zustand;
    for (const FigurTeil& t : fp->teile) {
        if (t.kappe && !kappen) {
            continue;
        }
        // NEBEL3 Punkt 2: fogPass hat der Shader der Flaeche nur bis SS_SEE_THROUGH - wie der Nebeldurchgang (zeichneNebel): die
        // Grundstufe mischt nicht
        bool flaecheDeckend = true;
        if (mitNebel && textures != nullptr && t.surface < textures->bySurface.size()) {
            flaecheDeckend = pipelineFor(batchStateFor(textures->bySurface[t.surface], 0.0F), false, false, false).blend == Blend::Opaque;
        }
        // --- rc602 kartenpruefung: die Stufen des Shaderskripts -------------
        //
        // RB_IterateStagesGeneric: je Stufe Farbe (ComputeColors), Alpha,
        // Texturkoordinaten (ComputeTexCoords), Bild (R_BindAnimatedImage)
        // und Mischart; ab der zweiten ohne Tiefe zu schreiben. glow-Stufen
        // im Hauptbild auch in den Gluehpuffer (RB_DrawSurfs).
        if (!g_figurStufenAus && textures != nullptr && t.surface < textures->stufen.size() &&
            !textures->stufen[t.surface].empty()) {
            const float zeitS = licht != nullptr ? licht->zeit : 0.0F;
            const auto& stufen = textures->stufen[t.surface];
            // R_BindAnimatedImage: (int)(Zeit * Tempo), oneshot bleibt auf
            // dem letzten Bild stehen, sonst im Kreis.
            auto bildNummer = [&](const ModelTextures::FigurStufe& fs) -> std::size_t {
                std::size_t nr = 0;
                const std::size_t anz = fs.bilder.size();
                if (anz > 1U) {
                    const int idx = static_cast<int>(std::floor(zeitS * fs.animFreq));
                    if (fs.animEinmal) {
                        nr = static_cast<std::size_t>(std::clamp(idx, 0, static_cast<int>(anz) - 1));
                    } else {
                        nr = static_cast<std::size_t>(std::max(idx, 0)) % anz;
                    }
                }
                return nr;
            };
            auto bildDerStufe = [&](const ModelTextures::FigurStufe& fs) -> const TextureSet::Tex& {
                return fs.bilder[bildNummer(fs)];
            };
            // rc603: die Bildpunkte dazu (geteilt, ModelTextures::FigurStufe::pixel).
            auto pixelDerStufe = [&](const ModelTextures::FigurStufe& fs) -> const TextureSet::Tex* {
                const std::size_t nr = bildNummer(fs);
                return nr < fs.pixel.size() ? fs.pixel[nr].get() : nullptr;
            };
            // ComputeColors / alphaGen / tcGen der Stufe als Werte fuer den
            // Vertexshader (figurStufe): [0] Farbe, [1] Alpha, [2] tcGen,
            // [4..6] rgb, [7] a.
            auto stufenWerte = [&](const FigurStufenArt& art, float* sd) {
                switch (art.farbe) {
                    case FigurFarbe::Licht: sd[kStufeArtAt] = 0.0F; break;
                    case FigurFarbe::Weiss: sd[kStufeArtAt] = 1.0F; break;
                    case FigurFarbe::Schwarz: sd[kStufeArtAt] = 3.0F; break;
                    case FigurFarbe::Fest:
                        sd[kStufeArtAt] = 2.0F;
                        for (std::size_t q = 0; q < 3; ++q) { sd[kStufeFarbeAt + q] = art.rgb[q]; }
                        break;
                    case FigurFarbe::Welle: {
                        sd[kStufeArtAt] = 2.0F;
                        const float w = figurWelle(art.rgbWelle, zeitS);
                        for (std::size_t q = 0; q < 3; ++q) { sd[kStufeFarbeAt + q] = w; }
                        break;
                    }
                    case FigurFarbe::Entity:   // Pruefung 4b: RF_RGB_TINT
                        sd[kStufeArtAt] = 2.0F;
                        for (std::size_t q = 0; q < 3; ++q) { sd[kStufeFarbeAt + q] = licht != nullptr ? licht->entityFarbe[q] : 1.0F; }
                        break;
                }
                switch (art.alpha) {
                    case FigurAlpha::Eins: sd[kStufeArtAt + 1U] = 0.0F; break;
                    case FigurAlpha::Spekular: sd[kStufeArtAt + 1U] = 1.0F; break;
                    case FigurAlpha::Fest: sd[kStufeArtAt + 1U] = 2.0F; sd[kStufeFarbeAt + 3U] = art.a; break;
                    case FigurAlpha::Welle: sd[kStufeArtAt + 1U] = 2.0F; sd[kStufeFarbeAt + 3U] = figurWelle(art.alphaWelle, zeitS); break;
                }
                sd[kStufeArtAt + 2U] = art.umgebung ? 1.0F : 0.0F;
            };
            // rc604 fix604b (B4): tcMod der Stufe - [3] an, [24..31] gStufeTcM0 und
            // gStufeTcO01 aus packeKonstanten (dieselbe Kette wie an der Karte, zur
            // Zeit der Stufe: tess.shaderTime, an Figuren refdef.floatTime).
            auto texModWerte = [&](const TextureSet::Tex& tex, float* sd) {
                if (tex.numTexMods <= 0 || g_figurTexModAus) { return; }
                ++g_figurTexModAufrufe;
                float k[kKonstFloats + 8] = {};
                packeKonstanten(batchStateFor(tex, zeitS), k, zeitS);
                sd[kStufeArtAt + 3U] = 1.0F;
                for (std::size_t q = 0; q < 8; ++q) { sd[kStufeTcM0At + q] = k[q]; }
                // FIX4 P33: [48..67] gStufeTcM1..3, gStufeTcO23, gStufeTcArt - im Stapelblock am Stueck ab kTcM1At
                for (std::size_t q = 0; q < 20; ++q) { sd[kStufeTcM1At + q] = k[kTcM1At + q]; }
            };
            // rc604: deformVertexes des Shaders (RB_DeformTessGeometry, code/rd-vanilla/tr_shade_calc.cpp OpenJK). FIX5: [32..47]
            // gDef0..3 aus gpu::verformung, dieselben Werte und dieselbe Rechnung (verformeEcke) wie an der Karte - die Eintraege in der
            // Reihenfolge des Shaders; autosprite/autosprite2 drehen an einer Figur nichts (Kartenpruefung "figur: deformvertexes
            // autosprite"). Zeit der Stufe: refdef.floatTime.
            auto deformWerte = [&](const TextureSet::Tex& tex, float* sd) {
                if (g_figurDeformAus) { return; }
                const Verformung v = verformung(tex.deform2, zeitS);
                if (!v.an) { return; }
                std::copy(v.d, v.d + 16, sd + kStufeDefAt);
                ++g_figurDeformAufrufe;
            };
            // Auge, Achsen der Entity und (MERGE2) Ursprung und Massstab - in beiden Wegen gleich.
            auto raumWerte = [&](float* sd) {
                if (licht != nullptr) {
                    for (std::size_t q = 0; q < 3; ++q) { sd[kStufeAugeAt + q] = licht->auge[q]; }
                }
                for (std::size_t a2 = 0; a2 < 3; ++a2) {
                    for (std::size_t q = 0; q < 3; ++q) { sd[kStufeAchse0At + a2 * 4U + q] = achsen[a2][q]; }
                }
                entityWerte(entSkala, entUrsprung, sd);
            };
            // --- rc603: der schnelle Stufenweg ------------------------------
            //
            // Dieselben Aufrufe, Zustaende, Werte und Bilder wie der
            // Bezugsweg darunter (rc602) - siehe StufenFlaeche. Was sich an
            // der Flaeche nicht aendert, steht im StufenSpeicher der Texturen;
            // die Werte aller Stufen kommen mit einem Map in den Ring.
            // NEBEL3 Punkt 2: mit Nebel der Bezugsweg (JeNebel je Stufe)
            if (!mitNebel && stufenSpeicher != nullptr && t.surface < stufenSpeicher->flaechen.size()) {
                StufenFlaeche& sf = stufenSpeicher->flaechen[t.surface];
                bool neuBauen = sf.pruef.size() != stufen.size();
                for (std::size_t k = 0; !neuBauen && k < stufen.size(); ++k) {
                    neuBauen = sf.pruef[k] != static_cast<const void*>(stufen[k].bilder.data());
                }
                if (neuBauen) {
                    sf = StufenFlaeche{};
                    for (std::size_t k = 0; k < stufen.size(); ++k) {
                        const ModelTextures::FigurStufe& fs = stufen[k];
                        sf.pruef.push_back(fs.bilder.data());
                        StufenFlaeche::Stufe st;
                        // Der Bezugsweg leitet den Zustand aus dem Bild der Zeit
                        // ab (bildDerStufe); alle Bilder einer Stufe tragen
                        // denselben (texturesFor) - sonst hier der Bezugsweg.
                        const PipelineState z =
                            pipelineFor(batchStateFor(fs.bilder.front(), 0.0F), false, false, k > 0U);
                        for (const TextureSet::Tex& b : fs.bilder) {
                            if (!z.gleichWie(pipelineFor(batchStateFor(b, 0.0F), false, false, k > 0U)) ||
                                b.glow != fs.bilder.front().glow) {
                                sf.geht = false;
                            }
                        }
                        st.bs = holeBlend(z.blend, z.srcFactor, z.dstFactor);
                        st.ds = tiefeAn() ? holeTiefe(z) : nullptr;
                        st.features = z.features;
                        st.glow = fs.bilder.front().glow;
                        st.zeitabh = fs.art.farbe == FigurFarbe::Welle || fs.art.farbe == FigurFarbe::Entity ||
                                     fs.art.alpha == FigurAlpha::Welle ||
                                     fs.bilder.front().numTexMods > 0;   // rc604 fix604b (B4)
                        if (!st.zeitabh) { stufenWerte(fs.art, st.sd); }
                        const std::size_t nb = fs.bilder.size();
                        st.bildTex.assign(nb, nullptr);
                        st.bildDaten.assign(nb, nullptr);
                        st.bildGen.assign(nb, 0U);
                        st.bildSrv.assign(nb, nullptr);
                        sf.stufen.push_back(std::move(st));
                    }
                }
                UINT erste = 0;
                float* ring = sf.geht ? ringReservieren(c, static_cast<UINT>(stufen.size()) * kStufeRingEintraege, erste) : nullptr;
                if (ring != nullptr) {
                    // b3 je Stufe wie im Bezugsweg: [0..7] stufenWerte, [8..10]
                    // Auge, [12..23] die drei Achsen.
                    for (std::size_t k = 0; k < stufen.size(); ++k) {
                        float sd[kStufeFloats] = {};
                        if (sf.stufen[k].zeitabh) {
                            stufenWerte(stufen[k].art, sd);
                            texModWerte(stufen[k].bilder.front(), sd);   // rc604 fix604b (B4)
                        } else {
                            std::memcpy(sd, sf.stufen[k].sd, sizeof(sf.stufen[k].sd));
                        }
                        deformWerte(stufen[k].bilder.front(), sd);   // rc604
                        raumWerte(sd);
                        std::memcpy(ring + k * kStufeRingEintraege * (kRingEintrag / 4U), sd, sizeof(sd));
                    }
                    ringFertig(c);
                    ID3D11ShaderResourceView* gebunden = nullptr;
                    bool ersteGebunden = false;
                    for (std::size_t k = 0; k < stufen.size(); ++k) {
                        StufenFlaeche::Stufe& st = sf.stufen[k];
                        const ModelTextures::FigurStufe& fs = stufen[k];
                        const std::size_t nr = bildNummer(fs);
                        const TextureSet::Tex* px = pixelDerStufe(fs);
                        ID3D11ShaderResourceView* sb = nullptr;
                        if (px != nullptr && st.bildTex[nr] == px && st.bildDaten[nr] == px->rgba.data() &&
                            st.bildGen[nr] == g_figurBilderGeneration && st.bildSrv[nr] != nullptr) {
                            sb = st.bildSrv[nr];
                        } else {
                            sb = holeTexBild(px);
                            st.bildTex[nr] = px;
                            st.bildDaten[nr] = px != nullptr ? px->rgba.data() : nullptr;
                            st.bildGen[nr] = g_figurBilderGeneration;
                            st.bildSrv[nr] = sb;
                        }
                        if (sb == nullptr) { continue; }
                        ID3D11RasterizerState* rs = nullptr;
                        if (keulenAn() && g_modellRaster != 0U) {
                            // mb1a1: Drahtgitter/beidseitig nur im Modellfenster - nicht im Merker der Stufe.
                            rs = holeRaster(st.features);
                        } else if (keulenAn()) {
                            ID3D11RasterizerState*& r = st.rs[g_spiegelnd ? 1 : 0];
                            if (r == nullptr) { r = holeRaster(st.features); }
                            rs = r;
                        }
                        // Nur setzen, was sich gegenueber der letzten Stufe aendert.
                        if (!aktGueltig || st.bs != aktBs || st.ds != aktDs || rs != aktRs) {
                            if (st.bs != nullptr) {
                                const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
                                c->OMSetBlendState(st.bs, faktor, 0xFFFFFFFFU);
                            }
                            if (st.ds != nullptr) { c->OMSetDepthStencilState(st.ds, 0); }
                            if (rs != nullptr) { c->RSSetState(rs); }
                            umrissUeberschreiben(c);
                            aktBs = st.bs;
                            aktDs = st.ds;
                            aktRs = rs;
                            aktGueltig = true;
                        }
                        const UINT ersteK = erste + static_cast<UINT>(k) * kStufeRingEintraege * (kRingEintrag / 16U);
                        const UINT anzahl = kStufeRingEintraege * (kRingEintrag / 16U);
                        g_ctx1->VSSetConstantBuffers1(3, 1, &g_cbRing, &ersteK, &anzahl);
                        b3ImRing = true;
                        if (!ersteGebunden) {
                            ID3D11ShaderResourceView* srvs[3] = {sb, nullptr, nullptr};
                            c->PSSetShaderResources(0, 3, srvs);
                            ersteGebunden = true;
                            gebunden = sb;
                        } else if (sb != gebunden) {
                            c->PSSetShaderResources(0, 1, &sb);
                            gebunden = sb;
                        }
                        c->DrawIndexed(t.numIndexes, t.firstIndex, 0);
                        ++abgesetzt;
                        ++g_figurStufenAufrufe;
                        ++g_figurStufenSchnell;
                        if (st.glow) {
                            if (!glowGefragt) {
                                glowGefragt = true;
                                c->OMGetRenderTargets(1, &glowRtv, &glowDsv);
                            }
                            if (g_figurGluehenAn && !ersatzBild && glowRtv == g_zielRtv && g_glowVollRtv != nullptr) {
                                ::bhed::render::zielSetzen(c, 1, &g_glowVollRtv, glowDsv);
                                c->DrawIndexed(t.numIndexes, t.firstIndex, 0);
                                ++abgesetzt;
                                ++g_figurGluehen;
                                ::bhed::render::zielSetzen(c, 1, &glowRtv, glowDsv);
                                g_zielVeraendert = true;
                            }
                        }
                    }
                    letzteStufe = nullptr;   // der Bezugsweg setzt danach neu
                    letzter = nullptr;       // der naechste Teil setzt seinen Zustand neu
                    continue;
                }
            }
            aktGueltig = false;   // rc603: der Bezugsweg setzt Zustaende
            b3Zurueck();
            for (std::size_t k = 0; k < stufen.size(); ++k) {
                const ModelTextures::FigurStufe& fs = stufen[k];
                const TextureSet::Tex& tex = bildDerStufe(fs);
                ID3D11ShaderResourceView* sb = holeTexBild(pixelDerStufe(fs));
                if (sb == nullptr) { continue; }
                const PipelineState z = pipelineFor(batchStateFor(tex, 0.0F), false, false, k > 0U);
                // Nur setzen, was sich gegenueber der letzten Stufe aendert.
                if (letzteStufe == nullptr || !letzteStufe->gleichWie(z)) {
                    stufenZustand = z;
                    letzteStufe = &stufenZustand;
                    ID3D11BlendState* bs = holeBlend(z.blend, z.srcFactor, z.dstFactor);
                    if (bs != nullptr) {
                        const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
                        c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
                    }
                    if (tiefeAn()) {
                        ID3D11DepthStencilState* ds = holeTiefe(z);
                        if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
                    }
                    if (keulenAn()) {
                        ID3D11RasterizerState* rs = holeRaster(z.features);
                        if (rs != nullptr) { c->RSSetState(rs); }
                    }
                    umrissUeberschreiben(c);
                }
                float sd[kStufeFloats] = {};
                stufenWerte(fs.art, sd);
                texModWerte(tex, sd);   // rc604 fix604b (B4)
                deformWerte(tex, sd);   // rc604
                raumWerte(sd);
                if (std::memcmp(sd, letzteDaten, sizeof(sd)) != 0) {
                    (void)schreibeStufe(sd);
                    std::memcpy(letzteDaten, sd, sizeof(sd));
                }
                std::uint32_t nebelBits = 0U;
                if (mitNebel) {
                    if (figGl && flaecheDeckend) { nebelBits |= kGlNebel; }
                    if (tex.nebelAnpassung != NebelAnpassung::Keine) { nebelBits |= kNebelEcke; }
                    (void)packeNebelWerte(c, *fns, tex.glNebel, tex.nebelAnpassung, nebelBits, figNebel);
                    ++g_figurNebelStufen;
                }
                ID3D11ShaderResourceView* srvs[3] = {sb, nullptr, nullptr};
                c->PSSetShaderResources(0, 3, srvs);
                c->DrawIndexed(t.numIndexes, t.firstIndex, 0);
                ++abgesetzt;
                ++g_figurStufenAufrufe;
                if (tex.glow) {
                    ID3D11RenderTargetView* rtv = nullptr;
                    ID3D11DepthStencilView* dsv = nullptr;
                    c->OMGetRenderTargets(1, &rtv, &dsv);
                    if (g_figurGluehenAn && !ersatzBild && rtv == g_zielRtv && g_glowVollRtv != nullptr) {
                        ::bhed::render::zielSetzen(c, 1, &g_glowVollRtv, dsv);
                        // NEBEL3 Punkt 2: im Gluehdurchgang die Nebelfarbe des Gluehens (StufenNebel::glNebelGlueh)
                        if (mitNebel) { (void)packeNebelWerte(c, *fns, tex.glNebelGlueh, tex.nebelAnpassung, nebelBits, figNebel); }
                        c->DrawIndexed(t.numIndexes, t.firstIndex, 0);
                        ++abgesetzt;
                        ++g_figurGluehen;
                        ::bhed::render::zielSetzen(c, 1, &rtv, dsv);
                        g_zielVeraendert = true;
                    }
                    if (rtv != nullptr) { rtv->Release(); }
                    if (dsv != nullptr) { dsv->Release(); }
                }
            }
            letzter = nullptr;   // der naechste Teil setzt seinen Zustand neu
            continue;
        }
        letzteStufe = nullptr;
        aktGueltig = false;   // rc603: der schnelle Stufenweg setzt danach neu
        ID3D11ShaderResourceView* bild = holeFigurBild(textures, t.surface);

        if (bild == nullptr && ersatzBild) {
            bild = holeErsatzBild();
        }
        if (bild == nullptr) {
            ++g_figurFlaechenOhneBild;
            continue;
        }
        // --- Der Zustand JE FLAECHE ------------------------------------
        //
        // Hier stand einmal vor der Schleife `holeBlend(Blend::Opaque)` -
        // fuer alle Flaechen derselbe. Ein Hologramm mit
        // `blendFunc GL_ONE GL_ONE` wurde damit zu einem schwarzen Viereck
        // mit einem blassen Umriss darin; genau das stand auf dem Tisch in
        // md_am_sith, sobald das Gluehen aus war.
        //
        // `ModelTextures::bySurface` traegt die volle Shaderangabe je
        // Flaeche - Mischart, Faktoren, Keulen, Tiefe. Sie war da und wurde
        // nicht gelesen.
        //
        // Die Ableitung ist dieselbe wie bei einer Kartenflaeche
        // (`batchStateFor`, seit rc451 auch fuer ein `TextureSet::Tex`).
        // Zwei Fassungen davon waeren wieder auseinandergelaufen.
        PipelineState neu;
        if (textures != nullptr && t.surface < textures->bySurface.size()) {
            const BatchState fbs =
                batchStateFor(textures->bySurface[t.surface], 0.0F);
            neu = pipelineFor(fbs, false, false, false);
        }
        if (letzter == nullptr || !letzter->gleichWie(neu)) {
            zustand = neu;
            letzter = &zustand;
            ID3D11BlendState* bs =
                holeBlend(zustand.blend, zustand.srcFactor, zustand.dstFactor);
            if (bs != nullptr) {
                const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
                c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
            }
            if (tiefeAn()) {
                ID3D11DepthStencilState* ds = holeTiefe(zustand);
                if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
            }
            if (keulenAn()) {
                ID3D11RasterizerState* rs = holeRaster(zustand.features);
                if (rs != nullptr) { c->RSSetState(rs); }
            }
            umrissUeberschreiben(c);
        }
        b3Zurueck();   // rc603
        if (std::memcmp(stufenDaten, letzteDaten, sizeof(stufenDaten)) != 0) {
            (void)schreibeStufe(stufenDaten);   // der alte Weg: Stufe 0
            std::memcpy(letzteDaten, stufenDaten, sizeof(stufenDaten));
        }
        if (mitNebel) {
            // NEBEL3 Punkt 2: eine Flaeche ohne Skript ist eine deckende Stufe (Nebelfarbe); eine gemischte ohne Stufenliste
            // bekommt adjustColorsForFog nach ihrer Mischart
            NebelAnpassung anp = NebelAnpassung::Keine;
            if (textures != nullptr && t.surface < textures->bySurface.size()) {
                const TextureSet::Tex& bt = textures->bySurface[t.surface];
                anp = nebelAnpassung(bt.srcFactor, bt.dstFactor, true);
            }
            const std::uint32_t nebelBits = ((figGl && neu.blend == Blend::Opaque) ? kGlNebel : 0U) | (anp != NebelAnpassung::Keine ? kNebelEcke : 0U);
            (void)packeNebelWerte(c, *fns, GlNebelFarbe::Nebel, anp, nebelBits, figNebel);
            ++g_figurNebelStufen;
        }
        ID3D11ShaderResourceView* srvs[3] = {bild, nullptr, nullptr};
        c->PSSetShaderResources(0, 3, srvs);
        c->DrawIndexed(t.numIndexes, t.firstIndex, 0);
        ++abgesetzt;
    }
    if (glowRtv != nullptr) { glowRtv->Release(); }   // rc603 (schneller Stufenweg)
    if (glowDsv != nullptr) { glowDsv->Release(); }
    // rc603: b3 wieder auf g_cbStufe - und fuer die Leuchtstufen unten auf den
    // alten Weg (Stufe 0). Bis rc603 stand dort, was die letzte Stufe der
    // Schleife geschrieben hatte (gStufe.x = 2: die Farbe der Stufe statt des
    // Lichts), wenn eine Figur Leuchtstufen UND Shaderstufen hatte.
    b3Zurueck();
    if (std::memcmp(stufenDaten, letzteDaten, sizeof(stufenDaten)) != 0) {
        (void)schreibeStufe(stufenDaten);
        std::memcpy(letzteDaten, stufenDaten, sizeof(stufenDaten));
    }
    // --- rc602: die Leuchtstufen (ModelTextures::gluehStufen) --------------
    //
    // Im Spiel zeichnet RB_IterateStagesGeneric die Stufen des Shaders
    // nacheinander, die Leuchtstufe also additiv ueber die Grundstufe - und
    // RB_DrawSurfs zeichnet sie mit g_bRenderGlowingObjects noch einmal in
    // den Gluehpuffer. Erst die mit rgbGen lightingDiffuse (beleuchtet wie
    // die Grundstufe), dann die ohne rgbGen (identityLighting, gLichtRichtung.w
    // = 2 im Figurenpuffer).
    if (textures != nullptr && !textures->gluehStufen.empty()) {
        struct Leucht {
            const FigurTeil* teil;
            const TextureSet::Tex* tex;
        };
        std::vector<Leucht> beleuchtet;
        std::vector<Leucht> unbeleuchtet;
        for (const FigurTeil& t : fp->teile) {
            if ((t.kappe && !kappen) || t.surface >= textures->gluehStufen.size()) {
                continue;
            }
            for (const TextureSet::Tex& z : textures->gluehStufen[t.surface]) {
                (z.rgbVertex ? beleuchtet : unbeleuchtet).push_back({&t, &z});
            }
        }
        auto zeichne = [&](const std::vector<Leucht>& liste) {
            for (const Leucht& l : liste) {
                ID3D11ShaderResourceView* bild = holeTexBild(l.tex);
                if (bild == nullptr) {
                    continue;
                }
                const PipelineState z = pipelineFor(batchStateFor(*l.tex, 0.0F), false, false, false);
                ID3D11BlendState* bs = holeBlend(z.blend, z.srcFactor, z.dstFactor);
                if (bs != nullptr) {
                    const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
                    c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
                }
                if (tiefeAn()) {
                    ID3D11DepthStencilState* ds = holeTiefe(z);
                    if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
                }
                if (keulenAn()) {
                    ID3D11RasterizerState* rs = holeRaster(z.features);
                    if (rs != nullptr) { c->RSSetState(rs); }
                }
                umrissUeberschreiben(c);
                // NEBEL3 Punkt 2: eine Leuchtstufe ist eine weitere Stufe (GL_ONE GL_ONE: der GL-Nebel schwarz - sie blendet aus)
                if (mitNebel) {
                    (void)packeNebelWerte(c, *fns, glNebelFarbe(l.tex->srcFactor, l.tex->dstFactor, false, false, 1U, false), NebelAnpassung::Keine,
                                          figGl ? kGlNebel : 0U, figNebel);
                }
                ID3D11ShaderResourceView* srvs[3] = {bild, nullptr, nullptr};
                c->PSSetShaderResources(0, 3, srvs);
                c->DrawIndexed(l.teil->numIndexes, l.teil->firstIndex, 0);
                ++abgesetzt;
            }
        };
        // Ins Bild und - im Hauptbild mit Gluehen - in den Gluehpuffer.
        auto beide = [&](const std::vector<Leucht>& liste) {
            if (liste.empty()) {
                return;
            }
            zeichne(liste);
            ID3D11RenderTargetView* rtv = nullptr;
            ID3D11DepthStencilView* dsv = nullptr;
            c->OMGetRenderTargets(1, &rtv, &dsv);
            if (g_figurGluehenAn && !ersatzBild && rtv == g_zielRtv && g_glowVollRtv != nullptr) {
                ::bhed::render::zielSetzen(c, 1, &g_glowVollRtv, dsv);
                const int vorher = abgesetzt;
                zeichne(liste);
                g_figurGluehen += abgesetzt - vorher;
                ::bhed::render::zielSetzen(c, 1, &rtv, dsv);
                g_zielVeraendert = true;
            }
            if (rtv != nullptr) { rtv->Release(); }
            if (dsv != nullptr) { dsv->Release(); }
        };
        beide(beleuchtet);
        if (!unbeleuchtet.empty()) {
            D3D11_MAPPED_SUBRESOURCE m{};
            if (SUCCEEDED(c->Map(g_cbFigur, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
                auto* f = static_cast<float*>(m.pData);
                packeKnochen(knochen, f);
                std::memcpy(f + static_cast<std::size_t>(kMaxKnochen) * 12U, welt, 16U * sizeof(float));
                float* l = f + static_cast<std::size_t>(kMaxKnochen) * 12U + 16U;
                for (int k = 0; k < 12; ++k) { l[k] = 0.0F; }
                l[11] = 2.0F;
                c->Unmap(g_cbFigur, 0);
                beide(unbeleuchtet);
            }
        }
    }
    return abgesetzt;
}

// --- Die Schattenarten 2 und 3 an den Figuren --------------------------------
namespace {

ID3D11VertexShader* g_volumenVs = nullptr;
ID3D11GeometryShader* g_volumenGs = nullptr;
ID3D11VertexShader* g_flachVs = nullptr;
ID3D11VertexShader* g_schattenVollVs = nullptr;
ID3D11PixelShader* g_schwarzPs = nullptr;
ID3D11PixelShader* g_abdunkelnPs = nullptr;
ID3D11DepthStencilState* g_dsVolumen = nullptr;
ID3D11DepthStencilState* g_dsAbdunkeln = nullptr;
ID3D11RasterizerState* g_rsVolumen = nullptr;
ID3D11BlendState* g_bsOhneFarbe = nullptr;
ID3D11Buffer* g_cbSchatten = nullptr;
bool g_figSchattenVersucht = false;

bool holeFigurSchattenZeug(std::string* fehler) {
    if (g_volumenVs != nullptr && g_volumenGs != nullptr && g_flachVs != nullptr &&
        g_schattenVollVs != nullptr && g_schwarzPs != nullptr && g_abdunkelnPs != nullptr &&
        g_dsVolumen != nullptr && g_dsAbdunkeln != nullptr && g_rsVolumen != nullptr &&
        g_bsOhneFarbe != nullptr && g_cbSchatten != nullptr) {
        return true;
    }
    if (g_figSchattenVersucht) {
        if (fehler != nullptr) { *fehler = "Schatten-Shader nicht uebersetzbar"; }
        return false;
    }
    g_figSchattenVersucht = true;
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return false;
    }
    struct Quelle {
        std::string text;
        const char* profil;
        const char* name;
    };
    const Quelle quellen[6] = {
        {schattenVolumenVsHlsl(), "vs_4_0", "schattenvolumen"},
        {schattenVolumenGsHlsl(), "gs_4_0", "schattenvolumen"},
        {schattenFlachVsHlsl(), "vs_4_0", "schattenflach"},
        {vollbildVertexShaderHlsl(), "vs_4_0", "schattenvoll"},
        {schattenSchwarzPsHlsl(), "ps_4_0", "schattenschwarz"},
        {schattenAbdunkelnPsHlsl(), "ps_4_0", "schattenabdunkeln"},
    };
    ID3DBlob* b[6] = {};
    bool ok = true;
    for (int i = 0; i < 6 && ok; ++i) {
        b[i] = uebersetze(quellen[i].text, quellen[i].profil, quellen[i].name, fehler);
        ok = (b[i] != nullptr);
    }
    if (ok) {
        d->CreateVertexShader(b[0]->GetBufferPointer(), b[0]->GetBufferSize(), nullptr, &g_volumenVs);
        d->CreateGeometryShader(b[1]->GetBufferPointer(), b[1]->GetBufferSize(), nullptr, &g_volumenGs);
        d->CreateVertexShader(b[2]->GetBufferPointer(), b[2]->GetBufferSize(), nullptr, &g_flachVs);
        d->CreateVertexShader(b[3]->GetBufferPointer(), b[3]->GetBufferSize(), nullptr, &g_schattenVollVs);
        d->CreatePixelShader(b[4]->GetBufferPointer(), b[4]->GetBufferSize(), nullptr, &g_schwarzPs);
        d->CreatePixelShader(b[5]->GetBufferPointer(), b[5]->GetBufferSize(), nullptr, &g_abdunkelnPs);
    }
    for (ID3DBlob* x : b) {
        if (x != nullptr) { x->Release(); }
    }
    if (!ok) {
        return false;
    }
    // Das Volumen: Tiefe pruefen (GL_LESS), nicht schreiben, keine Farbe.
    // Carmack Reverse wie in der Engine mit doStencilShadowsInOneDrawcall:
    // Vorderseiten zaehlen beim Tiefenfehler hoch, Rueckseiten herunter.
    {
        D3D11_DEPTH_STENCIL_DESC dd{};
        dd.DepthEnable = TRUE;
        dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        dd.DepthFunc = D3D11_COMPARISON_LESS;
        dd.StencilEnable = TRUE;
        dd.StencilReadMask = 0xFF;
        dd.StencilWriteMask = 0xFF;
        dd.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
        dd.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_INCR;
        dd.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
        dd.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
        dd.BackFace = dd.FrontFace;
        dd.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_DECR;
        d->CreateDepthStencilState(&dd, &g_dsVolumen);
    }
    // Das Abdunkeln: ueberall, wo der Zaehler nicht null ist.
    {
        D3D11_DEPTH_STENCIL_DESC dd{};
        dd.DepthEnable = FALSE;
        dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        dd.DepthFunc = D3D11_COMPARISON_ALWAYS;
        dd.StencilEnable = TRUE;
        dd.StencilReadMask = 0xFF;
        dd.StencilWriteMask = 0x00;
        dd.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
        dd.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
        dd.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
        dd.FrontFace.StencilFunc = D3D11_COMPARISON_NOT_EQUAL;
        dd.BackFace = dd.FrontFace;
        d->CreateDepthStencilState(&dd, &g_dsAbdunkeln);
    }
    // Beide Seiten (GL_Cull(CT_TWO_SIDED)). Ohne Tiefenbeschnitt: ein
    // Volumen, dessen hinterer Deckel an der fernen Ebene abgeschnitten
    // wird, zaehlt beim z-fail falsch.
    {
        D3D11_RASTERIZER_DESC rd{};
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_NONE;
        rd.FrontCounterClockwise = FALSE;
        rd.DepthClipEnable = FALSE;
        d->CreateRasterizerState(&rd, &g_rsVolumen);
    }
    {
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].BlendEnable = FALSE;
        bd.RenderTarget[0].RenderTargetWriteMask = 0;
        d->CreateBlendState(&bd, &g_bsOhneFarbe);
    }
    {
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = 16U;
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        d->CreateBuffer(&bd, nullptr, &g_cbSchatten);
    }
    if (g_dsVolumen == nullptr || g_dsAbdunkeln == nullptr || g_rsVolumen == nullptr ||
        g_bsOhneFarbe == nullptr || g_cbSchatten == nullptr) {
        if (fehler != nullptr) { *fehler = "Schatten-Zustaende nicht anlegbar"; }
        return false;
    }
    return true;
}

void gibFigurSchattenFrei() {
    if (g_volumenVs != nullptr) { g_volumenVs->Release(); g_volumenVs = nullptr; }
    if (g_volumenGs != nullptr) { g_volumenGs->Release(); g_volumenGs = nullptr; }
    if (g_flachVs != nullptr) { g_flachVs->Release(); g_flachVs = nullptr; }
    if (g_schattenVollVs != nullptr) { g_schattenVollVs->Release(); g_schattenVollVs = nullptr; }
    if (g_schwarzPs != nullptr) { g_schwarzPs->Release(); g_schwarzPs = nullptr; }
    if (g_abdunkelnPs != nullptr) { g_abdunkelnPs->Release(); g_abdunkelnPs = nullptr; }
    if (g_dsVolumen != nullptr) { g_dsVolumen->Release(); g_dsVolumen = nullptr; }
    if (g_dsAbdunkeln != nullptr) { g_dsAbdunkeln->Release(); g_dsAbdunkeln = nullptr; }
    if (g_rsVolumen != nullptr) { g_rsVolumen->Release(); g_rsVolumen = nullptr; }
    if (g_bsOhneFarbe != nullptr) { g_bsOhneFarbe->Release(); g_bsOhneFarbe = nullptr; }
    if (g_cbSchatten != nullptr) { g_cbSchatten->Release(); g_cbSchatten = nullptr; }
    g_figSchattenVersucht = false;
}

}  // namespace

int zeichneFigurSchatten(const std::vector<FigurSchatten>& figuren, int art,
                         const float* viewProj, std::string* fehler) {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr || figuren.empty() || viewProj == nullptr || (art != 2 && art != 3) ||
        g_zielRtv == nullptr || g_tiefeDsv == nullptr || g_cbFigur == nullptr) {
        return 0;
    }
    setzeSchritt("Schatten: Shader");
    if (!holeFigurSchattenZeug(fehler)) {
        return 0;
    }
    std::string sfehler;
    ShaderPaar* fig = holeFigurShader(&sfehler);
    if (fig == nullptr) {
        return 0;
    }
    if (g_bildDatenDa && g_cbBild != nullptr) {
        std::memcpy(g_bildDaten, viewProj, 16U * sizeof(float));
        D3D11_MAPPED_SUBRESOURCE mb{};
        if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &mb))) {
            std::memcpy(mb.pData, g_bildDaten, sizeof(g_bildDaten));
            c->Unmap(g_cbBild, 0);
        }
    }
    setzeSchritt("Schatten: binden");
    ::bhed::render::zielSetzen(c, 1, &g_zielRtv, g_tiefeDsv);
    g_zielVeraendert = true;
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->IASetInputLayout(fig->layout);
    const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
    const bool volumen = (art == 2);
    if (volumen) {
        c->VSSetShader(g_volumenVs, nullptr, 0);
        c->GSSetShader(g_volumenGs, nullptr, 0);
        c->PSSetShader(nullptr, nullptr, 0);
        c->OMSetDepthStencilState(g_dsVolumen, 0);
        c->RSSetState(g_rsVolumen);
        c->OMSetBlendState(g_bsOhneFarbe, faktor, 0xFFFFFFFFU);
        c->GSSetConstantBuffers(0, 1, &g_cbBild);
        c->GSSetConstantBuffers(5, 1, &g_cbSchatten);
    } else {
        // projectionShadow: polygonOffset, deckend, schreibt Tiefe.
        c->VSSetShader(g_flachVs, nullptr, 0);
        c->PSSetShader(g_schwarzPs, nullptr, 0);
        PipelineState deckend;
        ID3D11DepthStencilState* ds = holeTiefe(deckend);
        if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
        ID3D11RasterizerState* rs = holeRaster(kPolygonOffset);
        if (rs != nullptr) { c->RSSetState(rs); }
        ID3D11BlendState* bs = holeBlend(Blend::Opaque);
        if (bs != nullptr) { c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU); }
    }
    c->VSSetConstantBuffers(0, 1, &g_cbBild);
    c->VSSetConstantBuffers(2, 1, &g_cbFigur);
    c->VSSetConstantBuffers(5, 1, &g_cbSchatten);

    setzeSchritt("Schatten: zeichnen");
    int abgesetzt = 0;
    for (const FigurSchatten& f : figuren) {
        if (f.model == nullptr || !f.schatten) {
            continue;
        }
        if (!hatSichtbareFlaechen(*f.model)) {
            continue;   // rc602: nichts zu zeichnen ist kein Fehler
        }
        FigurPuffer* fp = holeFigurPuffer(*f.model, fehler);
        if (fp == nullptr) {
            continue;
        }
        D3D11_MAPPED_SUBRESOURCE m{};
        if (FAILED(c->Map(g_cbFigur, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            continue;
        }
        auto* fk = static_cast<float*>(m.pData);
        packeKnochen(f.knochen, fk);
        std::memcpy(fk + static_cast<std::size_t>(kMaxKnochen) * 12U, f.welt, 16U * sizeof(float));
        float* l = fk + static_cast<std::size_t>(kMaxKnochen) * 12U + 16U;
        for (int k = 0; k < 12; ++k) { l[k] = 0.0F; }
        c->Unmap(g_cbFigur, 0);
        if (FAILED(c->Map(g_cbSchatten, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            continue;
        }
        auto* sk = static_cast<float*>(m.pData);
        if (volumen) {
            // RB_DoShadowTessEnd: nur die waagrechte Lichtrichtung, mal
            // 0.3, und z = 1 - "just cast them straight down no matter
            // what onto the ground plane".
            float lx = f.richtung[0];
            float ly = f.richtung[1];
            const float lw = std::sqrt(lx * lx + ly * ly);
            if (lw > 1.0e-6F) {
                lx /= lw;
                ly /= lw;
            } else {
                lx = ly = 0.0F;
            }
            sk[0] = lx * 0.3F;
            sk[1] = ly * 0.3F;
            sk[2] = 1.0F;
        } else {
            sk[0] = f.richtung[0];
            sk[1] = f.richtung[1];
            sk[2] = f.richtung[2];
        }
        sk[3] = f.ebene;
        c->Unmap(g_cbSchatten, 0);

        const UINT schritt = sizeof(SkinVertex);
        const UINT versatz = 0;
        c->IASetVertexBuffers(0, 1, &fp->vb, &schritt, &versatz);
        c->IASetIndexBuffer(fp->ib, DXGI_FORMAT_R32_UINT, 0);
        for (const FigurTeil& t : fp->teile) {
            if (t.kappe && !f.kappen) {
                continue;
            }
            // Nur, was auch gezeichnet wird, und nur Deckendes
            // (shader->sort == SS_OPAQUE in RenderSurfaces).
            if (holeFigurBild(f.textures, t.surface) == nullptr) {
                continue;
            }
            if (f.textures != nullptr && t.surface < f.textures->bySurface.size()) {
                const BatchState fbs = batchStateFor(f.textures->bySurface[t.surface], 0.0F);
                if (pipelineFor(fbs, false, false, false).blend != Blend::Opaque) {
                    continue;
                }
            }
            c->DrawIndexed(t.numIndexes, t.firstIndex, 0);
            ++abgesetzt;
        }
    }
    if (volumen) {
        c->GSSetShader(nullptr, nullptr, 0);
        // RB_ShadowFinish: alles im Volumen mit Schwarz zu 50 % abdunkeln.
        setzeSchritt("Schatten: abdunkeln");
        c->IASetInputLayout(nullptr);
        c->VSSetShader(g_schattenVollVs, nullptr, 0);
        c->PSSetShader(g_abdunkelnPs, nullptr, 0);
        c->OMSetDepthStencilState(g_dsAbdunkeln, 0);
        c->RSSetState(g_rsVolumen);
        ID3D11BlendState* bs = holeBlend(Blend::AlphaBlend);
        if (bs != nullptr) { c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU); }
        c->Draw(3, 0);
        ++abgesetzt;
    }
    return abgesetzt;
}

// --- Nebel ------------------------------------------------------------------
namespace {

ID3D11VertexShader* g_nebelVs = nullptr;
ID3D11VertexShader* g_nebelFigurVs = nullptr;
ID3D11PixelShader* g_nebelPs = nullptr;
ID3D11InputLayout* g_nebelLayout = nullptr;
ID3D11Buffer* g_cbNebel = nullptr;
bool g_nebelVersucht = false;

bool holeNebelZeug(std::string* fehler) {
    if (g_nebelVs != nullptr && g_nebelFigurVs != nullptr && g_nebelPs != nullptr &&
        g_nebelLayout != nullptr && g_cbNebel != nullptr) {
        return true;
    }
    if (g_nebelVersucht) {
        if (fehler != nullptr) { *fehler = "Nebel-Shader nicht uebersetzbar"; }
        return false;
    }
    g_nebelVersucht = true;
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return false;
    }
    ID3DBlob* vs = uebersetze(nebelVertexShaderHlsl(), "vs_4_0", "nebel", fehler);
    ID3DBlob* vf = uebersetze(nebelFigurVertexShaderHlsl(), "vs_4_0", "nebelfigur", fehler);
    ID3DBlob* ps = uebersetze(nebelPixelShaderHlsl(), "ps_4_0", "nebel", fehler);
    const bool ok = vs != nullptr && vf != nullptr && ps != nullptr;
    if (ok) {
        d->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &g_nebelVs);
        d->CreateVertexShader(vf->GetBufferPointer(), vf->GetBufferSize(), nullptr, &g_nebelFigurVs);
        d->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &g_nebelPs);
        // Dieselbe Ecke wie in holeShader (zeichneKarte, `Ecke`, 44 Byte).
        const D3D11_INPUT_ELEMENT_DESC ein[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 40, D3D11_INPUT_PER_VERTEX_DATA, 0},
        };
        d->CreateInputLayout(ein, static_cast<UINT>(std::size(ein)), vs->GetBufferPointer(),
                             vs->GetBufferSize(), &g_nebelLayout);
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = 96U;   // NEBEL2: JeNebel mit gNebelGl und gNebelVorn, NEBEL3: gNebelLin (gpushader.cpp kNebelPuffer)
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        d->CreateBuffer(&bd, nullptr, &g_cbNebel);
    }
    if (vs != nullptr) { vs->Release(); }
    if (vf != nullptr) { vf->Release(); }
    if (ps != nullptr) { ps->Release(); }
    if (g_nebelVs == nullptr || g_nebelFigurVs == nullptr || g_nebelPs == nullptr ||
        g_nebelLayout == nullptr || g_cbNebel == nullptr) {
        if (fehler != nullptr && fehler->empty()) { *fehler = "Nebel-Shader unvollstaendig"; }
        return false;
    }
    return true;
}

void gibNebelFrei() {
    if (g_nebelVs != nullptr) { g_nebelVs->Release(); g_nebelVs = nullptr; }
    if (g_nebelFigurVs != nullptr) { g_nebelFigurVs->Release(); g_nebelFigurVs = nullptr; }
    if (g_nebelPs != nullptr) { g_nebelPs->Release(); g_nebelPs = nullptr; }
    if (g_nebelLayout != nullptr) { g_nebelLayout->Release(); g_nebelLayout = nullptr; }
    if (g_cbNebel != nullptr) { g_cbNebel->Release(); g_cbNebel = nullptr; }
    if (g_cbNebelStufe != nullptr) { g_cbNebelStufe->Release(); g_cbNebelStufe = nullptr; }   // NEBEL2
    g_nebelVersucht = false;
}

// JeNebel fuer einen Nebel und eine Alphaschwelle.
bool packeNebel(ID3D11DeviceContext* c, const NebelGpu& n, float augeT, float schwelle, float glDichte = 0.0F, float rangedFog = 0.0F,
                float distanceCull = 12000.0F) {
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g_cbNebel, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        return false;
    }
    auto* f = static_cast<float*>(m.pData);
    f[0] = n.farbe[0];
    f[1] = n.farbe[1];
    f[2] = n.farbe[2];
    f[3] = n.tcScale;
    for (int k = 0; k < 4; ++k) { f[4 + k] = n.ebene[k]; }
    f[8] = n.hatFlaeche ? 1.0F : 0.0F;
    f[9] = augeT;
    f[10] = schwelle;
    f[11] = 0.0F;
    // NEBEL2: gNebelGl - eine Figur im globalen Nebel mit r_drawfog 2 (GL-Nebel, Dichte > 0); gNebelVorn liest der Durchgang nicht
    for (int k = 0; k < 3; ++k) { f[12 + k] = n.farbe[k]; }
    f[15] = glDichte;
    for (int k = 16; k < 24; ++k) { f[k] = 0.0F; }
    if (glDichte > 0.0F) { glNebelLinear(rangedFog, n.tiefe, distanceCull, f + 20); }   // NEBEL3 Punkt 5: gNebelLin
    c->Unmap(g_cbNebel, 0);
    return true;
}

}  // namespace

// REST3c: der Nebeldurchgang im Gluehen (zeichneGluehen): RB_StageIteratorGeneric ruft RB_FogPass auch, wenn RB_DrawSurfs die
// Flaechen mit glow-Stufe ein zweites Mal fuer den Gluehpuffer zeichnet (g_bRenderGlowingObjects, tr_shade.cpp:2198-2203 MD,
// :2150-2153 OpenJK) - nur die glow-Stufen, der Nebel aber ueber die ganze Flaeche, mit GLS_DEPTHFUNC_EQUAL gegen die geteilte Tiefe.
// Gesetzt nur waehrend zeichneGluehen: Ziel ist der volle Gluehpuffer, gezeichnet werden nur Stapel mit glow-Stufe.
int zeichneNebel(const BspMesh& mesh, const TextureSet* textures, const BspGeometry* geo,
                 const float* viewProj, float zeitSekunden, const float* kamera,
                 const std::vector<NebelGpu>& nebel,
                 const std::vector<FigurSchatten>& figuren, std::string* fehler,
                 const float* welt, int objektNebel, int grasLage) {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr || nebel.empty() || viewProj == nullptr || kamera == nullptr ||
        g_zielRtv == nullptr || g_tiefeDsv == nullptr || geo == nullptr) {
        return 0;
    }
    setzeSchritt("Nebel: Shader");
    if (!holeNebelZeug(fehler)) {
        return 0;
    }
    // eye_t: die Tiefe des AUGES unter der Nebeloberflaeche - immer in der
    // Welt gerechnet, auch fuer einen Mover.
    std::vector<float> augeT(nebel.size(), 1.0F);
    for (std::size_t i = 0; i < nebel.size(); ++i) {
        const NebelGpu& n = nebel[i];
        if (n.hatFlaeche) {
            augeT[i] = kamera[0] * n.ebene[0] + kamera[1] * n.ebene[1] +
                       kamera[2] * n.ebene[2] + n.ebene[3];
        }
    }
    // --- Ein Mover: alles in seinen Raum -----------------------------------
    //
    // Mit A = Drehung/Massstab und T = Verschiebung des Movers gilt fuer
    // einen Punkt v im Modellraum:
    //     Abstand  = dot(A v + T - kamera, vorn) = dot(v, A^T vorn) - dot(kamera - T, vorn)
    //     Tiefe    = dot(A v + T, n) + w         = dot(v, A^T n) + (dot(T, n) + w)
    // Der Shader rechnet dot(v, gVorn) - dot(gKamera, gVorn); also wird
    // gVorn = A^T vorn und gKamera so gewaehlt, dass das Produkt stimmt.
    std::vector<NebelGpu> lokal;
    const std::vector<NebelGpu>* nebelListe = &nebel;
    float daten[40];
    std::memcpy(daten, g_bildDaten, sizeof(daten));
    std::memcpy(daten, viewProj, 16U * sizeof(float));
    Netzpuffer* npp = &g_netz[0];
    bool kartenNetz = true;
    if (grasLage != 0) {
        npp = &g_netz[2];   // rc604: die Halme, je Bild neu (zeichneKarte netzId 3)
    }
    if (welt != nullptr) {
        const auto it = g_moverNetze.find(&mesh);
        if (it == g_moverNetze.end()) {
            return 0;
        }
        npp = &it->second;
        kartenNetz = istKartenNetz(mesh, geo);
        multipliziere(viewProj, welt, daten);
        const float* vorn = g_bildDaten + 28;
        float vl[3];
        for (int k = 0; k < 3; ++k) {
            vl[k] = welt[0 * 4 + k] * vorn[0] + welt[1 * 4 + k] * vorn[1] + welt[2 * 4 + k] * vorn[2];
        }
        const float kt = (kamera[0] - welt[3]) * vorn[0] + (kamera[1] - welt[7]) * vorn[1] +
                         (kamera[2] - welt[11]) * vorn[2];
        const float vv = vl[0] * vl[0] + vl[1] * vl[1] + vl[2] * vl[2];
        for (int k = 0; k < 3; ++k) {
            daten[28 + k] = vl[k];
            daten[16 + k] = (vv > 1.0e-12F) ? vl[k] * kt / vv : 0.0F;
        }
        for (const NebelGpu& n : nebel) {
            NebelGpu m = n;
            if (n.hatFlaeche) {
                for (int k = 0; k < 3; ++k) {
                    m.ebene[k] = welt[0 * 4 + k] * n.ebene[0] + welt[1 * 4 + k] * n.ebene[1] +
                                 welt[2 * 4 + k] * n.ebene[2];
                }
                m.ebene[3] = welt[3] * n.ebene[0] + welt[7] * n.ebene[1] + welt[11] * n.ebene[2] +
                             n.ebene[3];
            }
            lokal.push_back(m);
        }
        nebelListe = &lokal;
    } else {
        std::memcpy(g_bildDaten, viewProj, 16U * sizeof(float));
        if (grasLage == 0) { std::copy(daten + 28, daten + 31, g_nebelVornProbe); }   // REST3c: Selbsttest
    }
    if (g_bildDatenDa && g_cbBild != nullptr) {
        D3D11_MAPPED_SUBRESOURCE mb{};
        if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &mb))) {
            std::memcpy(mb.pData, daten, sizeof(daten));
            c->Unmap(g_cbBild, 0);
        }
    }
    setzeSchritt("Nebel: binden");
    ID3D11RenderTargetView* ziel = g_nebelZiel != nullptr ? g_nebelZiel : g_zielRtv;
    ::bhed::render::zielSetzen(c, 1, &ziel, g_tiefeDsv);
    g_zielVeraendert = true;
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetConstantBuffers(0, 1, &g_cbBild);
    c->VSSetConstantBuffers(6, 1, &g_cbNebel);
    c->PSSetConstantBuffers(6, 1, &g_cbNebel);
    c->PSSetShader(g_nebelPs, nullptr, 0);
    c->PSSetSamplers(0, 1, &g_sampler);
    // FP_EQUAL: auf der schon gezeichneten Flaeche (holeTiefe: LESS_EQUAL).
    PipelineState tiefe;
    tiefe.blend = Blend::AlphaBlend;
    tiefe.depthWrite = false;
    tiefe.depthTestEqual = true;
    ID3D11DepthStencilState* ds = holeTiefe(tiefe);
    if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
    const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
    ID3D11BlendState* bs = holeBlend(Blend::AlphaBlend);
    if (bs != nullptr) { c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU); }

    int abgesetzt = 0;
    // NEBEL2 Punkt B: mit r_drawfog 2 hat der globale Nebel keinen RB_FogPass (tr_shade.cpp:2150 OpenJK) - er liegt als GL-Nebel in
    // den Stufen (zeichneAufrufe, kGlNebel); -1: kein globaler hier ausgenommen
    const int ohneGlobal = (g_nebelStufen != nullptr && g_nebelStufen->drawfog == 2) ? g_nebelStufen->global : -1;
    // --- Die Karte: je Flaeche ihr eigener Nebel (dsurface_t.fogNum) ------
    Netzpuffer& np = *npp;
    if (np.vb != nullptr && np.ib != nullptr && np.schrittweite != 0) {
        const UINT schritt = np.schrittweite;
        const UINT versatz = 0;
        c->IASetVertexBuffers(0, 1, &np.vb, &schritt, &versatz);
        c->IASetIndexBuffer(np.ib, DXGI_FORMAT_R32_UINT, 0);
        c->IASetInputLayout(g_nebelLayout);
        c->VSSetShader(g_nebelVs, nullptr, 0);
        setzeSchritt("Nebel: Karte");
        const std::vector<DrawCall>& calls = zeichenliste(mesh, textures, zeitSekunden);
        // REST3c: im Gluehen nur die Flaechen, deren Shader eine glow-Stufe hat (tr_backend.cpp:724 MD: !shader->hasGlow faellt weg)
        std::vector<char> glueht;
        if (g_nebelNurGlueh) {
            glueht.assign(mesh.batches.size(), 0);
            for (const DrawCall& call : calls) {
                if ((call.state.features & kGlow) != 0U && call.batch < glueht.size()) { glueht[call.batch] = 1; }
            }
        }
        for (const DrawCall& call : calls) {
            if (g_nebelNurGlueh && (call.batch >= glueht.size() || glueht[call.batch] == 0)) { continue; }
            // Nur Shader bis SS_SEE_THROUGH bekommen den Nebeldurchgang
            // (GeneratePermanentShader: fogPass = FP_EQUAL). Durchscheinendes
            // bleibt in der Engine ungenebelt - ausser den Nebelflaechen
            // selbst, die hier gar nicht gezeichnet werden.
            if (call.zusatzstufe || (call.state.features & (kSky | kBewegteEcken)) != 0U ||
                call.batch >= mesh.batches.size()) {
                continue;
            }
            // rc604: die gemischten Halme mit depthWrite bekommen ihren Nebel
            // im zweiten Durchgang (nach dem Zeichnen) - ueber GLS_DEPTHFUNC_EQUAL
            // trifft er nur, wo sie die Tiefe geschrieben haben.
            const bool deckend = (call.state.blend == Blend::Opaque);
            if (grasLage == 2 ? (deckend || !call.state.depthWrite) : !deckend) {
                continue;
            }
            const BspMesh::Batch& bt = mesh.batches[call.batch];
            const float stapelZeit = zeitSekunden - bt.shaderTime;
            ID3D11ShaderResourceView* bild =
                holeBild(textures, animBildFuer(textures, call.bild, stapelZeit));
            if (bild == nullptr) {
                continue;
            }
            const float schwelle = ((call.state.features & kAlphaTest) != 0U)
                                       ? std::max(call.state.alphaSchwelle, 1.0e-4F)
                                       : 0.0F;
            bool gebunden = false;
            // Abschnitte gleichen Nebels zusammenfassen.
            int offenNebel = -1;
            std::uint32_t offenAnfang = 0;
            std::uint32_t offenZahl = 0;
            auto absetzen = [&]() {
                if (offenNebel < 0 || offenZahl == 0U) {
                    return;
                }
                if (!gebunden) {
                    c->RSSetState(holeRaster(call.state.features));
                    ID3D11ShaderResourceView* srvs[1] = {bild};
                    c->PSSetShaderResources(0, 1, srvs);
                    gebunden = true;
                }
                if (packeNebel(c, (*nebelListe)[static_cast<std::size_t>(offenNebel)],
                               augeT[static_cast<std::size_t>(offenNebel)], schwelle)) {
                    c->DrawIndexed(offenZahl, offenAnfang, 0);
                    ++abgesetzt;
                }
            };
            // Ohne Abschnitte (Kartenmodelle aus .md3): der ganze Stapel im
            // Nebel des Ursprungs.
            if (bt.numRuns == 0U) {
                if (objektNebel >= 0 && static_cast<std::size_t>(objektNebel) < nebel.size() &&
                    nebel[static_cast<std::size_t>(objektNebel)].gueltig && objektNebel != ohneGlobal) {
                    offenNebel = objektNebel;
                    offenAnfang = call.firstIndex;
                    offenZahl = call.numIndexes;
                    absetzen();
                }
                continue;
            }
            const std::uint32_t ende = std::min<std::uint32_t>(
                bt.firstRun + bt.numRuns, static_cast<std::uint32_t>(mesh.runs.size()));
            for (std::uint32_t r = bt.firstRun; r < ende; ++r) {
                const BspMesh::Run& run = mesh.runs[r];
                // Brush-Flaechen tragen ihren Nebel selbst; ein Kartenmodell
                // bekommt den seines Ursprungs (R_ComputeFogNum).
                int fog = objektNebel;
                if (kartenNetz && run.surface < geo->surfaces.size()) {
                    fog = geo->surfaces[run.surface].fog;
                }
                if (fog < 0 || static_cast<std::size_t>(fog) >= nebel.size() ||
                    !nebel[static_cast<std::size_t>(fog)].gueltig || fog == ohneGlobal) {
                    fog = -1;
                }
                if (fog == offenNebel && fog >= 0 && run.firstIndex == offenAnfang + offenZahl) {
                    offenZahl += run.numIndexes;
                    continue;
                }
                absetzen();
                offenNebel = fog;
                offenAnfang = run.firstIndex;
                offenZahl = run.numIndexes;
            }
            absetzen();
        }
        // --- NEBEL2 Punkt A: die Nebelflaechen selbst ------------------------
        // Ein Nebelshader hat kein Skript mit Stufe (FinishShader: SS_FOG, keine Stufe, tr_shader.cpp:3265-3270 OpenJK) und
        // CONTENTS_FOG - GeneratePermanentShader gibt ihm FP_LE (:2811-2815), RB_FogPass zeichnet ihn ohne GLS_DEPTHFUNC_EQUAL
        // (tr_shade.cpp:1349-1354): nur die Nebelfarbe mit tr.fogImage als Alpha, Tiefentest LEQUAL, ohne Tiefe zu schreiben. Das
        // gilt fuer die Innenseite (fogNum, q3map2 "make a back side for fog"); die Aussenseite (fogNum -1) zeichnet gar nichts.
        // SS_FOG liegt hinter allem Deckenden und vor allem Gemischten - so wie zeichneNebel zwischen den Durchgaengen.
        if (!g_nebelNurGlueh && grasLage == 0 && textures != nullptr) {
            ID3D11ShaderResourceView* leer = holeErsatzBild();
            PipelineState le;
            le.blend = Blend::AlphaBlend;
            le.depthWrite = false;
            ID3D11DepthStencilState* dsLe = holeTiefe(le);
            bool leGesetzt = false;
            for (const BspMesh::Batch& bt : mesh.batches) {
                if (bt.numRuns == 0U || bt.shader < 0 || static_cast<std::size_t>(bt.shader) >= textures->byShader.size() ||
                    static_cast<std::size_t>(bt.shader) >= geo->shaders.size()) {
                    continue;
                }
                const TextureSet::Tex& tx = textures->byShader[static_cast<std::size_t>(bt.shader)];
                if (!tx.ohneStufe || (geo->shaders[static_cast<std::size_t>(bt.shader)].contentFlags & 0x00000008U) == 0U || leer == nullptr) {
                    continue;   // CONTENTS_FOG
                }
                if (!leGesetzt) {
                    if (dsLe != nullptr) { c->OMSetDepthStencilState(dsLe, 0); }
                    std::uint32_t merkmale = 0U;
                    if (tx.cull == CullMode::Two) { merkmale |= kCullNone; }
                    if (tx.cull == CullMode::Back) { merkmale |= kCullBack; }
                    c->RSSetState(holeRaster(merkmale));
                    c->PSSetShaderResources(0, 1, &leer);
                    leGesetzt = true;
                }
                const std::uint32_t ende = std::min<std::uint32_t>(bt.firstRun + bt.numRuns, static_cast<std::uint32_t>(mesh.runs.size()));
                for (std::uint32_t r = bt.firstRun; r < ende; ++r) {
                    const BspMesh::Run& run = mesh.runs[r];
                    const int fog = (kartenNetz && run.surface < geo->surfaces.size()) ? geo->surfaces[run.surface].fog : -1;
                    // NEBEL2: eine Nebelflaeche im globalen Nebel mit r_drawfog 2 - keine Stufe fuer den GL-Nebel, kein RB_FogPass
                    if (fog < 0 || static_cast<std::size_t>(fog) >= nebelListe->size() || !(*nebelListe)[static_cast<std::size_t>(fog)].gueltig ||
                        fog == ohneGlobal) {
                        continue;
                    }
                    if (packeNebel(c, (*nebelListe)[static_cast<std::size_t>(fog)], augeT[static_cast<std::size_t>(fog)], 0.0F)) {
                        c->DrawIndexed(run.numIndexes, run.firstIndex, 0);
                        ++abgesetzt;
                    }
                }
            }
            if (leGesetzt && ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
        }
    }

    // --- Die Figuren: ein Nebel je Figur (R_GComputeFogNum) ----------------
    std::string sfehler;
    ShaderPaar* fig = holeFigurShader(&sfehler);
    bool figurGebunden = false;
    for (const FigurSchatten& f : figuren) {
        if (f.model == nullptr || f.nebel < 0 || static_cast<std::size_t>(f.nebel) >= nebel.size() ||
            !nebel[static_cast<std::size_t>(f.nebel)].gueltig || fig == nullptr ||
            g_cbFigur == nullptr) {
            continue;
        }
        if (!hatSichtbareFlaechen(*f.model)) {
            continue;   // rc602: nichts zu zeichnen ist kein Fehler
        }
        // NEBEL3 Punkt 2: im globalen Nebel mit r_drawfog 2 liegt der GL-Nebel in den Stufen der Figur (zeichneFigurIn)
        if (f.nebelInStufen && f.nebel == ohneGlobal) { continue; }
        FigurPuffer* fp = holeFigurPuffer(*f.model, fehler);
        if (fp == nullptr) {
            continue;
        }
        if (!figurGebunden) {
            setzeSchritt("Nebel: Figuren");
            c->IASetInputLayout(fig->layout);
            c->VSSetShader(g_nebelFigurVs, nullptr, 0);
            c->VSSetConstantBuffers(2, 1, &g_cbFigur);
            c->RSSetState(holeRaster(kNichts));
            figurGebunden = true;
        }
        D3D11_MAPPED_SUBRESOURCE m{};
        if (FAILED(c->Map(g_cbFigur, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            continue;
        }
        auto* fk = static_cast<float*>(m.pData);
        packeKnochen(f.knochen, fk);
        std::memcpy(fk + static_cast<std::size_t>(kMaxKnochen) * 12U, f.welt, 16U * sizeof(float));
        float* l = fk + static_cast<std::size_t>(kMaxKnochen) * 12U + 16U;
        for (int k = 0; k < 12; ++k) { l[k] = 0.0F; }
        c->Unmap(g_cbFigur, 0);
        // NEBEL2 Punkt B: im globalen Nebel mit r_drawfog 2 der GL-Nebel (Dichte logtestExp2 / depthForOpaque)
        const float figurGl = (f.nebel == ohneGlobal) ? kLogtestExp2 / nebel[static_cast<std::size_t>(f.nebel)].tiefe : 0.0F;
        if (!packeNebel(c, nebel[static_cast<std::size_t>(f.nebel)],
                        augeT[static_cast<std::size_t>(f.nebel)], 0.0F, figurGl, g_nebelStufen != nullptr ? g_nebelStufen->rangedFog : 0.0F,
                        g_nebelStufen != nullptr ? g_nebelStufen->distanceCull : 12000.0F)) {
            continue;
        }
        const UINT schritt = sizeof(SkinVertex);
        const UINT versatz = 0;
        c->IASetVertexBuffers(0, 1, &fp->vb, &schritt, &versatz);
        c->IASetIndexBuffer(fp->ib, DXGI_FORMAT_R32_UINT, 0);
        for (const FigurTeil& t : fp->teile) {
            if (t.kappe && !f.kappen) {
                continue;
            }
            ID3D11ShaderResourceView* bild = holeFigurBild(f.textures, t.surface);
            if (bild == nullptr) {
                continue;
            }
            if (f.textures != nullptr && t.surface < f.textures->bySurface.size()) {
                const BatchState fbs = batchStateFor(f.textures->bySurface[t.surface], 0.0F);
                if (pipelineFor(fbs, false, false, false).blend != Blend::Opaque) {
                    continue;
                }
            }
            ID3D11ShaderResourceView* srvs[1] = {bild};
            c->PSSetShaderResources(0, 1, srvs);
            c->DrawIndexed(t.numIndexes, t.firstIndex, 0);
            ++abgesetzt;
        }
    }
    ID3D11ShaderResourceView* nichts[1] = {nullptr};
    c->PSSetShaderResources(0, 1, nichts);
    return abgesetzt;
}

// --- Die Klingen der Lichtschwerter -------------------------------------
namespace {
struct KlingenEcke {
    float pos[3];
    float uv[2];
    float farbe[4];
};
ID3DBlob* uebersetze(const std::string& src, const char* profil, const char* name,
                     std::string* fehler) {
    ID3DBlob* blob = nullptr;
    ID3DBlob* err = nullptr;
    if (FAILED(d3dUebersetzen(src.data(), src.size(), name, nullptr, nullptr, "main",
                          profil, uebersetzFahnen(), 0, &blob, &err))) {
        if (fehler != nullptr) {
            *fehler = std::string(name) + ": " +
                      ((err != nullptr) ? static_cast<const char*>(err->GetBufferPointer())
                                        : "nicht uebersetzbar");
        }
        if (err != nullptr) { err->Release(); }
        return nullptr;
    }
    if (err != nullptr) { err->Release(); }
    return blob;
}
}  // namespace

ShaderPaar* holeKlingeShader(std::string* fehler) {
    if (g_klingeShader.vs != nullptr) {
        return &g_klingeShader;
    }
    if (g_klingeShaderVersucht) {
        if (fehler != nullptr) { *fehler = "Klingen-Shader nicht uebersetzbar"; }
        return nullptr;
    }
    g_klingeShaderVersucht = true;
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return nullptr;
    }
    ID3DBlob* vs = uebersetze(klingeVertexShaderHlsl(), "vs_4_0", "klinge", fehler);
    if (vs == nullptr) {
        return nullptr;
    }
    ID3DBlob* ps = uebersetze(klingePixelShaderHlsl(), "ps_4_0", "klinge", fehler);
    if (ps == nullptr) {
        vs->Release();
        return nullptr;
    }
    d->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr,
                          &g_klingeShader.vs);
    d->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr,
                         &g_klingeShader.ps);
    const D3D11_INPUT_ELEMENT_DESC ein[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    d->CreateInputLayout(ein, static_cast<UINT>(std::size(ein)), vs->GetBufferPointer(),
                         vs->GetBufferSize(), &g_klingeShader.layout);
    vs->Release();
    ps->Release();
    if (g_klingeShader.vs == nullptr || g_klingeShader.ps == nullptr ||
        g_klingeShader.layout == nullptr) {
        if (fehler != nullptr) { *fehler = "Klingen-Shader unvollstaendig"; }
        return nullptr;
    }
    return &g_klingeShader;
}

// rc602 kartenpruefung: das Ziel waehlbar (Bild oder Gluehpuffer).
int zeichneKlingenIn(const std::vector<KlingenQuad>& quads, const float* viewProj,
                     std::string* fehler, ID3D11RenderTargetView* ziel);
int zeichneKlingen(const std::vector<KlingenQuad>& quads, const float* viewProj,
                   std::string* fehler) {
    return zeichneKlingenIn(quads, viewProj, fehler, g_zielRtv);
}
// M3: Mischung fuer Klingen mit blendFunc blend; menue = ins Menue-Ziel (mit Alpha)
ID3D11BlendState* g_klingenMischung[2] = {nullptr, nullptr};
ID3D11BlendState* holeKlingenMischung(ID3D11Device* d, bool menue) {
    ID3D11BlendState*& bs = g_klingenMischung[menue ? 1 : 0];
    if (bs != nullptr || d == nullptr) { return bs; }
    D3D11_BLEND_DESC bd{};
    D3D11_RENDER_TARGET_BLEND_DESC& rt = bd.RenderTarget[0];
    rt.BlendEnable = TRUE;
    rt.SrcBlend = D3D11_BLEND_SRC_ALPHA;
    rt.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    rt.BlendOp = D3D11_BLEND_OP_ADD;
    rt.SrcBlendAlpha = D3D11_BLEND_ONE;
    rt.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    rt.RenderTargetWriteMask = menue ? D3D11_COLOR_WRITE_ENABLE_ALL
                                     : (D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE);
    if (FAILED(d->CreateBlendState(&bd, &bs))) { bs = nullptr; }
    return bs;
}

int zeichneKlingenIn(const std::vector<KlingenQuad>& quads, const float* viewProj,
                     std::string* fehler, ID3D11RenderTargetView* ziel) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (quads.empty()) {
        return 0;
    }
    ID3D11DepthStencilView* const tiefe = g_menueZielAktiv ? g_menueTiefe.dsv : g_tiefeDsv;
    if (d == nullptr || c == nullptr || viewProj == nullptr || (g_zielRtv == nullptr && !g_menueZielAktiv) ||
        tiefe == nullptr || g_cbBild == nullptr) {
        if (fehler != nullptr) { *fehler = "Klingen: kein Ziel"; }
        return 0;
    }
    setzeSchritt("Klingen");
    ShaderPaar* sp = holeKlingeShader(fehler);
    if (sp == nullptr) {
        return 0;
    }
    // Sechs Ecken je Band (zwei Dreiecke: 0-1-2 und 0-2-3), die Textur QUER
    // ueber die Klinge wie im Rasterer.
    std::vector<KlingenEcke> ecken;
    ecken.reserve(quads.size() * 6U);
    const float uu[4] = {0.0F, 1.0F, 1.0F, 0.0F};
    const float vv[4] = {0.0F, 0.0F, 1.0F, 1.0F};
    const int folge[6] = {0, 1, 2, 0, 2, 3};
    for (const KlingenQuad& q : quads) {
        const bool mitBild = holeTexBild(q.tex) != nullptr;
        for (const int e : folge) {
            KlingenEcke k{};
            for (int a = 0; a < 3; ++a) { k.pos[a] = q.ecke[e][a]; }
            k.uv[0] = uu[e];
            k.uv[1] = vv[e];
            for (int a = 0; a < 3; ++a) { k.farbe[a] = q.farbe[a] / 255.0F; }
            k.farbe[3] = mitBild ? 1.0F : 0.0F;
            if (q.mischung == 1 && mitBild) {
                // M3 a >= 4: Bild x Farbe, Alpha des Bildes x (a - 4) - blendFunc blend
                k.farbe[3] = 4.0F + std::clamp(q.staerke, 0.0F, 1.0F);
            } else if (q.spur) {
                // a >= 2: Bild x Farbe x (a - 2) - siehe klingePixelShaderHlsl.
                if (mitBild) {
                    k.farbe[3] = 2.0F + std::clamp(q.staerke, 0.0F, 1.0F);
                } else {
                    for (int a = 0; a < 3; ++a) { k.farbe[a] *= std::clamp(q.staerke, 0.0F, 1.0F) * 0.5F; }
                }
            }
            ecken.push_back(k);
        }
    }
    if (g_klingeVb == nullptr || g_klingeVbEcken < ecken.size()) {
        if (g_klingeVb != nullptr) { g_klingeVb->Release(); g_klingeVb = nullptr; }
        D3D11_BUFFER_DESC bd{};
        g_klingeVbEcken = std::max<std::size_t>(ecken.size() * 2U, 96U);
        bd.ByteWidth = static_cast<UINT>(g_klingeVbEcken * sizeof(KlingenEcke));
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(d->CreateBuffer(&bd, nullptr, &g_klingeVb))) {
            g_klingeVbEcken = 0;
            if (fehler != nullptr) { *fehler = "Klingen-Eckenpuffer nicht anlegbar"; }
            return 0;
        }
    }
    {
        D3D11_MAPPED_SUBRESOURCE m{};
        if (FAILED(c->Map(g_klingeVb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            return 0;
        }
        std::memcpy(m.pData, ecken.data(), ecken.size() * sizeof(KlingenEcke));
        c->Unmap(g_klingeVb, 0);
    }
    // Die reine Kameramatrix - nach den Movern steht dort Kamera x Mover.
    std::memcpy(g_bildDaten, viewProj, 16U * sizeof(float));
    {
        D3D11_MAPPED_SUBRESOURCE mb{};
        if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &mb))) {
            std::memcpy(mb.pData, g_bildDaten, sizeof(g_bildDaten));
            c->Unmap(g_cbBild, 0);
        }
    }
    ::bhed::render::zielSetzen(c, 1, &ziel, tiefe);
    g_zielVeraendert = true;
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_menueZielAktiv ? g_menueW : g_zielW);
    vp.Height = static_cast<float>(g_menueZielAktiv ? g_menueH : g_zielH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    const UINT schritt = sizeof(KlingenEcke);
    const UINT versatz = 0;
    c->IASetVertexBuffers(0, 1, &g_klingeVb, &schritt, &versatz);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->IASetInputLayout(sp->layout);
    c->VSSetShader(sp->vs, nullptr, 0);
    c->PSSetShader(sp->ps, nullptr, 0);
    c->VSSetConstantBuffers(0, 1, &g_cbBild);
    c->PSSetSamplers(0, 1, (g_samplerRand != nullptr) ? &g_samplerRand : &g_sampler);
    // Additiv (blendFunc GL_ONE GL_ONE in shaders/sabers.shader), die Tiefe
    // TESTEN, nicht schreiben - ein Leuchten verdeckt nichts.
    ID3D11BlendState* bs = holeBlend(Blend::Add);
    if (bs != nullptr) {
        const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
        c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
    }
    PipelineState p;
    p.blend = Blend::Add;
    p.depthWrite = false;
    ID3D11DepthStencilState* ds = holeTiefe(p);
    if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
    ID3D11RasterizerState* rs = holeRaster(kCullNone);
    if (rs != nullptr) { c->RSSetState(rs); }
    // Aufeinanderfolgende Vierecke mit demselben Bild in EINEM Aufruf - die
    // Reihenfolge bleibt, also auch das Bild. Bei Schnee und Regen waren es
    // sonst Hunderte bis Tausende Aufrufe je Bild (Code-Pruefung rc592).
    // M3: blendFunc blend (schwarze Klingen) - Farbe SRC_ALPHA/INV_SRC_ALPHA; im Menue-Ziel
    // auch das Alpha (ONE/INV_SRC_ALPHA), damit das Auflegen vormultipliziert abdeckt
    ID3D11BlendState* bsMisch = holeKlingenMischung(d, g_menueZielAktiv);
    int n = 0;
    std::size_t lauf = 0;
    ID3D11ShaderResourceView* laufBild = nullptr;
    int laufMischung = 0;
    for (std::size_t i = 0; i <= quads.size(); ++i) {
        ID3D11ShaderResourceView* bild = (i < quads.size()) ? holeTexBild(quads[i].tex) : nullptr;
        const int mischung = (i < quads.size()) ? quads[i].mischung : 0;
        if (i == quads.size() || (i > lauf && (bild != laufBild || mischung != laufMischung))) {
            if (i > lauf) {
                ID3D11BlendState* b = laufMischung == 1 ? bsMisch : bs;
                if (b != nullptr) {
                    const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
                    c->OMSetBlendState(b, faktor, 0xFFFFFFFFU);
                }
                c->PSSetShaderResources(0, 1, &laufBild);
                c->Draw(static_cast<UINT>((i - lauf) * 6U), static_cast<UINT>(lauf * 6U));
                n += static_cast<int>(i - lauf);
            }
            lauf = i;
        }
        laufBild = bild;
        laufMischung = mischung;
    }
    ID3D11ShaderResourceView* nichts = nullptr;
    c->PSSetShaderResources(0, 1, &nichts);
    return n;
}

#include "gpumap_brechung.inc"   // KAMPF a3b: die Brechung des Machtstosses

// --- Das Modellfenster ---------------------------------------------------
namespace {
// modell1: fertige Zeitmarken des Modellfensters abholen (g_modellMess).
void holeModellMessung() {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr) { return; }
    for (ModellMessSatz& m : g_modellMess) {
        if (!m.offen) { continue; }
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj{};
        if (c->GetData(m.takt, &dj, sizeof(dj), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) { continue; }
        UINT64 a = 0;
        UINT64 e = 0;
        if (c->GetData(m.anfang, &a, sizeof(a), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK ||
            c->GetData(m.ende, &e, sizeof(e), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) {
            continue;
        }
        m.offen = false;
        if (dj.Disjoint == 0 && dj.Frequency != 0 && e >= a) {
            g_modellGpuMs = static_cast<float>(static_cast<double>(e - a) * 1000.0 / static_cast<double>(dj.Frequency));
        }
    }
}

// Den naechsten Satz beginnen; nullptr, wenn er noch aussteht oder das Geraet
// keine Zeitmarken kennt.
ModellMessSatz* beginneModellMessung() {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr) { return nullptr; }
    holeModellMessung();
    ModellMessSatz& m = g_modellMess[g_modellMessJetzt];
    if (m.offen) { return nullptr; }
    if (m.takt == nullptr) {
        D3D11_QUERY_DESC qd{};
        qd.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
        if (FAILED(d->CreateQuery(&qd, &m.takt))) { return nullptr; }
        qd.Query = D3D11_QUERY_TIMESTAMP;
        if (FAILED(d->CreateQuery(&qd, &m.anfang)) || FAILED(d->CreateQuery(&qd, &m.ende))) { return nullptr; }
    }
    if (m.anfang == nullptr || m.ende == nullptr) { return nullptr; }
    g_modellMessJetzt = (g_modellMessJetzt + 1U) % g_modellMess.size();
    c->Begin(m.takt);
    c->End(m.anfang);
    return &m;
}

void beendeModellMessung(ModellMessSatz* m) {
    ID3D11DeviceContext* c = ctx();
    if (m == nullptr || c == nullptr) { return; }
    c->End(m->ende);
    c->End(m->takt);
    m->offen = true;
}
}  // namespace

float modellGpuMs() {
    holeModellMessung();
    return g_modellGpuMs;
}

bool bereiteModellZiel(int breite, int hoehe) {
    ID3D11Device* d = dev();
    if (d == nullptr || breite <= 0 || hoehe <= 0) {
        return false;
    }
    if (g_modellRtv != nullptr && g_modellW == breite && g_modellH == hoehe) {
        return true;
    }
    if (g_modellSrv != nullptr) { g_modellSrv->Release(); g_modellSrv = nullptr; }
    if (g_modellRtv != nullptr) { g_modellRtv->Release(); g_modellRtv = nullptr; }
    if (g_modellTex != nullptr) { g_modellTex->Release(); g_modellTex = nullptr; }
    if (g_modellDsv != nullptr) { g_modellDsv->Release(); g_modellDsv = nullptr; }
    if (g_modellTiefeTex != nullptr) { g_modellTiefeTex->Release(); g_modellTiefeTex = nullptr; }
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(breite);
    td.Height = static_cast<UINT>(hoehe);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(d->CreateTexture2D(&td, nullptr, &g_modellTex)) ||
        FAILED(d->CreateRenderTargetView(g_modellTex, nullptr, &g_modellRtv)) ||
        FAILED(::bhed::render::sichtAnlegen(d, g_modellTex, nullptr, &g_modellSrv))) {
        gibModellFrei();
        return false;
    }
    D3D11_TEXTURE2D_DESC dd = td;
    dd.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dd.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    if (FAILED(d->CreateTexture2D(&dd, nullptr, &g_modellTiefeTex)) ||
        FAILED(d->CreateDepthStencilView(g_modellTiefeTex, nullptr, &g_modellDsv))) {
        gibModellFrei();
        return false;
    }
    g_modellW = breite;
    g_modellH = hoehe;
    return true;
}

void* modellZielTextur() { return g_modellSrv; }

void modellZielWaehlen(int nr) {
    if (nr < 0 || nr >= kModellZiele || nr == g_modellAktiv) { return; }
    ModellZielSatz& alt = g_modellSaetze[static_cast<std::size_t>(g_modellAktiv)];
    alt = ModellZielSatz{g_modellTex, g_modellRtv, g_modellSrv, g_modellTiefeTex, g_modellDsv, g_modellW, g_modellH};
    ModellZielSatz& neu = g_modellSaetze[static_cast<std::size_t>(nr)];
    g_modellTex = neu.tex;
    g_modellRtv = neu.rtv;
    g_modellSrv = neu.srv;
    g_modellTiefeTex = neu.tiefeTex;
    g_modellDsv = neu.dsv;
    g_modellW = neu.w;
    g_modellH = neu.h;
    neu = ModellZielSatz{};   // gehoert jetzt den Feldern oben
    g_modellAktiv = nr;
}

bool zeichneUeberlagerung(ImDrawList* liste) {
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr || g_modellRtv == nullptr || liste == nullptr) { return false; }
    ImDrawData dd;
    dd.Valid = true;
    dd.DisplayPos = ImVec2{0.0F, 0.0F};
    dd.DisplaySize = ImVec2{static_cast<float>(g_modellW), static_cast<float>(g_modellH)};
    dd.FramebufferScale = ImVec2{1.0F, 1.0F};
    dd.OwnerViewport = ImGui::GetMainViewport();
    dd.AddDrawList(liste);
    // D3D12 Stufe 1: unter Direct3D 12 zeichnet die Oberflaeche mit imgui_impl_dx12 - dieselbe Liste in dieselbe Textur.
    if (::bhed::render::current() == ::bhed::render::Backend::Direct3D12) {
        ::bhed::render::bemaltMerken(g_modellTex);
        return ::bhed::render::zeichneInD3d11Ziel(g_modellTex, &dd);
    }
    ::bhed::render::zielSetzen(c, 1, &g_modellRtv, nullptr);
    ImGui_ImplDX11_RenderDrawData(&dd);
    return true;
}

bool leseModellZiel(std::vector<std::uint8_t>& rgba, int& breite, int& hoehe) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || g_modellTex == nullptr) { return false; }
    D3D11_TEXTURE2D_DESC td{};
    g_modellTex->GetDesc(&td);
    D3D11_TEXTURE2D_DESC ld = td;
    ld.Usage = D3D11_USAGE_STAGING;
    ld.BindFlags = 0;
    ld.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ld.MiscFlags = 0;
    ID3D11Texture2D* lesen = nullptr;
    if (FAILED(d->CreateTexture2D(&ld, nullptr, &lesen)) || lesen == nullptr) { return false; }
    ::bhed::render::kopieren(c, lesen, g_modellTex);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(lesen, 0, D3D11_MAP_READ, 0, &m))) {
        lesen->Release();
        return false;
    }
    breite = static_cast<int>(td.Width);
    hoehe = static_cast<int>(td.Height);
    const std::size_t zeile = static_cast<std::size_t>(breite) * 4U;
    rgba.resize(zeile * static_cast<std::size_t>(hoehe));
    for (int y = 0; y < hoehe; ++y) {
        std::memcpy(rgba.data() + static_cast<std::size_t>(y) * zeile,
                    static_cast<const unsigned char*>(m.pData) + static_cast<std::size_t>(y) * m.RowPitch, zeile);
    }
    c->Unmap(lesen, 0);
    lesen->Release();
    return true;
}

// Die Grundausstattung, falls noch keine Karte gezeichnet wurde: die beiden
// Konstantenpuffer und der Sampler entstehen sonst erst dort (Modellfenster,
// Menue-Figuren).
bool figurGrundausstattung(ID3D11Device* d, std::string* fehler) {
    auto legeCb = [&](ID3D11Buffer** ziel, UINT bytes) {
        if (*ziel != nullptr) { return true; }
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = (bytes + 15U) & ~15U;
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        return SUCCEEDED(d->CreateBuffer(&bd, nullptr, ziel));
    };
    if (!legeCb(&g_cbBild, 44U * 4U) ||
        !legeCb(&g_cbStapel, static_cast<UINT>(kKonstFloats) * 4U)) {
        if (fehler != nullptr) { *fehler = "Konstantenpuffer nicht anlegbar"; }
        return false;
    }
    if (g_sampler == nullptr) {
        D3D11_SAMPLER_DESC sd{};
        // r_ext_texture_filter_anisotropic 16 (Vorgabe in OpenJK und Movie Duels, "16 of 16" im Protokoll).
        sd.Filter = D3D11_FILTER_ANISOTROPIC;
        sd.MaxAnisotropy = 16;
        sd.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        d->CreateSamplerState(&sd, &g_sampler);
    }
    if (!g_bildDatenDa) {
        for (float& f : g_bildDaten) { f = 0.0F; }
        g_bildDaten[20] = 1.0F;   // gHelligkeit - fuer kRohEcke ohne Belang
        g_bildDatenDa = true;
    }
    return true;
}

int zeichneModellAnsicht(const GlmModel& model, const ModelTextures* textures,
                         const std::vector<BoneMatrix>& knochen,
                         const float* viewProj, bool kappen, std::string* fehler) {
    return zeichneModellAnsicht(model, textures, knochen, viewProj, kappen, fehler, ModellAnsichtArt{}, {});
}

namespace {
// Stufe 3: Shader und Zustaende der Ghosts/Silhouette, einmal angelegt.
bool geistAnlegen(ID3D11Device* d) {
    if (g_geistVersucht) {
        return g_geistPs != nullptr && g_cbGeist != nullptr && g_geistOhneFarbe != nullptr && g_dsGeistTiefe != nullptr && g_dsGeistGleich != nullptr;
    }
    g_geistVersucht = true;
    const std::string ps = R"(
cbuffer Geist : register(b7) { float4 gGeist; };
Texture2D    gBild    : register(t0);
SamplerState gSampler : register(s0);
struct VSOut {
    float4 pos    : SV_POSITION;
    float2 uv     : TEXCOORD0;
    float2 uvLm   : TEXCOORD1;
    float4 farbe  : COLOR0;
};
float4 main(VSOut ein) : SV_TARGET {
    if (gBild.Sample(gSampler, ein.uv).a < 0.5) { discard; }
    return gGeist;
}
)";
    ID3DBlob* b = nullptr;
    ID3DBlob* err = nullptr;
    if (SUCCEEDED(d3dUebersetzen(ps.data(), ps.size(), "geist", nullptr, nullptr, "main", "ps_4_0", uebersetzFahnen(), 0, &b, &err))) {
        d->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &g_geistPs);
        b->Release();
    }
    if (err != nullptr) {
        diag::detail(std::string("Ghost: ") + static_cast<const char*>(err->GetBufferPointer()));
        err->Release();
    }
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = 16;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    d->CreateBuffer(&bd, nullptr, &g_cbGeist);
    D3D11_BLEND_DESC bl{};
    bl.RenderTarget[0].BlendEnable = FALSE;
    bl.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    bl.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO;
    bl.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bl.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bl.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    bl.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bl.RenderTarget[0].RenderTargetWriteMask = 0;   // nur die Tiefe
    d->CreateBlendState(&bl, &g_geistOhneFarbe);
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthEnable = TRUE;
    dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    dd.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    d->CreateDepthStencilState(&dd, &g_dsGeistTiefe);
    dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc = D3D11_COMPARISON_EQUAL;
    dd.StencilEnable = TRUE;
    dd.StencilReadMask = 0xFF;
    dd.StencilWriteMask = 0xFF;
    dd.FrontFace.StencilFunc = D3D11_COMPARISON_NOT_EQUAL;
    dd.FrontFace.StencilPassOp = D3D11_STENCIL_OP_REPLACE;
    dd.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
    dd.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
    dd.BackFace = dd.FrontFace;
    d->CreateDepthStencilState(&dd, &g_dsGeistGleich);
    return g_geistPs != nullptr && g_cbGeist != nullptr && g_geistOhneFarbe != nullptr && g_dsGeistTiefe != nullptr && g_dsGeistGleich != nullptr;
}

void geistFarbe(ID3D11DeviceContext* c, const float farbe[4], int modus) {
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(c->Map(g_cbGeist, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        std::memcpy(m.pData, farbe, 4U * sizeof(float));
        c->Unmap(g_cbGeist, 0);
    }
    g_geistModus = modus;
}

void gibGeistFrei() {
    for (IUnknown** p : {reinterpret_cast<IUnknown**>(&g_geistPs), reinterpret_cast<IUnknown**>(&g_cbGeist), reinterpret_cast<IUnknown**>(&g_geistOhneFarbe),
                         reinterpret_cast<IUnknown**>(&g_dsGeistTiefe), reinterpret_cast<IUnknown**>(&g_dsGeistGleich)}) {
        if (*p != nullptr) {
            (*p)->Release();
            *p = nullptr;
        }
    }
    g_geistVersucht = false;
    g_geistModus = 0;
}

// MBRASTER: das Bodenraster (ModellRaster) - Shader, Konstanten und Zustaende, einmal angelegt.
ID3D11VertexShader* g_rasterVs = nullptr;
ID3D11PixelShader* g_rasterPs = nullptr;
ID3D11Buffer* g_cbRaster = nullptr;
ID3D11BlendState* g_rasterMischen = nullptr;          // mit Alpha, nur RGB (das Ziel behaelt Alpha 1)
ID3D11DepthStencilState* g_dsRasterTiefe = nullptr;   // nach der Figur: LESS_EQUAL, schreibt nicht
ID3D11DepthStencilState* g_dsRasterHinten = nullptr;  // feste Orthoansicht: ohne Tiefentest, die Figur kommt danach
ID3D11RasterizerState* g_rsRaster = nullptr;
bool g_rasterVersucht = false;

// JeRaster (b8) in modellRasterVertexShaderHlsl/modellRasterPixelShaderHlsl
struct RasterKonstanten {
    float vp[16];
    float u[4];
    float v[4];
    float mitte[4];
    float ursprung[4];
    float kamera[4];
    float rechts[4];
    float normale[4];
    float rueck[4];
    float stufen[8];
    float neben[4];
    float haupt[4];
    float achseU[4];
    float achseV[4];
};
static_assert(sizeof(RasterKonstanten) % 16 == 0, "Konstantenpuffer in 16-Byte-Schritten");

bool rasterAnlegen(ID3D11Device* d, std::string* fehler) {
    if (g_rasterVersucht) {
        return g_rasterVs != nullptr && g_rasterPs != nullptr && g_cbRaster != nullptr && g_rasterMischen != nullptr && g_dsRasterTiefe != nullptr &&
               g_dsRasterHinten != nullptr && g_rsRaster != nullptr;
    }
    g_rasterVersucht = true;
    ID3DBlob* vs = uebersetze(modellRasterVertexShaderHlsl(), "vs_4_0", "modellraster", fehler);
    ID3DBlob* ps = uebersetze(modellRasterPixelShaderHlsl(), "ps_4_0", "modellraster", fehler);
    if (vs != nullptr) {
        d->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &g_rasterVs);
        vs->Release();
    }
    if (ps != nullptr) {
        d->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &g_rasterPs);
        ps->Release();
    }
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(RasterKonstanten);
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    d->CreateBuffer(&bd, nullptr, &g_cbRaster);
    D3D11_BLEND_DESC bl{};
    bl.RenderTarget[0].BlendEnable = TRUE;
    bl.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bl.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bl.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bl.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bl.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    bl.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bl.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    d->CreateBlendState(&bl, &g_rasterMischen);
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthEnable = TRUE;
    dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    d->CreateDepthStencilState(&dd, &g_dsRasterTiefe);
    dd.DepthEnable = FALSE;
    d->CreateDepthStencilState(&dd, &g_dsRasterHinten);
    // Auf dem grauen Boden (dieselbe Ebene) liegt das Raster um wenige Schritte der Tiefe naeher (D24: 16 / 2^24) und um die
    // Neigung eines Bildpunkts - so gewinnt es dort ohne Flimmern, und die Figur verdeckt es weiter (bei 100 Einheiten
    // Abstand 0,01 Einheiten).
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthBias = -16;
    rd.SlopeScaledDepthBias = -1.0F;
    rd.DepthClipEnable = TRUE;
    d->CreateRasterizerState(&rd, &g_rsRaster);
    return g_rasterVs != nullptr && g_rasterPs != nullptr && g_cbRaster != nullptr && g_rasterMischen != nullptr && g_dsRasterTiefe != nullptr &&
           g_dsRasterHinten != nullptr && g_rsRaster != nullptr;
}

int zeichneRaster(ID3D11DeviceContext* c, const ModellRaster& r, const float* viewProj) {
    RasterKonstanten k{};
    std::memcpy(k.vp, viewProj, sizeof k.vp);
    const auto vier = [](float* ziel, const float* q, float w) {
        ziel[0] = q[0];
        ziel[1] = q[1];
        ziel[2] = q[2];
        ziel[3] = w;
    };
    vier(k.u, r.u, r.halb);
    vier(k.v, r.v, r.blender ? 1.0F : 0.0F);
    vier(k.mitte, r.mitte, r.gitter ? 1.0F : 0.0F);
    vier(k.ursprung, r.ursprung, r.ausdehnung);
    vier(k.kamera, r.kamera, r.perspektive ? 1.0F : 0.0F);
    vier(k.rechts, r.rechts, r.fern);
    vier(k.normale, r.normale, 0.0F);
    vier(k.rueck, r.rueck, r.ebeneXY ? 1.0F : 0.0F);
    std::memcpy(k.stufen, r.stufen, sizeof k.stufen);
    std::memcpy(k.neben, r.neben, sizeof k.neben);
    std::memcpy(k.haupt, r.haupt, sizeof k.haupt);
    std::memcpy(k.achseU, r.achseU, sizeof k.achseU);
    std::memcpy(k.achseV, r.achseV, sizeof k.achseV);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g_cbRaster, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return 0; }
    std::memcpy(m.pData, &k, sizeof k);
    c->Unmap(g_cbRaster, 0);
    c->IASetInputLayout(nullptr);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(g_rasterVs, nullptr, 0);
    c->GSSetShader(nullptr, nullptr, 0);
    c->PSSetShader(g_rasterPs, nullptr, 0);
    c->VSSetConstantBuffers(8, 1, &g_cbRaster);
    c->PSSetConstantBuffers(8, 1, &g_cbRaster);
    const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
    c->OMSetBlendState(g_rasterMischen, faktor, 0xFFFFFFFFU);
    c->OMSetDepthStencilState(r.hinten ? g_dsRasterHinten : g_dsRasterTiefe, 0);
    c->RSSetState(g_rsRaster);
    c->Draw(8U * 8U * 6U, 0);
    return 1;
}

void gibRasterFrei() {
    for (IUnknown** p : {reinterpret_cast<IUnknown**>(&g_rasterVs), reinterpret_cast<IUnknown**>(&g_rasterPs), reinterpret_cast<IUnknown**>(&g_cbRaster),
                         reinterpret_cast<IUnknown**>(&g_rasterMischen), reinterpret_cast<IUnknown**>(&g_dsRasterTiefe),
                         reinterpret_cast<IUnknown**>(&g_dsRasterHinten), reinterpret_cast<IUnknown**>(&g_rsRaster)}) {
        if (*p != nullptr) {
            (*p)->Release();
            *p = nullptr;
        }
    }
    g_rasterVersucht = false;
}

#include "gpumap_formen.inc"   // AP13K: Formen (Knochen, Griffe) und Durchsicht
}  // namespace

int zeichneModellAnsicht(const GlmModel& model, const ModelTextures* textures, const std::vector<BoneMatrix>& knochen,
                         const float* viewProj, bool kappen, std::string* fehler, const ModellAnsichtArt& art,
                         const std::vector<ModellZusatz>& zusatz) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || g_modellRtv == nullptr || g_modellDsv == nullptr ||
        viewProj == nullptr) {
        if (fehler != nullptr) { *fehler = "Modellfenster: kein Ziel"; }
        return 0;
    }
    setzeSchritt("Modellfenster");
    if (!figurGrundausstattung(d, fehler)) { return 0; }
    ModellMessSatz* messung = beginneModellMessung();
    ::bhed::render::zielSetzen(c, 1, &g_modellRtv, g_modellDsv);
    // Auch das Bild loeschen, mit Alpha 1: die Mischzustaende schreiben nur
    // RGB (sonst schien bei den Hologrammen der Fensterhintergrund durch),
    // und ein nie geloeschtes Ziel bliebe mit Alpha 0 unsichtbar - genau so
    // war es beim ersten Versuch, das Modellfenster blieb leer.
    {
        const float grau[4] = {45.0F / 255.0F, 45.0F / 255.0F, 45.0F / 255.0F, 1.0F};
        // mb1a2: ein einfarbiger Hintergrund wie ModView (glClearColor(1/(256/_R), ...)) statt des Verlaufs
        const float farbe[4] = {static_cast<float>((art.hintergrund >> 16) & 0xFF) / 256.0F, static_cast<float>((art.hintergrund >> 8) & 0xFF) / 256.0F,
                                static_cast<float>(art.hintergrund & 0xFF) / 256.0F, 1.0F};
        ::bhed::render::leeren(c, g_modellRtv, art.hintergrund >= 0 ? farbe : grau);
    }
    c->ClearDepthStencilView(g_modellDsv, D3D11_CLEAR_DEPTH, 1.0F, 0);
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_modellW);
    vp.Height = static_cast<float>(g_modellH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    // --- Der Hintergrund ---------------------------------------------------
    if (g_modellHgVs == nullptr && g_modellHgPs == nullptr && !g_modellHgVersucht) {
        g_modellHgVersucht = true;
        ID3DBlob* vs = uebersetze(vollbildVertexShaderHlsl(), "vs_4_0", "modellhg", fehler);
        ID3DBlob* ps = uebersetze(modellHintergrundPixelShaderHlsl(), "ps_4_0", "modellhg", fehler);
        if (vs != nullptr && ps != nullptr) {
            d->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr,
                                  &g_modellHgVs);
            d->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr,
                                 &g_modellHgPs);
        }
        if (vs != nullptr) { vs->Release(); }
        if (ps != nullptr) { ps->Release(); }
    }
    if (g_modellHgVs != nullptr && g_modellHgPs != nullptr && art.hintergrund < 0) {
        c->IASetInputLayout(nullptr);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->VSSetShader(g_modellHgVs, nullptr, 0);
        c->PSSetShader(g_modellHgPs, nullptr, 0);
        ID3D11BlendState* bs = holeBlend(Blend::Opaque);
        if (bs != nullptr) {
            const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
            c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
        }
        PipelineState p;
        p.depthWrite = false;
        p.depthTestOff = true;
        ID3D11DepthStencilState* ds = holeTiefe(p);
        if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
        ID3D11RasterizerState* rs = holeRaster(kCullNone);
        if (rs != nullptr) { c->RSSetState(rs); }
        c->Draw(3, 0);
    }
    // Die Tiefe ERST JETZT loeschen: ein deckender Zustand schreibt immer
    // Tiefe (holeTiefe, wie die Engine), und das Vollbilddreieck liegt bei
    // z = 0. Vorher geloescht, stand danach ueberall 0 in der Tiefe, und
    // die Figur fiel an jedem Bildpunkt durch den Tiefentest - das
    // Modellfenster blieb leer.
    c->ClearDepthStencilView(g_modellDsv, D3D11_CLEAR_DEPTH, 1.0F, 0);
    // --- Das Modell, am Ursprung ------------------------------------------
    const float einheit[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    // mb1a1: Drahtgitter (F3) und beidseitig ueber den Rasterzustand, die Kanten
    // (F4) als zweiter Durchgang ohne Bild, zur Kamera gezogen.
    g_modellRaster = (art.drahtgitter ? kRasterDraht : 0U) | (art.zweiseitig ? kRasterBeidseitig : 0U);
    // Stufe 3: zuerst der Boden, dann die Ghosts, dann - nach dem Loeschen der Tiefe - die Figur deckend obenauf: die aktuelle
    // Pose bleibt ganz sichtbar, die Ghosts zeigen sich daneben (mb4_hb_de: ueber der Figur gezeichnet faerbten sie sie ganz ein).
    const bool silhouette = art.silhouette[3] > 0.0F && geistAnlegen(d);
    const std::uint32_t raster = g_modellRaster;
    // AP5: Alpha und Texturfilter wie ModView, nur fuer dieses Bild
    if (art.punktFilter && g_samplerPunkt == nullptr) {
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sd.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
        sd.MaxLOD = 0.0F;   // ModView: GL_NEAREST ohne Mipmaps
        d->CreateSamplerState(&sd, &g_samplerPunkt);
    }
    g_modellPunkt = art.punktFilter;
    g_modellOpak = art.opak;
    int n = 0;
    for (const ModellZusatz& z : zusatz) {
        if (!z.figur && z.modell != nullptr) { n += zeichneFigurIn(*z.modell, z.texturen, z.knochen, z.welt, viewProj, fehler, nullptr, false, true); }
    }
    // MBRASTER: in einer festen Orthoansicht liegt das Raster ueber Hintergrund und grauem Boden; Ghosts und Figur kommen darueber
    const bool rasterGeht = !art.raster.empty() && rasterAnlegen(d, fehler);
    for (const ModellRaster& r : art.raster) {
        if (rasterGeht && r.hinten) { n += zeichneRaster(c, r, viewProj); }
    }
    if (!art.geister.empty() && geistAnlegen(d)) {
        c->ClearDepthStencilView(g_modellDsv, D3D11_CLEAR_STENCIL, 1.0F, 0);
        g_modellRaster = art.zweiseitig ? kRasterBeidseitig : 0U;
        for (std::size_t i = 0; i < art.geister.size() && i < 250U; ++i) {
            g_geistNummer = static_cast<UINT>(i + 1U);
            geistFarbe(c, art.geister[i].farbe, 1);
            n += zeichneFigurIn(model, textures, art.geister[i].knochen, einheit, viewProj, fehler, nullptr, kappen, true);
            g_geistModus = 2;
            n += zeichneFigurIn(model, textures, art.geister[i].knochen, einheit, viewProj, fehler, nullptr, kappen, true);
        }
        g_geistModus = 0;
        g_modellRaster = raster;
        c->ClearDepthStencilView(g_modellDsv, D3D11_CLEAR_DEPTH, 1.0F, 0);
    }
    // AP13K: Formen (Knochen, Griffe) und Durchsicht der Figur (gpumap_formen.inc). Mit Durchsicht kommt zuerst, was hinter der
    // Figur liegt - das Raster der freien Ansichten und, wenn sie nicht im Vordergrund liegen, die Formen -, dann die Kopie des
    // Ziels; nur die Figur schreibt danach Tiefe.
    const bool formenGehen = (!art.formen.empty() || art.durchsicht > 0.0F) && formenAnlegen(d, fehler);
    const bool durch = art.durchsicht > 0.0F && formenGehen && durchsichtZiel(d);
    if (durch) {
        for (const ModellRaster& r : art.raster) {
            if (rasterGeht && !r.hinten) { n += zeichneRaster(c, r, viewProj); }
        }
        if (!art.formenVorn) { n += zeichneFormen(d, c, art.formen, FormTiefe::Vorn); }
        ::bhed::render::kopieren(c, g_durchTex, g_modellTex);
        ::bhed::render::zielSetzen(c, 1, &g_modellRtv, g_modellDsv);
        c->ClearDepthStencilView(g_modellDsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0F, 0);   // das Mischen markiert die Figur im Stencil
    }
    if (silhouette) { geistFarbe(c, art.silhouette, 3); }
    n += zeichneFigurIn(model, textures, knochen, einheit, viewProj, fehler, nullptr, kappen, true);
    for (const ModellZusatz& z : zusatz) {
        if (!z.figur || z.modell == nullptr) { continue; }
        g_geistModus = silhouette ? 3 : 0;
        n += zeichneFigurIn(*z.modell, z.texturen, z.knochen, z.welt, viewProj, fehler, nullptr, false, true);
    }
    g_geistModus = 0;
    if (art.kantenUeber && !art.drahtgitter) {
        g_modellRaster = kRasterDraht | kRasterVorzug | (art.zweiseitig ? kRasterBeidseitig : 0U);
        n += zeichneFigurIn(model, nullptr, knochen, einheit, viewProj, fehler, nullptr, kappen, true);
    }
    if (durch) { n += durchsichtMischen(c, art.durchsicht); }   // AP13K: was hinter der Figur lag, scheint durch sie hindurch
    // MBRASTER: Perspektive und freie Orthoansicht - nach der Figur mit Tiefentest, sie verdeckt den Boden (Blender: Floor)
    for (const ModellRaster& r : art.raster) {
        if (rasterGeht && !r.hinten && !durch) { n += zeichneRaster(c, r, viewProj); }
    }
    // AP13K: die Formen - im Vordergrund ohne Tiefentest, sonst verdeckt die Figur sie; mit Durchsicht stehen sie neben der Figur
    // schon im Ziel (vor der Kopie) und kommen nur noch dort dazu, wo sie vor der Figur liegen
    if (formenGehen) { n += zeichneFormen(d, c, art.formen, art.formenVorn ? FormTiefe::Vorn : (durch ? FormTiefe::NurAufFigur : FormTiefe::Verdeckt)); }
    g_modellRaster = 0;
    g_modellPunkt = false;
    g_modellOpak = false;
    beendeModellMessung(messung);
    return n;
}

// --- Menue-Editor M2: die Figuren eines Menues (ITEM_TYPE_MODEL) ----------------
//
// Je Item ein eigenes Ziel (mehrere Modelle in einem Menue), mit
// DURCHSICHTIGEM Grund: das Spiel zeichnet das Modell mit RDF_NOWORLDMODEL
// ueber das Menue. Die Figur selbst geht ueber zeichneFigurIn (Puffer und
// Bilder bleiben wie bei den Kartenfiguren zwischengespeichert, Skinning auf
// der Grafikkarte). Die Mischzustaende der Figur schreiben nur RGB - danach
// setzt ein Vollbilddreieck Alpha 1 ueberall, wo die Tiefe < 1 ist.
namespace {
struct MenueZiel {
    ID3D11Texture2D* tex = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    ID3D11Texture2D* tiefeTex = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    int w = 0, h = 0;
};
std::map<int, MenueZiel> g_menueZiele;
ID3D11VertexShader* g_menueAlphaVs = nullptr;
ID3D11PixelShader* g_menueAlphaPs = nullptr;
ID3D11BlendState* g_menueAlphaMisch = nullptr;
ID3D11DepthStencilState* g_menueAlphaTiefe = nullptr;
bool g_menueAlphaVersucht = false;

void gibMenueZielFrei(MenueZiel& z) {
    if (z.srv != nullptr) { z.srv->Release(); z.srv = nullptr; }
    if (z.rtv != nullptr) { z.rtv->Release(); z.rtv = nullptr; }
    if (z.tex != nullptr) { z.tex->Release(); z.tex = nullptr; }
    if (z.dsv != nullptr) { z.dsv->Release(); z.dsv = nullptr; }
    if (z.tiefeTex != nullptr) { z.tiefeTex->Release(); z.tiefeTex = nullptr; }
    z.w = z.h = 0;
}

void gibMenueZieleFrei() {
    for (auto& [nr, z] : g_menueZiele) {
        (void)nr;
        gibMenueZielFrei(z);
    }
    g_menueZiele.clear();
    if (g_menueAlphaVs != nullptr) { g_menueAlphaVs->Release(); g_menueAlphaVs = nullptr; }
    if (g_menueAlphaPs != nullptr) { g_menueAlphaPs->Release(); g_menueAlphaPs = nullptr; }
    if (g_menueAlphaMisch != nullptr) { g_menueAlphaMisch->Release(); g_menueAlphaMisch = nullptr; }
    if (g_menueAlphaTiefe != nullptr) { g_menueAlphaTiefe->Release(); g_menueAlphaTiefe = nullptr; }
    g_menueAlphaVersucht = false;
}

const char* const kMenueAlphaVs = R"(
float4 main(uint id : SV_VertexID) : SV_POSITION {
    float2 uv = float2((id << 1) & 2, id & 2);
    return float4(uv * float2(2, -2) + float2(-1, 1), 1, 1);
}
)";
const char* const kMenueAlphaPs = R"(
float4 main() : SV_TARGET { return float4(0, 0, 0, 1); }
)";
}  // namespace

bool bereiteMenueZiel(int nr, int breite, int hoehe) {
    ID3D11Device* d = dev();
    if (d == nullptr || breite <= 0 || hoehe <= 0) { return false; }
    MenueZiel& z = g_menueZiele[nr];
    if (z.rtv != nullptr && z.w == breite && z.h == hoehe) { return true; }
    gibMenueZielFrei(z);
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(breite);
    td.Height = static_cast<UINT>(hoehe);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    D3D11_TEXTURE2D_DESC dd = td;
    dd.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dd.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    if (FAILED(d->CreateTexture2D(&td, nullptr, &z.tex)) || FAILED(d->CreateRenderTargetView(z.tex, nullptr, &z.rtv)) ||
        FAILED(::bhed::render::sichtAnlegen(d, z.tex, nullptr, &z.srv)) || FAILED(d->CreateTexture2D(&dd, nullptr, &z.tiefeTex)) ||
        FAILED(d->CreateDepthStencilView(z.tiefeTex, nullptr, &z.dsv))) {
        gibMenueZielFrei(z);
        return false;
    }
    z.w = breite;
    z.h = hoehe;
    return true;
}

void* menueZielTextur(int nr) {
    const auto it = g_menueZiele.find(nr);
    return it != g_menueZiele.end() ? it->second.srv : nullptr;
}

int zeichneMenueFigur(int nr, const GlmModel& model, const ModelTextures* textures, const std::vector<BoneMatrix>& knochen,
                      const float* viewProj, const FigurLicht* licht, std::string* fehler) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    const auto it = g_menueZiele.find(nr);
    if (d == nullptr || c == nullptr || it == g_menueZiele.end() || it->second.rtv == nullptr || viewProj == nullptr) {
        if (fehler != nullptr) { *fehler = "Menue-Figur: kein Ziel"; }
        return 0;
    }
    MenueZiel& z = it->second;
    setzeSchritt("Menue-Figur");
    if (!figurGrundausstattung(d, fehler)) { return 0; }
    ::bhed::render::zielSetzen(c, 1, &z.rtv, z.dsv);
    const float leer[4] = {0.0F, 0.0F, 0.0F, 0.0F};
    ::bhed::render::leeren(c, z.rtv, leer);
    c->ClearDepthStencilView(z.dsv, D3D11_CLEAR_DEPTH, 1.0F, 0);
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(z.w);
    vp.Height = static_cast<float>(z.h);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    const float einheit[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    g_menueZielAktiv = true;
    const int n = zeichneFigurIn(model, textures, knochen, einheit, viewProj, fehler, licht, false, true);
    g_menueZielAktiv = false;
    // Alpha 1, wo die Figur Tiefe geschrieben hat (Vollbilddreieck bei z = 1, Tiefentest GREATER)
    if (!g_menueAlphaVersucht) {
        g_menueAlphaVersucht = true;
        ID3DBlob* vs = uebersetze(kMenueAlphaVs, "vs_4_0", "menuealpha", fehler);
        ID3DBlob* ps = uebersetze(kMenueAlphaPs, "ps_4_0", "menuealpha", fehler);
        if (vs != nullptr) {
            if (g_menueAlphaVs == nullptr) { d->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &g_menueAlphaVs); }
            vs->Release();
        }
        if (ps != nullptr) {
            if (g_menueAlphaPs == nullptr) { d->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &g_menueAlphaPs); }
            ps->Release();
        }
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].BlendEnable = FALSE;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALPHA;
        if (g_menueAlphaMisch == nullptr) { d->CreateBlendState(&bd, &g_menueAlphaMisch); }
        D3D11_DEPTH_STENCIL_DESC ds{};
        ds.DepthEnable = TRUE;
        ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        ds.DepthFunc = D3D11_COMPARISON_GREATER;
        if (g_menueAlphaTiefe == nullptr) { d->CreateDepthStencilState(&ds, &g_menueAlphaTiefe); }
    }
    if (g_menueAlphaVs != nullptr && g_menueAlphaPs != nullptr && g_menueAlphaMisch != nullptr && g_menueAlphaTiefe != nullptr) {
        c->IASetInputLayout(nullptr);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->VSSetShader(g_menueAlphaVs, nullptr, 0);
        c->PSSetShader(g_menueAlphaPs, nullptr, 0);
        const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
        c->OMSetBlendState(g_menueAlphaMisch, faktor, 0xFFFFFFFFU);
        c->OMSetDepthStencilState(g_menueAlphaTiefe, 0);
        ID3D11RasterizerState* rs = holeRaster(kCullNone);
        if (rs != nullptr) { c->RSSetState(rs); }
        c->Draw(3, 0);
    }
    return n;
}

int zeichneMenueKlingen(int nr, const std::vector<KlingenQuad>& quads, const float* viewProj, std::string* fehler, int tiefeVon) {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    const auto it = g_menueZiele.find(nr);
    if (d == nullptr || c == nullptr || it == g_menueZiele.end() || it->second.rtv == nullptr) {
        if (fehler != nullptr) { *fehler = "Menue-Klingen: kein Ziel"; }
        return 0;
    }
    MenueZiel& z = it->second;
    if (!figurGrundausstattung(d, fehler)) { return 0; }
    const float schwarz[4] = {0.0F, 0.0F, 0.0F, 0.0F};
    ::bhed::render::leeren(c, z.rtv, schwarz);
    const auto griff = g_menueZiele.find(tiefeVon);
    ID3D11DepthStencilView* tiefe = z.dsv;
    if (griff != g_menueZiele.end() && griff->second.dsv != nullptr && griff->second.w == z.w && griff->second.h == z.h) {
        tiefe = griff->second.dsv;
    } else {
        c->ClearDepthStencilView(z.dsv, D3D11_CLEAR_DEPTH, 1.0F, 0);
    }
    g_menueZielAktiv = true;
    g_menueTiefe.dsv = tiefe;
    g_menueW = z.w;
    g_menueH = z.h;
    const int n = zeichneKlingenIn(quads, viewProj, fehler, z.rtv);
    g_menueZielAktiv = false;
    g_menueTiefe.dsv = nullptr;
    return n;
}

int veralteteKartenBilder() { return g_veraltet; }

SpeicherStand speicherStand() {
    SpeicherStand s;
    s.bilder = static_cast<int>(g_bilder.size());
    s.lightmaps = static_cast<int>(g_lightmaps.size());
    s.moverNetze = static_cast<int>(g_moverNetze.size());
    s.figuren = static_cast<int>(g_figuren.size());
    s.figurBilder = static_cast<int>(g_figurBilder.size());
    s.figurBildInhalte = static_cast<int>(g_figurBildInhalt.size());
    // Belegter Grafikspeicher ueber DXGI 1.4 (ab Windows 10).
    if (ID3D11Device* d = dev()) {
        IDXGIDevice* dx = nullptr;
        if (SUCCEEDED(d->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&dx))) && dx != nullptr) {
            IDXGIAdapter* ad = nullptr;
            if (SUCCEEDED(dx->GetAdapter(&ad)) && ad != nullptr) {
                IDXGIAdapter3* ad3 = nullptr;
                if (SUCCEEDED(ad->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&ad3))) &&
                    ad3 != nullptr) {
                    DXGI_QUERY_VIDEO_MEMORY_INFO mi{};
                    if (SUCCEEDED(ad3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &mi))) {
                        s.grafikBytes = static_cast<long long>(mi.CurrentUsage);
                    }
                    ad3->Release();
                }
                ad->Release();
            }
            dx->Release();
        }
    }
    PROCESS_MEMORY_COUNTERS_EX pm{};
    if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm),
                                sizeof(pm)) != 0) {
        s.prozessBytes = static_cast<long long>(pm.PrivateUsage);
        s.arbeitsBytes = static_cast<long long>(pm.WorkingSetSize);
    }
    std::vector<HANDLE> heaps(GetProcessHeaps(0, nullptr) + 16U);
    const DWORD zahl = GetProcessHeaps(static_cast<DWORD>(heaps.size()), heaps.data());
    if (zahl > 0 && zahl <= heaps.size()) {
        s.heapZugeteilt = 0;
        s.heapBelegt = 0;
        for (DWORD k = 0; k < zahl; ++k) {
            HEAP_SUMMARY hs{};
            hs.cb = sizeof(hs);
            if (HeapSummary(heaps[k], 0, &hs) != 0) {
                s.heapZugeteilt += static_cast<long long>(hs.cbAllocated);
                s.heapBelegt += static_cast<long long>(hs.cbCommitted);
            }
        }
    }
    return s;
}

void vergissNetz(const BspMesh* netz) {
    const auto it = g_moverNetze.find(netz);
    if (it == g_moverNetze.end()) {
        return;
    }
    if (it->second.vb != nullptr) { it->second.vb->Release(); }
    if (it->second.ib != nullptr) { it->second.ib->Release(); }
    g_moverNetze.erase(it);
}

void vergissMoverNetze() {
    vergissKastenSaetze();
    // Schluessel ist die Adresse des Netzes in brushMeshes. Wird das geleert
    // (Kartenwechsel, Detail, Himmel an/aus), blieben die Puffer bis zum
    // Beenden liegen - mit jeder Karte mehr Grafikspeicher.
    for (auto& [k, n] : g_moverNetze) {
        if (n.vb != nullptr) { n.vb->Release(); }
        if (n.ib != nullptr) { n.ib->Release(); }
    }
    g_moverNetze.clear();
}

namespace {
void gibNetzpufferFrei();
}  // namespace

void vergissKarte() {
    vergissKastenSaetze();
    geteilteAufraeumen();   // MR8 Punkt 2
    // rc610 R1: was es nur fuer DIESE Karte gab, geht mit ihr (allekarten: nach der Rueckkehr auf academy1 lagen noch 82 MB
    // Zielsatz des Himmelsportals von yavin2). Die Puffer des Netzes, der Effekte und des Grases legt das naechste Bild
    // in der Groesse der neuen Karte an; der Effekt- und der Graspuffer wuchsen bisher nur. Das Himmelsportal
    // (misc_skyportal) und der Spiegel zeichnen im Spiel in den Bildpuffer (kein eigener Speicher) - ihre Zielsaetze
    // legt die naechste Karte, die eins hat, neu an.
    gibNetzpufferFrei();
    for (const int satz : szeneJetzt() == 0 ? std::array<int, 2>{2, 3} : std::array<int, 2>{kZielKarteneditorPortal, kZielKarteneditorSpiegel}) {
        if (satz != g_zielSatz) { gibZielFelderFrei(g_geparkt[satz]); }
    }
    g_auffaellig.clear();
    g_auffaelligName.clear();
    // Kartenwechsel (Kartenpruefung 27.09., shank: "es waren einfach alle
    // Texturen oder UV-Maps falsch, von jeder Map"): beide Speicher waren
    // nach Nummer abgelegt und wurden nur beim Beenden geleert. Die zweite
    // Karte zeichnete also mit den Bildern der ersten - Nummer 5 der neuen
    // Karte mit Bild 5 der alten, samt deren Lightmaps.
    for (auto& [k, s2] : g_bilder) { if (s2 != nullptr) { s2->Release(); } }
    g_bilder.clear();
    g_bildQuelle.clear();
    for (auto& [k, s2] : g_lightmaps) { if (s2 != nullptr) { s2->Release(); } }
    g_lightmaps.clear();
    g_lightmapQuelle.clear();
    vergissHimmel();
    vergissMoverNetze();
    // Endrunde rc608: der Zwischenspeicher der Himmelsbox haengt an Netz, Zahl der Aufrufe und Bildersatz. Eine neue Karte
    // kann dieselbe Adresse und Zahl haben - dann rechnete er mit den Flaechen der alten Karte.
    g_himmelBox = HimmelBox{};
    g_himmelBoxNetz = nullptr;
}

bool himmelBoxGemerkt() { return g_himmelBoxNetz != nullptr; }

BilderDxt bilderDxt(bool zuruecksetzen) {
    const BilderDxt b = g_bilderDxt;
    if (zuruecksetzen) { g_bilderDxt = BilderDxt{}; }
    return b;
}

BilderDxt himmelProbe(bool keinTc) {
    TextureSet satz;
    std::vector<int> seiten;
    for (int i = 0; i < 6; ++i) {
        TextureSet::Tex t;
        t.width = 8;
        t.height = 8;
        t.rgba.schreiben().assign(8U * 8U * 4U, static_cast<std::uint8_t>(32 + i));
        t.keinTc = keinTc;
        satz.byShader.push_back(std::move(t));
        seiten.push_back(i);
    }
    const BilderDxt vorher = g_bilderDxt;
    g_bilderDxt = BilderDxt{};
    vergissHimmel();
    (void)holeHimmel(&satz, &seiten);
    const BilderDxt b = g_bilderDxt;
    g_bilderDxt = vorher;
    vergissHimmel();
    return b;
}

void kartenPlaetze(int& bild, int& lightmap) {
    bild = g_bilder.groessterPlatz();
    lightmap = g_lightmaps.groessterPlatz();
}

bool lightmapAbtasterWieImSpiel() {
    if (g_samplerLm == nullptr) { return false; }
    D3D11_SAMPLER_DESC sd{};
    g_samplerLm->GetDesc(&sd);
    return sd.Filter == D3D11_FILTER_MIN_MAG_MIP_LINEAR && sd.MaxAnisotropy <= 1U && sd.AddressU == D3D11_TEXTURE_ADDRESS_CLAMP &&
           sd.AddressV == D3D11_TEXTURE_ADDRESS_CLAMP;
}

void gibAlleSzenenFrei();   // rc608 Teil 11, bei szeneWaehlen
void gibSpielGammaFrei();   // Endrunde rc608, weiter unten bei spielGammaAnwenden

void shutdown() {
    gibKlingenFrei();
    gibSpielGammaFrei();
    gibModellFrei();
    gibMenueZieleFrei();
    gibLichtFrei();
    gibFigurSchattenFrei();
    gibNebelFrei();
    // Ausgeschrieben fuer lint_d3dbesitz (die drei Aufrufe darueber haben
    // schon genullt).
    if (g_menueAlphaVs != nullptr) { g_menueAlphaVs->Release(); g_menueAlphaVs = nullptr; }
    if (g_menueAlphaPs != nullptr) { g_menueAlphaPs->Release(); g_menueAlphaPs = nullptr; }
    if (g_menueAlphaMisch != nullptr) { g_menueAlphaMisch->Release(); g_menueAlphaMisch = nullptr; }
    if (g_menueAlphaTiefe != nullptr) { g_menueAlphaTiefe->Release(); g_menueAlphaTiefe = nullptr; }
    if (g_lichtVs != nullptr) { g_lichtVs->Release(); g_lichtVs = nullptr; }
    if (g_lichtPs != nullptr) { g_lichtPs->Release(); g_lichtPs = nullptr; }
    if (g_schattenPs != nullptr) { g_schattenPs->Release(); g_schattenPs = nullptr; }
    if (g_lichtLayout != nullptr) { g_lichtLayout->Release(); g_lichtLayout = nullptr; }
    if (g_cbLicht != nullptr) { g_cbLicht->Release(); g_cbLicht = nullptr; }
    if (g_volumenVs != nullptr) { g_volumenVs->Release(); g_volumenVs = nullptr; }
    if (g_volumenGs != nullptr) { g_volumenGs->Release(); g_volumenGs = nullptr; }
    if (g_flachVs != nullptr) { g_flachVs->Release(); g_flachVs = nullptr; }
    if (g_schattenVollVs != nullptr) { g_schattenVollVs->Release(); g_schattenVollVs = nullptr; }
    if (g_schwarzPs != nullptr) { g_schwarzPs->Release(); g_schwarzPs = nullptr; }
    if (g_abdunkelnPs != nullptr) { g_abdunkelnPs->Release(); g_abdunkelnPs = nullptr; }
    if (g_dsVolumen != nullptr) { g_dsVolumen->Release(); g_dsVolumen = nullptr; }
    if (g_dsAbdunkeln != nullptr) { g_dsAbdunkeln->Release(); g_dsAbdunkeln = nullptr; }
    if (g_rsVolumen != nullptr) { g_rsVolumen->Release(); g_rsVolumen = nullptr; }
    if (g_bsOhneFarbe != nullptr) { g_bsOhneFarbe->Release(); g_bsOhneFarbe = nullptr; }
    if (g_cbSchatten != nullptr) { g_cbSchatten->Release(); g_cbSchatten = nullptr; }
    if (g_nebelVs != nullptr) { g_nebelVs->Release(); g_nebelVs = nullptr; }
    if (g_nebelFigurVs != nullptr) { g_nebelFigurVs->Release(); g_nebelFigurVs = nullptr; }
    if (g_nebelPs != nullptr) { g_nebelPs->Release(); g_nebelPs = nullptr; }
    if (g_nebelLayout != nullptr) { g_nebelLayout->Release(); g_nebelLayout = nullptr; }
    if (g_cbNebel != nullptr) { g_cbNebel->Release(); g_cbNebel = nullptr; }
    if (g_cbNebelStufe != nullptr) { g_cbNebelStufe->Release(); g_cbNebelStufe = nullptr; }   // NEBEL2
    // Dieselben Freigaben noch einmal ausgeschrieben, damit lint_d3dbesitz
    // sie sieht (gibKlingenFrei/gibModellFrei haben sie schon genullt).
    if (g_klingeVb != nullptr) { g_klingeVb->Release(); g_klingeVb = nullptr; }
    if (g_ersatzBild != nullptr) { g_ersatzBild->Release(); g_ersatzBild = nullptr; }
    if (g_modellTex != nullptr) { g_modellTex->Release(); g_modellTex = nullptr; }
    if (g_modellRtv != nullptr) { g_modellRtv->Release(); g_modellRtv = nullptr; }
    if (g_modellSrv != nullptr) { g_modellSrv->Release(); g_modellSrv = nullptr; }
    if (g_modellTiefeTex != nullptr) { g_modellTiefeTex->Release(); g_modellTiefeTex = nullptr; }
    if (g_modellDsv != nullptr) { g_modellDsv->Release(); g_modellDsv = nullptr; }
    if (g_modellHgVs != nullptr) { g_modellHgVs->Release(); g_modellHgVs = nullptr; }
    if (g_modellHgPs != nullptr) { g_modellHgPs->Release(); g_modellHgPs = nullptr; }
    for (auto& [name, p] : g_shader) {
        if (p.vs != nullptr) { p.vs->Release(); }
        if (p.ps != nullptr) { p.ps->Release(); }
        if (p.layout != nullptr) { p.layout->Release(); }
    }
    g_shader.clear();
    g_shaderSchnell.clear();
    for (auto& [k, s] : g_blend) { if (s != nullptr) { s->Release(); } }
    g_blend.clear();
    for (ID3D11BlendState*& b : g_klingenMischung) {
        if (b != nullptr) { b->Release(); }
        b = nullptr;
    }
    for (auto& [k, s] : g_depth) { if (s != nullptr) { s->Release(); } }
    g_depth.clear();
    for (auto& [k, s] : g_raster) { if (s != nullptr) { s->Release(); } }
    g_raster.clear();
    if (g_cbBild != nullptr) { g_cbBild->Release(); g_cbBild = nullptr; }
    if (g_cbModell != nullptr) { g_cbModell->Release(); g_cbModell = nullptr; }
    if (g_cbStapel != nullptr) { g_cbStapel->Release(); g_cbStapel = nullptr; }
    if (g_cbRing != nullptr) { g_cbRing->Release(); g_cbRing = nullptr; }
    gibUmrissFrei();
    gibGeistFrei();
    gibRasterFrei();
    gibFormenFrei();   // AP13K
    gibBrechungFrei();   // KAMPF a3b
    if (g_ctx1 != nullptr) { g_ctx1->Release(); g_ctx1 = nullptr; }
    g_ringGeht = -1;
    g_ringStand = kRingGroesse;
    if (g_sampler != nullptr) { g_sampler->Release(); g_sampler = nullptr; }
    if (g_samplerRand != nullptr) {
        g_samplerRand->Release();
        g_samplerRand = nullptr;
    }
    if (g_samplerLm != nullptr) { g_samplerLm->Release(); g_samplerLm = nullptr; }
    if (g_samplerPunkt != nullptr) { g_samplerPunkt->Release(); g_samplerPunkt = nullptr; }   // AP5
    vergissKarte();
    for (auto& [k, s2] : g_bilder) { if (s2 != nullptr) { s2->Release(); } }
    g_bilder.clear();
    for (auto& [k, s2] : g_lightmaps) { if (s2 != nullptr) { s2->Release(); } }
    g_lightmaps.clear();
    for (auto& [k, fp] : g_figuren) {
        if (fp.vb != nullptr) { fp.vb->Release(); }
        if (fp.ib != nullptr) { fp.ib->Release(); }
    }
    g_figuren.clear();
    glmWegMelden = nullptr;   // rc610 R1: danach hoert niemand mehr zu
    texWegMelden = nullptr;   // reste2 Punkt 2: danach hoert niemand mehr zu
    figurBilderAllesLoesen();
    g_figurBilder.clear();   // ausgeschrieben fuer lint_d3dbesitz (figurBilderAllesLoesen hat freigegeben)
    ++g_geraetGeneration;   // rc603: gemerkte Zustaende der Figurstufen ungueltig
    if (g_cbFigur != nullptr) { g_cbFigur->Release(); g_cbFigur = nullptr; }
    if (g_cbStufe != nullptr) { g_cbStufe->Release(); g_cbStufe = nullptr; }
    if (g_figurShader.vs != nullptr) { g_figurShader.vs->Release(); }
    if (g_figurShader.ps != nullptr) { g_figurShader.ps->Release(); }
    if (g_figurShader.layout != nullptr) { g_figurShader.layout->Release(); }
    g_figurShader = ShaderPaar{};
    g_figurShaderVersucht = false;
    if (g_figurNebelShader.vs != nullptr) { g_figurNebelShader.vs->Release(); }   // NEBEL3 Punkt 2
    if (g_figurNebelShader.ps != nullptr) { g_figurNebelShader.ps->Release(); }
    g_figurNebelShader = ShaderPaar{};
    g_figurNebelVersucht = false;
    if (g_glowVollSrv != nullptr) { g_glowVollSrv->Release(); g_glowVollSrv = nullptr; }
    if (g_glowVollRtv != nullptr) { g_glowVollRtv->Release(); g_glowVollRtv = nullptr; }
    if (g_glowVollTex != nullptr) { g_glowVollTex->Release(); g_glowVollTex = nullptr; }
    if (g_glowVollAufTex != nullptr) { g_glowVollAufTex->Release(); g_glowVollAufTex = nullptr; }
    g_glowVollProben = 1;
    for (int i = 0; i < 2; ++i) {
        if (g_glowSrv[i] != nullptr) { g_glowSrv[i]->Release(); g_glowSrv[i] = nullptr; }
        if (g_glowRtv[i] != nullptr) { g_glowRtv[i]->Release(); g_glowRtv[i] = nullptr; }
        if (g_glowTex[i] != nullptr) { g_glowTex[i]->Release(); g_glowTex[i] = nullptr; }
    }
    for (int i = 0; i < 2; ++i) {
        if (g_glowFremdSrv[i] != nullptr) { g_glowFremdSrv[i]->Release(); g_glowFremdSrv[i] = nullptr; }
        if (g_glowFremdRtv[i] != nullptr) { g_glowFremdRtv[i]->Release(); g_glowFremdRtv[i] = nullptr; }
        if (g_glowFremdTex[i] != nullptr) { g_glowFremdTex[i]->Release(); g_glowFremdTex[i] = nullptr; }
    }
    g_glowFremdW = 0;
    g_glowFremdH = 0;
    if (g_cbGlow != nullptr) { g_cbGlow->Release(); g_cbGlow = nullptr; }
    if (g_vollbildVs != nullptr) { g_vollbildVs->Release(); g_vollbildVs = nullptr; }
    if (g_glowBlurPs != nullptr) { g_glowBlurPs->Release(); g_glowBlurPs = nullptr; }
    if (g_glowCompPs != nullptr) { g_glowCompPs->Release(); g_glowCompPs = nullptr; }
    g_glowShaderVersucht = false;
    g_glowW = 0;
    g_glowH = 0;
    g_glowVollW = 0;
    g_glowVollH = 0;
    g_bildDatenDa = false;
    // Die Abfragen gehoeren dem Geraet. Bleiben sie beim Aufraeumen stehen,
    // meldet die Debugschicht beim Beenden lebende Objekte - und beim
    // naechsten Geraet zeigten sie auf ein totes.
    gibMessungenFrei();
    vergissHimmel();
    if (g_zielSrv != nullptr) { g_zielSrv->Release(); g_zielSrv = nullptr; }
    if (g_zielRtv != nullptr) { g_zielRtv->Release(); g_zielRtv = nullptr; }
    if (g_zielTex != nullptr) { g_zielTex->Release(); g_zielTex = nullptr; }
    if (g_tiefeDsv != nullptr) { g_tiefeDsv->Release(); g_tiefeDsv = nullptr; }
    if (g_tiefeTex != nullptr) { g_tiefeTex->Release(); g_tiefeTex = nullptr; }
    if (g_tiefeLesen != nullptr) { g_tiefeLesen->Release(); g_tiefeLesen = nullptr; }
    if (g_tiefeVorig != nullptr) { g_tiefeVorig->Release(); g_tiefeVorig = nullptr; }
    if (g_zielAufTex != nullptr) { g_zielAufTex->Release(); g_zielAufTex = nullptr; }
    if (g_tiefeMsSrv != nullptr) { g_tiefeMsSrv->Release(); g_tiefeMsSrv = nullptr; }
    if (g_tiefeEinzelRtv != nullptr) { g_tiefeEinzelRtv->Release(); g_tiefeEinzelRtv = nullptr; }
    if (g_tiefeEinzelTex != nullptr) { g_tiefeEinzelTex->Release(); g_tiefeEinzelTex = nullptr; }
    if (g_tiefeEinzelPs != nullptr) { g_tiefeEinzelPs->Release(); g_tiefeEinzelPs = nullptr; }
    g_tiefeEinzelVersucht = false;
    g_tiefeEinzelFrisch = false;
    g_tiefeVorigDa = false;
    g_zielW = 0;
    g_zielH = 0;
    g_zielProben = 1;
    g_zielVeraendert = false;
    for (ZielFelder& z : g_geparkt) { gibZielFelderFrei(z); }
    geteilteFreigeben();   // MR8 Punkt 2
    g_zielSatz = 0;
    g_himmelPortalSatz = -1;
    g_spiegelSatz = -1;
    g_spiegelnd = false;
    g_nebenSicht = false;
    if (g_himmelVb != nullptr) {
        g_himmelVb->Release();
        g_himmelVb = nullptr;
    }
    if (g_himmelIb != nullptr) {
        g_himmelIb->Release();
        g_himmelIb = nullptr;
    }
    g_himmelPlaetze = 0U;
    gibAlleSzenenFrei();
}

const char* abschnittName(Abschnitt a) {
    switch (a) {
        case Abschnitt::KarteDeckend:    return "Karte deckend";
        case Abschnitt::KarteGemischt:   return "Karte gemischt";
        case Abschnitt::EffekteDeckend:  return "Effekte deckend";
        case Abschnitt::EffekteGemischt: return "Effekte gemischt";
        case Abschnitt::MoverDeckend:    return "Mover deckend";
        case Abschnitt::MoverGemischt:   return "Mover gemischt";
        case Abschnitt::Figuren:         return "Figuren";
        case Abschnitt::Gluehen:         return "Gluehen";
        case Abschnitt::HalmeDeckend:    return "Halme deckend";
        case Abschnitt::HalmeGemischt:   return "Halme gemischt";
        case Abschnitt::Nebel:           return "Nebel";
        case Abschnitt::Nebensicht:      return "Nebensicht";
        case Abschnitt::Wetter:          return "Wetter";
        case Abschnitt::Gamma:           return "Gamma";
        case Abschnitt::kAnzahl: break;
    }
    return "?";
}

// --- Die Warteschlange der Debugschicht leeren -------------------------
//
// Die Schicht laeuft seit rc425 immer mit. Sie schreibt ihre Beanstandungen
// an den Windows-Debugger - und wer das Programm normal startet, sieht
// nichts davon. Jede Meldung seit rc425 war damit unsichtbar, obwohl sie
// erzeugt wurde.
//
// `ID3D11InfoQueue` ist die Warteschlange dahinter. Sie haengt am GERAET,
// nicht am Kontext, und ist nur da, wenn die Schicht laeuft.
std::vector<std::string> debugMeldungen() {
    std::vector<std::string> aus;
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return aus;
    }
    static ID3D11InfoQueue* q = nullptr;
    static ID3D11Device* fuer = nullptr;
    if (fuer != d) {
        // Beim Geraetewechsel neu holen - die alte Warteschlange gehoerte
        // dem alten Geraet.
        if (q != nullptr) { q->Release(); q = nullptr; }
        fuer = d;
        if (FAILED(d->QueryInterface(__uuidof(ID3D11InfoQueue),
                                     reinterpret_cast<void**>(&q)))) {
            q = nullptr;
        }
    }
    if (q == nullptr) {
        return aus;   // ohne Debugschicht gestartet
    }

    // --- Auf Beanstandungen anhalten -----------------------------------
    //
    // `SetBreakOnSeverity` haelt das Programm an der Stelle an, an der
    // Direct3D etwas beanstandet - statt es hinterher im Protokoll zu
    // suchen. Der Aufrufstapel im Debugger sagt dann unmittelbar, welcher
    // Zeichenaufruf es war.
    //
    // NUR auf Anforderung: ohne angehaengten Debugger ist ein Haltepunkt
    // ein Absturz. `BHED_D3D_BREAK=1` setzt ihn, und dann auch nur fuer
    // FEHLER und SCHWER - Warnungen kommen zu haeufig, um bei jeder
    // anzuhalten.
    static bool halteGesetzt = false;
    if (!halteGesetzt) {
        halteGesetzt = true;
        const char* e = std::getenv("BHED_D3D_BREAK");
        if (e != nullptr && e[0] == '1') {
            q->SetBreakOnSeverity(D3D11_MESSAGE_SEVERITY_CORRUPTION, TRUE);
            q->SetBreakOnSeverity(D3D11_MESSAGE_SEVERITY_ERROR, TRUE);
        }
    }

    // Gleiche Meldungen nur EINMAL.
    //
    // Die Schicht wiederholt dieselbe Beanstandung in jedem Bild. Bei 300
    // Bildern je Sekunde stuenden nach einer Minute achtzehntausend gleiche
    // Zeilen im Protokoll, und die eine ANDERE darunter faende niemand.
    static std::map<std::string, int> gesehen;

    const UINT64 n = q->GetNumStoredMessages();
    for (UINT64 i = 0; i < n; ++i) {
        SIZE_T laenge = 0;
        if (FAILED(q->GetMessage(i, nullptr, &laenge)) || laenge == 0) {
            continue;
        }
        std::vector<char> puffer(laenge);
        auto* m = reinterpret_cast<D3D11_MESSAGE*>(puffer.data());
        if (FAILED(q->GetMessage(i, m, &laenge))) {
            continue;
        }
        const char* stufe = "?";
        switch (m->Severity) {
            case D3D11_MESSAGE_SEVERITY_CORRUPTION: stufe = "SCHWER"; break;
            case D3D11_MESSAGE_SEVERITY_ERROR:      stufe = "FEHLER"; break;
            case D3D11_MESSAGE_SEVERITY_WARNING:    stufe = "WARNUNG"; break;
            case D3D11_MESSAGE_SEVERITY_INFO:       stufe = "Hinweis"; break;
            case D3D11_MESSAGE_SEVERITY_MESSAGE:    stufe = "Meldung"; break;
            default: break;
        }
        std::string text(m->pDescription,
                         m->pDescription + m->DescriptionByteLength);
        while (!text.empty() &&
               (text.back() == '\0' || text.back() == '\n')) {
            text.pop_back();
        }
        // --- WO ist das passiert? ------------------------------------
        //
        // Die Meldung der Debugschicht nennt den Aufruf, aber nicht den
        // Zusammenhang. "Index buffer has not enough space" sagt nichts
        // darueber, ob es die Karte, ein Mover, eine Figur oder der
        // Gluehdurchgang war - und die vier haben verschiedene Puffer.
        //
        // `setzeSchritt` steht seit rc4xx im ganzen Zeichenweg und wurde
        // bisher nur im Absturzbericht benutzt. Hier kostet er nichts und
        // beantwortet genau die Frage, die sonst eine Runde kostet.
        const char* wo = letzterSchritt();
        const std::string zeile = std::string(stufe) + ": " + text +
                                  ((wo != nullptr && wo[0] != '\0')
                                       ? ("   [waehrend: " + std::string(wo) +
                                          "]")
                                       : std::string());
        auto& zahl = gesehen[zeile];
        ++zahl;
        if (zahl == 1) {
            aus.push_back(zeile);
        } else if (zahl == 100) {
            aus.push_back("(die vorige Meldung kam hundertmal - weitere "
                          "werden nicht mehr genannt)");
        }
    }
    q->ClearStoredMessages();
    return aus;
}

std::string geraetInfo() {
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return "kein Direct3D-Geraet";
    }
    std::string aus;
    // Geraet -> IDXGIDevice -> Adapter.
    IDXGIDevice* dxdev = nullptr;
    if (SUCCEEDED(d->QueryInterface(__uuidof(IDXGIDevice),
                                    reinterpret_cast<void**>(&dxdev))) &&
        dxdev != nullptr) {
        IDXGIAdapter* ad = nullptr;
        if (SUCCEEDED(dxdev->GetAdapter(&ad)) && ad != nullptr) {
            DXGI_ADAPTER_DESC beschr{};
            if (SUCCEEDED(ad->GetDesc(&beschr))) {
                for (const WCHAR* p = beschr.Description; *p != 0; ++p) {
                    // Die Namen sind reines ASCII; alles andere wird ein
                    // Fragezeichen, statt das Protokoll zu verstuemmeln.
                    aus += (*p < 128) ? static_cast<char>(*p) : '?';
                }
                aus += ", " +
                       std::to_string(beschr.DedicatedVideoMemory /
                                      (1024ULL * 1024ULL)) +
                       " MB eigener Speicher";
            }
            ad->Release();
        }
        dxdev->Release();
    }
    if (aus.empty()) {
        aus = "Adapter nicht lesbar";
    }
    const int stufe = static_cast<int>(d->GetFeatureLevel());
    char merk[48];
    std::snprintf(merk, sizeof(merk), ", Merkmalsstufe %d.%d",
                  (stufe >> 12) & 0xF, (stufe >> 8) & 0xF);
    aus += merk;
    // Laeuft die Debugschicht wirklich? Das ist die Frage, die man sonst
    // nicht beantworten kann, wenn keine Meldung kommt.
    ID3D11InfoQueue* q = nullptr;
    const bool schicht =
        SUCCEEDED(d->QueryInterface(__uuidof(ID3D11InfoQueue),
                                    reinterpret_cast<void**>(&q))) &&
        q != nullptr;
    if (q != nullptr) { q->Release(); }
    aus += schicht ? ", Debugschicht LAEUFT" : ", Debugschicht aus";
    // Die Schalter mit ausgeben. Sonst steht im Bericht ein Shader ohne
    // Debugangaben, und niemand weiss, ob der Schalter vergessen wurde
    // oder nicht wirkt.
    if (uebersetzFahnen() != 0U) {
        aus += ", Shader MIT Debugangaben (BHED_D3D_SHADERDEBUG)";
    }
    const char* halt = std::getenv("BHED_D3D_BREAK");
    if (halt != nullptr && halt[0] == '1') {
        aus += ", haelt bei FEHLER an (BHED_D3D_BREAK)";
    }
    return aus;
}

std::vector<StapelNotiz> auffaelligeStapel() {
    std::vector<StapelNotiz> aus;
    aus.reserve(g_auffaellig.size());
    static const char* kArt[3] = {"autosprite", "glow", "unbekannte Mischart"};
    for (const auto& [schluessel, n] : g_auffaellig) {
        StapelNotiz notiz;
        const auto nm = g_auffaelligName.find(schluessel.first);
        notiz.shader = (nm != g_auffaelligName.end()) ? nm->second : std::to_string(schluessel.first);
        notiz.was = kArt[std::clamp(schluessel.second, 0, 2)];
        notiz.anzahl = n;
        aus.push_back(notiz);
    }
    // Die alte Fassung sortierte nach dem Namen (std::map ueber Zeichenketten).
    std::sort(aus.begin(), aus.end(), [](const StapelNotiz& a, const StapelNotiz& b) {
        return (a.shader + "  " + a.was) < (b.shader + "  " + b.was);
    });
    return aus;
}

std::string berichtText() {
    std::string s;
    s += "Figurenflaechen ohne Bild: " +
         std::to_string(g_figurFlaechenOhneBild) + "\n";
    s += "Geraet   : " + geraetInfo() + "\n";
    // `zustandsLage()` bringt die Beschriftung schon mit - hier stand
    // "Zustaende: " noch einmal davor, und im Bericht las man
    // "Zustaende: Zustaende: Tiefe und Keulen".
    s += std::string(zustandsLage()) + "\n";
    s += "Shader   : " + std::to_string(g_shader.size()) + " uebersetzt\n";
    for (const auto& [name, unbenutzt] : g_shader) {
        (void)unbenutzt;
        s += "           " + name + "\n";
    }
    s += "Zeiten der Grafikkarte (ms, -1 = keine Messung):\n";
    for (int i = 0; i < kAbschnitte; ++i) {
        const auto a = static_cast<Abschnitt>(i);
        char z[96];
        std::snprintf(z, sizeof(z), "           %-18s %7.3f\n",
                      abschnittName(a),
                      static_cast<double>(millisekunden(a)));
        s += z;
    }
    return s;
}

int zustandsArt() { return zustandsSchalter(); }

const char* zustandsLage() {
    switch (zustandsSchalter()) {
        case 0: return "Zustaende: keine (wie vor rc434)";
        case 1: return "Zustaende: nur Tiefe";
        case 2: return "Zustaende: nur Keulen";
        default: break;
    }
    return "Zustaende: Tiefe und Keulen";
}

float millisekundenBeide(Abschnitt a, Abschnitt b) {
    const float x = millisekunden(a);
    const float y = millisekunden(b);
    if (x < 0.0F && y < 0.0F) { return -1.0F; }
    return (x < 0.0F ? 0.0F : x) + (y < 0.0F ? 0.0F : y);
}

void bildBeginnt() {
    g_moverSpriteAufrufe = 0;   // rc605: je Hauptbild (vor den Movern)
    if (!messungBereit()) { return; }
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr) { return; }
    // Erst abholen, DANN den neuen Satz beginnen: der abzuholende ist der
    // aelteste, und der wird gleich ueberschrieben.
    holeMessung();
    g_messJetzt = (g_messJetzt + 1) % kMessTiefe;
    MessSatz& m = g_mess[g_messJetzt];
    // Ein Satz, dessen Ergebnis noch aussteht, wird NICHT neu begonnen:
    // End auf eine Abfrage, deren Werte nie abgeholt wurden, meldet die
    // D3D-Debugschicht ("End is being invoked on a Query, where the previous
    // results have not been obtained" - im Szenenlauf 28.09., wenn Bilder
    // schneller kommen als die Grafikkarte antwortet). Dieses Bild bleibt
    // dann ohne Messwert; lieber das als ein Wartepunkt.
    if (m.abzuholen) {
        m.offen = false;
        return;
    }
    for (int i = 0; i < kAbschnitte; ++i) {
        m.vollstaendig[i] = false;
        m.begonnen[i] = false;
    }
    m.abzuholen = false;
    c->Begin(m.disjoint);
    m.offen = true;
}

namespace {
ID3D11Texture2D* g_gammaTex = nullptr;
ID3D11ShaderResourceView* g_gammaSrv = nullptr;
ID3D11PixelShader* g_gammaPs = nullptr;
bool g_gammaVersucht = false;
int g_gammaW = 0;
int g_gammaH = 0;
}   // namespace

// Shader und Kopie haengen am Geraet: beim Beenden und nach einem Geraeteverlust (main_win32.cpp, Neuaufbau) frei,
// damit das neue Geraet sie neu anlegt. Vorher blieben sie stehen, und das neue Geraet zeichnete mit dem Shader des alten.
void gibSpielGammaFrei() {
    if (g_gammaSrv != nullptr) { g_gammaSrv->Release(); g_gammaSrv = nullptr; }
    if (g_gammaTex != nullptr) { g_gammaTex->Release(); g_gammaTex = nullptr; }
    if (g_gammaPs != nullptr) { g_gammaPs->Release(); g_gammaPs = nullptr; }
    g_gammaVersucht = false;
    g_gammaW = 0;
    g_gammaH = 0;
}

int spielGammaStand() {
    if (g_gammaPs == nullptr) { return 0; }
    ID3D11Device* von = nullptr;
    g_gammaPs->GetDevice(&von);
    const bool hier = von != nullptr && von == dev();
    if (von != nullptr) { von->Release(); }
    return hier ? 1 : 2;
}

void spielGammaAnwenden() {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || g_zielTex == nullptr || g_zielRtv == nullptr || !wechsleAufVollbild()) { return; }
    if (g_gammaPs == nullptr && !g_gammaVersucht) {
        g_gammaVersucht = true;
        std::string fehler;
        if (ID3DBlob* blob = uebersetze(spielGammaPixelShaderHlsl(), "ps_4_0", "spielgamma", &fehler)) {
            d->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, &g_gammaPs);
            blob->Release();
        }
    }
    if (g_gammaPs == nullptr) { return; }
    if (g_gammaTex == nullptr || g_gammaW != g_zielW || g_gammaH != g_zielH) {
        if (g_gammaSrv != nullptr) { g_gammaSrv->Release(); g_gammaSrv = nullptr; }
        if (g_gammaTex != nullptr) { g_gammaTex->Release(); g_gammaTex = nullptr; }
        D3D11_TEXTURE2D_DESC td{};
        g_zielTex->GetDesc(&td);
        td.SampleDesc.Count = 1;
        td.SampleDesc.Quality = 0;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(d->CreateTexture2D(&td, nullptr, &g_gammaTex)) ||
            FAILED(::bhed::render::sichtAnlegen(d, g_gammaTex, nullptr, &g_gammaSrv))) {
            return;
        }
        g_gammaW = g_zielW;
        g_gammaH = g_zielH;
    }
    setzeSchritt("Spielgamma");
    // Mit Mehrfachabtastung zeichnet der Durchgang gleich in das aufgeloeste Bild (g_zielAufTex) statt in das Ziel mit Proben:
    // das Vollbilddreieck schriebe in jede Probe eines Bildpunkts denselben Wert, und das Aufloesen danach gaebe genau diesen
    // Wert zurueck - derselbe Inhalt, aber ein Vollbilddurchgang mit Proben und ein Aufloesen weniger je Bild (gemessen
    // 12.11., 1920 x 1440 mit 8 Proben: 0,14 + 0,10 ms unter Direct3D 12). Das Ziel mit Proben behaelt das Bild VOR dem Gamma;
    // es ist der letzte Durchgang des Bildes, und der naechste erste Durchgang loescht oder ersetzt es.
    ID3D11RenderTargetView* aufRtv = nullptr;
    if (g_zielProben > 1 && g_zielAufTex != nullptr && FAILED(d->CreateRenderTargetView(g_zielAufTex, nullptr, &aufRtv))) { aufRtv = nullptr; }
    ::bhed::render::zielSetzen(c, 0, nullptr, nullptr);
    // Die Tabelle gilt fuer den aufgeloesten Bildpuffer (R_SetColorMappings am Bildschirm).
    if (g_zielProben > 1) {
        ::bhed::render::aufloesen(c, g_gammaTex, 0, g_zielTex, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    } else {
        ::bhed::render::kopieren(c, g_gammaTex, g_zielTex);
    }
    if (aufRtv != nullptr) {
        ::bhed::render::zielSetzen(c, 1, &aufRtv, nullptr);
        g_zielVeraendert = false;   // das aufgeloeste Bild ist das fertige
        g_gammaAufSatz = g_zielSatz;
    } else {
        ::bhed::render::zielSetzen(c, 1, &g_zielRtv, nullptr);
        g_zielVeraendert = true;
    }
    c->PSSetShader(g_gammaPs, nullptr, 0);
    c->PSSetShaderResources(0, 1, &g_gammaSrv);
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    c->Draw(3, 0);
    ID3D11ShaderResourceView* nichts = nullptr;
    c->PSSetShaderResources(0, 1, &nichts);
    if (aufRtv != nullptr) {
        c->OMSetRenderTargets(1, &g_zielRtv, nullptr);   // gebunden bleibt wie bisher das Ziel der Ansicht
        aufRtv->Release();
    }
}

void bildFertig() {
    if (!g_messGeht) { return; }
    ID3D11DeviceContext* c = ctx();
    if (c == nullptr) { return; }
    MessSatz& m = g_mess[g_messJetzt];
    if (!m.offen) { return; }
    c->End(m.disjoint);
    m.offen = false;
    m.abzuholen = true;
}

void beginneMessung(Abschnitt a) {
    if (!g_messGeht) { return; }
    const int i = static_cast<int>(a);
    if (i < 0 || i >= kAbschnitte) { return; }
    ID3D11DeviceContext* c = ctx();
    MessSatz& m = g_mess[g_messJetzt];
    // Ausserhalb der Bildklammer nicht messen - sonst stuende eine Marke
    // in einem Satz, dessen Frequenzabfrage nie laeuft, und GetData wartet
    // ewig darauf.
    if (c == nullptr || !m.offen || m.begonnen[i]) { return; }
    c->End(m.anfang[i]);
    m.begonnen[i] = true;
}

void beendeMessung(Abschnitt a) {
    if (!g_messGeht) { return; }
    const int i = static_cast<int>(a);
    if (i < 0 || i >= kAbschnitte) { return; }
    ID3D11DeviceContext* c = ctx();
    MessSatz& m = g_mess[g_messJetzt];
    if (c == nullptr || !m.offen || !m.begonnen[i]) { return; }
    c->End(m.ende[i]);
    m.vollstaendig[i] = true;
}

float millisekunden(Abschnitt a);

float millisekunden(Abschnitt a) {
    const int i = static_cast<int>(a);
    if (i < 0 || i >= kAbschnitte) { return -1.0F; }
    return g_messWert[i];
}

void messwerteVergessen() {
    for (float& w : g_messWert) { w = -1.0F; }
}

bool verfuegbar() {
    return dev() != nullptr && ctx() != nullptr;
}

namespace {
const BspGeometry* g_verdecktGeo = nullptr;
std::vector<char> g_verdeckt;
std::uint64_t g_verdecktStand = 1U;
}  // namespace

void setzeVerdeckteFlaechen(const BspGeometry* geo, const std::vector<char>* verdeckt) {
    g_verdecktGeo = verdeckt != nullptr ? geo : nullptr;
    g_verdeckt = verdeckt != nullptr ? *verdeckt : std::vector<char>{};
    ++g_verdecktStand;
}

namespace {
// rc608 Teil 11: Was an EINER Karte haengt (Netzpuffer, Bilder und Lightmaps nach Platz, Himmel, verdeckte Flaechen),
// je Szene. Die gewaehlte steht in den gewohnten g_-Feldern, die andere liegt hier geparkt - umgeschaltet wird wie
// beim Zielsatz (waehleZiel) durch Tauschen. So behalten Vorschau und Karten-Editor ihre Bilder auf der Grafikkarte,
// statt sie bei jedem Reiterwechsel neu hochzuladen.
struct SzenenSpeicher {
    Netzpuffer netz[3];
    std::map<const BspMesh*, Netzpuffer> moverNetze;
    NachPlatz<ID3D11ShaderResourceView*> bilder;
    NachPlatz<BildQuelle> bildQuelle;
    NachPlatz<BildQuelle> lightmapQuelle;
    NachPlatz<ID3D11ShaderResourceView*> lightmaps;
    NachPlatz<std::uint32_t> lightmapStandGpu;
    std::vector<HimmelEintrag> himmelListe;
    HimmelBox himmelBox;
    const void* himmelBoxNetz = nullptr;
    std::size_t himmelBoxStand = 0U;
    const TextureSet* himmelBoxBilder = nullptr;
    const BspGeometry* verdecktGeo = nullptr;
    std::vector<char> verdeckt;
    std::uint64_t verdecktStand = 1U;
};
constexpr int kSzenen = 2;
SzenenSpeicher g_szenenGeparkt[kSzenen];
int g_szene = 0;

void tauscheSzene(SzenenSpeicher& s) {
    for (int i = 0; i < 3; ++i) { std::swap(g_netz[i], s.netz[i]); }
    std::swap(g_moverNetze, s.moverNetze);
    std::swap(g_bilder, s.bilder);
    std::swap(g_bildQuelle, s.bildQuelle);
    std::swap(g_lightmapQuelle, s.lightmapQuelle);
    std::swap(g_lightmaps, s.lightmaps);
    std::swap(g_lightmapStandGpu, s.lightmapStandGpu);
    std::swap(g_himmelListe, s.himmelListe);
    std::swap(g_himmelBox, s.himmelBox);
    std::swap(g_himmelBoxNetz, s.himmelBoxNetz);
    std::swap(g_himmelBoxStand, s.himmelBoxStand);
    std::swap(g_himmelBoxBilder, s.himmelBoxBilder);
    std::swap(g_verdecktGeo, s.verdecktGeo);
    std::swap(g_verdeckt, s.verdeckt);
    std::swap(g_verdecktStand, s.verdecktStand);
}

void gibNetzpufferFrei() {
    for (Netzpuffer& n : g_netz) {
        if (n.vb != nullptr) { n.vb->Release(); n.vb = nullptr; }
        if (n.ib != nullptr) { n.ib->Release(); n.ib = nullptr; }
        if (n.ibAlt != nullptr) { n.ibAlt->Release(); n.ibAlt = nullptr; }   // rc608 Teil 12
        n.ibMaskeDa = false;
        n.ibAltDa = false;
        n.vbGroesse = 0;
        n.ibGroesse = 0;
    }
}
}  // namespace

// rc608 Teil 11: jede Szene (die geparkte ueber Tauschen) gibt ihre Karte frei.
void gibAlleSzenenFrei() {
    for (int s = 0; s < kSzenen; ++s) {
        if (s != g_szene) { tauscheSzene(g_szenenGeparkt[s]); }
        vergissKarte();
        gibNetzpufferFrei();
        if (s != g_szene) { tauscheSzene(g_szenenGeparkt[s]); }
    }
}

// MR6 P22 / MR7 P39: Regelwerk umgestellt - die Bilder BEIDER Szenen (Vorschau und Karten-Editor, die andere ueber Tauschen wie
// gibAlleSzenenFrei) und die Figurenbilder verwerfen; Lightmaps bleiben (r_ext_compress_lightmaps 0 in jedem Regelwerk).
void bilderNeuHochladen() {
    for (int s = 0; s < kSzenen; ++s) {
        if (s != g_szene) { tauscheSzene(g_szenenGeparkt[s]); }
        for (auto& [k, s2] : g_bilder) { if (s2 != nullptr) { s2->Release(); } }
        g_bilder.clear();
        g_bildQuelle.clear();
        vergissHimmel();
        if (s != g_szene) { tauscheSzene(g_szenenGeparkt[s]); }
    }
    figurBilderAllesLoesen();
}

std::uint64_t patchLodAenderungen() { return g_patchLodAenderungen; }
std::uint64_t moverPatchLodAenderungen() { return g_patchLodMover; }

void szeneWaehlen(int nr) {
    if (nr == g_szene || nr < 0 || nr >= kSzenen) { return; }
    tauscheSzene(g_szenenGeparkt[g_szene]);   // die alte parken
    tauscheSzene(g_szenenGeparkt[nr]);        // die neue holen, ihr Fach ist danach leer
    g_szene = nr;
}

int szeneJetzt() { return g_szene; }

std::vector<std::pair<const void*, long long>> kartenBildTexturen(int szene) {
    std::vector<std::pair<const void*, long long>> out;
    if (szene < 0 || szene >= kSzenen) { return out; }
    for (const auto& [platz, srv] : szene == g_szene ? g_bilder : g_szenenGeparkt[szene].bilder) {
        (void)platz;
        if (srv == nullptr) { continue; }
        ID3D11Resource* res = nullptr;
        srv->GetResource(&res);
        if (res == nullptr) { continue; }
        long long bytes = 0;
        ID3D11Texture2D* tex = nullptr;
        if (SUCCEEDED(res->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&tex))) && tex != nullptr) {
            D3D11_TEXTURE2D_DESC td{};
            tex->GetDesc(&td);
            for (UINT m = 0; m < td.MipLevels; ++m) {
                bytes += static_cast<long long>(std::max(1U, td.Width >> m)) * static_cast<long long>(std::max(1U, td.Height >> m)) * 4LL;
            }
            tex->Release();
        }
        out.emplace_back(res, bytes);
        res->Release();
    }
    return out;
}

namespace {
// RB_StageIteratorSky fuer ein Netz der Karte: qglDepthRange(1, 1), GL_State(0), die Rechtecke der Box. Die Stufen
// rechnen ihre Farbe aus der Richtung des Bildpunkts, die Ecken bestimmen nur, welche Bildpunkte es sind.
struct HimmelBoxEcke {
    float pos[3];
    float normal[3];
    float uv[2];
    float uvLm[2];
    std::uint8_t farbe[4];
};
static_assert(sizeof(HimmelBoxEcke) == 44, "Eingabelayout erwartet 44 Byte je Ecke");

bool himmelPuffer(ID3D11Device* d, std::size_t plaetze) {
    if (plaetze <= g_himmelPlaetze && g_himmelVb != nullptr && g_himmelIb != nullptr) { return true; }
    if (g_himmelVb != nullptr) {
        g_himmelVb->Release();
        g_himmelVb = nullptr;
    }
    if (g_himmelIb != nullptr) {
        g_himmelIb->Release();
        g_himmelIb = nullptr;
    }
    g_himmelPlaetze = 0U;
    const std::size_t neu = std::max<std::size_t>(plaetze * 2U, 64U);
    D3D11_BUFFER_DESC vd{};
    vd.ByteWidth = static_cast<UINT>(neu * 4U * sizeof(HimmelBoxEcke));
    vd.Usage = D3D11_USAGE_DYNAMIC;
    vd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(d->CreateBuffer(&vd, nullptr, &g_himmelVb))) { return false; }
    std::vector<std::uint32_t> idx;
    idx.reserve(neu * 6U);
    for (std::size_t i = 0; i < neu; ++i) {
        const auto e = static_cast<std::uint32_t>(i * 4U);
        for (const std::uint32_t k : {e, e + 1U, e + 2U, e, e + 2U, e + 3U}) { idx.push_back(k); }
    }
    D3D11_BUFFER_DESC id{};
    id.ByteWidth = static_cast<UINT>(idx.size() * sizeof(std::uint32_t));
    id.Usage = D3D11_USAGE_IMMUTABLE;
    id.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA init{};
    init.pSysMem = idx.data();
    if (FAILED(d->CreateBuffer(&id, &init, &g_himmelIb))) { return false; }
    g_himmelPlaetze = neu;
    return true;
}

// Liefert die Zahl der abgesetzten Zeichenaufrufe. Die Puffer des Netzes muss der Aufrufer danach wieder binden.
int zeichneHimmelBox(const std::vector<DrawCall>& alleCalls, const BspMesh& mesh, const TextureSet* textures, const BspGeometry* geo,
                     const float* vorn, const float* rechts, const float* hoch, float fokus, float zeitSekunden, std::string* fehler) {
    g_himmelRechtecke.clear();
    if (geo == nullptr || g_himmelPortalSatz >= 0) { return 0; }
    if (g_himmelBoxNetz != mesh.indexes.data() || g_himmelBoxStand != alleCalls.size() || g_himmelBoxBilder != textures) {
        std::vector<HimmelKeule> keulen(geo->shaders.size(), kKeinHimmel);
        for (const DrawCall& a : alleCalls) {
            if ((a.state.features & (kSky | kWolke)) == 0U || a.batch >= mesh.batches.size()) { continue; }
            const int si = mesh.batches[a.batch].shader;
            if (si < 0 || static_cast<std::size_t>(si) >= keulen.size()) { continue; }
            keulen[static_cast<std::size_t>(si)] = (a.state.features & kCullNone) != 0U   ? kHimmelBeide
                                                   : (a.state.features & kCullBack) != 0U ? kHimmelHinten
                                                                                          : kHimmelVorn;
        }
        g_himmelBox.anlegen(*geo, mesh, keulen);
        g_himmelBoxNetz = mesh.indexes.data();
        g_himmelBoxStand = alleCalls.size();
        g_himmelBoxBilder = textures;
    }
    if (g_himmelBox.leer() || vorn == nullptr || rechts == nullptr || hoch == nullptr || fokus <= 0.0F) { return 0; }
    HimmelSicht sicht;
    for (int k = 0; k < 3; ++k) {
        sicht.auge[k] = g_himmelVorgabe.augeOrt[k];
        sicht.pvsOrt[k] = g_himmelVorgabe.pvsOrt[k];
        sicht.vorn[k] = vorn[k];
        sicht.links[k] = -rechts[k];
        sicht.hoch[k] = hoch[k];
    }
    // CalcFov: gleiche Brennweite, das Seitenverhaeltnis des Ziels.
    const float grad = 360.0F / 3.14159265358979323846F;
    sicht.fovY = std::atan(1.0F / fokus) * grad;
    sicht.fovX = std::atan(static_cast<float>(g_zielW) / static_cast<float>(std::max(g_zielH, 1)) / fokus) * grad;
    sicht.distanceCull = g_himmelVorgabe.distanceCull;
    sicht.kugelEbenen = g_himmelVorgabe.kugelEbenen;
    sicht.portale = g_himmelVorgabe.portale;
    sicht.gebiet = g_himmelVorgabe.gebiet;
    g_himmelBox.rechne(sicht, g_himmelRechtecke);
    if (g_himmelRechtecke.empty()) { return 0; }
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (!himmelPuffer(d, g_himmelRechtecke.size())) { return 0; }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g_himmelVb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return 0; }
    auto* ziel = static_cast<HimmelBoxEcke*>(m.pData);
    // MakeSkyVec: zFar / 1.75, die Ecken liegen noch vor der fernen Ebene.
    const float box = g_himmelVorgabe.fern / 1.75F;
    for (const HimmelRechteck& r : g_himmelRechtecke) {
        const float st[4][2] = {{r.s0, r.t0}, {r.s1, r.t0}, {r.s1, r.t1}, {r.s0, r.t1}};
        for (const auto& e : st) {
            HimmelBoxEcke x{};
            himmelEcke(r.seite, e[0], e[1], box, x.pos);
            for (int k = 0; k < 3; ++k) { x.pos[k] += sicht.auge[k]; }
            x.normal[2] = 1.0F;
            x.farbe[0] = x.farbe[1] = x.farbe[2] = x.farbe[3] = 255U;
            *ziel++ = x;
        }
    }
    c->Unmap(g_himmelVb, 0);
    std::vector<DrawCall> aufrufe;
    for (std::size_t i = 0; i < g_himmelRechtecke.size(); ++i) {
        for (const DrawCall& a : alleCalls) {
            if ((a.state.features & (kSky | kWolke)) == 0U || a.batch >= mesh.batches.size() || mesh.batches[a.batch].shader != g_himmelRechtecke[i].shader) { continue; }
            // FillCloudBox: "still don't want to draw the bottom" (tr_sky.cpp:526-528 OpenJK) - die Wolken ohne Unterseite.
            if ((a.state.features & kWolke) != 0U && g_himmelRechtecke[i].seite == 5) { continue; }
            DrawCall z = a;
            z.firstIndex = static_cast<std::uint32_t>(i * 6U);
            z.numIndexes = 6U;
            z.state.features = himmelMerkmale(a.state.features);
            z.state.depthWrite = false;
            z.state.depthTestOff = true;
            aufrufe.push_back(z);
        }
    }
    const UINT schritt = sizeof(HimmelBoxEcke);
    const UINT versatz = 0;
    c->IASetVertexBuffers(0, 1, &g_himmelVb, &schritt, &versatz);
    c->IASetIndexBuffer(g_himmelIb, DXGI_FORMAT_R32_UINT, 0);
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MinDepth = 1.0F;
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    return zeichneAufrufe(aufrufe, mesh, textures, geo, zeitSekunden, fehler);
}
}  // namespace

// rc608 Teil 13b/13c: Patch-LOD wie im Spiel. RB_SurfaceGrid nimmt je Bild nur die Spalten und Zeilen, deren Fehler
// hoechstens r_lodCurveError / Abstand ist (LodErrorForVolume: Abstand von lodOrigin entlang der Blickrichtung, minus
// lodRadius; lodOrigin mit der Stellung der Entity in die Welt, backEnd.ori). Die Wahl ist eine Zahl je Patch
// (patchLodWahl); geschrieben wird nur ein Patch, dessen Wahl sich geaendert hat. Die Dreiecke, die wegfallen, werden
// leer (alle Indizes 0) wie die verdeckten; verdeckte Patches bleiben leer. `ziel`: alle sichtbaren Patches in diese
// Indizes schreiben (danach laedt der Aufrufer sie ganz hoch), sonst je geaendertem Patch ein UpdateSubresource.
// `mover`: Stellung (welt) und Blickrichtung in der Welt eines Movers, sonst die Welt.
void patchLodSchreiben(const BspMesh& mesh, Netzpuffer& np, std::size_t nIdx, const float* kameraPos, const float* vorn, const MoverLod* mover,
                       std::uint32_t* ziel, ID3D11DeviceContext* c) {
    if (np.patchStand.size() != mesh.patches.size()) {
        np.patchStand.resize(mesh.patches.size());
        for (std::size_t i = 0; i < mesh.patches.size(); ++i) { np.patchStand[i] = patchLodVoll(mesh.patches[i]); }
    }
    const float* blick = mover != nullptr ? mover->vorn : vorn;
    if (kameraPos == nullptr || blick == nullptr) { return; }   // ohne Kamera bleibt, was im Puffer steht
    std::vector<int> spalten;
    std::vector<int> zeilen;
    std::vector<std::uint32_t> neu;
    for (const std::uint32_t ri : np.patchRuns) {
        const BspMesh::Run& r = mesh.runs[ri];
        if (static_cast<std::size_t>(r.firstIndex) + r.numIndexes > nIdx) { continue; }
        if (r.surface < np.ibMaske.size() && np.ibMaske[r.surface] != 0) { continue; }
        const BspMesh::PatchGitter& g = mesh.patches[static_cast<std::size_t>(r.patch)];
        float lodOrt[3] = {g.lodOrt[0], g.lodOrt[1], g.lodOrt[2]};
        if (mover != nullptr) {
            const float* w = mover->welt;   // zeilenweise wie baueMoverWelt
            for (int k = 0; k < 3; ++k) { lodOrt[k] = w[k * 4] * g.lodOrt[0] + w[k * 4 + 1] * g.lodOrt[1] + w[k * 4 + 2] * g.lodOrt[2] + w[k * 4 + 3]; }
        }
        const std::uint32_t wahl = patchLodWahl(g, lodOrt, kameraPos, blick, kRLodCurveError);
        std::uint32_t& stand = np.patchStand[static_cast<std::size_t>(r.patch)];
        if (wahl == stand && (ziel == nullptr || wahl == patchLodVoll(g))) { continue; }
        neu.clear();
        patchLodTabellen(g, lodOrt, kameraPos, blick, kRLodCurveError, spalten, zeilen);
        patchLodIndizes(g, spalten, zeilen, neu);
        neu.resize(r.numIndexes, 0U);
        if (ziel != nullptr) {
            std::copy(neu.begin(), neu.end(), ziel + r.firstIndex);
        } else {
            D3D11_BOX box{};
            box.left = r.firstIndex * 4U;
            box.right = (r.firstIndex + r.numIndexes) * 4U;
            box.top = 0;
            box.bottom = 1;
            box.front = 0;
            box.back = 1;
            ::bhed::render::hochladen(c, np.ib, 0, &box, neu.data(), 0, 0);
        }
        ++(mover != nullptr ? g_patchLodMover : g_patchLodAenderungen);
        stand = wahl;
    }
}

int zeichneKarte(const BspMesh& mesh, const TextureSet* textures,
                 const BspGeometry* geo, const float* viewProj,
                 const float* kameraPos, float zeitSekunden,
                 float helligkeit, float grundlicht, int netzId,
                 const float* vorn, const float* rechts, const float* hoch,
                 float fokus, std::string* fehler, int* uebersprungenAus,
                 Lage lage) {
    BHED_MESS("Karte zeichnen");
    // Die Marke ganz nach vorn: die Pruefschleife weiter unten laeuft ueber
    // die Stapel des Netzes, und wenn DIE abstuerzt, soll der Bericht es
    // sagen.
    // Beim letzten Absturz stand sie hinter der Schleife, und die Zeile im
    // Protokoll fehlte deshalb - was mich auf die falsche Faehrte brachte.
    setzeSchritt("Karte: Netz pruefen");
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || viewProj == nullptr ||
        mesh.indexes.empty() || mesh.verts.empty()) {
        if (fehler != nullptr) { *fehler = "kein Geraet oder kein Netz"; }
        return 0;
    }
    // --- Ist das Netz ueberhaupt fertig? ---------------------------------
    //
    // Beim Laden einer Mission wird es aufgebaut, waehrend die Ansicht
    // weiterlaeuft. Ein halbes Netz hat Stapel, die auf Ecken zeigen, die es
    // noch nicht gibt - und daraus wird ein Zugriff daneben.
    //
    // Der Rasterer hat das Problem nicht: er wird erst gerufen, wenn
    // `mapDirty` gesetzt ist, und das passiert nach dem Laden. Der GPU-Weg
    // steht an einer anderen Stelle im Ablauf und muss selbst nachsehen.
    for (const BspMesh::Batch& b : mesh.batches) {
        if (static_cast<std::size_t>(b.firstIndex) +
                static_cast<std::size_t>(b.numIndexes) > mesh.indexes.size()) {
            if (fehler != nullptr) { *fehler = "Netz noch unvollstaendig"; }
            return 0;
        }
    }

    // --- Die Ecken in die Form bringen, die der Shader erwartet ----------
    //
    // BspVertex hat eine andere Reihenfolge als VSIn (dort erst normal, dann
    // st). Umsortiert wird EINMAL beim Anlegen des Puffers, nicht je Bild -
    // und die Reihenfolge hier muss zum Eingabelayout in holeShader passen.
    struct Ecke {
        float pos[3];
        float normal[3];
        float uv[2];
        float uvLm[2];
        std::uint8_t farbe[4];
    };
    // Muss zum Eingabelayout passen (drei Stellen, eine Wahrheit).
    static_assert(sizeof(Ecke) == 44, "Eingabelayout erwartet 44 Byte je Ecke");

    // --- Die Groessen EINMAL lesen ---------------------------------------
    //
    // Sie standen dreimal einzeln da: fuer die Puffergroesse, fuer
    // `ecken.resize` und als Schleifengrenze. Waechst das Netz dazwischen -
    // und beim Laden einer Mission waechst es -, dann ist die Schleifengrenze
    // groesser als das Feld, und sie schreibt darueber hinaus.
    //
    // Gemeldet als:
    //
    //     ABSTURZ code 0xC0000005
    //       schreibend an Adresse 0x000000000007F804
    //       waehrend: Grafikschnittstelle starten
    //
    // Ein SCHREIBzugriff daneben, waehrend eine Mission geladen wurde und
    // der Schalter an war. Genau dieses Muster.
    //
    // Eine Kopie der Groesse loest das nicht vollstaendig - wenn der Vektor
    // umzieht, ist auch `.data()` von vorhin ungueltig. Deshalb steht unten
    // zusaetzlich eine Pruefung, dass ueberhaupt ein vollstaendiges Netz da
    // ist.
    setzeSchritt("Karte: Groessen lesen");
    const std::size_t nVerts = mesh.verts.size();
    const std::size_t nIdx = mesh.indexes.size();
    const std::size_t ibBytes = nIdx * sizeof(std::uint32_t);

    // Neu anlegen, wenn sich die Groesse geaendert hat - also bei einem
    // Kartenwechsel. Innerhalb einer Karte aendert sich das Netz nicht.
    // netzId 2 heisst: ein Mover, Puffer nach Netz. Sonst Karte oder
    // Effektnetz.
    // netzId 3 (rc604): die Halme der surfaceSprites, je Bild neu wie die
    // Effekte - ein eigener Puffer, damit sich beide nicht verdraengen.
    Netzpuffer& np = (netzId == 2) ? g_moverNetze[&mesh]
                                   : g_netz[(netzId == 1) ? 1 : (netzId == 3) ? 2 : 0];
    // Das Effektnetz aendert sich jedes Bild - DYNAMIC und ueberschreiben.
    // Die Karte aendert sich nur beim Kartenwechsel - IMMUTABLE.
    // Nur das Effektnetz ist dynamisch. Mover-Netze aendern sich nicht -
    // nur ihre Stellung, und die steht in der Matrix.
    const bool dyn = (netzId == 1 || netzId == 3);
    // --- Die Ecken VOR dem if -------------------------------------------
    //
    // Sie werden in beiden Zweigen gebraucht: beim Anlegen als Startinhalt,
    // beim Ueberschreiben als Quelle. Standen sie im ersten Zweig, war der
    // zweite nicht uebersetzbar - genau das hat shanks Bau gemeldet:
    //
    //     error C2065: "ecken": nichtdeklarierter Bezeichner
    //
    // Dieselbe Sorte Fehler wie das lokale `bs` in rc388. Dort hat ihn kein
    // Compiler gefunden, weil der Zeiger gueltig AUSSAH; hier bricht der Bau,
    // und das ist der bessere Fall.
    std::vector<Ecke> ecken;
    // --- REST3: welche Stapel verformt die CPU? ------------------------------
    // Shader mit autosprite/autosprite2 (spriteAufCpu): verformeTess (gpudraw.h) rechnet ihre ganze deformVertexes-Folge wie
    // RB_DeformTessGeometry, der Vertex-Shader reicht die Ecken durch.
    std::vector<char> cpuStapel(mesh.batches.size(), 0);
    std::size_t spriteZeichen = 0;
    if (textures != nullptr) {
        for (std::size_t b = 0; b < mesh.batches.size(); ++b) {
            const int platz = mesh.batches[b].shader;
            if (platz < 0 || static_cast<std::size_t>(platz) >= textures->byShader.size()) { continue; }
            if (spriteAufCpu(textures->byShader[static_cast<std::size_t>(platz)].deform2)) {
                cpuStapel[b] = 1;
                spriteZeichen += (b + 1U) * 7919U + 1U;
            }
        }
    }
    // Hat sich das Netz geaendert? Siehe Netzpuffer::quelleVerts.
    const bool anderesNetz = (np.quelleVerts != mesh.verts.data() ||
                              np.quelleIdx != mesh.indexes.data() ||
                              np.nVerts != nVerts || np.nIdx != nIdx ||
                              np.spriteZeichen != spriteZeichen);
    // --- REST3: die Abschnitte der CPU-Stapel -------------------------------
    //
    // Einmal je Netz: je Flaeche (mesh.runs; ohne Tabelle der ganze Stapel) die Ecken von der kleinsten bis zur groessten Nummer -
    // bspgeo.cpp legt die Ecken einer Flaeche in ihrer Reihenfolge hintereinander, also wie RB_SurfaceFace sie nach tess kopiert.
    // Patches (ihr Gitter waehlt je Bild seine Detailstufe) und Abschnitte, an denen AutospriteDeform im Spiel mit ERR_DROP
    // abbricht (Eckenzahl nicht durch vier teilbar, nicht sechs Indizes je Viereck), bleiben unverformt.
    if (anderesNetz || dyn) {
        np.cpuAbschnitte.clear();
        np.cpuIdx.clear();
        np.cpuEcken = 0;
        np.cpuStand.clear();
        np.cpuPatchRun.assign(mesh.runs.size(), 0);
        const auto abschnitt = [&](std::size_t b, std::uint32_t first, std::uint32_t count) {
            if (count == 0U || static_cast<std::size_t>(first) + count > nIdx) { return; }
            std::uint32_t lo = ~0U;
            std::uint32_t hi = 0U;
            for (std::uint32_t q = 0; q < count; ++q) {
                const std::uint32_t id = mesh.indexes[first + q];
                if (id >= nVerts) { return; }
                lo = std::min(lo, id);
                hi = std::max(hi, id);
            }
            const std::uint32_t n = hi - lo + 1U;
            const DeformZusatz& z = textures->byShader[static_cast<std::size_t>(mesh.batches[b].shader)].deform2;
            bool sprite1 = false;
            for (int i = 0; i < z.anzahl; ++i) { sprite1 = sprite1 || z.eintraege[i].art == kFolgeSprite; }
            if (sprite1 && ((n & 3U) != 0U || count != (n >> 2U) * 6U)) { return; }
            np.cpuAbschnitte.push_back({first, count, lo, n, static_cast<std::uint32_t>(np.cpuEcken), static_cast<std::uint32_t>(b)});
            np.cpuEcken += n;
        };
        for (std::size_t b = 0; b < mesh.batches.size() && spriteZeichen != 0U; ++b) {
            if (cpuStapel[b] == 0) { continue; }
            const BspMesh::Batch& bt = mesh.batches[b];
            if (bt.numRuns > 0U && !mesh.runs.empty()) {
                for (std::uint32_t k = 0; k < bt.numRuns; ++k) {
                    const std::size_t at = static_cast<std::size_t>(bt.firstRun) + k;
                    if (at >= mesh.runs.size()) { break; }
                    const BspMesh::Run& r = mesh.runs[at];
                    if (r.patch >= 0) {
                        // REST3b: RB_DeformTessGeometry gilt fuer jede Flaeche, auch ein Gitter (RB_SurfaceGrid legt es in tess). Platz
                        // fuer das volle Gitter; welche Zeilen und Spalten, waehlt jedes Bild (rechnePatch). AutospriteDeform bricht dort im
                        // Spiel ab, ausser bei 2 x 2 Ecken (ERR_DROP) - dann zeichnet die Vorschau das Gitter unverformt.
                        if (static_cast<std::size_t>(r.patch) >= mesh.patches.size() || static_cast<std::size_t>(r.firstIndex) + r.numIndexes > nIdx) { continue; }
                        const BspMesh::PatchGitter& g = mesh.patches[static_cast<std::size_t>(r.patch)];
                        const auto n = static_cast<std::uint32_t>(g.breite * g.hoehe);
                        if (n == 0U || static_cast<std::size_t>(g.ersteEcke) + n > nVerts) { continue; }
                        np.cpuAbschnitte.push_back({r.firstIndex, r.numIndexes, g.ersteEcke, n, static_cast<std::uint32_t>(np.cpuEcken),
                                                    static_cast<std::uint32_t>(b), r.patch, static_cast<std::uint32_t>(at)});
                        np.cpuEcken += n;
                        np.cpuPatchRun[at] = 1;
                        continue;
                    }
                    abschnitt(b, r.firstIndex, r.numIndexes);
                }
            } else {
                abschnitt(b, bt.firstIndex, bt.numIndexes);
            }
        }
        if (!np.cpuAbschnitte.empty()) { np.cpuIdx = mesh.indexes; }
    }
    // Die Sicht wie backEnd.viewParms.ori fuer verformeTess: left = axis[1] = -rechts, up = axis[2], forward = axis[0]; an einem
    // Mover im Raum des Modells (zeichneMover dreht sie wie GlobalVectorToLocal), die Normale des Plaettchens aus der Welt.
    SpriteSicht sicht;
    {
        const float* vw = (netzId == 2 && g_moverLod != nullptr && g_moverLod->vorn != nullptr) ? g_moverLod->vorn : vorn;
        for (int k = 0; k < 3; ++k) {
            sicht.links[k] = (rechts != nullptr) ? -rechts[k] : 0.0F;
            sicht.hoch[k] = (hoch != nullptr) ? hoch[k] : 0.0F;
            sicht.vorn[k] = (vorn != nullptr) ? vorn[k] : 0.0F;
            sicht.vornWelt[k] = (vw != nullptr) ? vw[k] : 0.0F;
        }
        sicht.spiegel = g_spiegelnd;
    }
    if (netzId == 2 && np.cpuEcken > 0U && g_moverLod != nullptr && g_moverLod->welt != nullptr) {
        g_spriteProbe.da = true;
        std::copy(g_moverLod->welt, g_moverLod->welt + 16, g_spriteProbe.welt);
        std::copy(g_spriteProbeWelt, g_spriteProbeWelt + 9, g_spriteProbe.weltAchsen);
        g_spriteProbe.sicht = sicht;
    }
    std::vector<float> cpuStand;
    if (np.cpuEcken > 0U) {
        cpuStand = {zeitSekunden, sicht.links[0], sicht.links[1], sicht.links[2], sicht.hoch[0], sicht.hoch[1], sicht.hoch[2],
                    sicht.vorn[0], sicht.vorn[1], sicht.vorn[2], sicht.vornWelt[0], sicht.vornWelt[1], sicht.vornWelt[2],
                    sicht.spiegel ? 1.0F : 0.0F};
        if (std::any_of(np.cpuAbschnitte.begin(), np.cpuAbschnitte.end(), [](const Netzpuffer::CpuAbschnitt& a) { return a.patch >= 0; })) {
            // REST3b: die Detailstufe eines Patches haengt am Augpunkt und an der Stellung (LodErrorForVolume)
            for (int k = 0; k < 3; ++k) { cpuStand.push_back(kameraPos != nullptr ? kameraPos[k] : 0.0F); }
            if (netzId == 2 && g_moverLod != nullptr && g_moverLod->welt != nullptr) {
                cpuStand.insert(cpuStand.end(), g_moverLod->welt, g_moverLod->welt + 16);
            }
        }
    }
    // REST3b: ein Patch auf dem CPU-Weg - Zeilen und Spalten wie patchLodSchreiben (LodErrorForVolume, am Mover mit seiner Stellung),
    // tess wie RB_SurfaceGrid (gitterTess), dann RB_DeformTessGeometry (verformeTess). Bricht AutospriteDeform im Spiel ab, bleibt das
    // Gitter unverformt. Die Indizes zeigen auf die Ecken ab cpuStart, der Rest des Abschnitts wird leer (0) wie bei patchLodIndizes.
    const auto rechnePatch = [&](const Netzpuffer::CpuAbschnitt& a, Ecke* ziel) {
        const BspMesh::PatchGitter& g = mesh.patches[static_cast<std::size_t>(a.patch)];
        float lodOrt[3] = {g.lodOrt[0], g.lodOrt[1], g.lodOrt[2]};
        const bool amMover = netzId == 2 && g_moverLod != nullptr && g_moverLod->welt != nullptr;
        if (amMover) {
            const float* w = g_moverLod->welt;
            for (int k = 0; k < 3; ++k) { lodOrt[k] = w[k * 4] * g.lodOrt[0] + w[k * 4 + 1] * g.lodOrt[1] + w[k * 4 + 2] * g.lodOrt[2] + w[k * 4 + 3]; }
        }
        const float* blick = amMover && g_moverLod->vorn != nullptr ? g_moverLod->vorn : vorn;
        std::vector<int> spalten;
        std::vector<int> zeilen;
        if (kameraPos != nullptr && blick != nullptr) {
            patchLodTabellen(g, lodOrt, kameraPos, blick, kRLodCurveError, spalten, zeilen);
        } else {
            for (int s = 0; s < g.breite; ++s) { spalten.push_back(s); }
            for (int z2 = 0; z2 < g.hoehe; ++z2) { zeilen.push_back(z2); }
        }
        std::vector<TessEcke> gitter(a.eckenZahl);
        for (std::uint32_t i = 0; i < a.eckenZahl; ++i) {
            const BspVertex& v = mesh.verts[a.ersteEcke + i];
            TessEcke& e = gitter[i];
            std::copy(v.xyz, v.xyz + 3, e.xyz);
            std::copy(v.normal, v.normal + 3, e.normal);
            std::copy(v.st, v.st + 2, e.st);
            std::copy(v.lightmap, v.lightmap + 2, e.lm);
            std::copy(v.colour, v.colour + 4, e.farbe);
        }
        std::vector<TessEcke> te;
        std::vector<std::uint32_t> idx;
        gitterTess(gitter, g.breite, spalten, zeilen, te, idx);
        const DeformZusatz& z = textures->byShader[static_cast<std::size_t>(mesh.batches[a.batch].shader)].deform2;
        if (verformeTess(z, zeitSekunden, sicht, te, idx)) {
            g_spritePatchEcken += static_cast<long long>(te.size());
        } else {
            gitterTess(gitter, g.breite, spalten, zeilen, te, idx);   // im Spiel ERR_DROP
        }
        for (std::size_t i = 0; i < te.size() && i < a.eckenZahl; ++i) {
            const TessEcke& tq = te[i];
            Ecke& e = ziel[a.cpuStart + i];
            std::copy(tq.xyz, tq.xyz + 3, e.pos);
            std::copy(tq.normal, tq.normal + 3, e.normal);
            std::copy(tq.st, tq.st + 2, e.uv);
            std::copy(tq.lm, tq.lm + 2, e.uvLm);
            std::copy(tq.farbe, tq.farbe + 4, e.farbe);
        }
        for (std::uint32_t q = 0; q < a.numIndexes; ++q) {
            np.cpuIdx[a.firstIndex + q] = q < idx.size() ? static_cast<std::uint32_t>(nVerts) + a.cpuStart + idx[q] : 0U;
        }
    };
    // Die verformten Ecken der Abschnitte (ab cpuStart) und ihre Indizes in np.cpuIdx (auf nVerts + cpuStart + Nummer in tess).
    const auto rechneCpu = [&](Ecke* ziel) {
        std::vector<TessEcke> te;
        std::vector<std::uint32_t> idx;
        for (const Netzpuffer::CpuAbschnitt& a : np.cpuAbschnitte) {
            if (a.patch >= 0) {
                rechnePatch(a, ziel);
                continue;
            }
            g_spriteCpuEcken += a.eckenZahl;
            te.assign(a.eckenZahl, TessEcke{});
            for (std::uint32_t i = 0; i < a.eckenZahl; ++i) {
                const BspVertex& v = mesh.verts[a.ersteEcke + i];
                TessEcke& t = te[i];
                std::copy(v.xyz, v.xyz + 3, t.xyz);
                std::copy(v.normal, v.normal + 3, t.normal);
                std::copy(v.st, v.st + 2, t.st);
                std::copy(v.lightmap, v.lightmap + 2, t.lm);
                std::copy(v.colour, v.colour + 4, t.farbe);
            }
            idx.resize(a.numIndexes);
            for (std::uint32_t q = 0; q < a.numIndexes; ++q) { idx[q] = mesh.indexes[a.firstIndex + q] - a.ersteEcke; }
            const DeformZusatz& z = textures->byShader[static_cast<std::size_t>(mesh.batches[a.batch].shader)].deform2;
            (void)verformeTess(z, zeitSekunden, sicht, te, idx);   // die Abbruchfaelle sind oben schon ausgelassen
            for (std::uint32_t i = 0; i < a.eckenZahl; ++i) {
                const TessEcke& t = te[i];
                Ecke& e = ziel[a.cpuStart + i];
                std::copy(t.xyz, t.xyz + 3, e.pos);
                std::copy(t.normal, t.normal + 3, e.normal);
                std::copy(t.st, t.st + 2, e.uv);
                std::copy(t.lm, t.lm + 2, e.uvLm);
                std::copy(t.farbe, t.farbe + 4, e.farbe);
            }
            for (std::uint32_t q = 0; q < a.numIndexes; ++q) {
                np.cpuIdx[a.firstIndex + q] = static_cast<std::uint32_t>(nVerts) + a.cpuStart + idx[q];
            }
        }
    };
    const std::size_t vbBytes = (nVerts + np.cpuEcken) * sizeof(Ecke);
    // --- EINE Bedingung, aus der die andere folgt ----------------------
    //
    // Hier standen zwei Ausdruecke, die dasselbe entscheiden sollten:
    //
    //   brauchtEcken = vb==0 || vbGroesse != vbBytes || dynamisch != dyn || dyn
    //   vbZuKlein    = vb==0 || vbGroesse <  vbBytes || dynamisch != dyn
    //                  || (!dyn && anderesNetz)
    //
    // Der Fall, in dem sie auseinanderlaufen: ein FESTES Netz wird gegen ein
    // anderes GLEICHER GROESSE getauscht. Alle Mover teilen sich Netzplatz 2;
    // haben zwei gleich viele Ecken, ist `vbGroesse == vbBytes`, aber
    // `anderesNetz` steht. Dann ist `brauchtEcken` falsch - niemand baut die
    // Ecken - und `vbZuKlein` wahr - der Puffer wird neu angelegt, mit einer
    // LEEREN Eckenliste.
    //
    // Genau das stand auf shanks Bild zu rc437:
    //   "GPU: Ecken fehlen - die beiden Bedingungen sind auseinandergelaufen"
    //
    // Die Meldung aus rc425 hat also getan, wozu sie da war. Die Bedingungen
    // gleichzuhalten hat sie nicht geschafft - dafuer waren es zwei.
    //
    // Jetzt ist es EINE: `vbZuKlein` wird zuerst gerechnet, `brauchtEcken`
    // folgt daraus. Ecken braucht man genau dann, wenn der Puffer neu
    // angelegt (`vbZuKlein`) oder ueberschrieben wird (`dyn`).
    const std::size_t vbPlatz = ((vbBytes + 65535U) / 65536U) * 65536U;
    const bool vbZuKlein = (np.vb == nullptr || np.vbGroesse < vbBytes ||
                            np.dynamisch != dyn ||
                            // Ein festes Netz wird beim Wechsel NEU angelegt:
                            // es ist IMMUTABLE und laesst sich nicht
                            // ueberschreiben.
                            (!dyn && anderesNetz));
    // Das Effektnetz ist im selben Bild dasselbe - Deckend, Gemischt und die
    // Nebenbilder (Spiegel, Portal, Vorschau) laden es nicht noch einmal hoch.
    // REST3: ausser die CPU-Ecken gehoeren zu einer anderen Sicht (Spiegel, Portal).
    const bool schonDiesesBild = dyn && !vbZuKlein && np.ib != nullptr && np.dynBild == g_bildNummer &&
                                 !anderesNetz && np.ibGroesse >= ibBytes && cpuStand == np.cpuStand;
    const bool brauchtEcken = (vbZuKlein || (dyn && !schonDiesesBild));
    // REST3: die CPU-Ecken neu rechnen, wenn der Puffer neu gefuellt wird oder sich Zeit oder Sicht geaendert haben.
    std::vector<Ecke> cpuDaten;
    if (np.cpuEcken > 0U && (brauchtEcken || cpuStand != np.cpuStand)) {
        setzeSchritt("Karte: deformVertexes auf der CPU");
        cpuDaten.resize(np.cpuEcken);
        rechneCpu(cpuDaten.data());
        np.cpuStand = cpuStand;
        const auto* roh = reinterpret_cast<const std::uint8_t*>(cpuDaten.data());
        np.cpuDaten = std::make_shared<const std::vector<std::uint8_t>>(roh, roh + cpuDaten.size() * sizeof(Ecke));
    }
    if (netzId == 2 && np.cpuEcken > 0U && np.cpuDaten && g_moverLod != nullptr && g_moverLod->welt != nullptr) {
        // REST3b: Sicht und Ecken dieser Instanz fuer den Gluehdurchgang (CpuInstanz); aeltere Bilder fallen weg
        std::erase_if(g_cpuInstanzen, [](const CpuInstanz& i) { return i.bild != g_bildNummer; });
        CpuInstanz neu;
        neu.mesh = &mesh;
        std::copy(g_moverLod->welt, g_moverLod->welt + 16, neu.welt.begin());
        neu.bild = g_bildNummer;
        neu.stand = np.cpuStand;
        neu.daten = np.cpuDaten;
        const auto gleich = std::find_if(g_cpuInstanzen.begin(), g_cpuInstanzen.end(),
                                         [&](const CpuInstanz& i) { return i.mesh == neu.mesh && i.welt == neu.welt; });
        if (gleich != g_cpuInstanzen.end()) {
            *gleich = std::move(neu);
        } else {
            g_cpuInstanzen.push_back(std::move(neu));
        }
    }
    if (brauchtEcken) {
        setzeSchritt("Karte: Ecken umsortieren");
        // --- Zeiger und Anzahl ZUSAMMEN festhalten ------------------------
        //
        // Gemeldet: Absturz mit der Marke "Karte: Ecken umsortieren",
        // LESEND an einer gueltig aussehenden Adresse - beim Drehen an der
        // Detailstufe und beim Bewegen der Zeitleiste. Beides baut das Netz
        // neu.
        //
        // `nVerts` wurde oben gelesen, `mesh.verts[i]` hier - dazwischen kann
        // der Vektor umgezogen sein, und dann zeigt der alte Speicher ins
        // Leere. Ein Zeiger, der zu einer anderen Anzahl gehoert, ist die
        // haeufigste Form dieses Fehlers.
        //
        // Beides zusammen holen und NICHT mehr auf `mesh` zugreifen.
        const BspVertex* quelle = mesh.verts.data();
        const std::size_t anzahl = std::min(nVerts, mesh.verts.size());
        if (quelle == nullptr || anzahl == 0) {
            if (fehler != nullptr) { *fehler = "Netz waehrend des Lesens veraendert"; }
            return 0;
        }
        ecken.resize(anzahl);
        for (std::size_t i = 0; i < anzahl; ++i) {
            const BspVertex& v = quelle[i];
            Ecke& e = ecken[i];
            for (int k = 0; k < 3; ++k) {
                e.pos[k] = v.xyz[k];
                e.normal[k] = v.normal[k];
            }
            e.uv[0] = v.st[0];
            e.uv[1] = v.st[1];
            e.uvLm[0] = v.lightmap[0];
            e.uvLm[1] = v.lightmap[1];
            for (int k = 0; k < 4; ++k) { e.farbe[k] = v.colour[k]; }
        }
        // REST3: hinter den Ecken des Netzes die von der CPU verformten
        ecken.resize(nVerts + np.cpuEcken);
        std::copy(cpuDaten.begin(), cpuDaten.end(), ecken.begin() + static_cast<std::ptrdiff_t>(nVerts));
    }
    const bool ibNeu = (np.ib == nullptr || np.ibGroesse < ibBytes ||
                        (!dyn && anderesNetz));
    // REST3: die Indizes der CPU-Abschnitte zeigen hinter die Ecken des Netzes (rechneCpu)
    const std::uint32_t* idxDaten = np.cpuIdx.empty() ? mesh.indexes.data() : np.cpuIdx.data();

    // --- Nicht bei jeder Groessenaenderung neu anlegen -------------------
    //
    // Das Effektnetz aendert seine Groesse in JEDEM Bild. Mit einer Pruefung
    // auf Gleichheit wurde der Puffer bei 240 Bildern je Sekunde 240-mal
    // freigegeben und neu angelegt.
    //
    // Direct3D gibt einen Puffer nicht sofort frei - es wartet, bis die
    // Grafikkarte mit ihm fertig ist. Bei diesem Tempo staut sich das, bis
    // der Speicher voll ist. Gemeldet als: "ich kann die Map sehen und die
    // Kamera drehen, dann freezed es und crashed" - erst langsam, dann tot.
    //
    // Deshalb waechst der Puffer nur und schrumpft nie: passt der Inhalt
    // hinein, bleibt er. Aufgerundet auf 64 KiB, damit auch das Wachsen
    // selten ist.
    if (vbZuKlein) {
        if (np.vb != nullptr) { np.vb->Release(); np.vb = nullptr; }
        D3D11_BUFFER_DESC bd{};
        // Beim festen Netz genau passend, beim dynamischen mit Reserve.
        bd.ByteWidth = static_cast<UINT>(dyn ? vbPlatz : vbBytes);
        // REST3: mit CPU-Ecken DEFAULT - sie werden je Sicht nachgeschrieben (UpdateSubresource unten)
        bd.Usage = dyn ? D3D11_USAGE_DYNAMIC : (np.cpuEcken > 0U ? D3D11_USAGE_DEFAULT : D3D11_USAGE_IMMUTABLE);
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        // Nicht `: 0U` - der eine Zweig waere ein Aufzaehlungswert, der
        // andere eine Zahl. GCC beanstandet das unter -Wextra, MSVC bei /W4.
        bd.CPUAccessFlags =
            dyn ? static_cast<UINT>(D3D11_CPU_ACCESS_WRITE) : 0U;
        D3D11_SUBRESOURCE_DATA sd{};
        sd.pSysMem = ecken.data();
        // Ein IMMUTABLE-Puffer OHNE Startinhalt ist nicht erlaubt - und genau
        // das passiert, wenn `ecken` leer blieb, weil `brauchtEcken` und
        // `vbZuKlein` auseinandergelaufen sind. Lieber hier melden.
        if (!dyn && ecken.empty()) {
            if (fehler != nullptr) {
                *fehler = "Ecken fehlen - die beiden Bedingungen sind "
                          "auseinandergelaufen";
            }
            return 0;
        }
        if (FAILED(d->CreateBuffer(&bd, dyn ? nullptr : &sd, &np.vb))) {
            if (fehler != nullptr) { *fehler = "Vertexpuffer nicht anlegbar"; }
            return 0;
        }
        np.vbGroesse = dyn ? vbPlatz : vbBytes;
        // Der Name landet in jeder Meldung der Debugschicht und in
        // RenderDoc. Ohne ihn heisst der Puffer dort `<unnamed>`.
        benenne(np.vb, netzId == 0   ? "Ecken: Karte"
                       : netzId == 1 ? "Ecken: Effekte"
                       : netzId == 3 ? "Ecken: Gras"
                                     : "Ecken: Mover");
        np.dynamisch = dyn;
    }
    // Ein DYNAMISCHER Puffer wird ohne Inhalt angelegt - also auch im Bild
    // des Anlegens fuellen. Vorher stand hier `else if`, und im ersten Bild
    // (und bei jedem Wachsen) zeichnete der deckende Durchgang aus einem
    // leeren Puffer (Code-Pruefung rc592).
    if (dyn && !schonDiesesBild) {
        // Gleiche Groesse, neuer Inhalt: ueberschreiben statt neu anlegen.
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(c->Map(np.vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            std::memcpy(m.pData, ecken.data(), vbBytes);
            c->Unmap(np.vb, 0);
        }
    } else if (!dyn && !vbZuKlein && !cpuDaten.empty()) {
        // REST3: nur die CPU-Ecken hinter dem Netz nachschreiben
        D3D11_BOX box{};
        box.left = static_cast<UINT>(nVerts * sizeof(Ecke));
        box.right = static_cast<UINT>(vbBytes);
        box.bottom = 1;
        box.back = 1;
        c->UpdateSubresource(np.vb, 0, &box, cpuDaten.data(), 0, 0);
    }
    setzeSchritt("Karte: Indexpuffer");
    const std::size_t ibPlatz = ((ibBytes + 65535U) / 65536U) * 65536U;
    if (ibNeu) {
        // Eine Zeile, nicht zwei: hier standen zwei Freigaben desselben
        // Zeigers hintereinander, von denen die erste wirkungslos war.
        if (np.ib != nullptr) { np.ib->Release(); np.ib = nullptr; }
        if (np.ibAlt != nullptr) { np.ibAlt->Release(); np.ibAlt = nullptr; }   // rc608 Teil 12: gehoerte zum alten Netz
        np.ibMaskeDa = false;
        np.ibAltDa = false;
        np.patchStand.clear();
        np.patchStandAlt.clear();
        np.patchRuns.clear();
        for (std::size_t i = 0; i < mesh.runs.size(); ++i) {
            const BspMesh::Run& r = mesh.runs[i];
            if (r.patch >= 0 && static_cast<std::size_t>(r.patch) < mesh.patches.size() && static_cast<std::size_t>(r.firstIndex) + r.numIndexes <= nIdx &&
                (i >= np.cpuPatchRun.size() || np.cpuPatchRun[i] == 0)) {   // REST3b: ohne die Patches auf dem CPU-Weg
                np.patchRuns.push_back(static_cast<std::uint32_t>(i));
            }
        }
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = static_cast<UINT>(dyn ? ibPlatz : ibBytes);
        // Die Karte: UpdateSubresource, wenn sich hinter Portalen etwas aendert; Karte und Mover mit Patches auch fuer die
        // Wahl der Patch-Gitter je Bild (rc608 Teil 13c).
        bd.Usage = dyn ? D3D11_USAGE_DYNAMIC : ((netzId == 0 || (netzId == 2 && !mesh.patches.empty())) ? D3D11_USAGE_DEFAULT : D3D11_USAGE_IMMUTABLE);
        bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
        // Nicht `: 0U` - der eine Zweig waere ein Aufzaehlungswert, der
        // andere eine Zahl. GCC beanstandet das unter -Wextra, MSVC bei /W4.
        bd.CPUAccessFlags =
            dyn ? static_cast<UINT>(D3D11_CPU_ACCESS_WRITE) : 0U;
        D3D11_SUBRESOURCE_DATA sd{};
        sd.pSysMem = idxDaten;
        if (FAILED(d->CreateBuffer(&bd, dyn ? nullptr : &sd, &np.ib))) {
            if (fehler != nullptr) { *fehler = "Indexpuffer nicht anlegbar"; }
            return 0;
        }
        np.ibGroesse = dyn ? ibPlatz : ibBytes;
        benenne(np.ib, netzId == 0   ? "Indizes: Karte"
                       : netzId == 1 ? "Indizes: Effekte"
                       : netzId == 3 ? "Indizes: Gras"
                                     : "Indizes: Mover");
    }
    // Hinter Portalen: die Dreiecke dieser Flaechen werden leer (alle Indizes gleich).
    if (netzId == 0 && (ibNeu || np.verdecktStand != g_verdecktStand)) {
        np.verdecktStand = g_verdecktStand;
        static const std::vector<char> kAllesSichtbar;
        const bool mitMaske = geo == g_verdecktGeo && geo != nullptr && g_verdeckt.size() == geo->surfaces.size();
        const std::vector<char>& maske = mitMaske ? g_verdeckt : kAllesSichtbar;
        const auto tauscheFaecher = [&np] {
            std::swap(np.ib, np.ibAlt);
            std::swap(np.ibMaske, np.ibAltMaske);
            std::swap(np.ibMaskeDa, np.ibAltDa);
            std::swap(np.patchStand, np.patchStandAlt);
        };
        // rc608 Teil 12: Steht diese Maske schon in einem der beiden Puffer, ist ihr Inhalt fertig - nur binden.
        if (np.ibMaskeDa && np.ibMaske == maske) {
            // unveraendert
        } else if (np.ibAltDa && np.ibAlt != nullptr && np.ibAltMaske == maske) {
            tauscheFaecher();
        } else {
            if (np.ibMaskeDa) {
                // Das jetzige wird das vorige; gefuellt wird das andere (beim ersten Mal neu angelegt, gleich gross).
                tauscheFaecher();
                if (np.ib == nullptr) {
                    D3D11_BUFFER_DESC bd{};
                    bd.ByteWidth = static_cast<UINT>(np.ibGroesse);
                    bd.Usage = D3D11_USAGE_DEFAULT;
                    bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
                    if (FAILED(d->CreateBuffer(&bd, nullptr, &np.ib))) {
                        tauscheFaecher();   // kein zweiter Puffer: wie bisher den einen neu fuellen
                    } else {
                        benenne(np.ib, "Indizes: Karte (zweite Sicht)");
                    }
                }
            }
            std::vector<std::uint32_t> neu(idxDaten, idxDaten + nIdx);
            if (mitMaske) {
                for (const BspMesh::Run& r : mesh.runs) {
                    if (r.surface < g_verdeckt.size() && g_verdeckt[r.surface] != 0 && static_cast<std::size_t>(r.firstIndex) + r.numIndexes <= nIdx) {
                        std::fill_n(neu.begin() + static_cast<std::ptrdiff_t>(r.firstIndex), r.numIndexes, 0U);
                    }
                }
            }
            np.ibMaske = maske;
            np.ibMaskeDa = true;
            // rc608 Teil 13c: die Patch-Gitter dieses Bildes gleich mit hinein - ein Hochladen statt eines je Patch danach.
            np.patchStand.clear();
            patchLodSchreiben(mesh, np, nIdx, kameraPos, vorn, nullptr, neu.data(), c);
            ::bhed::render::hochladen(c, np.ib, 0, nullptr, neu.data(), static_cast<UINT>(ibBytes), 0);
        }
    }
    // rc608 Teil 13b: Patch-LOD wie im Spiel (patchLodSchreiben), fuer die Welt und fuer Mover (rc608 Teil 13c).
    if ((netzId == 0 || netzId == 2) && !np.patchRuns.empty()) {
        patchLodSchreiben(mesh, np, nIdx, kameraPos, vorn, netzId == 2 ? g_moverLod : nullptr, nullptr, c);
    }
    // REST3b: die Indizes der Patches auf dem CPU-Weg (ihre Detailstufe dieses Bildes, rechnePatch); verdeckte bleiben leer
    if (!dyn && np.ib != nullptr && !np.cpuIdx.empty()) {
        for (const Netzpuffer::CpuAbschnitt& a : np.cpuAbschnitte) {
            if (a.patch < 0) { continue; }
            const BspMesh::Run& r = mesh.runs[a.run];
            if (r.surface < np.ibMaske.size() && np.ibMaske[r.surface] != 0) { continue; }
            D3D11_BOX box{};
            box.left = a.firstIndex * 4U;
            box.right = (a.firstIndex + a.numIndexes) * 4U;
            box.bottom = 1;
            box.back = 1;
            ::bhed::render::hochladen(c, np.ib, 0, &box, np.cpuIdx.data() + a.firstIndex, 0, 0);
        }
    }
    np.quelleVerts = mesh.verts.data();
    np.quelleIdx = mesh.indexes.data();
    np.nVerts = nVerts;
    np.nIdx = nIdx;
    np.spriteZeichen = spriteZeichen;
    if (dyn && !schonDiesesBild) {
        // Immer schreiben - auch direkt nach dem Anlegen, weil der
        // dynamische Puffer leer erzeugt wird. Nur nicht ein zweites Mal im
        // selben Bild (schonDiesesBild).
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(c->Map(np.ib, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            std::memcpy(m.pData, idxDaten, ibBytes);
            c->Unmap(np.ib, 0);
        }
        np.dynBild = g_bildNummer;
    }

    // --- Die beiden Konstantenpuffer -------------------------------------
    //
    // D3D11 verlangt Vielfache von 16 Byte. Die Groessen stehen deshalb
    // aufgerundet da, nicht als sizeof.
    auto legeCb = [&](ID3D11Buffer** ziel, UINT bytes) {
        if (*ziel != nullptr) { return true; }
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = (bytes + 15U) & ~15U;
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        return SUCCEEDED(d->CreateBuffer(&bd, nullptr, ziel));
    };
    // JeBild: float4x4 + float3 + float = 20 float.
    // 40 float - siehe die Lagentabelle beim Fuellen. Nicht 38: die
    // Ausrichtungsluecken zaehlen mit.
    if (!legeCb(&g_cbBild, 44U * 4U) ||
        !legeCb(&g_cbStapel, static_cast<UINT>(kKonstFloats) * 4U)) {
        if (fehler != nullptr) { *fehler = "Konstantenpuffer nicht anlegbar"; }
        return 0;
    }
    if (g_sampler == nullptr) {
        D3D11_SAMPLER_DESC sd{};
        // r_ext_texture_filter_anisotropic 16 (Vorgabe in OpenJK und Movie Duels, "16 of 16" im Protokoll).
        sd.Filter = D3D11_FILTER_ANISOTROPIC;
        sd.MaxAnisotropy = 16;
        sd.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        d->CreateSamplerState(&sd, &g_sampler);
    }
    (void)randAbtasterAnlegen(d);

    // JeBild fuellen.
    setzeSchritt("Karte: Konstanten fuellen");
    {
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            auto* f = static_cast<float*>(m.pData);
            std::memcpy(f, viewProj, 16U * sizeof(float));
            f[16] = (kameraPos != nullptr) ? kameraPos[0] : 0.0F;
            f[17] = (kameraPos != nullptr) ? kameraPos[1] : 0.0F;
            f[18] = (kameraPos != nullptr) ? kameraPos[2] : 0.0F;
            f[19] = zeitSekunden;
            f[20] = helligkeit;
            f[21] = grundlicht;
            // Die Groessen fuer den Himmel - dieselben wie die Handrechnung
            // des Rasterers. Die Fuellwerte dazwischen sind nicht Zierde:
            // HLSL laesst ein float3 keinen Viererblock ueberschreiten.
            // --- Die Lagen sind NICHT fortlaufend ----------------------
            //
            // HLSL laesst ein float3 keine 16-Byte-Grenze ueberschreiten.
            // `gVorn` stuende bei 26 - das waere 26,27,28 ueber die Grenze
            // bei 28 hinweg -, also schiebt HLSL es auf 28. Dasselbe fuer
            // die beiden anderen Achsen.
            //
            // Ich habe fortlaufend geschrieben. Die Folge war ein Himmel aus
            // radialen Strahlen: `d = gVorn + gRechts*a + gHoch*b` bekam
            // Muell fuer die Achsen, uebrig blieb ein reiner Bildschirm-
            // faecher - genau das Muster im Bild.
            //
            //   Feld            HLSL   vorher (falsch)
            //   gHalb             22     22
            //   gFokus            24     24
            //   gVorn             28     26
            //   gRechts           32     30
            //   gHoch             36     34
            f[22] = static_cast<float>(g_zielW) * 0.5F;   // halfW
            f[23] = static_cast<float>(g_zielH) * 0.5F;   // halfH
            f[24] = fokus;
            f[25] = 0.0F;
            f[26] = 0.0F;  f[27] = 0.0F;
            // --- Die Achsen duerfen fehlen -----------------------------
            //
            // `zeichneMover` uebergibt nullptr: ein Mover braucht keinen
            // Himmel, und die Achsen werden nur dafuer gelesen.
            //
            // Hier stand der Zugriff OHNE Pruefung. Gemeldet als:
            //
            //     ABSTURZ code 0xC0000005
            //       lesend an Adresse 0x0000000000000000
            //       GPU-Weg zuletzt: Karte: Indexpuffer
            //
            // Die Marke stand auf "Indexpuffer", weil danach keine mehr
            // kommt - das Fuellen der Konstanten hatte keine eigene.
            auto achse = [&](const float* a, int k) {
                return (a != nullptr) ? a[k] : 0.0F;
            };
            f[28] = achse(vorn, 0);   f[29] = achse(vorn, 1);
            f[30] = achse(vorn, 2);   f[31] = 0.0F;
            f[32] = achse(rechts, 0); f[33] = achse(rechts, 1);
            f[34] = achse(rechts, 2); f[35] = 0.0F;
            f[36] = achse(hoch, 0);   f[37] = achse(hoch, 1);
            f[38] = achse(hoch, 2);   f[39] = 0.0F;
            // Schnittebene (rc593) - im Spiegeldurchgang die Spiegelebene.
            f[40] = g_clip[0];        f[41] = g_clip[1];
            f[42] = g_clip[2];        f[43] = g_clip[3];
            // Merken, damit zeichneFigur nur die Matrix austauschen kann.
            std::memcpy(g_bildDaten, f, sizeof(g_bildDaten));
            g_bildDatenDa = true;
            c->Unmap(g_cbBild, 0);
        }
    }

    // --- Die geprüfte Liste abarbeiten ------------------------------------
    setzeSchritt("Karte: Zeichenliste bauen");
    const std::vector<DrawCall>& alleCalls = zeichenliste(mesh, textures, zeitSekunden);
    std::vector<DrawCall> calls = nurLage(alleCalls, lage);
    if (calls.empty()) {
        // Eine LEERE LAGE ist kein Fehler.
        //
        // Ein Netz ganz ohne gemischte Flaechen - die meisten Mover - hat im
        // zweiten Durchgang nichts zu tun. Nur wenn die VOLLE Liste leer ist,
        // stimmt etwas nicht; sonst stuende bei jedem Bild "die Zeichenliste
        // ist leer" im Panel, und die Meldung waere wertlos.
        //
        // Auch ein MOVER ohne zeichenbare Flaeche ist keiner: ein Brush-
        // Modell nur aus fehlenden Bildern (textures/colors/black_nomarks,
        // nodraw) hat schlicht nichts zu zeigen. Die Meldung stand sonst im
        // Panel, obwohl die Karte vollstaendig gezeichnet war
        // (Kartenpruefung 27.09.: 33 Karten, alle wegen eines Movers).
        if (alleCalls.empty() && fehler != nullptr && netzId != 2) {
            *fehler = "die Zeichenliste ist leer";
        }
        return 0;
    }

    // --- Ziel setzen und loeschen ----------------------------------------
    //
    // Ohne das Loeschen des Tiefenpuffers steht dort der Wert des vorigen
    // Bildes, und die Karte verschwindet teilweise hinter sich selbst.
    if (g_zielRtv == nullptr || g_tiefeDsv == nullptr) {
        if (fehler != nullptr) { *fehler = "kein Renderziel - bereiteZiel() fehlt"; }
        return 0;
    }
    const float leer[4] = {0.0F, 0.0F, 0.0F, 1.0F};
    // Im Maskendurchgang des Umrisses (rc597) in die Maske, nicht ins Bild.
    ::bhed::render::zielSetzen(c, 1, (g_umriss && g_maskeRtv != nullptr) ? &g_maskeRtv : &g_zielRtv, g_tiefeDsv);
    g_zielVeraendert = true;
    // Nur das ERSTE Netz loescht. Das Effektnetz kommt danach und muss auf
    // die Tiefe der Karte treffen - sonst schweben die Teilchen vor allem,
    // genau der Fehler, der im Rasterer rc377 gekostet hat.
    // Nur der ERSTE Durchgang loescht. Im gemischten Durchgang stuenden
    // sonst Bild und Tiefe wieder auf Null - und alles Deckende, das gerade
    // gezeichnet wurde, waere weg.
    if (netzId == 0 && lage != Lage::Gemischt) {
        g_tiefeEinzelFrisch = false;
        // CG_DrawSkyBoxPortal: Die Portalszene steht zuerst im Bild, die Hauptszene loescht die Farbe nicht
        // (RB_BeginDrawingView), ausser mit r_DynamicGlow und globalem Nebel. Dort, wo die Karte nichts zeichnet, bleibt
        // sie stehen; das ist alles, was die Hauptszene vom Himmel zeigt.
        ZielFelder* pz = nullptr;
        if (!g_umriss && g_himmelPortalSatz >= 0 && g_himmelPortalSatz != g_zielSatz && !g_himmelVorgabe.szeneLoescht) {
            ZielFelder& kandidat = g_geparkt[g_himmelPortalSatz];
            if (kandidat.tex != nullptr && kandidat.w == g_zielW && kandidat.h == g_zielH && kandidat.proben == g_zielProben) { pz = &kandidat; }
        }
        if (pz != nullptr && g_zielProben > 1 && pz->rtv != nullptr && g_portalGetauscht) {
            // Das Portalbild steht schon im Ziel (getauscht) - ein zweiter erster Durchgang derselben Sicht braeuchte es noch einmal.
            static bool gemeldet = false;
            if (!gemeldet) {
                gemeldet = true;
                diag::error("gpumap: das Bild des Himmelsportals wurde in einer Sicht zweimal verlangt (nach dem Tauschen der Ziele gibt es es nur einmal)");
            }
            pz = nullptr;
        }
        if (pz != nullptr && g_zielProben > 1 && pz->rtv != nullptr) {
            g_portalGetauscht = true;
            // Mit Mehrfachabtastung das Portalbild nicht kopieren (1920 x 1440 mit 8 Proben: 88 MB je Bild, gemessen 12.11. 0,28 ms
            // unter Direct3D 12 und 0,19 ms unter Direct3D 11), sondern die beiden Ziele tauschen: das Ziel mit Proben ist nur
            // Ziel (gelesen wird das aufgeloeste Bild, bereiteZiel), und der Portalsatz wird vor seinem naechsten Gebrauch neu
            // geloescht und gezeichnet - sein altes Bild liest niemand mehr. Der Inhalt des Ziels ist derselbe wie nach dem Kopieren.
            std::swap(g_zielTex, pz->tex);
            std::swap(g_zielRtv, pz->rtv);
            pz->veraendert = false;   // sein aufgeloestes Bild gehoert nicht mehr zu seinem Ziel; neu erst nach dem naechsten Zeichnen
            ::bhed::render::zielSetzen(c, 1, &g_zielRtv, g_tiefeDsv);
        } else {
            // Mit der Farbe des globalen Nebels (setzeHintergrund), wie das Spiel;
            // die Maske des Umrisses bleibt leer.
            ::bhed::render::leeren(c, g_zielRtv, g_umriss ? leer : g_hintergrund);
            if (pz != nullptr) { ::bhed::render::kopieren(c, g_zielTex, pz->tex); }
        }
        c->ClearDepthStencilView(g_tiefeDsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0F, 0);
    }
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);

    np.schrittweite = sizeof(Ecke);
    const UINT schritt = np.schrittweite;
    const UINT versatz = 0;
    c->IASetVertexBuffers(0, 1, &np.vb, &schritt, &versatz);
    c->IASetIndexBuffer(np.ib, DXGI_FORMAT_R32_UINT, 0);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetConstantBuffers(0, 1, &g_cbBild);
    c->PSSetConstantBuffers(0, 1, &g_cbBild);
    c->PSSetSamplers(0, 1, &g_sampler);

    // --- Der Himmel (RB_StageIteratorSky): nie ueber die Flaechen ------------
    if (netzId == 0 && !g_umriss) {
        calls.erase(std::remove_if(calls.begin(), calls.end(), [](const DrawCall& a) { return (a.state.features & (kSky | kWolke)) != 0U; }), calls.end());
        if (lage != Lage::Gemischt) {
            setzeSchritt("Karte: Himmelsbox");
            (void)zeichneHimmelBox(alleCalls, mesh, textures, geo, vorn, rechts, hoch, fokus, zeitSekunden, fehler);
            c->IASetVertexBuffers(0, 1, &np.vb, &schritt, &versatz);
            c->IASetIndexBuffer(np.ib, DXGI_FORMAT_R32_UINT, 0);
            c->RSSetViewports(1, &vp);
        }
    }

    setzeSchritt("Karte: zeichnen");
    // --- Dieselbe Schleife wie der Gluehdurchgang -------------------------
    //
    // Hier stand eine zweite, wortgleiche Fassung. Zwei Schleifen, die
    // dasselbe binden, laufen frueher oder spaeter auseinander - beim
    // Einbau der Modellmatrix haette ich sie an einer Stelle vergessen, und
    // Mover waeren an der falschen Stelle gezeichnet worden.
    const int abgesetzt = zeichneAufrufe(calls, mesh, textures, geo,
                                         zeitSekunden, fehler);
    if (uebersprungenAus != nullptr) {
        // ADDIEREN, nicht zuweisen. Bei zwei Lagen laeuft diese Funktion
        // zweimal ueber dasselbe Netz; eine Zuweisung wuerde die Zahl des
        // deckenden Durchgangs verwerfen. Der Aufrufer setzt vorher auf null.
        *uebersprungenAus += static_cast<int>(calls.size()) - abgesetzt;
    }
    return abgesetzt;
}

// --- Vorwaermen (rc596) ------------------------------------------------------
//
// Alles, was die Karte spaeter brauchen kann, schon jetzt anlegen: die
// Shader fuer Licht und Schatten, Nebel, Figuren, Klingen, die Varianten
// der Kartenstapel und die der Effekte - deren Stapel haben immer dieselbe
// Form (kein Lightmap, Farbe in den Ecken), also lassen sich ihre
// Zeichenzustaende vorab bilden wie in buildEffectMesh. Dazu die Bilder der
// Effekte. Bis rc595 geschah das erst beim ersten Gebrauch - mitten im
// Fliegen ein Ruckler von bis zu 816 ms (Lichtshader, md_am_sith).
// Wiederholbar: was schon da ist, kostet nichts.
int vorwaermen(const BspMesh& karte, const TextureSet* textures, const std::vector<int>& effektPlaetze) {
    if (dev() == nullptr || textures == nullptr) {
        return 0;
    }
    const int vorher = g_shaderAngelegt;
    std::string f;
    (void)holeLichtShader(&f);
    (void)holeNebelZeug(&f);
    (void)holeFigurShader(&f);
    (void)holeKlingeShader(&f);
    (void)holeFigurSchattenZeug(&f);
    // Umriss der Auswahl und Rauch vor dem Gluehen (rc597) - sonst kamen sie
    // beim ersten Waehlen bzw. beim Abspielen dazu.
    (void)umrissAnlegen();
    const auto stapel = [&](const BspMesh& netz) {
        for (const DrawCall& c : buildDrawCalls(netz, textures, 0.0F)) {
            (void)holeShader(c.state.features, c.state.numTexMods, &f);
            if ((c.state.features & (kSky | kWolke)) != 0U) { (void)holeShader(himmelMerkmale(c.state.features), c.state.numTexMods, &f); }
        }
    };
    stapel(karte);
    BspMesh effekte;
    std::set<int> gesehen;
    for (const int platz : effektPlaetze) {
        if (platz < 0 || static_cast<std::size_t>(platz) >= textures->byShader.size() || !gesehen.insert(platz).second) {
            continue;
        }
        BspMesh::Batch b;
        b.lightmap = -1;
        b.vertexColour = true;
        b.shader = platz;
        b.firstIndex = 0;
        b.numIndexes = 3;
        effekte.batches.push_back(b);
        (void)holeBild(textures, platz);
    }
    if (!effekte.batches.empty()) {
        stapel(effekte);
    }
    return g_shaderAngelegt - vorher;
}

namespace {
bool umrissAnlegen() {
    if (g_umrissVersucht) {
        return g_umrissPs != nullptr && g_umrissRandPs != nullptr && g_dsUmriss != nullptr && g_cbUmriss != nullptr;
    }
    g_umrissVersucht = true;
    ID3D11Device* d = dev();
    if (d == nullptr) {
        return false;
    }
    const std::string weiss = R"(
float4 main(float4 pos : SV_POSITION) : SV_TARGET { return float4(1, 1, 1, 1); }
)";
    const std::string rand = R"(
cbuffer Umriss : register(b3) {
    float4 gFarbe;
    float  gDicke;
    float3 gFrei;
};
Texture2D<float> gMaske : register(t0);
struct VSOut {
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};
float4 main(VSOut ein) : SV_TARGET {
    const int2 p = int2(ein.pos.xy);
    if (gMaske.Load(int3(p, 0)) > 0.5) { discard; }
    const int r = (int)gDicke;
    float n = 0.0;
    [loop] for (int y = -4; y <= 4; ++y) {
        [loop] for (int x = -4; x <= 4; ++x) {
            if (abs(x) <= r && abs(y) <= r && x * x + y * y <= r * r + r) {
                n = max(n, gMaske.Load(int3(p + int2(x, y), 0)));
            }
        }
    }
    if (n < 0.5) { discard; }
    return gFarbe;
}
)";
    ID3DBlob* b1 = nullptr;
    ID3DBlob* b2 = nullptr;
    ID3DBlob* err = nullptr;
    if (SUCCEEDED(d3dUebersetzen(weiss.data(), weiss.size(), "umriss", nullptr, nullptr, "main", "ps_4_0", uebersetzFahnen(),
                                 0, &b1, &err))) {
        d->CreatePixelShader(b1->GetBufferPointer(), b1->GetBufferSize(), nullptr, &g_umrissPs);
        b1->Release();
    }
    if (err != nullptr) { err->Release(); err = nullptr; }
    if (SUCCEEDED(d3dUebersetzen(rand.data(), rand.size(), "umrissrand", nullptr, nullptr, "main", "ps_4_0",
                                 uebersetzFahnen(), 0, &b2, &err))) {
        d->CreatePixelShader(b2->GetBufferPointer(), b2->GetBufferSize(), nullptr, &g_umrissRandPs);
        b2->Release();
    }
    if (err != nullptr) {
        diag::detail(std::string("Umriss: ") + static_cast<const char*>(err->GetBufferPointer()));
        err->Release();
        err = nullptr;
    }
    // Rauch vor dem Gluehen: schwarz, so deckend wie das Teilchen.
    const std::string dunkel = R"(
Texture2D    gBild    : register(t0);
SamplerState gSampler : register(s0);
struct VSOut {
    float4 pos    : SV_POSITION;
    float2 uv     : TEXCOORD0;
    float2 uvLm   : TEXCOORD1;
    float4 farbe  : COLOR0;
};
float4 main(VSOut ein) : SV_TARGET {
    const float a = saturate(gBild.Sample(gSampler, ein.uv).a * ein.farbe.a);
    return float4(0, 0, 0, a);
}
)";
    ID3DBlob* b3 = nullptr;
    if (SUCCEEDED(d3dUebersetzen(dunkel.data(), dunkel.size(), "verdunkeln", nullptr, nullptr, "main", "ps_4_0",
                                 uebersetzFahnen(), 0, &b3, &err))) {
        d->CreatePixelShader(b3->GetBufferPointer(), b3->GetBufferSize(), nullptr, &g_verdunkelnPs);
        b3->Release();
    }
    if (err != nullptr) {
        diag::detail(std::string("Verdunkeln: ") + static_cast<const char*>(err->GetBufferPointer()));
        err->Release();
    }
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthEnable = TRUE;
    dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    d->CreateDepthStencilState(&dd, &g_dsUmriss);
    dd.StencilEnable = TRUE;   // rc610 R2a: Stencil == 1 (der gewaehlte Mover war dort zuletzt im Bild)
    dd.StencilReadMask = 0x01;
    dd.StencilWriteMask = 0x00;
    dd.FrontFace.StencilFunc = D3D11_COMPARISON_EQUAL;
    dd.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
    dd.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
    dd.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
    dd.BackFace = dd.FrontFace;
    d->CreateDepthStencilState(&dd, &g_dsUmrissSichtbar);
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = 32;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    d->CreateBuffer(&bd, nullptr, &g_cbUmriss);
    return g_umrissPs != nullptr && g_umrissRandPs != nullptr && g_dsUmriss != nullptr && g_cbUmriss != nullptr && g_dsUmrissSichtbar != nullptr;
}

void gibUmrissFrei() {
    for (IUnknown** p : {reinterpret_cast<IUnknown**>(&g_maskeTex), reinterpret_cast<IUnknown**>(&g_maskeRtv),
                         reinterpret_cast<IUnknown**>(&g_maskeSrv), reinterpret_cast<IUnknown**>(&g_maskeAufTex),
                         reinterpret_cast<IUnknown**>(&g_umrissPs),
                         reinterpret_cast<IUnknown**>(&g_umrissRandPs), reinterpret_cast<IUnknown**>(&g_dsUmriss),
                         reinterpret_cast<IUnknown**>(&g_dsUmrissSichtbar),
                         reinterpret_cast<IUnknown**>(&g_cbUmriss), reinterpret_cast<IUnknown**>(&g_verdunkelnPs)}) {
        if (*p != nullptr) {
            (*p)->Release();
            *p = nullptr;
        }
    }
    g_maskeW = 0;
    g_maskeH = 0;
    g_maskeProben = 1;
    g_umrissVersucht = false;
    g_umriss = false;
    g_verdunkeln = false;
}
}  // namespace

void umrissMarke(bool an) { g_auswahlMarke = an; }
void umrissNurSichtbar(bool an) { g_umrissNurSichtbar = an; }

bool umrissBeginnen() {
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || g_tiefeDsv == nullptr || g_zielW <= 0 || g_zielH <= 0 || !umrissAnlegen()) {
        return false;
    }
    if (g_maskeTex == nullptr || g_maskeW != g_zielW || g_maskeH != g_zielH || g_maskeProben != g_zielProben) {
        if (g_maskeSrv != nullptr) { g_maskeSrv->Release(); g_maskeSrv = nullptr; }
        if (g_maskeRtv != nullptr) { g_maskeRtv->Release(); g_maskeRtv = nullptr; }
        if (g_maskeTex != nullptr) { g_maskeTex->Release(); g_maskeTex = nullptr; }
        if (g_maskeAufTex != nullptr) { g_maskeAufTex->Release(); g_maskeAufTex = nullptr; }
        D3D11_TEXTURE2D_DESC td{};
        td.Width = static_cast<UINT>(g_zielW);
        td.Height = static_cast<UINT>(g_zielH);
        td.MipLevels = 1;
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8_UNORM;
        td.SampleDesc.Count = static_cast<UINT>(g_zielProben);
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = g_zielProben > 1 ? D3D11_BIND_RENDER_TARGET : (D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE);
        if (FAILED(d->CreateTexture2D(&td, nullptr, &g_maskeTex)) || FAILED(d->CreateRenderTargetView(g_maskeTex, nullptr, &g_maskeRtv))) {
            return false;
        }
        ID3D11Texture2D* lesbar = g_maskeTex;
        if (g_zielProben > 1) {
            D3D11_TEXTURE2D_DESC ad = td;
            ad.SampleDesc.Count = 1;
            ad.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            if (FAILED(d->CreateTexture2D(&ad, nullptr, &g_maskeAufTex))) {
                return false;
            }
            lesbar = g_maskeAufTex;
        }
        if (FAILED(::bhed::render::sichtAnlegen(d, lesbar, nullptr, &g_maskeSrv))) {
            return false;
        }
        g_maskeW = g_zielW;
        g_maskeH = g_zielH;
        g_maskeProben = g_zielProben;
    }
    ID3D11ShaderResourceView* nichts[4] = {nullptr, nullptr, nullptr, nullptr};
    c->PSSetShaderResources(0, 4, nichts);
    const float leer[4] = {0.0F, 0.0F, 0.0F, 0.0F};
    ::bhed::render::leeren(c, g_maskeRtv, leer);
    ::bhed::render::zielSetzen(c, 1, &g_maskeRtv, g_tiefeDsv);
    // Das Gluehen davor arbeitet klein - den ganzen Schirm zurueck.
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    g_umriss = true;
    return true;
}

void umrissBeenden(const float farbe[4], float dicke) {
    ID3D11DeviceContext* c = ctx();
    g_umriss = false;
    g_umrissNurSichtbar = false;
    if (c == nullptr || g_zielRtv == nullptr || g_maskeSrv == nullptr || g_umrissRandPs == nullptr) {
        return;
    }
    if (g_maskeAufTex != nullptr) {
        ::bhed::render::zielSetzen(c, 0, nullptr, nullptr);
        ::bhed::render::aufloesen(c, g_maskeAufTex, 0, g_maskeTex, 0, DXGI_FORMAT_R8_UNORM);
    }
    ::bhed::render::zielSetzen(c, 1, &g_zielRtv, nullptr);
    g_zielVeraendert = true;
    if (!wechsleAufVollbild()) {
        ::bhed::render::zielSetzen(c, 1, &g_zielRtv, g_tiefeDsv);
        return;
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(c->Map(g_cbUmriss, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        auto* f = static_cast<float*>(m.pData);
        for (int k = 0; k < 4; ++k) { f[k] = farbe[k]; }
        f[4] = std::clamp(dicke, 1.0F, 4.0F);
        f[5] = f[6] = f[7] = 0.0F;
        c->Unmap(g_cbUmriss, 0);
    }
    c->PSSetShader(g_umrissRandPs, nullptr, 0);
    c->PSSetConstantBuffers(3, 1, &g_cbUmriss);
    c->PSSetShaderResources(0, 1, &g_maskeSrv);
    if (ID3D11BlendState* bs = holeBlend(Blend::AlphaBlend)) {
        const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
        c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
    }
    c->Draw(3, 0);
    ID3D11ShaderResourceView* nichts = nullptr;
    c->PSSetShaderResources(0, 1, &nichts);
    ::bhed::render::zielSetzen(c, 1, &g_zielRtv, g_tiefeDsv);
}

}  // namespace bhed::gpu

#else   // kein Direct3D

namespace bhed::gpu {
void shutdown() {}
void vergissKarte() {}
void bilderNeuHochladen() {}
BilderDxt bilderDxt(bool) { return {}; }
BilderDxt himmelProbe(bool) { return {}; }
void vergissMoverNetze() {}
void vergissNetz(const BspMesh*) {}
int veralteteKartenBilder() { return 0; }
SpeicherStand speicherStand() { return SpeicherStand{}; }
bool verfuegbar() { return false; }
int zeichneMover(const BspMesh&, const TextureSet*, const BspGeometry*,
                 const float*, const float*, const float*, const float*,
                 const float*, const float*, float, float, float, float,
                 std::string* fehler, int*, Lage, const GridLight*) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int gluehenRauchAufrufe() { return 0; }
int zeichneGluehen(const BspMesh&, const TextureSet*, const BspGeometry*,
                   const float*, float, int, int, bool,
                   std::string* fehler, const BspMesh*) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int gluehenMoverAufrufe() { return 0; }
void gluehenNebel(const std::vector<NebelGpu>*, const float*) {}
void setzeNebelStufen(const NebelStufen*) {}
const NebelStufen* nebelStufen() { return nullptr; }
int gluehenNebelAufrufe() { return 0; }
void gluehenCpuInstanzen(int& eigen, int& fremd) {
    eigen = 0;
    fremd = 0;
}
void gluehenEffekte(const BspMesh*) {}
int gluehenEffektAufrufe() { return 0; }
void gluehenKlingen(const std::vector<KlingenQuad>*) {}
int gluehenKlingenAufrufe() { return 0; }
int figurStufenAufrufe() { return 0; }
int figurNebelStufen() { return 0; }
bool figurNebelBereit() { return false; }
void figurStufenAus(bool) {}
int figurTexModAufrufe() { return 0; }   // rc604 fix604b (B4)
void figurTexModAus(bool) {}
int figurStufenSchnellAufrufe() { return 0; }
void figurStufenBezugsweg(bool) {}
void figurAchsenProbe(std::vector<FigurAchsenEintrag>*) {}
void figurBilderTeilen(bool) {}
void figurBilderZahlen(int& hochgeladen, int& geteilt) {
    hochgeladen = 0;
    geteilt = 0;
}
bool figurBildBereich(const TextureSet::Tex*, int, int, int, int) { return false; }
bool leseFigurBild(const TextureSet::Tex*, int, std::vector<std::uint8_t>&, int&, int&) { return false; }
bool leseKartenBild(const TextureSet*, int, int, std::vector<std::uint8_t>&, int&, int&, int*) { return false; }
void* stufenBildGeteilt(const unsigned char* const*, const int*, const int*, int) { return nullptr; }
BilderTeilen bilderTeilen() { return {}; }
int gluehenFigurAufrufe() { return 0; }
void gluehenFigurenBeginnen(bool, int, int) {}
void gluehenFigurenEnde() {}
int zeichneGluehen(const BspMesh&, const TextureSet*, const BspGeometry*,
                   const float*, float, int, int, bool,
                   std::string* fehler, const BspMesh*, const std::vector<GluehQuelle>&) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int zeichneNebel(const BspMesh&, const TextureSet*, const BspGeometry*, const float*, float,
                 const float*, const std::vector<NebelGpu>&,
                 const std::vector<FigurSchatten>&, std::string* fehler, const float*, int, int) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int zeichneFigurSchatten(const std::vector<FigurSchatten>&, int, const float*,
                         std::string* fehler) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int zeichneLichtUndSchatten(const BspMesh&, const TextureSet*, const BspGeometry*,
                            const float*, float,
                            const std::vector<WeltLicht>&,
                            const std::vector<BlobSchatten>&,
                            const TextureSet::Tex*, const TextureSet::Tex*,
                            std::string* fehler, const float*) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int zeichneFigur(const GlmModel&, const ModelTextures*,
                 const std::vector<BoneMatrix>&, const float*, const float*,
                 std::string* fehler, const FigurLicht*, bool) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int zeichneKlingen(const std::vector<KlingenQuad>&, const float*, std::string* fehler) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int zeichneBrechung(const std::vector<BrechungsKugel>&, const float*, std::string* fehler) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
void brechungZahlen(int& kopien, int& aufrufe) {
    kopien = 0;
    aufrufe = 0;
}
bool bereiteModellZiel(int, int) { return false; }
bool bereiteMenueZiel(int, int, int) { return false; }
void* menueZielTextur(int) { return nullptr; }
int zeichneMenueFigur(int, const GlmModel&, const ModelTextures*, const std::vector<BoneMatrix>&, const float*, const FigurLicht*,
                      std::string* fehler) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int zeichneMenueKlingen(int, const std::vector<KlingenQuad>&, const float*, std::string* fehler, int) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
void* modellZielTextur() { return nullptr; }
void modellZielWaehlen(int) {}
bool leseModellZiel(std::vector<std::uint8_t>&, int&, int&) { return false; }
bool zeichneUeberlagerung(ImDrawList*) { return false; }
int zeichneModellAnsicht(const GlmModel&, const ModelTextures*, const std::vector<BoneMatrix>&,
                         const float*, bool, std::string* fehler) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
int zeichneModellAnsicht(const GlmModel&, const ModelTextures*, const std::vector<BoneMatrix>&, const float*, bool,
                         std::string* fehler, const ModellAnsichtArt&, const std::vector<ModellZusatz>&) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
float modellGpuMs() { return -1.0F; }
bool bereiteZiel(int, int) { return false; }
void setzeMultisample(int) {}
int zielProben() { return 1; }
void* zielTextur() { return nullptr; }
void waehleZiel(int) {}
void neuesBild() {}
void setzeHintergrund(float, float, float) {}
void setzeHimmelPortal(int) {}
void setzeHimmelSicht(const HimmelVorgabe&) {}
const std::vector<HimmelRechteck>& himmelRechteckeZuletzt() {
    static const std::vector<HimmelRechteck> kLeer;
    return kLeer;
}
void setzeSpiegelBild(int) {}
void setzeSpiegelung(bool, const float*, bool) {}
void* zielTexturSatz(int) { return nullptr; }
bool tiefeAbbilden(TiefenSicht& sicht, int, int, bool) { sicht = TiefenSicht{}; return false; }
int shaderAngelegt() { return 0; }
bool umrissBeginnen() { return false; }
void umrissMarke(bool) {}
void umrissNurSichtbar(bool) {}
void umrissBeenden(const float*, float) {}
int vorwaermen(const BspMesh&, const TextureSet*, const std::vector<int>&) { return 0; }
void tiefeFreigeben() {}
bool leseFarbe(std::vector<std::uint8_t>&, int&, int&) { return false; }
bool leseUmrissMaske(std::vector<std::uint8_t>&, int&, int&) { return false; }
const char* abschnittName(Abschnitt) { return "?"; }
void bildBeginnt() {}
void spielGammaAnwenden() {}
int spielGammaStand() { return 0; }
bool himmelBoxGemerkt() { return false; }
void kartenPlaetze(int& bild, int& lightmap) {
    bild = -1;
    lightmap = -1;
}
bool lightmapAbtasterWieImSpiel() { return false; }
void bildFertig() {}
void beginneMessung(Abschnitt) {}
void beendeMessung(Abschnitt) {}
float millisekunden(Abschnitt) { return -1.0F; }
void messwerteVergessen() {}
float millisekundenBeide(Abschnitt, Abschnitt) { return -1.0F; }
const char* zustandsLage() { return "ohne Direct3D gebaut"; }
int zustandsArt() { return -1; }
std::vector<std::string> debugMeldungen() { return {}; }
std::string geraetInfo() { return "ohne Direct3D gebaut"; }
std::string berichtText() { return "ohne Direct3D gebaut\n"; }
std::vector<StapelNotiz> auffaelligeStapel() { return {}; }
void setzeVerdeckteFlaechen(const BspGeometry*, const std::vector<char>*) {}
void szeneWaehlen(int) {}
std::uint64_t patchLodAenderungen() { return 0; }
std::uint64_t moverPatchLodAenderungen() { return 0; }
int szeneJetzt() { return 0; }
std::vector<std::pair<const void*, long long>> kartenBildTexturen(int) { return {}; }
int zeichneKarte(const BspMesh&, const TextureSet*, const BspGeometry*,
                 const float*, const float*, float, float, float, int,
                 const float*, const float*, const float*, float,
                 std::string* fehler, int*, Lage) {
    if (fehler != nullptr) { *fehler = "ohne Direct3D gebaut"; }
    return 0;
}
}  // namespace bhed::gpu

#endif
