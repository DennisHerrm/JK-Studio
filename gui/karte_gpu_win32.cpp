// karte_gpu_win32.cpp - Karten-Editor: Zeichnen ueber Direct3D 11 (siehe
// karte_gpu.h). Je Ansicht ein Renderziel mit Mehrfachabtastung (NRC: FBO
// mit MSAA, Vorgabe 8 Abtastungen, xywindow.cpp:2291 "XYMSAA"), Linien als
// Linienliste, breite Linien (glLineWidth 2) ueber einen Geometrie-Shader.
#include "karte_gpu.h"
#include "karte_dxr.h"   // DXR (rc612): Schattenstrahlen im Echtzeit-Licht

#include "bhed/arbeiter.h"
#include "bhed/diag.h"
#include "bhed/gpushader.h"
#include "bhed/schattenatlas.h"
#include "bhed/karte/texturen.h"

#include "backend.h"
#include "bemalt.h"   // rc609 T1: was bemalt wurde (Leerlauf je Fenster)
#include "gpumap.h"   // MR8 Punkt 2: gpu::stufenBildGeteilt

#include "imgui.h"

#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_4.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace bhed::gui::kartegpu {

namespace {

// rc608 Teil 11: der Lightmap-Faktor des Spiels (gpu::kSpielLightmapFaktor) als HLSL-Makro LM_FAKTOR.
std::string lightmapFaktorText() {
    char z[32];
    std::snprintf(z, sizeof(z), "%.6f", static_cast<double>(bhed::gpu::kSpielLightmapFaktor));
    return z;
}

std::vector<std::pair<ID3D11ShaderResourceView*, int>> g_spaeter;   // bildFreigeben: Bild, ImGui-Bild der Freigabe

struct Punkt {
    float x, y, z;
    std::uint32_t farbe;   // R8G8B8A8_UNORM (Rot im niedrigsten Byte)
};

struct Konstanten {
    float mvp[16];
    float groesse[2];
    float breite;
    float frei;
    float muster[4];   // x glLineStipple-Muster (0 = aus), y Faktor
};

struct Ziel {
    ID3D11Texture2D* tex = nullptr;        // mit Mehrfachabtastung
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11Texture2D* aufgeloest = nullptr; // ohne, fuer ImGui
    ID3D11ShaderResourceView* srv = nullptr;
    ID3D11Texture2D* tiefe = nullptr;      // D24S8 (nur die Kamera)
    ID3D11DepthStencilView* dsv = nullptr;
    int breite = 0;
    int hoehe = 0;
    int msaa = 1;
};

const char* const kShader = R"(
cbuffer B : register(b0) { float4x4 mvp; float2 groesse; float breite; float frei; float4 muster; };
struct VSI { float3 pos : POSITION; float4 farbe : COLOR; };
struct VSO { float4 pos : SV_Position; float4 farbe : COLOR; nointerpolation float2 start : TEXCOORD0; };
VSO vs(VSI i) {
    VSO o;
    o.pos = mul(mvp, float4(i.pos, 1.0));
    o.pos.z = (o.pos.z + o.pos.w) * 0.5;   // OpenGL-Tiefe -1..1 -> Direct3D 0..1
    o.farbe = i.farbe;
    o.start = float2(0.0, 0.0);
    return o;
}
[maxvertexcount(4)]
void gs(line VSO e[2], inout TriangleStream<VSO> s) {
    float2 h = groesse * 0.5;
    if (frei > 0.5) {
        // glPointSize: ein Quadrat breite x breite um den Punkt
        float2 q = (breite * 0.5) / h;
        VSO p;
        p = e[0]; p.pos.xy += float2(-q.x, q.y) * e[0].pos.w; s.Append(p);
        p = e[0]; p.pos.xy += float2(-q.x, -q.y) * e[0].pos.w; s.Append(p);
        p = e[0]; p.pos.xy += float2(q.x, q.y) * e[0].pos.w; s.Append(p);
        p = e[0]; p.pos.xy += float2(q.x, -q.y) * e[0].pos.w; s.Append(p);
        return;
    }
    float2 a = e[0].pos.xy / e[0].pos.w * h;
    float2 b = e[1].pos.xy / e[1].pos.w * h;
    float2 d = b - a;
    float l = length(d);
    d = (l > 1e-6) ? d / l : float2(1.0, 0.0);
    float2 n = float2(-d.y, d.x) * (breite * 0.5) / h;
    // glLineStipple: der Zaehler beginnt an jedem Anfang einer GL_LINES-Strecke
    float2 st = float2(a.x + h.x, h.y - a.y);
    VSO v;
    v = e[0]; v.pos.xy += n * e[0].pos.w; v.start = st; s.Append(v);
    v = e[0]; v.pos.xy -= n * e[0].pos.w; v.start = st; s.Append(v);
    v = e[1]; v.pos.xy += n * e[1].pos.w; v.start = st; s.Append(v);
    v = e[1]; v.pos.xy -= n * e[1].pos.w; v.start = st; s.Append(v);
}
// GL_LINE_STIPPLE: Bit (Bildpunkte entlang der Hauptachse / Faktor) mod 16 des Musters
float4 ps(VSO i) : SV_Target {
    if (muster.x > 0.5) {
        float2 d = abs(i.pos.xy - i.start);
        uint zaehler = (uint)floor(max(d.x, d.y));
        uint bit = (zaehler / (uint)muster.y) & 15u;
        if (((((uint)muster.x) >> bit) & 1u) == 0u) { discard; }
    }
    return i.farbe;
}
)";

struct Zustand {
    unsigned stand = ~0U;
    bool gescheitert = false;
    ID3D11VertexShader* vs = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ID3D11Buffer* cb = nullptr;
    ID3D11BlendState* blend = nullptr;
    ID3D11RasterizerState* rsMsaa = nullptr;
    ID3D11RasterizerState* rsEinfach = nullptr;
    ID3D11DepthStencilState* dsAus = nullptr;
    ID3D11Buffer* einmal = nullptr;   // gemeinsamer Puffer fuer Einmal-Linien
    std::size_t einmalPlatz = 0;
    std::size_t einmalBelegt = 0;     // ECHTFX: Punkte im Ring seit dem letzten WRITE_DISCARD
    ID3D11BlendState* blendRechteck[2] = {nullptr, nullptr};   // XORRectangle: additiv, Filter
    // 3D (Kamera)
    bool gescheitert3 = false;
    ID3D11VertexShader* vs3 = nullptr;
    ID3D11PixelShader* ps3 = nullptr;
    ID3D11VertexShader* vsl = nullptr;
    ID3D11GeometryShader* gsl = nullptr;
    ID3D11GeometryShader* gslBreit = nullptr;   // glLineWidth > 1
    ID3D11PixelShader* psl = nullptr;
    ID3D11InputLayout* layout3 = nullptr;
    ID3D11InputLayout* layoutl = nullptr;
    ID3D11Buffer* cb3 = nullptr;
    // BILDSPEICHER: was zuletzt in cb3 hochgeladen wurde (zustandSetzen, g_cb3Inhalt); gilt nur fuer diesen Puffer
    ID3D11Buffer* cb3Fuer = nullptr;
    ID3D11BlendState* blendAus = nullptr;
    ID3D11BlendState* blendAdd = nullptr;
    ID3D11RasterizerState* rs3[8] = {};   // [gespiegelt][msaa][wegschneiden] (rc609 P: gespiegelt = Wicklung umgekehrt)
    std::map<int, ID3D11DepthStencilState*> tiefen;   // Test * 2 + Schreiben
    ID3D11SamplerState* abtaster = nullptr;
    ID3D11SamplerState* abtasterKlemm = nullptr;   // MR9 Punkt 4: wie abtaster, Adressen CLAMP
    ID3D11SamplerState* wuerfelAbtaster = nullptr;
    ID3D11Buffer* einmal3 = nullptr;   // Einmal-Dreiecke
    std::size_t einmal3Platz = 0;
    std::size_t einmal3Belegt = 0;     // ECHTFX: so weit ist der Ring seit dem letzten WRITE_DISCARD beschrieben
    ID3D11Buffer* einmalL = nullptr;   // Einmal-Linien (3D)
    std::size_t einmalLPlatz = 0;
    std::size_t einmalLBelegt = 0;
    std::map<int, Ziel> ziele;
    // Stufe 7/9c: Echtzeit-Licht
    bool gescheitert4 = false;
    ID3D11VertexShader* vs4 = nullptr;
    ID3D11PixelShader* ps4 = nullptr;
    ID3D11VertexShader* vsSchatten = nullptr;
    ID3D11PixelShader* psSchatten = nullptr;     // Wuerfel: Abstand / Weite
    ID3D11PixelShader* psSchattenA = nullptr;    // dasselbe mit Alpha-Test (alphashadow)
    ID3D11PixelShader* psHimmel = nullptr;       // Sonne: Tiefe der Himmelsflaechen, die von der Sonne wegzeigen (S)
    ID3D11PixelShader* psUnter = nullptr;        // Sonne: Tiefe der Verdecker unter dem Himmel (O)
    ID3D11PixelShader* psUnterA = nullptr;       // dasselbe mit Alpha-Test
    ID3D11Buffer* cb4 = nullptr;          // Umgebung, Kaskaden, Himmelskarten
    ID3D11PixelShader* ps4Nebel = nullptr;   // Stufe 9d: nur der Nebel (Nebelflaeche)
    // NEBEL613: dieselben mit NEBEL_ECKE (s und t je Ecke) - nur, wenn die Karte Nebel hat (nebelEcke)
    ID3D11VertexShader* vs4Ecke = nullptr;
    ID3D11PixelShader* ps4Ecke = nullptr;
    ID3D11PixelShader* ps4NebelEcke = nullptr;
    ID3D11PixelShader* ps4DurchEcke = nullptr;   // NEBEL2 Punkt C: gemischte Stufe im Nebel (adjustColorsForFog), nur mit NEBEL_ECKE
    ID3D11PixelShader* ps4NebelNachEcke = nullptr;   // NEBEL3 Punkt 4: RB_FogPass nach den weiteren Stufen (FP_EQUAL), nur mit NEBEL_ECKE
    bool nebelEcke = false;
    ID3D11Buffer* cbNebel = nullptr;         // Stufe 9d: die Nebel (B5)
    ID3D11Buffer* cbSchatten = nullptr;   // eine Seite bzw. eine Sonnenkarte
    ID3D11Buffer* lichtBuf = nullptr;     // Buffer<float4>: 7 je Licht
    ID3D11ShaderResourceView* lichtSrv = nullptr;
    std::size_t lichtPlatz = 0;           // rc610 LICHT1: Lichter, fuer die der Puffer reicht (waechst)
    std::vector<float> lichtKugeln;       // TESTER1811: je Licht des Bilds Ort und Huelle (x y z r) - fuer Konstanten3::lichtMaske
    int lichtSonnen = 0;                  //   ... die ersten sind Sonnen (ueberall, nicht in der Maske)
    ID3D11Buffer* eckenBuf = nullptr;     // Buffer<float4>: Ecken der Flaechenlichter
    ID3D11ShaderResourceView* eckenSrv = nullptr;
    std::size_t eckenPlatz = 0;
    ID3D11Buffer* kachelBuf = nullptr;    // Buffer<uint>: Bitmasken je Kachel
    ID3D11ShaderResourceView* kachelSrv = nullptr;
    std::size_t kachelPlatz = 0;
    struct Atlas {                         // rc610 LICHT1: die Schattenwuerfel (bhed/schattenatlas.h)
        int seiten = 0;
        ID3D11Texture2D* tex = nullptr;    // kAtlasBreite x kAtlasHoehe x seiten, R16_FLOAT
        ID3D11ShaderResourceView* srv = nullptr;
        ID3D11Texture2D* ziel = nullptr;   // eine Wuerfelseite bis 512 x 512 (danach in den Atlas kopiert)
        ID3D11RenderTargetView* zielRtv = nullptr;
        ID3D11Texture2D* tiefe = nullptr;
        ID3D11DepthStencilView* dsv = nullptr;
    };
    Atlas atlas;
    struct Karten {                        // Sonnenkarten: Schichten mit O und S
        int groesse = 0;
        int schichten = 0;
        ID3D11Texture2D* texO = nullptr;
        ID3D11Texture2D* texS = nullptr;
        std::vector<ID3D11RenderTargetView*> rtvO;
        std::vector<ID3D11RenderTargetView*> rtvS;
        ID3D11ShaderResourceView* srvO = nullptr;
        ID3D11ShaderResourceView* srvS = nullptr;
        ID3D11Texture2D* tiefe = nullptr;
        ID3D11DepthStencilView* dsv = nullptr;
    };
    Karten kaskaden;                       // 2 Schichten kKaskadeGroesse
    Karten himmelK;                        // kHimmelSonnenMax Schichten 1024
    float kaskadeVp[2][16] = {};
    float kaskadeTexel[2] = {0, 0};
    float kaskadeRichtung[4] = {0, 0, 1, 0};   // Stufe 9d: zur Sonne der Kaskaden
    bool kaskadeAn[2] = {false, false};
    float himmelVp[kHimmelSonnenMax][16] = {};
    float himmelTexel = 0;
    ID3D11SamplerState* punktAbtaster = nullptr;
    ID3D11RasterizerState* rsSchatten = nullptr;
    std::map<int, ID3D11BlendState*> spielMischen;   // Stufe 9c: blendFunc der ersten Stufe
    // Stufe 7 Punkt 5b: gebackene Flaechen mit Lightmap
    bool gescheitertG = false;
    ID3D11VertexShader* vsG = nullptr;
    ID3D11PixelShader* psG = nullptr;
    ID3D11InputLayout* layoutG = nullptr;
    // rc608 Teil 11: das Spielbild unterlegen, nur Tiefe schreiben
    bool gescheitertU = false;
    ID3D11VertexShader* vsU = nullptr;
    ID3D11PixelShader* psU = nullptr;
    ID3D11BlendState* blendNurTiefe = nullptr;
    // rc610 R3: das Gluehen im Echtzeit-Licht (RB_DrawSurfs, tr_backend.cpp:1335-1389): die leuchtenden Stufen in einen
    // eigenen Puffer mit der Tiefe der Szene, weichgezeichnet von gpu::gluehenWeichzeichnen, dann aufgelegt (RB_DrawGlowOverlay)
    ID3D11Texture2D* glueh = nullptr;              // mit den Proben des Ziels (teilt dessen Tiefe)
    ID3D11RenderTargetView* gluehRtv = nullptr;
    ID3D11Texture2D* gluehAuf = nullptr;           // aufgeloest (nur mit Mehrfachabtastung)
    ID3D11ShaderResourceView* gluehSrv = nullptr;
    int gluehBreite = 0;
    int gluehHoehe = 0;
    int gluehProben = 0;
    bool gescheitertA = false;
    ID3D11VertexShader* vsA = nullptr;
    ID3D11PixelShader* psA = nullptr;
    ID3D11BlendState* blendAuflegen[2] = {nullptr, nullptr};   // r_DynamicGlowSoft 1: GL_ONE GL_ONE_MINUS_SRC_COLOR; 0: GL_ONE GL_ONE
    ID3D11SamplerState* klemmAbtaster = nullptr;               // GL_LINEAR, am Rand geklemmt (GL_TEXTURE_RECTANGLE_ARB)
    // NEBEL3 Punkt 1: r_gammaShaders von Movie Duels im Echtzeit-Licht (RB_GammaCorrectRender, md9 tr_backend.cpp:1650-1727)
    bool gescheitertGamma = false;
    ID3D11PixelShader* psGamma = nullptr;
    ID3D11BlendState* blendGamma = nullptr;        // ohne Mischen, nur die Farbe (qglColorMask ohne Alpha)
    ID3D11Texture2D* gammaTex = nullptr;           // das Bild vor der Tabelle, aufgeloest (tr.sceneImage)
    ID3D11ShaderResourceView* gammaSrv = nullptr;
    int gammaBreite = 0;
    int gammaHoehe = 0;
    int gammaZiel = -1;                            // das Ziel, dessen letztes Bild durch die Tabelle ging (Selbsttest)
    // waehrend beginnen/beenden
    int aktiv = -1;
    ID3D11RenderTargetView* altRtv = nullptr;
    ID3D11DepthStencilView* altDsv = nullptr;
    D3D11_VIEWPORT altVp{};
    UINT altVpAnzahl = 0;
};
Zustand g;

template<typename T>
void los(T*& p) {
    if (p != nullptr) {
        p->Release();
        p = nullptr;
    }
}

void atlasLoesen(Zustand::Atlas& a) {
    los(a.srv);
    los(a.tex);
    a.seiten = 0;
    los(a.zielRtv);
    los(a.ziel);
    los(a.dsv);
    los(a.tiefe);
}
void kartenLoesen(Zustand::Karten& k) {
    for (auto& v : k.rtvO) { los(v); }
    for (auto& v : k.rtvS) { los(v); }
    k.rtvO.clear();
    k.rtvS.clear();
    los(k.srvO);
    los(k.srvS);
    los(k.texO);
    los(k.texS);
    los(k.dsv);
    los(k.tiefe);
}

void gluehLoesen() {
    los(g.gluehSrv);
    los(g.gluehAuf);
    los(g.gluehRtv);
    los(g.glueh);
    g.gluehBreite = 0;
    g.gluehHoehe = 0;
    g.gluehProben = 0;
}

void gammaLoesen() {
    los(g.gammaSrv);
    los(g.gammaTex);
    g.gammaBreite = 0;
    g.gammaHoehe = 0;
    g.gammaZiel = -1;
}

void echtLichtLoesen() {
    dxr::loesen();   // DXR: Beschleunigungsstrukturen und DXIL-Shader (karte_dxr_win32.cpp)
    los(g.vs4);
    los(g.ps4);
    los(g.vsSchatten);
    los(g.psSchatten);
    los(g.psSchattenA);
    los(g.psHimmel);
    los(g.psUnter);
    los(g.psUnterA);
    los(g.cb4);
    los(g.ps4Nebel);
    los(g.vs4Ecke);
    los(g.ps4Ecke);
    los(g.ps4NebelEcke);
    los(g.ps4DurchEcke);
    los(g.ps4NebelNachEcke);
    los(g.cbNebel);
    los(g.cbSchatten);
    los(g.lichtBuf);
    los(g.lichtSrv);
    g.lichtPlatz = 0;
    los(g.eckenBuf);
    los(g.eckenSrv);
    g.eckenPlatz = 0;
    los(g.kachelBuf);
    los(g.kachelSrv);
    g.kachelPlatz = 0;
    atlasLoesen(g.atlas);
    kartenLoesen(g.kaskaden);
    kartenLoesen(g.himmelK);
    los(g.punktAbtaster);
    los(g.rsSchatten);
    for (auto& [k, v] : g.spielMischen) { los(v); }
    g.spielMischen.clear();
    los(g.vsG);
    los(g.psG);
    los(g.layoutG);
    g.gescheitertG = false;
    los(g.vsU);
    los(g.psU);
    los(g.blendNurTiefe);
    g.gescheitertU = false;
    gluehLoesen();
    los(g.vsA);
    los(g.psA);
    los(g.blendAuflegen[0]);
    los(g.blendAuflegen[1]);
    los(g.klemmAbtaster);
    g.gescheitertA = false;
    gammaLoesen();
    los(g.psGamma);
    los(g.blendGamma);
    g.gescheitertGamma = false;
    g.gescheitert4 = false;
    g.kaskadeAn[0] = g.kaskadeAn[1] = false;
}

void zielLoesen(Ziel& z) {
    los(z.dsv);
    los(z.tiefe);
    los(z.srv);
    los(z.aufgeloest);
    los(z.rtv);
    los(z.tex);
}

void allesLoesen() {
    for (auto& [k, z] : g.ziele) {
        (void)k;
        zielLoesen(z);
    }
    g.ziele.clear();
    echtLichtLoesen();
    los(g.einmal);
    g.einmalPlatz = 0;
    g.einmalBelegt = 0;
    los(g.blendRechteck[0]);
    los(g.blendRechteck[1]);
    los(g.einmal3);
    g.einmal3Platz = 0;
    g.einmal3Belegt = 0;
    los(g.einmalL);
    g.einmalLPlatz = 0;
    g.einmalLBelegt = 0;
    for (auto& [k, t] : g.tiefen) {
        (void)k;
        los(t);
    }
    g.tiefen.clear();
    for (auto& r : g.rs3) { los(r); }
    los(g.wuerfelAbtaster);
    los(g.abtaster);
    los(g.abtasterKlemm);
    los(g.blendAdd);
    los(g.blendAus);
    los(g.cb3);
    g.cb3Fuer = nullptr;
    los(g.layoutl);
    los(g.layout3);
    los(g.psl);
    los(g.gslBreit);
    los(g.gsl);
    los(g.vsl);
    los(g.ps3);
    los(g.vs3);
    g.gescheitert3 = false;
    los(g.dsAus);
    los(g.rsEinfach);
    los(g.rsMsaa);
    los(g.blend);
    los(g.cb);
    los(g.layout);
    los(g.ps);
    los(g.gs);
    los(g.vs);
}

ID3D11Device* geraet() { return static_cast<ID3D11Device*>(render::d3dDevice()); }
ID3D11DeviceContext* kontext() { return static_cast<ID3D11DeviceContext*>(render::d3dContext()); }

// Shader und Zustaende anlegen (einmal je Geraet).
bool bereit() {
    ID3D11Device* d = geraet();
    if (d == nullptr) { return false; }
    if (g.stand != render::texturStand()) {
        // Geraet neu (Wechsel, Verlust): alles von vorn.
        allesLoesen();
        g.stand = render::texturStand();
        g.gescheitert = false;
    }
    if (g.vs != nullptr) { return true; }
    if (g.gescheitert) { return false; }
    g.gescheitert = true;
    const auto uebersetzen = [](const char* einstieg, const char* ziel, ID3DBlob** code) {
        ID3DBlob* fehler = nullptr;
        const HRESULT hr = D3DCompile(kShader, std::strlen(kShader), "karte", nullptr, nullptr, einstieg, ziel,
                                      D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, code, &fehler);
        los(fehler);
        return SUCCEEDED(hr);
    };
    ID3DBlob* vsCode = nullptr;
    ID3DBlob* gsCode = nullptr;
    ID3DBlob* psCode = nullptr;
    if (!uebersetzen("vs", "vs_4_0", &vsCode) || !uebersetzen("gs", "gs_4_0", &gsCode) || !uebersetzen("ps", "ps_4_0", &psCode)) {
        los(vsCode);
        los(gsCode);
        los(psCode);
        return false;
    }
    d->CreateVertexShader(vsCode->GetBufferPointer(), vsCode->GetBufferSize(), nullptr, &g.vs);
    d->CreateGeometryShader(gsCode->GetBufferPointer(), gsCode->GetBufferSize(), nullptr, &g.gs);
    d->CreatePixelShader(psCode->GetBufferPointer(), psCode->GetBufferSize(), nullptr, &g.ps);
    const D3D11_INPUT_ELEMENT_DESC elemente[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    d->CreateInputLayout(elemente, 2, vsCode->GetBufferPointer(), vsCode->GetBufferSize(), &g.layout);
    los(vsCode);
    los(gsCode);
    los(psCode);
    D3D11_BUFFER_DESC cb{};
    cb.ByteWidth = sizeof(Konstanten);
    cb.Usage = D3D11_USAGE_DYNAMIC;
    cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    d->CreateBuffer(&cb, nullptr, &g.cb);
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    d->CreateBlendState(&bd, &g.blend);
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    rd.MultisampleEnable = TRUE;
    d->CreateRasterizerState(&rd, &g.rsMsaa);
    rd.MultisampleEnable = FALSE;
    d->CreateRasterizerState(&rd, &g.rsEinfach);
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthEnable = FALSE;
    dd.StencilEnable = FALSE;
    d->CreateDepthStencilState(&dd, &g.dsAus);
    g.gescheitert = g.vs == nullptr || g.gs == nullptr || g.ps == nullptr || g.layout == nullptr || g.cb == nullptr;
    return !g.gescheitert;
}

EinmalZahlen g_einmalZahlen;   // ECHTFX

// ECHTFX: n Punkte im Einmal-Puffer der 2D-Ansichten (g.einmal) abbilden - ein Ring wie dynamischFuellen (Teil 1): hinter die vorigen
// (WRITE_NO_OVERWRITE), WRITE_DISCARD erst, wenn sie nicht mehr passen. Bisher verwarf jeder Aufruf den ganzen Puffer; der waechst
// mit der laengsten Linienliste (1,5-fach, nie kleiner) - nach einer langen (Portale in 2D, Plugin-Drahtmodelle) nahm unter
// Direct3D 12 jeder der folgenden Aufrufe je Bild (Raster, Kamera, Kreuz ...) einen eigenen grossen Block. Rueckgabe: das Ziel
// (danach Unmap) und in erstes der erste Punkt im Puffer; nullptr: geht nicht.
Punkt* einmalAbbilden(std::size_t punkte, std::size_t& erstes) {
    erstes = 0;
    ID3D11Device* d = geraet();
    if (d == nullptr || punkte == 0) { return nullptr; }
    const std::size_t linien = (punkte + 1) / 2;
    if (linien > g.einmalPlatz || g.einmal == nullptr) {
        los(g.einmal);
        g.einmalPlatz = std::max<std::size_t>(linien + linien / 2, 1024);
        g.einmalBelegt = g.einmalPlatz * 2;   // der erste Aufruf auf dem neuen Puffer beginnt vorn (WRITE_DISCARD)
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = static_cast<UINT>(g.einmalPlatz * 2 * sizeof(Punkt));
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(d->CreateBuffer(&bd, nullptr, &g.einmal))) {
            g.einmalPlatz = 0;
            return nullptr;
        }
    }
    const std::size_t kapazitaet = g.einmalPlatz * 2;
    std::size_t ab = g.einmalBelegt;
    D3D11_MAP art = D3D11_MAP_WRITE_NO_OVERWRITE;
    if (ab > kapazitaet || punkte > kapazitaet - ab) {
        ab = 0;
        art = D3D11_MAP_WRITE_DISCARD;
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(kontext()->Map(g.einmal, 0, art, 0, &m))) { return nullptr; }
    ++g_einmalZahlen.aufrufe2d;
    if (art == D3D11_MAP_WRITE_DISCARD) {
        ++g_einmalZahlen.verworfen2d;
        g_einmalZahlen.verworfen2dBytes += kapazitaet * sizeof(Punkt);
    }
    g_einmalZahlen.geschrieben2d += punkte * sizeof(Punkt);
    g.einmalBelegt = ab + punkte;
    erstes = ab;
    return static_cast<Punkt*>(m.pData) + ab;
}

// Eine Linienliste in einen eigenen dynamischen Puffer schreiben (bei Bedarf groesser) - Puffer::setzen, nur bei Aenderung.
bool fuellen(ID3D11Buffer*& vb, std::size_t& platz, const std::vector<karte::Linie>& linien) {
    ID3D11Device* d = geraet();
    if (d == nullptr) { return false; }
    if (linien.size() > platz || vb == nullptr) {
        los(vb);
        platz = std::max<std::size_t>(linien.size() + linien.size() / 2, 1024);
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = static_cast<UINT>(platz * 2 * sizeof(Punkt));
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(d->CreateBuffer(&bd, nullptr, &vb))) {
            platz = 0;
            return false;
        }
    }
    if (linien.empty()) { return true; }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(kontext()->Map(vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return false; }
    auto* p = static_cast<Punkt*>(m.pData);
    for (const karte::Linie& l : linien) {
        *p++ = {l.a[0], l.a[1], l.a[2], l.farbe};
        *p++ = {l.b[0], l.b[1], l.b[2], l.farbe};
    }
    kontext()->Unmap(vb, 0);
    return true;
}

// Eine Linienliste in den Einmal-Puffer der 2D-Ansichten schreiben (Ring, siehe einmalAbbilden); erstes: ihr erster Punkt.
bool fuellen(const std::vector<karte::Linie>& linien, std::size_t& erstes) {
    Punkt* p = einmalAbbilden(linien.size() * 2, erstes);
    if (p == nullptr) { return false; }
    for (const karte::Linie& l : linien) {
        *p++ = {l.a[0], l.a[1], l.a[2], l.farbe};
        *p++ = {l.b[0], l.b[1], l.b[2], l.farbe};
    }
    kontext()->Unmap(g.einmal, 0);
    return true;
}

ID3D11DepthStencilState* tiefenZustand(TiefenTest t, bool schreiben);
ID3D11BlendState* spielMischung(int q, int z);   // Stufe 9c: blendFunc der ersten Stufe

void ziehen(ID3D11Buffer* vb, std::size_t anzahl, const float* matrix, float breite, bool punktModus = false,
            ID3D11DepthStencilState* tiefe = nullptr, unsigned muster = 0, int musterFaktor = 1, std::size_t erstes = 0) {
    if (g.aktiv < 0 || vb == nullptr || anzahl == 0) { return; }
    ID3D11DeviceContext* c = kontext();
    const Ziel& z = g.ziele[g.aktiv];
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g.cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return; }
    auto* k = static_cast<Konstanten*>(m.pData);
    std::memcpy(k->mvp, matrix, sizeof(k->mvp));
    k->groesse[0] = static_cast<float>(z.breite);
    k->groesse[1] = static_cast<float>(z.hoehe);
    k->breite = breite;
    k->frei = punktModus ? 1.0F : 0.0F;
    k->muster[0] = static_cast<float>(muster);
    k->muster[1] = static_cast<float>(std::max(1, musterFaktor));
    k->muster[2] = 0.0F;
    k->muster[3] = 0.0F;
    c->Unmap(g.cb, 0);
    const UINT schritt = sizeof(Punkt);
    const UINT versatz = 0;
    // Zustand der 2D-Linien (nach einem 3D-Durchgang im selben Ziel noetig)
    const float faktor[4] = {0, 0, 0, 0};
    c->OMSetBlendState(g.blend, faktor, 0xFFFFFFFFU);
    c->OMSetDepthStencilState(tiefe != nullptr ? tiefe : g.dsAus, 0);
    c->RSSetState(z.msaa > 1 ? g.rsMsaa : g.rsEinfach);
    c->IASetVertexBuffers(0, 1, &vb, &schritt, &versatz);
    c->IASetInputLayout(g.layout);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    c->VSSetShader(g.vs, nullptr, 0);
    c->VSSetConstantBuffers(0, 1, &g.cb);
    if (breite > 1.0F || punktModus || muster != 0) {   // das Muster braucht den Anfang der Strecke
        c->GSSetShader(g.gs, nullptr, 0);
        c->GSSetConstantBuffers(0, 1, &g.cb);
    } else {
        c->GSSetShader(nullptr, nullptr, 0);
    }
    c->PSSetShader(g.ps, nullptr, 0);
    c->PSSetConstantBuffers(0, 1, &g.cb);   // das Strichmuster (glLineStipple)
    c->Draw(static_cast<UINT>(anzahl * 2), static_cast<UINT>(erstes));
    c->GSSetShader(nullptr, nullptr, 0);
}

}  // namespace

// D3D12 Stufe 1: unter Direct3D 12 ist d3dDevice() das D3D11On12-Geraet - dieselben Wege.
bool verfuegbar() { return (render::current() == render::Backend::Direct3D11 || render::current() == render::Backend::Direct3D12) && bereit(); }

// Nach einem Geraetewechsel gehoert m_vb dem frueheren Geraet: freigeben statt vergessen (der Abgeber von Direct3D 12 gibt ein
// Objekt eines frueheren Geraets nur selbst frei, Direct3D 11 erlaubt das Freigeben ohnehin) - sonst ein Leck je Geraeteverlust.
// Nur solange eine Grafikschnittstelle laeuft: nach render::shutdown am Programmende (statische Objekte) ist der Abgeber schon
// abgebaut - dort bleibt es beim Vergessen wie bisher.
namespace {
bool freigebenErlaubt(unsigned stand) { return stand == render::texturStand() || render::ready(); }
}  // namespace
Puffer::~Puffer() {
    if (m_vb != nullptr && freigebenErlaubt(m_stand)) { static_cast<ID3D11Buffer*>(m_vb)->Release(); }
}

void Puffer::setzen(const std::vector<karte::Linie>& linien) {
    if (!bereit()) { return; }
    if (m_stand != render::texturStand()) {   // altes Geraet: der Puffer taugt hier nicht mehr - freigeben
        if (m_vb != nullptr) { static_cast<ID3D11Buffer*>(m_vb)->Release(); }
        m_vb = nullptr;
        m_platz = 0;
        m_stand = render::texturStand();
    }
    auto* vb = static_cast<ID3D11Buffer*>(m_vb);
    if (fuellen(vb, m_platz, linien)) {
        m_vb = vb;
        m_anzahl = linien.size();
    } else {
        m_vb = vb;
        m_anzahl = 0;
    }
}

bool beginnen(int kennung, int breite, int hoehe, int msaa, const float* hinten, bool tiefe) {
    if (!bereit() || breite <= 0 || hoehe <= 0) { return false; }
    ID3D11Device* d = geraet();
    ID3D11DeviceContext* c = kontext();
    // Mehrfachabtastung: die verlangte Stufe oder die naechstkleinere, die
    // das Geraet kann.
    int stufe = std::max(1, msaa);
    while (stufe > 1) {
        UINT q = 0;
        if (SUCCEEDED(d->CheckMultisampleQualityLevels(DXGI_FORMAT_R8G8B8A8_UNORM, static_cast<UINT>(stufe), &q)) && q > 0) { break; }
        stufe /= 2;
    }
    Ziel& z = g.ziele[kennung];
    if (z.tex == nullptr || z.breite != breite || z.hoehe != hoehe || z.msaa != stufe || (tiefe && z.dsv == nullptr)) {
        zielLoesen(z);
        D3D11_TEXTURE2D_DESC td{};
        td.Width = static_cast<UINT>(breite);
        td.Height = static_cast<UINT>(hoehe);
        td.MipLevels = 1;
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = static_cast<UINT>(stufe);
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(d->CreateTexture2D(&td, nullptr, &z.tex))) { return false; }
        d->CreateRenderTargetView(z.tex, nullptr, &z.rtv);
        td.SampleDesc.Count = 1;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(d->CreateTexture2D(&td, nullptr, &z.aufgeloest))) { return false; }
        ::bhed::render::sichtAnlegen(d, z.aufgeloest, nullptr, &z.srv);
        if (tiefe) {
            td.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
            td.SampleDesc.Count = static_cast<UINT>(stufe);
            td.BindFlags = D3D11_BIND_DEPTH_STENCIL;
            if (FAILED(d->CreateTexture2D(&td, nullptr, &z.tiefe))) { return false; }
            d->CreateDepthStencilView(z.tiefe, nullptr, &z.dsv);
        }
        z.breite = breite;
        z.hoehe = hoehe;
        z.msaa = stufe;
    }
    if (z.rtv == nullptr) { return false; }
    g.altVpAnzahl = 1;
    c->RSGetViewports(&g.altVpAnzahl, &g.altVp);
    c->OMGetRenderTargets(1, &g.altRtv, &g.altDsv);
    ::bhed::render::zielSetzen(c, 1, &z.rtv, tiefe ? z.dsv : nullptr);
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(breite);
    vp.Height = static_cast<float>(hoehe);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    ::bhed::render::leeren(c, z.rtv, hinten);
    if (tiefe && z.dsv != nullptr) { c->ClearDepthStencilView(z.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0F, 0); }
    const float faktor[4] = {0, 0, 0, 0};
    c->OMSetBlendState(g.blend, faktor, 0xFFFFFFFFU);
    c->OMSetDepthStencilState(g.dsAus, 0);
    c->RSSetState(stufe > 1 ? g.rsMsaa : g.rsEinfach);
    g.aktiv = kennung;
    if (g.gammaZiel == kennung) { g.gammaZiel = -1; }   // NEBEL3: ein neues Bild dieses Ziels - noch ohne die Tabelle
    return true;
}

void zeichnen(const Puffer& p, const float* matrix, float breite) {
    if (p.m_stand != render::texturStand()) { return; }
    ziehen(static_cast<ID3D11Buffer*>(p.m_vb), p.m_anzahl, matrix, breite);
}

void zeichnenBereich(const Puffer& p, std::size_t erste, std::size_t anzahl, const float* matrix, float breite) {
    if (p.m_stand != render::texturStand() || erste >= p.m_anzahl) { return; }
    ziehen(static_cast<ID3D11Buffer*>(p.m_vb), std::min(anzahl, p.m_anzahl - erste), matrix, breite, false, nullptr, 0, 1, erste * 2);
}

void zeichnen(const Puffer& p, const float* matrix, float breite, unsigned muster, int faktor) {
    if (p.m_stand != render::texturStand()) { return; }
    ziehen(static_cast<ID3D11Buffer*>(p.m_vb), p.m_anzahl, matrix, breite, false, nullptr, muster, faktor);
}

void punkte(const std::vector<karte::Linie>& punkte, const float* matrix, float groesse) {
    if (g.aktiv < 0 || punkte.empty()) { return; }
    std::size_t erstes = 0;
    if (!fuellen(punkte, erstes)) { return; }
    ziehen(g.einmal, punkte.size(), matrix, groesse, true, nullptr, 0, 1, erstes);
}

void punkte(const std::vector<karte::Linie>& punkte, const float* matrix, float groesse, TiefenTest test) {
    if (g.aktiv < 0 || punkte.empty()) { return; }
    std::size_t erstes = 0;
    if (!fuellen(punkte, erstes)) { return; }
    ziehen(g.einmal, punkte.size(), matrix, groesse, true, tiefenZustand(test, false), 0, 1, erstes);
}

void auswahlRechteck(float x0, float y0, float x1, float y1, int art) {
    if (g.aktiv < 0 || !bereit()) { return; }
    if (x1 == x0 || y1 == y0) { return; }
    ID3D11Device* d = geraet();
    if (g.blendRechteck[0] == nullptr) {
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        // additiv fuer dunklen Hintergrund: glBlendFunc( GL_ONE, GL_ONE )
        bd.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
        bd.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
        bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
        bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
        d->CreateBlendState(&bd, &g.blendRechteck[0]);
        // Filter fuer hellen Hintergrund: glBlendFunc( GL_ZERO, GL_SRC_COLOR )
        bd.RenderTarget[0].SrcBlend = D3D11_BLEND_ZERO;
        bd.RenderTarget[0].DestBlend = D3D11_BLEND_SRC_COLOR;
        bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
        bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_SRC_ALPHA;
        d->CreateBlendState(&bd, &g.blendRechteck[1]);
    }
    const auto farbe = [](float r, float gr, float b, float a) {
        const auto k = [](float v) { return static_cast<std::uint32_t>(std::lround(std::clamp(v, 0.0F, 1.0F) * 255.0F)); };
        return k(r) | (k(gr) << 8U) | (k(b) << 16U) | (k(a) << 24U);
    };
    const float r = 10.F;
    std::uint32_t f[4];
    switch (art) {
    case 1:
        f[0] = farbe(0.F, 0.F, 1.F / r, 1);
        f[1] = farbe(.8F, .8F, 1.F, 1);
        f[2] = farbe(0.F, 0.F, 1.F, .3F);
        break;
    case 2:
        f[0] = farbe(1.F / r, 1.F / r, 1.F / r, 1);
        f[1] = farbe(.8F, .8F, .8F, 1);
        f[2] = farbe(1.F, 1.F, 1.F, .3F);
        break;
    default:
        f[0] = farbe(1.F / r, .5F / r, 0.F, 1);
        f[1] = farbe(1.F, .9F, .7F, 1);
        f[2] = farbe(1.F, .5F, 0.F, .3F);
        break;
    }
    f[3] = farbe(1.F, .5F, 0.F, 1);   // der Rand
    ID3D11DeviceContext* c = kontext();
    const Ziel& z = g.ziele[g.aktiv];
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g.cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return; }
    auto* k = static_cast<Konstanten*>(m.pData);
    static const float kEins[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};   // glOrtho( -1, 1, -1, 1, ... )
    std::memcpy(k->mvp, kEins, sizeof(k->mvp));
    k->groesse[0] = static_cast<float>(z.breite);
    k->groesse[1] = static_cast<float>(z.hoehe);
    k->breite = 1;
    k->frei = 0;
    c->Unmap(g.cb, 0);
    const float faktor[4] = {0, 0, 0, 0};
    c->OMSetDepthStencilState(g.dsAus, 0);
    c->RSSetState(g.rsEinfach);   // glDisable( GL_MULTISAMPLE )
    c->IASetInputLayout(g.layout);
    c->VSSetShader(g.vs, nullptr, 0);
    c->VSSetConstantBuffers(0, 1, &g.cb);
    c->GSSetShader(nullptr, nullptr, 0);
    c->PSSetShader(g.ps, nullptr, 0);
    const UINT schritt = sizeof(Punkt);
    const UINT versatz = 0;
    for (int pass = 0; pass < 4; ++pass) {
        Punkt p[8];
        std::size_t n = 0;
        if (pass < 3) {   // GL_QUADS (x0,y1) (x1,y1) (x1,y0) (x0,y0) als zwei Dreiecke
            const Punkt q[4] = {{x0, y1, 0, f[pass]}, {x1, y1, 0, f[pass]}, {x1, y0, 0, f[pass]}, {x0, y0, 0, f[pass]}};
            p[0] = q[0];
            p[1] = q[1];
            p[2] = q[2];
            p[3] = q[0];
            p[4] = q[2];
            p[5] = q[3];
            n = 6;
        } else {   // GL_LINE_LOOP
            const Punkt q[4] = {{x0, y1, 0, f[3]}, {x1, y1, 0, f[3]}, {x1, y0, 0, f[3]}, {x0, y0, 0, f[3]}};
            for (std::size_t i = 0; i < 4; ++i) {
                p[i * 2] = q[i];
                p[i * 2 + 1] = q[(i + 1) % 4];
            }
            n = 8;
        }
        std::size_t erstes = 0;   // ECHTFX: im Ring (einmalAbbilden)
        Punkt* ziel = einmalAbbilden(n, erstes);
        if (ziel == nullptr) { return; }
        std::memcpy(ziel, p, n * sizeof(Punkt));
        c->Unmap(g.einmal, 0);
        ID3D11BlendState* b = pass == 0 ? g.blendRechteck[0] : pass == 1 ? g.blendRechteck[1] : g.blend;
        if (pass == 3) { b = nullptr; }   // glDisable( GL_BLEND )
        c->OMSetBlendState(b, faktor, 0xFFFFFFFFU);
        c->IASetVertexBuffers(0, 1, &g.einmal, &schritt, &versatz);
        c->IASetPrimitiveTopology(pass < 3 ? D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST : D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        c->Draw(static_cast<UINT>(n), static_cast<UINT>(erstes));
    }
}

void zeichnen(const std::vector<karte::Linie>& linien, const float* matrix, float breite) {
    if (g.aktiv < 0 || linien.empty()) { return; }
    std::size_t erstes = 0;
    if (!fuellen(linien, erstes)) { return; }
    ziehen(g.einmal, linien.size(), matrix, breite, false, nullptr, 0, 1, erstes);
}

void beenden() {
    if (g.aktiv < 0) { return; }
    ID3D11DeviceContext* c = kontext();
    Ziel& z = g.ziele[g.aktiv];
    if (z.msaa > 1) {
        ::bhed::render::aufloesen(c, z.aufgeloest, 0, z.tex, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    } else {
        ::bhed::render::kopieren(c, z.aufgeloest, z.tex);
    }
    ::bhed::render::zielSetzen(c, 1, &g.altRtv, g.altDsv);
    if (g.altVpAnzahl > 0) { c->RSSetViewports(1, &g.altVp); }
    los(g.altRtv);
    los(g.altDsv);
    g.aktiv = -1;
}

void* textur(int kennung) {
    const auto it = g.ziele.find(kennung);
    if (it == g.ziele.end() || g.stand != render::texturStand()) { return nullptr; }
    return it->second.srv;
}

void freigeben() {
    allesLoesen();
    for (auto& s : g_spaeter) { s.first->Release(); }
    g_spaeter.clear();
}

// --- 3D (Kamera) ---------------------------------------------------------------

namespace {

struct Konstanten3 {
    float mvp[16];
    float farbe[4];
    float vpnLicht[4];     // xyz Lichtrichtung, w Licht an
    float augeHimmel[4];   // xyz Auge, w Himmel
    float alpha[4];        // x Funktion, y Bezug, z Bild, w Wegschneiden (Linien)
    float versatz[4];      // x Faktor, y Einheiten, z an, w r
    float muster[4];       // x Muster, y Faktor, z/w Bildgroesse
    float linie[4];        // x Breite
    float nebel[4];        // rgb Farbe, a Dichte (GL_EXP; 0 = aus)
    float extra[4];        // Stufe 9d: x 1 = nur Nebel (Nebelflaeche, nur kShader4 liest es); y Ecklicht; z rc609 P: portalRange; w rc610 R2a: graues Licht (Halme)
    float schnitt[4];      // rc609 P: Schnittebene der Spiegel-/Portalsicht (n, -d); (0 0 0 1) = aus
    float tcVorn[8];       // p_render / FIX4 P33: tcMod-Kette je Schritt (gpu::tcKetteLegen): tcM0, tcO01
    float tcGenS[4];       //   ... tcGen vector s, w: tcGen (0 base, 1 environment, 2 vector)
    float tcGenT[4];       //   ... tcGen vector t; w TESTER1811: > 0 die Hoehe der Wolkenkuppel (Wolkenstufe eines Himmels, ps3), -1 alle Lichter (ps4)
    float tcHinten[20];    // FIX4 P33: tcM1, tcM2, tcM3, tcO23, tcArt
    // TESTER1811: fuer ein bewegtes Teil (tcGenT.w = -1) die Lichter des Bilds, deren Huelle seinen Kasten am Platz der Karte
    // trifft - ein Bit je Licht fuer die ersten 256 (ps4); dahinter laeuft die Liste ganz
    std::uint32_t lichtMaske[8];
    float glanz[4];        // ECHTGLOW: x 1 = alphaGen lightingSpecular (vs3, vs4), yzw lightOrigin der Welt
};
// BILDSPEICHER: der zuletzt hochgeladene Inhalt von g.cb3 (gueltig, solange g.cb3Fuer == g.cb3). zustandSetzen laedt nur hoch, wenn
// sich die Konstanten davon unterscheiden (zwischen den Stapeln der Effekte fast nie) - dieselben Werte, nur ohne Map(WRITE_DISCARD).
// Selbsttest: g_cb3ImmerHochladen wie bis BILDSPEICHER (jeder Aufruf laedt hoch), g_cb3Zahlen zaehlt beides.
Konstanten3 g_cb3Inhalt{};
bool g_cb3ImmerHochladen = false;
KonstantenZahlen g_cb3Zahlen;

// renderstate.cpp: Licht (abgeleitet aus Cam_Draw: Umgebung 0,2 + 0,4,
// diffus 0,4 aus Blickrichtung), GL_MODULATE, Alpha-Test, Skybox
// (gl/skybox_vp.glsl, skybox_fp.glsl), glPolygonOffset und glLineStipple.
const char* const kShader3 = R"(
cbuffer B3 : register(b0) {
    float4x4 mvp; float4 farbe; float4 vpnLicht; float4 augeHimmel; float4 alpha; float4 versatz; float4 muster; float4 linie; float4 nebel; float4 extra;
    float4 schnitt; float4 tcM0; float4 tcO01; float4 tcGenS; float4 tcGenT; float4 tcM1;
    float4 tcM2; float4 tcM3; float4 tcO23; float4 tcArt;
    uint4 lichtMaske[2];
    float4 glanz;   // ECHTGLOW: x 1 = alphaGen lightingSpecular, yzw lightOrigin
};
// p_render: ComputeTexCoords (code/rd-vanilla/tr_shade.cpp) - tcGen environment wie RB_CalcEnvironmentTexCoords
// (tr_shade_calc.cpp, MD gleich: st = n.xy * d - 0.5 * viewer.xy, viewer per Q_rsqrt), tcGen vector, dann die tcMod-Kette und turb
// (RB_CalcTurbulentTexCoords: (x + z) und y durch 1024, sin) wie die Vorschau (gpushader.cpp)
float2 stufeSt(float3 p, float3 n, float2 st) {
    float2 s = st;
    if (tcGenS.w > 1.5) {
        s = float2(dot(p, tcGenS.xyz), dot(p, tcGenT.xyz));
    } else if (tcGenS.w > 0.5) {
        float3 zur = augeHimmel.xyz - p;
        float zahl = dot(zur, zur);
        float y = asfloat(0x5f3759df - (asint(zahl) >> 1));
        float3 v = zur * (y * (1.5 - (zahl * 0.5 * y * y)));
        float d = dot(n, v);
        s = float2(n.x * d - 0.5 * v.x, n.y * d - 0.5 * v.y);
    }
    // FIX2 P16 / FIX3 / FIX4 P33: die tcMod-Kette je Schritt, turb an seiner Stelle (tcKette, gpu::tcModHlsl)
    precise float2 ort = float2(p.x + p.z, p.y);
    return tcKette(s, tcM0, tcO01, tcM1, tcM2, tcM3, tcO23, tcArt, ort, true);
}
Texture2D bild : register(t0);
TextureCube wuerfel : register(t1);
SamplerState abtaster : register(s0);
SamplerState wuerfelAbtaster : register(s1);
float licht(float3 n) { return saturate(0.6 + 0.4 * max(0.0, dot(normalize(n), vpnLicht.xyz))); }
float4 clip3(float3 p) { float4 c = mul(mvp, float4(p, 1.0)); c.z = (c.z + c.w) * 0.5; return c; }
struct VI3 { float3 pos : POSITION; float3 n : NORMAL; float2 st : TEXCOORD0; float4 farbe : COLOR; };
// ECHTGLOW: alphaGen lightingSpecular auf der Welt (RB_CalcSpecularAlpha, tr_shade_calc.cpp:1046-1099 OpenJK, MD9 :995-1043): die
// Richtung zum festen lightOrigin (VectorNormalizeFast: Q_rsqrt), an der Normale gespiegelt, gegen die Richtung zum Auge (Q_rsqrt),
// unter 0 nichts, sonst hoch 4 als Byte (b = l * 255, hoechstens 255)
float qRsqrt(float zahl) {
    float y = asfloat(0x5f3759df - (asint(zahl) >> 1));
    return y * (1.5 - (zahl * 0.5 * y * y));
}
float glanzAlpha(float3 p, float3 n) {
    float3 l = glanz.yzw - p;
    l *= qRsqrt(dot(l, l));
    float d = 2.0 * dot(n, l);
    float3 r = n * d - l;
    float3 v = augeHimmel.xyz - p;
    float s = dot(r, v) * qRsqrt(dot(v, v));
    if (s < 0.0) { return 0.0; }
    s = s * s;
    s = s * s;
    return min(floor(s * 255.0), 255.0) / 255.0;
}
struct VO3 { float4 pos : SV_Position; float4 farbe : COLOR; float2 st : TEXCOORD0; float3 richtung : TEXCOORD1; float tiefe : TEXCOORD2;
             float schnitt : SV_ClipDistance0; };
// GL_FOG_MODE GL_EXP: C = f * C + (1 - f) * Nebelfarbe, f = exp(-Dichte * Abstand)
float3 genebelt(float3 c, float abstand) {
    if (nebel.w <= 0.0) { return c; }
    float f = saturate(exp(-nebel.w * abs(abstand)));
    return lerp(nebel.rgb, c, f);
}
VO3 vs3(VI3 i) {
    VO3 o;
    o.pos = clip3(i.pos);
    float4 c = i.farbe * farbe;
    if (vpnLicht.w > 0.5) { c.rgb *= licht(i.n); }
    // rc609 P: alphaGen portal (RB_CalcAlphaFromPortal, je Ecke): Abstand zum Auge durch portalRange, hoechstens 1
    if (extra.z > 0.0) { c.a = saturate(length(i.pos - augeHimmel.xyz) / extra.z); }
    if (glanz.x > 0.5) { c.a = glanzAlpha(i.pos, i.n); }   // ECHTGLOW
    o.farbe = c;
    o.st = stufeSt(i.pos, i.n, i.st);
    o.richtung = i.pos - augeHimmel.xyz;
    o.tiefe = o.pos.w;
    o.schnitt = dot(float4(i.pos, 1.0), schnitt);
    return o;
}
bool alphaGut(float a) {
    int f = (int)alpha.x;
    float r = alpha.y;
    if (f == 1) { return a == r; }
    if (f == 2) { return a < r; }
    if (f == 3) { return a > r; }
    if (f == 4) { return a <= r; }
    if (f == 5) { return a >= r; }
    return true;
}
float4 ps3(VO3 i) : SV_Target {
    if (augeHimmel.w > 2.5) {
        // TESTER1811: die Wolkenstufe eines Himmelsshaders. R_InitSkyTexCoords (tr_sky.cpp:638-700 OpenJK, :598-650 MD9): der
        // Blickstrahl trifft die Kugel mit Radius radiusWorld + heightCloud, deren Mitte radiusWorld unter dem Auge liegt
        // (radiusWorld = MAX_WORLD_COORD = 64 * 1024, q_shared.h:802); vom Schnittpunkt, normiert von der Kugelmitte aus,
        // st = (acos x, acos y). Darauf die tcMod-Kette der Stufe. FillCloudBox (:516-560) laesst die Unterseite weg und nimmt
        // von den Seiten nur die obere Haelfte: unter dem Horizont keine Wolken.
        float3 d = normalize(i.richtung);
        clip(d.z);
        float R = 1.0;            // tcGenT.w ist cloudHeight / radiusWorld (himmelWolkenRadius, bhed/himmelbox.h)
        float h = tcGenT.w;
        float p = -R * d.z + sqrt(R * R * d.z * d.z + 2.0 * R * h + h * h);
        float3 v = normalize(d * p + float3(0.0, 0.0, R));
        float2 wst = float2(acos(clamp(v.x, -1.0, 1.0)), acos(clamp(v.y, -1.0, 1.0)));
        float4 wc = i.farbe * bild.Sample(abtaster, tcKette(wst, tcM0, tcO01, tcM1, tcM2, tcM3, tcO23, tcArt, float2(0.0, 0.0), false));
        if (!alphaGut(wc.a)) { discard; }
        return wc;
    }
    if (augeHimmel.w > 1.5) {   // Stufe 9d: misc_skyportal - das Portalbild an derselben Bildstelle
        return float4(bild.Sample(abtaster, i.pos.xy / muster.zw).rgb, 1.0);
    }
    if (augeHimmel.w > 0.5) {
        // doing rotation/flip to fix skybox orientation
        return wuerfel.Sample(wuerfelAbtaster, float3(-i.richtung.y, i.richtung.z, i.richtung.x));
    }
    float4 c = i.farbe;
    if (alpha.z > 0.5) { c *= bild.Sample(abtaster, i.st); }
    c.rgb = genebelt(c.rgb, i.tiefe);
    if (!alphaGut(c.a)) { discard; }
    return c;
}
struct VIL { float3 pos : POSITION; float4 farbe : COLOR; float4 extra : TEXCOORD0; };
struct VOL { float4 pos : SV_Position; float4 farbe : COLOR; float3 welt : TEXCOORD0; float4 extra : TEXCOORD1; float4 dritte : TEXCOORD2; };
VOL vsl(VIL i) {
    VOL o;
    o.pos = clip3(i.pos);
    float4 c = i.farbe * farbe;
    if (vpnLicht.w > 0.5 && i.extra.w < 0.5) { c.rgb *= licht(i.extra.xyz); }
    o.farbe = c;
    o.welt = i.pos;
    o.extra = i.extra;
    o.dritte = i.extra.w > 0.5 ? clip3(i.extra.xyz) : float4(0.0, 0.0, 0.0, 1.0);
    return o;
}
struct GOL { float4 pos : SV_Position; float4 farbe : COLOR; nointerpolation float2 start : TEXCOORD0; float tiefe : TEXCOORD1; };
float3 fenster(float4 c) {
    float2 h = muster.zw * 0.5;
    return float3((c.x / c.w + 1.0) * h.x, (1.0 - c.y / c.w) * h.y, c.z / c.w);
}
[maxvertexcount(2)]
void gsl(line VOL e[2], inout LineStream<GOL> s) {
    float o = 0.0;
    if (e[0].extra.w > 0.5) {
        float3 a = e[0].welt;
        float3 n = cross(e[1].welt - a, e[0].extra.xyz - a);
        // glFrontFace( GL_CW ), glCullFace( GL_BACK )
        if (alpha.w > 0.5 && dot(n, augeHimmel.xyz - a) >= 0.0) { return; }
        if (versatz.z > 0.5 && e[0].pos.w > 0.0 && e[1].pos.w > 0.0 && e[0].dritte.w > 0.0) {
            float3 p0 = fenster(e[0].pos);
            float3 m = cross(fenster(e[1].pos) - p0, fenster(e[0].dritte) - p0);
            float steigung = abs(m.z) > 1e-20 ? max(abs(m.x / m.z), abs(m.y / m.z)) : 0.0;
            o = versatz.x * steigung + versatz.y * versatz.w;
        }
    }
    float2 st = e[0].pos.w > 0.0 ? fenster(e[0].pos).xy : fenster(e[1].pos).xy;
    for (int k = 0; k < 2; ++k) {
        GOL v;
        v.pos = e[k].pos;
        v.pos.z += o * v.pos.w;
        v.farbe = e[k].farbe;
        v.start = st;
        v.tiefe = e[k].pos.w;
        s.Append(v);
    }
}
// glLineWidth > 1: dasselbe wie gsl, die Linie als Viereck breite Bildpunkte breit
[maxvertexcount(4)]
void gslBreit(line VOL e[2], inout TriangleStream<GOL> s) {
    float o = 0.0;
    if (e[0].extra.w > 0.5) {
        float3 a = e[0].welt;
        float3 n = cross(e[1].welt - a, e[0].extra.xyz - a);
        if (alpha.w > 0.5 && dot(n, augeHimmel.xyz - a) >= 0.0) { return; }
        if (versatz.z > 0.5 && e[0].pos.w > 0.0 && e[1].pos.w > 0.0 && e[0].dritte.w > 0.0) {
            float3 p0 = fenster(e[0].pos);
            float3 m = cross(fenster(e[1].pos) - p0, fenster(e[0].dritte) - p0);
            float steigung = abs(m.z) > 1e-20 ? max(abs(m.x / m.z), abs(m.y / m.z)) : 0.0;
            o = versatz.x * steigung + versatz.y * versatz.w;
        }
    }
    float2 st = e[0].pos.w > 0.0 ? fenster(e[0].pos).xy : fenster(e[1].pos).xy;
    float2 h = muster.zw * 0.5;
    float2 pa = e[0].pos.xy / e[0].pos.w * h;
    float2 pb = e[1].pos.xy / e[1].pos.w * h;
    float2 d = pb - pa;
    float l = length(d);
    d = (l > 1e-6) ? d / l : float2(1.0, 0.0);
    float2 q = float2(-d.y, d.x) * (linie.x * 0.5) / h;
    for (int k = 0; k < 2; ++k) {
        for (int seite = 0; seite < 2; ++seite) {
            GOL v;
            v.pos = e[k].pos;
            v.pos.z += o * v.pos.w;
            v.pos.xy += (seite == 0 ? q : -q) * e[k].pos.w;
            v.farbe = e[k].farbe;
            v.start = st;
            v.tiefe = e[k].pos.w;
            s.Append(v);
        }
    }
}
float4 psl(GOL i) : SV_Target {
    if (muster.x > 0.5) {
        float2 d = abs(i.pos.xy - i.start);
        uint zaehler = (uint)floor(max(d.x, d.y));
        uint bit = (zaehler / (uint)muster.y) & 15u;
        if (((((uint)muster.x) >> bit) & 1u) == 0u) { discard; }
    }
    float4 c = i.farbe;
    c.rgb = genebelt(c.rgb, i.tiefe);
    return c;
}
)";

bool bereit3() {
    if (!bereit()) { return false; }
    if (g.vs3 != nullptr) { return true; }
    if (g.gescheitert3) { return false; }
    g.gescheitert3 = true;
    ID3D11Device* d = geraet();
    const auto uebersetzen = [](const char* einstieg, const char* ziel, ID3DBlob** code) {
        ID3DBlob* fehler = nullptr;
        static const std::string quelle = bhed::gpu::tcModHlsl() + kShader3;   // FIX3 / FIX4 P33: tcKette
        const HRESULT hr = D3DCompile(quelle.data(), quelle.size(), "karte3", nullptr, nullptr, einstieg, ziel,
                                      D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, code, &fehler);
        los(fehler);
        return SUCCEEDED(hr);
    };
    ID3DBlob* b[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
    // FIX5 P35: vs3 rechnet die tcMod-Kette (precise) - vs_5_0 traegt [precise] je Anweisung; vs_4_0 rechnete auf der Intel UHD
    // Graphics nicht bitgleich (ctest turbgpu), also ab Merkmalsstufe 11_0 vs_5_0
    const char* const vs3Ziel = d->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0 ? "vs_5_0" : "vs_4_0";
    if (!uebersetzen("vs3", vs3Ziel, &b[0]) || !uebersetzen("ps3", "ps_4_0", &b[1]) || !uebersetzen("vsl", "vs_4_0", &b[2]) ||
        !uebersetzen("gsl", "gs_4_0", &b[3]) || !uebersetzen("psl", "ps_4_0", &b[4]) || !uebersetzen("gslBreit", "gs_4_0", &b[5])) {
        for (auto*& x : b) { los(x); }
        return false;
    }
    d->CreateVertexShader(b[0]->GetBufferPointer(), b[0]->GetBufferSize(), nullptr, &g.vs3);
    d->CreatePixelShader(b[1]->GetBufferPointer(), b[1]->GetBufferSize(), nullptr, &g.ps3);
    d->CreateVertexShader(b[2]->GetBufferPointer(), b[2]->GetBufferSize(), nullptr, &g.vsl);
    d->CreateGeometryShader(b[3]->GetBufferPointer(), b[3]->GetBufferSize(), nullptr, &g.gsl);
    d->CreatePixelShader(b[4]->GetBufferPointer(), b[4]->GetBufferSize(), nullptr, &g.psl);
    d->CreateGeometryShader(b[5]->GetBufferPointer(), b[5]->GetBufferSize(), nullptr, &g.gslBreit);
    const D3D11_INPUT_ELEMENT_DESC e3[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    d->CreateInputLayout(e3, 4, b[0]->GetBufferPointer(), b[0]->GetBufferSize(), &g.layout3);
    const D3D11_INPUT_ELEMENT_DESC el[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    d->CreateInputLayout(el, 3, b[2]->GetBufferPointer(), b[2]->GetBufferSize(), &g.layoutl);
    for (auto*& x : b) { los(x); }
    D3D11_BUFFER_DESC cb{};
    cb.ByteWidth = sizeof(Konstanten3);
    cb.Usage = D3D11_USAGE_DYNAMIC;
    cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    d->CreateBuffer(&cb, nullptr, &g.cb3);
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = FALSE;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    d->CreateBlendState(&bd, &g.blendAus);
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    d->CreateBlendState(&bd, &g.blendAdd);
    for (int i = 0; i < 8; ++i) {
        D3D11_RASTERIZER_DESC rd{};
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = (i & 1) != 0 ? D3D11_CULL_BACK : D3D11_CULL_NONE;
        rd.FrontCounterClockwise = (i & 4) != 0 ? TRUE : FALSE;   // glFrontFace( GL_CW ); im Spiegel umgekehrt (isMirror)
        rd.DepthClipEnable = TRUE;
        rd.MultisampleEnable = (i & 2) != 0 ? TRUE : FALSE;
        d->CreateRasterizerState(&rd, &g.rs3[i]);
    }
    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_ANISOTROPIC;   // GL_LINEAR_MIPMAP_LINEAR + GL_TEXTURE_MAX_ANISOTROPY_EXT
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MaxAnisotropy = 16;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    // REST612: abtasterSetzen (Texturqualitaet, app_karte_cam) kann auf einem neuen Geraet schon vor diesem Teil gelaufen sein -
    // dann nicht ueberschreiben. Vorher wurde der Abtaster hier ein zweites Mal angelegt: Gleiche Beschreibung gibt (Direct3D 11
    // wie der Abgeber) dasselbe Objekt mit einem Verweis mehr, den niemand freigab - je Geraeteverlust zwei Abtaster des
    // frueheren Geraets (Selbsttest grafik, verlustreihe: 2 / 4 / 6); mit einer anderen Texturqualitaet galt danach wieder die
    // Vorgabe statt der Einstellung.
    if (g.abtaster == nullptr) { d->CreateSamplerState(&sd, &g.abtaster); }
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    if (g.abtasterKlemm == nullptr) { d->CreateSamplerState(&sd, &g.abtasterKlemm); }
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxAnisotropy = 1;
    sd.MaxLOD = 0;
    if (g.wuerfelAbtaster == nullptr) { d->CreateSamplerState(&sd, &g.wuerfelAbtaster); }
    g.gescheitert3 = g.vs3 == nullptr || g.ps3 == nullptr || g.vsl == nullptr || g.gsl == nullptr || g.psl == nullptr ||
                     g.layout3 == nullptr || g.layoutl == nullptr || g.cb3 == nullptr || g.abtaster == nullptr;
    return !g.gescheitert3;
}

ID3D11DepthStencilState* tiefenZustand(TiefenTest t, bool schreiben) {
    const int schl = (static_cast<int>(t) * 2) + (schreiben ? 1 : 0);
    const auto it = g.tiefen.find(schl);
    if (it != g.tiefen.end()) { return it->second; }
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthEnable = t != TiefenTest::Aus ? TRUE : FALSE;
    dd.DepthWriteMask = schreiben ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc = t == TiefenTest::KleinerGleich ? D3D11_COMPARISON_LESS_EQUAL
                   : t == TiefenTest::Groesser    ? D3D11_COMPARISON_GREATER
                   : t == TiefenTest::Gleich      ? D3D11_COMPARISON_EQUAL   // NEBEL3 Punkt 4: GLS_DEPTHFUNC_EQUAL
                                                  : D3D11_COMPARISON_LESS;
    dd.StencilEnable = FALSE;
    ID3D11DepthStencilState* z = nullptr;
    geraet()->CreateDepthStencilState(&dd, &z);
    g.tiefen[schl] = z;
    return z;
}

bool bereit4();

// rc608 Teil 11: Mischen::NurTiefe - keine Farbe, nur die Tiefe (unter dem Spielbild)
ID3D11BlendState* nurTiefeMischung() {
    if (g.blendNurTiefe == nullptr) {
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].BlendEnable = FALSE;
        bd.RenderTarget[0].RenderTargetWriteMask = 0;
        geraet()->CreateBlendState(&bd, &g.blendNurTiefe);
    }
    return g.blendNurTiefe;
}

// Zustand und Konstanten setzen; false: nichts zu zeichnen.
bool zustandSetzen(const Zustand3& z, bool linie) {
    if (g.aktiv < 0 || !bereit3() || z.matrix == nullptr) { return false; }
    ID3D11DeviceContext* c = kontext();
    const Ziel& ziel = g.ziele[g.aktiv];
    // BILDSPEICHER: erst hier zusammenstellen, hochgeladen nur, wenn er sich vom zuletzt hochgeladenen unterscheidet (siehe unten)
    Konstanten3 neu;
    std::memset(&neu, 0, sizeof(neu));
    Konstanten3* k = &neu;
    std::memcpy(k->mvp, z.matrix, sizeof(k->mvp));
    std::memcpy(k->farbe, z.farbe, sizeof(k->farbe));
    k->vpnLicht[0] = z.vpn[0];
    k->vpnLicht[1] = z.vpn[1];
    k->vpnLicht[2] = z.vpn[2];
    k->vpnLicht[3] = z.licht ? 1.0F : 0.0F;
    k->augeHimmel[0] = z.auge[0];
    k->augeHimmel[1] = z.auge[1];
    k->augeHimmel[2] = z.auge[2];
    k->augeHimmel[3] = linie ? 0.0F : z.wolkenHoehe > 0.0F ? 3.0F : z.himmelPortal != nullptr ? 2.0F : z.himmel != nullptr ? 1.0F : 0.0F;   // 3: TESTER1811
    k->alpha[0] = static_cast<float>(z.alphaFunktion);
    k->alpha[1] = z.alphaRef;
    k->alpha[2] = z.bild != nullptr ? 1.0F : 0.0F;
    k->alpha[3] = z.wegschneiden ? 1.0F : 0.0F;
    k->versatz[0] = z.versatzFaktor;
    k->versatz[1] = z.versatzEinheiten;
    k->versatz[2] = z.versatz ? 1.0F : 0.0F;
    k->versatz[3] = 1.0F / 16777215.0F;   // r fuer GL_DEPTH_COMPONENT24
    k->muster[0] = static_cast<float>(z.muster);
    k->muster[1] = static_cast<float>(std::max(1, z.musterFaktor));
    k->muster[2] = static_cast<float>(ziel.breite);
    k->muster[3] = static_cast<float>(ziel.hoehe);
    k->linie[0] = z.breite;
    // NEBEL2 Punkt D: q3map_noFog (nur kShader4 liest es); NEBEL3 Punkt 4: dazu 2 = RB_FogPass erst nach den weiteren Stufen,
    // 4 * glNebelStufe = die Farbe des GL-Nebels einer weiteren Stufe
    k->linie[1] = static_cast<float>((z.keinNebel ? 1 : 0) + (z.nebelSpaeter ? 2 : 0) + 4 * (z.glNebelStufe & 3));
    k->linie[2] = static_cast<float>(z.nebelAnpassung);   // NEBEL2 Punkt C: adjustColorsForFog (nur kShader4)
    k->linie[3] = static_cast<float>(z.nebelZwang + 1);   // NEBEL2 Punkt E: Nebel der ganzen Flaeche + 1 (0: am Ort)
    std::memcpy(k->nebel, z.nebel, sizeof(k->nebel));
    k->extra[0] = z.nebelNur ? 1.0F : 0.0F;
    k->extra[1] = z.eckLicht ? 1.0F : 0.0F;
    k->extra[2] = linie ? 0.0F : z.portalWeite;
    k->extra[3] = z.grauLicht ? 1.0F : 0.0F;
    std::memcpy(k->schnitt, z.schnitt, sizeof(k->schnitt));
    std::memcpy(k->tcVorn, z.tcVorn, sizeof(k->tcVorn));   // FIX4 P33
    std::memcpy(k->tcHinten, z.tcHinten, sizeof(k->tcHinten));
    k->tcGenS[0] = z.tcGenVec[0];
    k->tcGenS[1] = z.tcGenVec[1];
    k->tcGenS[2] = z.tcGenVec[2];
    k->tcGenS[3] = linie ? 0.0F : static_cast<float>(z.tcGen);
    k->tcGenT[0] = z.tcGenVec[3];
    k->tcGenT[1] = z.tcGenVec[4];
    k->tcGenT[2] = z.tcGenVec[5];
    k->tcGenT[3] = linie ? 0.0F : z.wolkenHoehe > 0.0F ? z.wolkenHoehe : z.alleLichter ? -1.0F : 0.0F;   // TESTER1811: Wolkenkuppel (ps3), -1 alle Lichter (ps4)
    std::memset(k->lichtMaske, 0, sizeof(k->lichtMaske));
    // ECHTGLOW: lightOrigin (tr_shade_calc.cpp:1044 OpenJK, MD9 :993: "FIXME: track dynamically")
    k->glanz[0] = (!linie && z.glanz) ? 1.0F : 0.0F;
    k->glanz[1] = -960.0F;
    k->glanz[2] = 1980.0F;
    k->glanz[3] = 96.0F;
    if (!linie && z.alleLichter) {
        // die Lichter, deren Huelle (Kugel) den Kasten des Teils trifft: lichtVon endet fuer jedes andere an derselben Huelle
        const std::size_t zahl = std::min<std::size_t>(g.lichtKugeln.size() / 4U, 256U);
        for (std::size_t i = static_cast<std::size_t>(std::max(0, g.lichtSonnen)); i < zahl; ++i) {
            const float* kugel = &g.lichtKugeln[i * 4U];
            float d2 = 0.0F;
            for (int a = 0; a < 3; ++a) {
                const float unter = z.lichtKasten[a] - kugel[a];
                const float ueber = kugel[a] - z.lichtKasten[a + 3];
                const float d = unter > 0.0F ? unter : (ueber > 0.0F ? ueber : 0.0F);
                d2 += d * d;
            }
            if (d2 < kugel[3] * kugel[3]) { k->lichtMaske[i >> 5U] |= 1U << (i & 31U); }
        }
    }
    // BILDSPEICHER: dieselben Konstanten wie beim letzten Hochladen (zwischen den Stapeln der Effekte fast immer) - kein
    // Map(WRITE_DISCARD); der Puffer behaelt seinen Inhalt, gebunden wird er unten wie bisher. Unter Direct3D 12 nimmt sonst jeder
    // Aufruf einen frischen Block (abgeber12_kontext_win32.cpp Map). Das Bild bleibt dasselbe - gemessen ohne Mehrfachabtastung
    // (NVIDIA, Direct3D 12 und 11) und auf einer Intel UHD Graphics auch mit 8 Proben Byte fuer Byte gleich. Nur NVIDIA mit
    // Mehrfachabtastung rundet an Kanten und in schwachen Teilchen um 1 bis 6 Stufen anders, je nachdem, ob aufeinanderfolgende
    // Zeichenaufrufe ihre Konstanten aus derselben Adresse lesen - dasselbe Wackeln zeigt die Karte dort schon von Lauf zu Lauf
    // (docs/intern/NOTIZEN_bildspeicher_2011.md).
    if (g_cb3ImmerHochladen || g.cb3Fuer != g.cb3 || std::memcmp(&neu, &g_cb3Inhalt, sizeof(neu)) != 0) {
        D3D11_MAPPED_SUBRESOURCE m{};
        if (FAILED(c->Map(g.cb3, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            g.cb3Fuer = nullptr;
            return false;
        }
        std::memcpy(m.pData, &neu, sizeof(neu));
        c->Unmap(g.cb3, 0);
        g_cb3Inhalt = neu;
        g.cb3Fuer = g.cb3;
        ++g_cb3Zahlen.hochgeladen;
    } else {
        ++g_cb3Zahlen.gleich;
    }
    const float faktor[4] = {0, 0, 0, 0};
    c->OMSetBlendState(z.mischen == Mischen::Spiel      ? spielMischung(z.mischQuelle, z.mischZiel)
                       : z.mischen == Mischen::NurTiefe ? nurTiefeMischung()
                       : z.mischen == Mischen::Aus      ? g.blendAus
                       : z.mischen == Mischen::Alpha ? g.blend
                                                     : g.blendAdd,
                       faktor, 0xFFFFFFFFU);
    c->OMSetDepthStencilState(tiefenZustand(z.tiefe, z.tiefeSchreiben), 0);
    c->RSSetState(g.rs3[(z.wicklungUmkehren ? 4 : 0) + ((ziel.msaa > 1) ? 2 : 0) + ((!linie && z.wegschneiden) ? 1 : 0)]);
    if (linie) {
        c->IASetInputLayout(g.layoutl);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        c->VSSetShader(g.vsl, nullptr, 0);
        c->GSSetShader(z.breite > 1.0F && g.gslBreit != nullptr ? g.gslBreit : g.gsl, nullptr, 0);
        c->PSSetShader(g.psl, nullptr, 0);
        c->VSSetConstantBuffers(0, 1, &g.cb3);
        c->GSSetConstantBuffers(0, 1, &g.cb3);
        c->PSSetConstantBuffers(0, 1, &g.cb3);
    } else if (z.echtLicht && !linie && z.himmel == nullptr && z.himmelPortal == nullptr && bereit4()) {
        // Stufe 7: Echtzeit-Licht
        c->IASetInputLayout(g.layout3);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        // NEBEL613: mit Nebel die Fassung mit s und t je Ecke
        c->VSSetShader(g.nebelEcke ? g.vs4Ecke : g.vs4, nullptr, 0);
        c->GSSetShader(nullptr, nullptr, 0);
        // NEBEL3 Punkt 4: nebelNach - nur RB_FogPass ueber die fertige Flaeche (es gibt ihn nur mit Nebel in der Karte)
        const bool nebelNach = z.nebelNach && g.nebelEcke;
        c->PSSetShader(nebelNach ? g.ps4NebelNachEcke
                                 : z.nebelNur ? (g.nebelEcke ? g.ps4NebelEcke : g.ps4Nebel) : (g.nebelEcke ? g.ps4Ecke : g.ps4), nullptr, 0);
        ID3D11Buffer* cbs[2] = {g.cb3, g.cb4};
        c->VSSetConstantBuffers(0, 2, cbs);
        c->PSSetConstantBuffers(0, 2, cbs);
        c->PSSetConstantBuffers(3, 1, &g.cbNebel);   // Stufe 9d: B5, die Nebel (b2 gehoert den Schattenkarten)
        c->VSSetConstantBuffers(3, 1, &g.cbNebel);   // NEBEL613: vs4 rechnet s und t je Ecke
        ID3D11ShaderResourceView* srv[11] = {static_cast<ID3D11ShaderResourceView*>(z.bild),
                                             nullptr,
                                             g.atlas.srv,
                                             nullptr,
                                             g.kaskaden.srvO,
                                             g.kaskaden.srvS,
                                             g.himmelK.srvO,
                                             g.himmelK.srvS,
                                             g.lichtSrv,
                                             g.eckenSrv,
                                             g.kachelSrv};
        c->PSSetShaderResources(0, 11, srv);
        ID3D11SamplerState* sm[3] = {z.klammern && g.abtasterKlemm != nullptr ? g.abtasterKlemm : g.abtaster, g.wuerfelAbtaster, g.punktAbtaster};
        c->PSSetSamplers(0, 3, sm);
        // DXR: mit Schattenstrahlen die DXIL-Fassung derselben Shader und t11 bis t13 (karte_dxr_win32.cpp). Der Durchgang nebelNach
        // rechnet kein Licht und bleibt bei den DXBC-Shadern - wie die weiteren Stufen (ps4Durch), die mit DXR ebenfalls ueber der
        // mit DXIL gezeichneten Grundstufe liegen. (Die DXIL-Fassung von vs4 laesst sich nicht mit einem DXBC-Pixelshader
        // verbinden: Fehler der Debugschicht, der Durchgang zeichnet nichts.)
        if (!nebelNach) { dxr::lichtBinden(c, z.nebelNur); }
    } else if ((z.nebelAnpassung > 0 || z.glNebelStufe > 0) && !z.echtLicht && z.himmel == nullptr && z.himmelPortal == nullptr && z.portalWeite <= 0.0F &&
               !z.licht && g.nebelEcke && bereit4()) {
        // NEBEL2 Punkt C: wie ps3 (ohne Licht aus Blickrichtung, ohne Himmel und Portalweite), dazu adjustColorsForFog je Ecke;
        // NEBEL3 Punkt 4: oder der GL-Nebel einer weiteren Stufe (glNebelStufe)
        c->IASetInputLayout(g.layout3);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->VSSetShader(g.vs4Ecke, nullptr, 0);
        c->GSSetShader(nullptr, nullptr, 0);
        c->PSSetShader(g.ps4DurchEcke, nullptr, 0);
        ID3D11Buffer* cbs[2] = {g.cb3, g.cb4};
        c->VSSetConstantBuffers(0, 2, cbs);
        c->PSSetConstantBuffers(0, 2, cbs);
        c->PSSetConstantBuffers(3, 1, &g.cbNebel);
        c->VSSetConstantBuffers(3, 1, &g.cbNebel);
        ID3D11ShaderResourceView* srv[1] = {static_cast<ID3D11ShaderResourceView*>(z.bild)};
        c->PSSetShaderResources(0, 1, srv);
        ID3D11SamplerState* sm[1] = {z.klammern && g.abtasterKlemm != nullptr ? g.abtasterKlemm : g.abtaster};
        c->PSSetSamplers(0, 1, sm);
    } else {
        c->IASetInputLayout(g.layout3);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->VSSetShader(g.vs3, nullptr, 0);
        c->GSSetShader(nullptr, nullptr, 0);
        c->PSSetShader(g.ps3, nullptr, 0);
        c->VSSetConstantBuffers(0, 1, &g.cb3);
        c->PSSetConstantBuffers(0, 1, &g.cb3);
        ID3D11ShaderResourceView* srv[2] = {static_cast<ID3D11ShaderResourceView*>(z.himmelPortal != nullptr ? z.himmelPortal : z.bild),
                                            static_cast<ID3D11ShaderResourceView*>(z.himmel)};
        c->PSSetShaderResources(0, 2, srv);
        ID3D11SamplerState* sm[2] = {z.klammern && g.abtasterKlemm != nullptr ? g.abtasterKlemm : g.abtaster, g.wuerfelAbtaster};
        c->PSSetSamplers(0, 2, sm);
    }
    return true;
}

// Die Ecken eines Aufrufs von dreiecke()/linien() mit std::vector in den Einmal-Puffer; erstes: die erste Ecke darin.
// ECHTFX: ein Ring. Bis hierher verwarf JEDER Aufruf den ganzen Puffer (Map mit WRITE_DISCARD) - und der Puffer waechst mit dem
// groessten Stapel (1,5-fach, nie kleiner). Die Effekte der Echtzeit-Ansicht zeichnen je Bild rund tausend Stapel (je Shader
// einer, gewuerfelt je Teilchen); nach einem einzigen Stapel ueber 64 KB nahm unter Direct3D 12 jeder dieser Aufrufe einen frischen
// Block in voller Groesse, ueber 64 KB eine eigene Ressource (abgeber12_geraet_win32.cpp blockNehmen; von gleich grossen freien
// hebt der Abgeber hoechstens drei auf): auf duel_mos_espa 0,3 bis 0,8 ms je Aufruf statt 0,01 ms, Bilder bis ueber 1 s, und das
// blieb so. Jetzt haengt jeder Aufruf seine Ecken hinter die des vorigen (WRITE_NO_OVERWRITE, die Grafikkarte liest die vorigen
// noch); erst wenn sie nicht mehr dahinter passen, beginnt der Ring mit WRITE_DISCARD vorn. Gezeichnet werden dieselben Ecken mit
// demselben Zustand in derselben Reihenfolge - nur aus einer anderen Stelle des Puffers.
bool dynamischFuellen(ID3D11Buffer*& vb, std::size_t& platz, std::size_t& belegt, const void* daten, std::size_t bytes, std::size_t schritt,
                      std::size_t& erstes) {
    erstes = 0;
    ID3D11Device* d = geraet();
    if (d == nullptr || schritt == 0) { return false; }
    if (bytes > platz || vb == nullptr) {
        los(vb);
        platz = std::max<std::size_t>(bytes + bytes / 2, 64 * 1024);
        belegt = platz;   // der erste Aufruf auf dem neuen Puffer beginnt vorn (WRITE_DISCARD)
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = static_cast<UINT>(platz);
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(d->CreateBuffer(&bd, nullptr, &vb))) {
            platz = 0;
            return false;
        }
    }
    if (bytes == 0) { return true; }
    std::size_t ab = (belegt + schritt - 1) / schritt * schritt;   // auf ganze Ecken (StartVertexLocation)
    D3D11_MAP art = D3D11_MAP_WRITE_NO_OVERWRITE;
    if (ab > platz || bytes > platz - ab) {
        ab = 0;
        art = D3D11_MAP_WRITE_DISCARD;
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(kontext()->Map(vb, 0, art, 0, &m))) { return false; }
    ++g_einmalZahlen.aufrufe;
    if (art == D3D11_MAP_WRITE_DISCARD) {
        ++g_einmalZahlen.verworfen;
        g_einmalZahlen.verworfenBytes += platz;
    }
    g_einmalZahlen.geschrieben += bytes;
    std::memcpy(static_cast<unsigned char*>(m.pData) + ab, daten, bytes);
    kontext()->Unmap(vb, 0);
    belegt = ab + bytes;
    erstes = ab / schritt;
    return true;
}

void ziehen3(ID3D11Buffer* vb, UINT schritt, std::size_t erstes, std::size_t anzahl, const Zustand3& z, bool linie) {
    if (vb == nullptr || anzahl == 0 || !zustandSetzen(z, linie)) { return; }
    ID3D11DeviceContext* c = kontext();
    const UINT versatz = 0;
    c->IASetVertexBuffers(0, 1, &vb, &schritt, &versatz);
    c->Draw(static_cast<UINT>(anzahl), static_cast<UINT>(erstes));
    c->GSSetShader(nullptr, nullptr, 0);
}

}  // namespace

struct Zugriff3 {
    static ID3D11Buffer* vb(const Puffer3& p) {
        return p.m_stand == render::texturStand() ? static_cast<ID3D11Buffer*>(p.m_vb) : nullptr;
    }
};

Puffer3::~Puffer3() {
    if (m_vb != nullptr && freigebenErlaubt(m_stand)) { static_cast<ID3D11Buffer*>(m_vb)->Release(); }   // auch vom frueheren Geraet (siehe Puffer)
}

bool Puffer3::gueltig() const { return m_vb != nullptr && m_stand == render::texturStand(); }

void Puffer3::setzen(const void* daten, std::size_t bytes) {
    if (!bereit()) { return; }
    if (m_stand != render::texturStand()) {   // altes Geraet: freigeben (siehe Puffer)
        if (m_vb != nullptr) { static_cast<ID3D11Buffer*>(m_vb)->Release(); }
        m_vb = nullptr;
        m_platz = 0;
        m_stand = render::texturStand();
    }
    auto* vb = static_cast<ID3D11Buffer*>(m_vb);
    // Neu anlegen, wenn er zu klein ist - oder viel zu gross (Punkt 12: nach
    // dem Drahtmodell blieb der Linienpuffer sonst in voller Groesse).
    if (vb == nullptr || bytes > m_platz || bytes < m_platz / 2) {
        los(vb);
        m_vb = nullptr;
        m_platz = 0;
        if (bytes == 0) { return; }
        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = static_cast<UINT>(bytes);
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA sd{};
        sd.pSysMem = daten;
        if (FAILED(geraet()->CreateBuffer(&bd, &sd, &vb))) { return; }
        m_platz = bytes;
        m_vb = vb;
        return;
    }
    if (bytes > 0) {
        D3D11_BOX box{0, 0, 0, static_cast<UINT>(bytes), 1, 1};
        ::bhed::render::hochladen(kontext(), vb, 0, &box, daten, 0, 0);
    }
}

bool Puffer3::teilSetzen(std::size_t ab, const void* daten, std::size_t bytes) {
    if (!bereit() || !gueltig() || ab + bytes > m_platz) { return false; }
    if (bytes == 0) { return true; }
    D3D11_BOX box{static_cast<UINT>(ab), 0, 0, static_cast<UINT>(ab + bytes), 1, 1};
    ::bhed::render::hochladen(kontext(), static_cast<ID3D11Buffer*>(m_vb), 0, &box, daten, 0, 0);
    return true;
}

void dreiecke(const Puffer3& p, std::size_t erstes, std::size_t anzahl, const Zustand3& z) {
    ziehen3(Zugriff3::vb(p), sizeof(Punkt3), erstes, anzahl, z, false);
}

void linien(const Puffer3& p, std::size_t erstes, std::size_t anzahl, const Zustand3& z) {
    ziehen3(Zugriff3::vb(p), sizeof(LinienPunkt), erstes, anzahl, z, true);
}

void dreiecke(const Punkt3* p, std::size_t anzahl, const Zustand3& z) {
    if (p == nullptr || anzahl == 0 || g.aktiv < 0) { return; }
    std::size_t erstes = 0;
    if (!dynamischFuellen(g.einmal3, g.einmal3Platz, g.einmal3Belegt, p, anzahl * sizeof(Punkt3), sizeof(Punkt3), erstes)) { return; }
    ziehen3(g.einmal3, sizeof(Punkt3), erstes, anzahl, z, false);
}

void dreiecke(const std::vector<Punkt3>& p, const Zustand3& z) { dreiecke(p.data(), p.size(), z); }

void linien(const std::vector<LinienPunkt>& p, const Zustand3& z) {
    if (p.empty() || g.aktiv < 0) { return; }
    std::size_t erstes = 0;
    if (!dynamischFuellen(g.einmalL, g.einmalLPlatz, g.einmalLBelegt, p.data(), p.size() * sizeof(LinienPunkt), sizeof(LinienPunkt), erstes)) { return; }
    ziehen3(g.einmalL, sizeof(LinienPunkt), erstes, p.size(), z, true);
}

EinmalZahlen einmalZahlen() { return g_einmalZahlen; }

KonstantenZahlen konstantenZahlen() { return g_cb3Zahlen; }

void konstantenImmerHochladen(bool an) {
    g_cb3ImmerHochladen = an;
    g.cb3Fuer = nullptr;
}


// --- Stufe 7/9c: Echtzeit-Licht ----------------------------------------------------------
//
// Die Formeln von LightContributionToSample (q3map2 light.cpp:777-1177 mit -fast,
// siehe bhed/karte/echtlicht.cpp echtLichtBeitrag - der Unit-Test karte_echtlicht
// prueft dieselben Werte auf dem Prozessor). Der Luxel wie StoreSurfaceLightmaps/
// ColorToBytes: Umgebung + Summe, mindestens _minlight, ueber 255 auf 255
// normiert; im Spielbild Textur mal Luxel mal gpu::kSpielLightmapFaktor (rc608 Teil 11:
// bisher mal 2 "wie r_mapOverBrightBits", im Spiel gemessen 1). Vorschau: kein
// Bounce, kein Filter, kein Supersampling, Schatten aus Karten statt Strahlen.
//
// Stufe 9c: Lichter in einem Puffer (rc610 LICHT1: ohne Grenze, mit Tiefenstufen), je Kachel eine Bitmaske;
// Flaechenlichter mit PointToPolygonFormFactor ueber ihre Ecken; Schatten mit
// 5 bzw. 9 Proben (PCF) und Versatz entlang der Normale. Sonne wie TraceLine mit
// testAll (light_trace.cpp:1702-1755): der Strahl zur Sonne endet am ersten festen
// Blatt; hell nur, wenn er davor eine Himmelsflaeche traf und kein deckendes
// Dreieck. Nachgebildet mit zwei Karten je Sonne: S = Tiefe der Himmelsflaechen,
// die von der Sonne wegzeigen (die naechste vor der Stelle), O = die naechsten
// Verdecker darunter (deckende Dreiecke und die Volumen strukturell deckender
// Pinsel ausser den Himmelspinseln).
namespace {

struct Konstanten4 {
    float umgebung[4];
    float minimum[4];
    float minimumEcken[4];   // rc608 Teil 11: _minvertexlight (Flaechen ohne Lightmap, extra.y)
    float sonne[4];        // x Kaskade 0 an, y Kaskade 1 an, z Texel 0 (Einheiten), w Texel 1
    float himmelInfo[4];   // x Texel der Himmelskarten
    int anzahl[4];         // x Lichter, y Kacheln x, z Kacheln y, w Worte je Kachel
    float kaskadeRichtung[4];   // Stufe 9d: zur Sonne, mit der die Kaskaden gerendert sind
    float kaskadeVp[2][16];
    float himmelVp[kHimmelSonnenMax][16];
    int sonnen[4];         // rc610 LICHT1: x Sonnen vorn in der Liste
    float zbinInfo[4];     //   ... x kZbinNah, y kZbinJeOktave, z kZbins
    std::uint32_t zbin[kZbins / 2][4];   //   ... je Tiefenstufe [von, bis) der Lichter (zwei Stufen je Eintrag)
};
struct KonstantenNebel {   // Stufe 9d: B5
    int zahl[4];           // x Nebel, y der globale (-1: keiner)
    float vorn[4];         // xyz Blickrichtung, w dot(Auge, vorn)
    float farbe[kNebelMax][4];
    float flaeche[kNebelMax][4];
    float info[kNebelMax][4];
    float ebene[kNebelEbenenMax][4];
    float lin[4];          // NEBEL3 Punkt 5: linFogStart - GL_LINEAR (gpu::glNebelLinear), z 1 = an
};
struct KonstantenSchatten {
    float vp[16];          // zeilenweise
    float licht[4];        // xyz Ursprung, w Weite (Wuerfel)
    float zurSonne[4];     // xyz zur Sonne (Sonnenkarten)
    float werte[4];        // y Schicht (S), z Spielraum (Einheiten)
};

const char* const kShader4 = R"(
cbuffer B3 : register(b0) {
    float4x4 mvp; float4 farbe; float4 vpnLicht; float4 augeHimmel; float4 alpha; float4 versatz; float4 muster; float4 linie; float4 nebel; float4 extra;
    float4 schnitt; float4 tcM0; float4 tcO01; float4 tcGenS; float4 tcGenT; float4 tcM1;
    float4 tcM2; float4 tcM3; float4 tcO23; float4 tcArt;
    uint4 lichtMaske[2];
    float4 glanz;   // ECHTGLOW: x 1 = alphaGen lightingSpecular, yzw lightOrigin
};
// p_render: ComputeTexCoords (code/rd-vanilla/tr_shade.cpp) - tcGen environment wie RB_CalcEnvironmentTexCoords
// (tr_shade_calc.cpp, MD gleich: st = n.xy * d - 0.5 * viewer.xy, viewer per Q_rsqrt), tcGen vector, dann die tcMod-Kette und turb
// (RB_CalcTurbulentTexCoords: (x + z) und y durch 1024, sin) wie die Vorschau (gpushader.cpp)
float2 stufeSt(float3 p, float3 n, float2 st) {
    float2 s = st;
    if (tcGenS.w > 1.5) {
        s = float2(dot(p, tcGenS.xyz), dot(p, tcGenT.xyz));
    } else if (tcGenS.w > 0.5) {
        float3 zur = augeHimmel.xyz - p;
        float zahl = dot(zur, zur);
        float y = asfloat(0x5f3759df - (asint(zahl) >> 1));
        float3 v = zur * (y * (1.5 - (zahl * 0.5 * y * y)));
        float d = dot(n, v);
        s = float2(n.x * d - 0.5 * v.x, n.y * d - 0.5 * v.y);
    }
    // FIX2 P16 / FIX3 / FIX4 P33: die tcMod-Kette je Schritt, turb an seiner Stelle (tcKette, gpu::tcModHlsl)
    precise float2 ort = float2(p.x + p.z, p.y);
    return tcKette(s, tcM0, tcO01, tcM1, tcM2, tcM3, tcO23, tcArt, ort, true);
}
cbuffer B5 : register(b3) {
    int4 nebelZahl; float4 nebelVorn; float4 nebelFarbe[16]; float4 nebelFlaeche[16]; float4 nebelInfo[16]; float4 nebelEbene[128];
    float4 nebelLin;
};
// NEBEL2 Punkt B, NEBEL3 Punkt 5: der Faktor f des GL-Nebels im globalen Nebel mit r_drawfog 2 (RB_IterateStagesGeneric,
// tr_shade.cpp:1809-1857 OpenJK) im Abstand z der Augenebene - GL_EXP2 mit der Dichte logtestExp2 / depthForOpaque
// (asfloat(nebelZahl.w)); mit dem worldspawn-Schluessel linFogStart GL_LINEAR (nebelLin: x 1 / (Ende - Anfang),
// y Ende / (Ende - Anfang), z 1; gpu::glNebelLinear)
float glNebelF(float z) {
    if (nebelLin.z > 0.5) { return saturate(nebelLin.y - z * nebelLin.x); }
    float d = asfloat(nebelZahl.w) * z;
    return saturate(exp(-d * d));
}
cbuffer B4 : register(b1) {
    float4 umgebung; float4 minimum; float4 minimumEcken; float4 sonne; float4 himmelInfo; int4 anzahl; float4 kaskadeRichtung;
    row_major float4x4 kaskadeVp[2];
    row_major float4x4 himmelVp[16];
    int4 sonnen; float4 zbinInfo; uint4 zbin[64];
};
Texture2D bild : register(t0);
Texture2DArray<float> schattenAtlas : register(t2);
Texture2DArray kaskO : register(t4);
Texture2DArray kaskS : register(t5);
Texture2DArray himO : register(t6);
Texture2DArray himS : register(t7);
Buffer<float4> lichtB : register(t8);
Buffer<float4> eckenB : register(t9);
Buffer<uint> kachelB : register(t10);
SamplerState abtaster : register(s0);
SamplerState punktAbtaster : register(s2);
)"  // p_render: zwei Literale (MSVC C2026: hoechstens 16380 Zeichen je Literal)
    R"(
// ECHTGLOW: alphaGen lightingSpecular auf der Welt (RB_CalcSpecularAlpha, tr_shade_calc.cpp:1046-1099 OpenJK, MD9 :995-1043): die
// Richtung zum festen lightOrigin (VectorNormalizeFast: Q_rsqrt), an der Normale gespiegelt, gegen die Richtung zum Auge (Q_rsqrt),
// unter 0 nichts, sonst hoch 4 als Byte (b = l * 255, hoechstens 255)
float qRsqrt(float zahl) {
    float y = asfloat(0x5f3759df - (asint(zahl) >> 1));
    return y * (1.5 - (zahl * 0.5 * y * y));
}
float glanzAlpha(float3 p, float3 n) {
    float3 l = glanz.yzw - p;
    l *= qRsqrt(dot(l, l));
    float d = 2.0 * dot(n, l);
    float3 r = n * d - l;
    float3 v = augeHimmel.xyz - p;
    float s = dot(r, v) * qRsqrt(dot(v, v));
    if (s < 0.0) { return 0.0; }
    s = s * s;
    s = s * s;
    return min(floor(s * 255.0), 255.0) / 255.0;
}
float4 clip3(float3 p) { float4 c = mul(mvp, float4(p, 1.0)); c.z = (c.z + c.w) * 0.5; return c; }
struct VI3 { float3 pos : POSITION; float3 n : NORMAL; float2 st : TEXCOORD0; float4 farbe : COLOR; };
// NEBEL613: nebelSt - s, t (RB_CalcFogTexCoords je Ecke), z Nummer des Nebels der Ecke (-1: keiner), w ihr Quadrat. Nur in der
// Fassung fuer Karten mit Nebel (NEBEL_ECKE): ohne Nebel kostete das Interpolat 1 bis 2 % Bildzeit fuer nichts.
struct VO4 { float4 pos : SV_Position; float4 farbe : COLOR; float2 st : TEXCOORD0; float3 welt : TEXCOORD1; float3 n : TEXCOORD2; float tiefe : TEXCOORD3;
#ifdef NEBEL_ECKE
             float4 nebelSt : TEXCOORD4;
             float nebelFaktor : TEXCOORD5;   // NEBEL2 Punkt C: 1 - R_FogFactor der Ecke (Byte), fuer adjustColorsForFog
#endif
             float schnitt : SV_ClipDistance0; };
bool alphaGut(float a) {
    int f = (int)alpha.x;
    float r = alpha.y;
    if (f == 1) { return a == r; }
    if (f == 2) { return a < r; }
    if (f == 3) { return a > r; }
    if (f == 4) { return a <= r; }
    if (f == 5) { return a >= r; }
    return true;
}
// Stufe 9d: der erste Nebel, dessen Pinsel die Stelle enthaelt, sonst der globale (-1: keiner)
int nebelFuer(float3 p, float eps) {
    [loop] for (int n = 0; n < nebelZahl.x; ++n) {
        int zahl = (int)nebelInfo[n].y;
        if (zahl <= 0) { continue; }
        int erste = (int)nebelInfo[n].x;
        bool drin = true;
        [loop] for (int j = 0; j < zahl; ++j) {
            float4 e = nebelEbene[erste + j];
            if (dot(e.xyz, p) - e.w > eps) { drin = false; break; }
        }
        if (drin) { return n; }
    }
    return nebelZahl.y;
}
// RB_CalcFogTexCoords (tr_shade_calc.cpp:818, MD9 gleich): s und t an der Stelle p fuer den Nebel n
float2 nebelSt(int n, float3 p) {
    float s = nebelFarbe[n].w * (dot(p, nebelVorn.xyz) - nebelVorn.w) + 1.0 / 512.0;
    float t = 1.0;
    float augeT = 1.0;   // "non-surface fog always has eye inside"
    if (nebelInfo[n].z > 0.5) {
        t = dot(p, nebelFlaeche[n].xyz) + nebelFlaeche[n].w;
        augeT = nebelInfo[n].w;
    }
    if (augeT < 0.0) {
        t = (t < 1.0) ? 1.0 / 32.0 : 1.0 / 32.0 + 30.0 / 32.0 * t / (t - augeT);   // "cut the distance at the fog plane"
    } else {
        t = (t < 0.0) ? 1.0 / 32.0 : 31.0 / 32.0;
    }
    return float2(s, t);
}
// NEBEL613: RB_FogPass liest tr.fogImage (nebelBild aus gpu::nebelBildHlsl: R_FogFactor je Texel, Byte, GL_LINEAR) - die
// Wurzel ohne das Bild war nahe am Auge und an der Nebelgrenze zu dicht (wie die Vorschau vor rc608 Teil 7)
float nebelDichte(int n, float3 p) { return nebelBild(nebelSt(n, p)); }
// NEBEL2 Punkt C: R_FogFactor (tr_image.cpp:1210-1234) mit tr.fogTable (R_InitFogTable :1187-1199: pow(i / 255, 0.5)) - so rechnet
// RB_CalcModulate*ByFog (tr_shade_calc.cpp:743-799) die Farben der Ecken einer gemischten Stufe im Nebel
float nebelFaktor(float2 st) {
    float s = st.x - 1.0 / 512.0;
    float t = st.y;
    if (s < 0.0 || t < 1.0 / 32.0) { return 0.0; }
    if (t < 31.0 / 32.0) { s *= (t - 1.0 / 32.0) / (30.0 / 32.0); }
    s = min(s * 8.0, 1.0);
    return sqrt(floor(s * 255.0) / 255.0);
}
)"  // NEBEL613: ein drittes Literal (MSVC C2026: hoechstens 16380 Zeichen je Literal)
    R"(
VO4 vs4(VI3 i) {
    VO4 o;
    o.pos = clip3(i.pos);
    o.farbe = i.farbe * farbe;
    if (glanz.x > 0.5) { o.farbe.a = glanzAlpha(i.pos, i.n); }   // ECHTGLOW
    o.st = stufeSt(i.pos, i.n, i.st);
    o.welt = i.pos;
    o.n = i.n;
    o.tiefe = o.pos.w;
    o.schnitt = dot(float4(i.pos, 1.0), schnitt);   // rc609 P: portalPlane der Spiegel-/Portalsicht
#ifdef NEBEL_ECKE
    // NEBEL613: RB_CalcFogTexCoords rechnet s und t je Ecke, GL mischt sie im Dreieck linear - hier fuer den Nebel, in dem die
    // Ecke liegt (die Pinselflaechen teilt kameraSzeneBauen dafuer wie q3map2 an den Nebelpinseln). Ohne Nebel: -1.
    o.nebelSt = float4(0.0, 0.0, -1.0, 1.0);
    o.nebelFaktor = 1.0;
    // NEBEL2 Punkt E: eine Flaeche ganz in einem Nebel (linie.w = Nummer + 1) - jede Ecke mit seinem s und t
    int nb = linie.w > 0.5 ? (int)(linie.w + 0.5) - 1 : nebelFuer(i.pos, 1.0);
    if (nb >= 0) {
        o.nebelSt = float4(nebelSt(nb, i.pos), (float)nb, (float)(nb * nb));
        float nf = 1.0 - nebelFaktor(o.nebelSt.xy);
        o.nebelFaktor = floor(255.0 * nf) / 255.0;   // colors[i] *= 1 - f (Byte)
        // NEBEL3 Punkt 3: adjustColorsForFog (linie.z) schneidet das Byte der Eckenfarbe ab - fuer Weiss dasselbe wie bisher
        if (linie.z > 0.5) {
            float4 nb = floor(round(saturate(o.farbe) * 255.0) * nf) / 255.0;
            if (linie.z < 1.5 || linie.z > 2.5) { o.farbe.rgb = nb.rgb; }
            if (linie.z > 1.5) { o.farbe.a = nb.a; }
            o.nebelFaktor = 1.0;
        }
    }
#endif
    return o;
}
// NEBEL613: das Alpha von RB_FogPass an einem Bildpunkt im Nebel nb. Liegen alle drei Ecken des Dreiecks in diesem Nebel (die
// Nummer streut nicht: Mittel der Quadrate = Quadrat des Mittels), gilt das gemischte st der Ecken wie im Spiel; sonst (ein Patch
// oder Modell, das aus dem Nebel ragt) st an diesem Punkt.
float nebelAlpha(int nb, VO4 i) {
#ifdef NEBEL_ECKE
    float streu = i.nebelSt.w - i.nebelSt.z * i.nebelSt.z;
    if (abs(i.nebelSt.z - (float)nb) < 0.01 && streu < 0.001) { return nebelBild(i.nebelSt.xy); }
#endif
    return nebelDichte(nb, i.welt);
}
float3 genebelt(float3 c, float abstand) {
    if (nebel.w <= 0.0) { return c; }
    float f = saturate(exp(-nebel.w * abs(abstand)));
    return lerp(nebel.rgb, c, f);
}
)"  // NEBEL2: ein viertes Literal (MSVC C2026: hoechstens 16380 Zeichen je Literal)
    R"(
struct LichtD { float4 pos; float4 farbe; float4 richtung; float4 werte; float4 mehr; float4 flaeche; float4 zusatz; };
LichtD lichtLesen(uint k) {
    LichtD L;
    uint b = k * 7u;
    L.pos = lichtB[b];
    L.farbe = lichtB[b + 1u];
    L.richtung = lichtB[b + 2u];
    L.werte = lichtB[b + 3u];
    L.mehr = lichtB[b + 4u];
    L.flaeche = lichtB[b + 5u];
    L.zusatz = lichtB[b + 6u];
    return L;
}
float3 einheit(float3 d) { float l = length(d); return l > 0.0 ? d / l : float3(0, 0, 0); }
// PointToPolygonFormFactor (light.cpp:734)
float formFaktor(float3 p, float3 n, uint erste, uint zahl) {
    float3 d0 = einheit(eckenB[erste].xyz - p);
    float3 a = d0;
    float total = 0.0;
    [loop] for (uint i = 1u; i <= zahl; ++i) {
        float3 b = i < zahl ? einheit(eckenB[erste + i].xyz - p) : d0;
        float3 tri = cross(a, b);
        float l = length(tri);
        if (l >= 0.0001) {
            tri /= l;
            total += dot(n, tri) * acos(clamp(dot(a, b), -1.0, 1.0));
            if (total > 6.3 || total < -6.3) { return 0.0; }
        }
        a = b;
    }
    return total * 0.15915494;
}
// LightContributionToSample ohne Strahl
float beitrag(LichtD L, float3 p, float3 n) {
    int art = (int)L.farbe.a;
    if (art == 2) {
        float w = L.werte.y > 0.5 ? dot(n, L.richtung.xyz) : 1.0;
        return max(0.0, L.pos.w * w);
    }
    if (art == 3 && L.flaeche.w > 2.5) {
        float d = dot(p, L.richtung.xyz) - dot(L.pos.xyz, L.richtung.xyz);
        bool zwei = L.flaeche.y > 0.5;
        // Fernfeld (Abstand ueber dem Vierfachen des Stuecks): der Grenzwert von
        // PointToPolygonFormFactor, A cos1 cos2 / (pi d^2) - spart die Winkel je Ecke
        float3 zum = L.pos.xyz - p;
        float dd = length(zum);
        if (dd > 4.0 * L.zusatz.z && d >= 8.0) {
            if (dd >= L.werte.w) { return 0.0; }
            float3 dir = zum / dd;
            float c1 = dot(n, dir);
            float c2 = -dot(L.richtung.xyz, dir);
            if (c1 <= 0.0 || c2 <= 0.0) { return 0.0; }
            float addF = L.zusatz.y * c1 * c2 / (3.14159265 * dd * dd) * L.flaeche.x;
            return addF <= 1.0 ? 0.0 : addF;
        }
        if (d < 3.0) {
            if (!zwei && d < -1.0) { return 0.0; }
            if (d > -3.0 && dot(n, L.richtung.xyz) > 0.9) { return 0.0; }
        }
        float3 q = (d > -8.0 && d < 8.0) ? p + L.richtung.xyz * (8.0 - d) : p;
        if (length(L.pos.xyz - p) >= L.werte.w) { return 0.0; }
        float f = formFaktor(q, n, (uint)L.flaeche.z, (uint)L.flaeche.w);
        if (f == 0.0) { return 0.0; }
        if (f < 0.0) {
            if (!zwei) { return 0.0; }
            f = -f;
            if (length(L.pos.xyz - L.richtung.xyz * 2.0 - p) >= L.werte.w) { return 0.0; }
        }
        float add = f * L.flaeche.x;
        return add <= 1.0 ? 0.0 : add;
    }
    if (dot(L.pos.xyz, n) - dot(p, n) < 0.0) { return 0.0; }
    float3 d = L.pos.xyz - p;
    float abstand = length(d);
    if (abstand >= L.werte.w) { return 0.0; }
    float3 richtung = abstand > 0.0 ? d / abstand : float3(0, 0, 1);
    abstand = max(16.0, sqrt(abstand * abstand + L.mehr.w * L.mehr.w));
    float w = 1.0;
    if (L.werte.y > 0.5) { w = dot(n, richtung); }
    if (L.mehr.z != 0.0) { w = min(w / L.mehr.z, 1.0); }
    float add;
    if (art == 3) {
        w *= -dot(L.richtung.xyz, richtung);
        if (w <= 0.0) { return 0.0; }
        add = L.pos.w / (abstand * abstand) * w;
    } else if (L.werte.x > 0.5) {
        add = max(0.0, w * L.pos.w * (1.0 / 8000.0) - abstand * L.werte.z);
    } else {
        add = max(0.0, (L.pos.w / (abstand * abstand)) * w);
    }
    if (art == 1) {
        float entlang = dot(p - L.pos.xyz, L.richtung.xyz);
        if (entlang < 0.0) { return 0.0; }
        float3 dort = L.pos.xyz + L.richtung.xyz * entlang;
        float rd = L.richtung.w * entlang;
        float r = length(p - dort);
        if (r >= rd) { return 0.0; }
        if (r > rd - 32.0) { add = max(0.0, add * ((rd - r) / 32.0)); }
    }
    if (add <= 1.0) { return 0.0; }
    return add;
}
// rc610 LICHT1: ein Texel eines Wuerfels im Atlas - die Seite und st wie bei TextureCube (die groesste Komponente,
// D3D-Seiten +X -X +Y -Y +Z -Z wie schattenWuerfel sie rendert, nebeneinander ab der Ecke o), Punktabtastung
float wuerfelTexel(float3 d, uint2 o, uint schicht, float g) {
    float3 a = abs(d);
    uint seite;
    float sc;
    float tc;
    float ma;
    if (a.x >= a.y && a.x >= a.z) {
        ma = a.x; seite = d.x >= 0.0 ? 0u : 1u; sc = d.x >= 0.0 ? -d.z : d.z; tc = -d.y;
    } else if (a.y >= a.z) {
        ma = a.y; seite = d.y >= 0.0 ? 2u : 3u; sc = d.x; tc = d.y >= 0.0 ? d.z : -d.z;
    } else {
        ma = a.z; seite = d.z >= 0.0 ? 4u : 5u; sc = d.z >= 0.0 ? d.x : -d.x; tc = -d.y;
    }
    float2 uv = float2(sc, tc) / ma * 0.5 + 0.5;
    int2 t = (int2)clamp(uv * g, 0.0, g - 1.0);
    return schattenAtlas.Load(int4((int)(o.x + seite * (uint)g) + t.x, (int)o.y + t.y, (int)schicht, 0));
}
// Schattenwuerfel: 5 Proben, Versatz entlang der Normale um gut einen Texel
float wuerfelSicht(LichtD L, float3 p, float3 n, bool weich) {
    if (L.mehr.x < 0.0) { return 1.0; }
    // mehr.x = (Seite * 64 + Ecke x / 64) * 64 + Ecke y / 64 (app_karte_echtlicht.cpp)
    uint code = (uint)L.mehr.x;
    uint schicht = code >> 12u;
    uint2 o = uint2(((code >> 6u) & 63u) * 64u, (code & 63u) * 64u);
    float groesse = L.zusatz.w;
    float texel = 2.0 * length(p - L.pos.xyz) / groesse;
    float3 q = p + n * (texel * 1.5 + 0.5);
    float3 d = q - L.pos.xyz;
    float ab = length(d);
    float3 dn = d / max(ab, 0.001);
    float3 t1 = normalize(cross(dn, abs(dn.z) < 0.9 ? float3(0, 0, 1) : float3(1, 0, 0)));
    float3 t2 = cross(dn, t1);
    float r = 1.5 * 2.0 / groesse;
    float bias = 1.0 + ab * 0.003;
    if (!weich) {   // schwache Lichter: eine Probe reicht (die Kante faellt kaum auf)
        return (ab - bias <= wuerfelTexel(dn, o, schicht, groesse) * L.mehr.y) ? 1.0 : 0.0;
    }
    float summe = 0.0;
    const float2 versatz5[5] = {float2(0, 0), float2(1, 0.3), float2(-1, -0.3), float2(-0.3, 1), float2(0.3, -1)};
    [unroll] for (int k = 0; k < 5; ++k) {
        float3 dir = dn + (t1 * versatz5[k].x + t2 * versatz5[k].y) * r;
        summe += (ab - bias <= wuerfelTexel(dir, o, schicht, groesse) * L.mehr.y) ? 1.0 : 0.0;
    }
    return summe * 0.2;
}
// Sonne: 3 x 3 Proben; hell, wenn ein Himmel ueber der Stelle liegt (t >= S) und kein Verdecker dazwischen (t <= O)
float sonnenProben(Texture2DArray O, Texture2DArray S, float schicht, float2 uv, float t, float du, float spiel) {
    float summe = 0.0;
    [unroll] for (int y = -1; y <= 1; ++y) {
        [unroll] for (int x = -1; x <= 1; ++x) {
            float3 q = float3(uv + float2(x, y) * du, schicht);
            float s = S.SampleLevel(punktAbtaster, q, 0).r;
            float o = O.SampleLevel(punktAbtaster, q, 0).r;
            summe += (s > -1.0e29 && t >= s - spiel && t <= o + spiel) ? 1.0 : 0.0;
        }
    }
    return summe / 9.0;
}
float sonnenSicht(float3 p, float3 n, float3 zurSonne) {
    if (sonne.x < 0.5) { return 1.0; }
    [unroll] for (int k = 1; k >= 0; --k) {
        float an = k == 1 ? sonne.y : sonne.x;
        if (an < 0.5) { continue; }
        float texel = k == 1 ? sonne.w : sonne.z;
        float3 q = p + n * (texel * 1.5 + 0.25);
        float4 c = mul(float4(q, 1.0), kaskadeVp[k]);
        float2 uv = float2(c.x * 0.5 + 0.5, 0.5 - c.y * 0.5);
        if (k == 1 && (uv.x < 0.01 || uv.y < 0.01 || uv.x > 0.99 || uv.y > 0.99)) { continue; }
        if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0) { return 0.0; }
        return sonnenProben(kaskO, kaskS, (float)k, uv, -dot(q, zurSonne), 1.0 / 2048.0, texel * 2.0 + 1.0);
    }
    return 1.0;
}
float himmelSicht(LichtD L, float3 p, float3 n) {
    int s = (int)L.mehr.x;
    float texel = himmelInfo.x;
    float3 q = p + n * (texel * 1.5 + 0.25);
    float4 c = mul(float4(q, 1.0), himmelVp[s]);
    float2 uv = float2(c.x * 0.5 + 0.5, 0.5 - c.y * 0.5);
    if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0) { return 0.0; }
    return sonnenProben(himO, himS, (float)s, uv, -dot(q, L.richtung.xyz), 1.0 / 1024.0, texel * 2.0 + 1.0);
}
)"  // TESTER1811: noch ein Literal (MSVC C2026: hoechstens 16380 Zeichen je Literal)
    R"(
float3 lichtVon(uint k, float3 p, float3 n) {
    // erst Ort und Huelle (2 von 7 Werten): die meisten Lichter enden hier
    float4 pos = lichtB[k * 7u];
    float4 werte = lichtB[k * 7u + 3u];
    if (length(pos.xyz - p) >= werte.w) { return float3(0, 0, 0); }
    LichtD L = lichtLesen(k);
    float add = beitrag(L, p, n);
    if (add <= 0.0) { return float3(0, 0, 0); }
#ifdef DXR_SCHATTEN
    // DXR (rc612): ein Schattenstrahl je Licht statt der Schattenkarten - gui/karte_dxr.hlsl, vom Bau mit dxc uebersetzt
    float3 s = dxrSicht((int)L.farbe.a, L.pos.xyz, L.richtung.xyz, (int)round(L.zusatz.z) - 1, p, n);   // TESTER2111: zusatz.z Himmel + 1
#else
    float s;
    if ((int)L.farbe.a == 2) {
        // Stufe 9d: die Kaskaden gelten in ihrer Richtung (auch fuer die Proben derselben Sonne)
        s = L.mehr.x < -2.5 ? sonnenSicht(p, n, kaskadeRichtung.xyz) : (L.mehr.x >= 0.0 ? himmelSicht(L, p, n) : 1.0);
    } else {
        s = wuerfelSicht(L, p, n, add > 8.0);
    }
#endif
    return L.farbe.rgb * add * s * (L.zusatz.x > 0.5 ? -1.0 : 1.0);
}
float4 ps4(VO4 i) : SV_Target {
    float3 n = normalize(i.n);
    float3 lm = umgebung.rgb;
    uint kx = min((uint)i.pos.x / 32u, (uint)max(anzahl.y - 1, 0));
    uint ky = min((uint)i.pos.y / 32u, (uint)max(anzahl.z - 1, 0));
    uint worte = (uint)anzahl.w;
    uint basis = (ky * (uint)anzahl.y + kx) * worte;
    // rc610 LICHT1: erst die Sonnen (ueberall), dann nur die Lichter der Tiefenstufe dieses Bildpunkts [von, bis)
    [loop] for (int s = 0; s < sonnen.x; ++s) { lm += lichtVon((uint)s, i.welt, n); }
    // TESTER1811: ein bewegtes Teil traegt das Licht seiner Ruhelage (i.welt), steht aber an anderer Bildstelle - Kachel und
    // Tiefenstufe des Bildpunkts gelten dafuer nicht: alle Lichter des Bilds (lichtVon endet an der Huelle)
    // Aus der Liste nur die Lichter, deren Huelle den Kasten des Teils trifft (lichtMaske, die ersten 256), dahinter alle.
    // Ueber die Grenzen statt ueber eine Verzweigung: fuer alles andere laeuft keine der Schleifen ein einziges Mal.
    bool alleLichter = tcGenT.w < -0.5;
    uint maskenWorte = alleLichter ? 8u : 0u;
    [loop] for (uint mw = 0u; mw < maskenWorte; ++mw) {
        uint mm = lichtMaske[mw >> 2u][mw & 3u];
#ifdef OHNE_FBL
        [loop] for (uint mbit = 0u; mbit < 32u && mm != 0u; ++mbit) {
            if ((mm & (1u << mbit)) == 0u) { continue; }
            mm &= ~(1u << mbit);
            lm += lichtVon(mw * 32u + mbit, i.welt, n);
        }
#else
        [loop] while (mm != 0u) {
            uint mbit = firstbitlow(mm);
            mm &= mm - 1u;
            lm += lichtVon(mw * 32u + mbit, i.welt, n);
        }
#endif
    }
    int alleVon = alleLichter ? max(sonnen.x, 256) : anzahl.x;
    [loop] for (int a = alleVon; a < anzahl.x; ++a) { lm += lichtVon((uint)a, i.welt, n); }
    int zb = (int)clamp(floor(log2(max(i.tiefe, zbinInfo.x) / zbinInfo.x) * zbinInfo.y), 0.0, zbinInfo.z - 1.0);
    uint4 zq = zbin[zb >> 1];
    uint von = (zb & 1) != 0 ? zq.z : zq.x;
    uint bis = (zb & 1) != 0 ? zq.w : zq.y;
    uint w0 = von >> 5u;
    uint w1 = (von < bis && !alleLichter) ? ((bis - 1u) >> 5u) + 1u : w0;
    [loop] for (uint w = w0; w < w1 && w < worte; ++w) {
        uint m = kachelB[basis + w];
        if (w == w0) { m &= 0xFFFFFFFFu << (von & 31u); }
        if (w + 1u == w1) { m &= 0xFFFFFFFFu >> (31u - ((bis - 1u) & 31u)); }
#ifdef OHNE_FBL
        [loop] for (uint bit = 0u; bit < 32u && m != 0u; ++bit) {
            if ((m & (1u << bit)) == 0u) { continue; }
            m &= ~(1u << bit);
            lm += lichtVon(w * 32u + bit, i.welt, n);
        }
#else
        [loop] while (m != 0u) {
            uint bit = firstbitlow(m);
            m &= m - 1u;
            lm += lichtVon(w * 32u + bit, i.welt, n);
        }
#endif
    }
    lm = max(lm, extra.y > 0.5 ? minimumEcken.rgb : minimum.rgb);
    if (extra.w > 0.5) { lm = lm.bbb; }   // rc610 R2a: Halme - das Licht grau aus dem Blau (tr_surfacesprites.cpp:649)
    float mx = max(lm.r, max(lm.g, lm.b));
    if (mx > 255.0) { lm *= 255.0 / mx; }
    float4 c = i.farbe;
    if (alpha.z > 0.5) { c *= bild.Sample(abtaster, i.st); }
    c.rgb = saturate(c.rgb * (lm / 255.0) * LM_FAKTOR);   // gpu::kSpielLightmapFaktor
    c.rgb = genebelt(c.rgb, i.tiefe);
    if (!alphaGut(c.a)) { discard; }
    // Stufe 9d: RB_FogPass (GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA mit der Nebelfarbe). NEBEL2: q3map_noFog (linie.y) ohne Nebel
    // (q3map2: fogNum -1); r_drawfog (nebelZahl.z) 0 ohne; mit 2 der globale Nebel als GL-Nebel GL_EXP2 (tr_shade.cpp:1809-1857
    // OpenJK): f = exp(-(Dichte z)^2) mit z = Abstand in der Augenebene (w), Dichte logtestExp2 / depthForOpaque
    // NEBEL3 Punkt 4: linie.y in Bits - 1 q3map_noFog, 2 der Shader hat weitere Stufen: RB_FogPass kommt nach allen Stufen als
    // eigener Durchgang (ps4NebelNach), hier nur der GL-Nebel (der gilt je Stufe)
    int na = (int)(linie.y + 0.5);
    int nb = (na & 1) != 0 ? -1 : (linie.w > 0.5 ? (int)(linie.w + 0.5) - 1 : nebelFuer(i.welt, 0.1));
    // ECHTGLOW: eine weitere Stufe mit Licht je Bildpunkt (na & 2: RB_FogPass erst nach allen Stufen; adjustColorsForFog rechnet vs4
    // schon in die Eckfarbe) - im globalen Nebel der GL-Nebel mit der Farbe nach mGLFogColorOverride der Stufe (linie.y Bits 4 und 8:
    // 1 die Nebelfarbe, 2 schwarz, 3 weiss); die Grundstufe hat sie nicht (0)
    int gs = ((na >> 2) & 3);
    if (nb >= 0 && nebelZahl.z >= 1) {
        if (nebelZahl.z == 2 && nb == nebelZahl.y) {
            float3 gf = ((na & 2) != 0 && gs == 2) ? float3(0.0, 0.0, 0.0) : (((na & 2) != 0 && gs == 3) ? float3(1.0, 1.0, 1.0) : nebelFarbe[nb].rgb);
            c.rgb = lerp(gf, c.rgb, glNebelF(i.tiefe));
        } else if ((na & 2) == 0) {
            c.rgb = lerp(c.rgb, nebelFarbe[nb].rgb, nebelAlpha(nb, i));
        }
    }
    return c;
}
// NEBEL3 Punkt 4: RB_FogPass nach allen Stufen eines Shaders (RB_StageIteratorGeneric, tr_shade.cpp:2130-2154 OpenJK; FP_EQUAL:
// GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA mit GLS_DEPTHFUNC_EQUAL, :1333-1361) - derselbe Nebel wie in ps4, nur als eigener
// Durchgang ueber die fertige Flaeche; der globale Nebel mit r_drawfog 2 hat keinen (GL-Nebel in den Stufen)
float4 ps4NebelNach(VO4 i) : SV_Target {
    int na = (int)(linie.y + 0.5);
    int nb = (na & 1) != 0 ? -1 : (linie.w > 0.5 ? (int)(linie.w + 0.5) - 1 : nebelFuer(i.welt, 0.1));
    if (nb < 0 || nebelZahl.z < 1 || (nebelZahl.z == 2 && nb == nebelZahl.y)) { discard; }
    return float4(nebelFarbe[nb].rgb, nebelAlpha(nb, i));
}
// Stufe 9d: eine Nebelflaeche - nur der Nebel (FP_LE), gemischt mit Alpha
float4 ps4Nebel(VO4 i) : SV_Target {
    int nb = nebelFuer(i.welt, 1.0);
    if (nb < 0 || nebelInfo[nb].y < 0.5 || nebelZahl.z < 1 || (nebelZahl.z == 2 && nb == nebelZahl.y)) { discard; }
    return float4(nebelFarbe[nb].rgb, nebelAlpha(nb, i));
}
// NEBEL2 Punkt C: eine gemischte Stufe eines gemischten Shaders im Nebel (Echtzeit-Licht aus wie ps3, dieselbe Rechnung) - kein
// RB_FogPass, sondern adjustColorsForFog: die Farbe (linie.z 1), das Alpha (2) oder beides (3) mal 1 - R_FogFactor der Ecken
float4 ps4Durch(VO4 i) : SV_Target {
    float4 c = i.farbe;
    if (alpha.z > 0.5) { c *= bild.Sample(abtaster, i.st); }
    c.rgb = genebelt(c.rgb, i.tiefe);
    if (!alphaGut(c.a)) { discard; }
#ifdef NEBEL_ECKE
    if (linie.z > 0.5 && linie.z < 1.5) { c.rgb *= i.nebelFaktor; }
    if (linie.z > 1.5 && linie.z < 2.5) { c.a *= i.nebelFaktor; }
    if (linie.z > 2.5) { c *= i.nebelFaktor; }
#endif
    // NEBEL3 Punkt 4: eine weitere Stufe im globalen Nebel mit r_drawfog 2 - GL-Nebel wie die Grundstufe (RB_IterateStagesGeneric
    // setzt ihn fuer alle Stufen), die Farbe nach mGLFogColorOverride der Stufe (tr_shader.cpp:3184-3229; linie.y Bits 4 und 8:
    // 1 die Nebelfarbe, 2 schwarz, 3 weiss; 0 ohne). Nach der Texturumgebung, vor dem Mischen.
    int gs = ((int)(linie.y + 0.5) >> 2) & 3;
    if (gs != 0 && nebelZahl.z == 2 && nebelZahl.y >= 0) {
        float3 gf = gs == 1 ? nebelFarbe[nebelZahl.y].rgb : (gs == 2 ? float3(0.0, 0.0, 0.0) : float3(1.0, 1.0, 1.0));
        c.rgb = lerp(gf, saturate(c.rgb), glNebelF(i.tiefe));
    }
    return c;
}
cbuffer BS : register(b2) { row_major float4x4 seiteVp; float4 lichtPos; float4 zurSonne; float4 werteS; };
Texture2DArray hS : register(t1);
struct VOS { float4 pos : SV_Position; float3 welt : TEXCOORD0; float3 n : TEXCOORD1; float2 st : TEXCOORD2; };
VOS vss(VI3 i) {
    VOS o;
    o.pos = mul(float4(i.pos, 1.0), seiteVp);
    o.welt = i.pos;
    o.n = i.n;
    o.st = i.st;
    return o;
}
float pss(VOS i) : SV_Target { return length(i.welt - lichtPos.xyz) / lichtPos.w; }
float pssA(VOS i) : SV_Target {
    if (bild.Sample(abtaster, i.st).a < 0.5) { discard; }
    return length(i.welt - lichtPos.xyz) / lichtPos.w;
}
float psHimmel(VOS i) : SV_Target {
    if (dot(i.n, zurSonne.xyz) >= 0.0) { discard; }
    return -dot(i.welt, zurSonne.xyz);
}
float psUnter(VOS i) : SV_Target {
    float t = -dot(i.welt, zurSonne.xyz);
    float s = hS.Load(int4((int)i.pos.x, (int)i.pos.y, (int)werteS.y, 0)).r;
    if (t < s - werteS.z) { discard; }
    return t;
}
float psUnterA(VOS i) : SV_Target {
    if (bild.Sample(abtaster, i.st).a < 0.5) { discard; }
    float t = -dot(i.welt, zurSonne.xyz);
    float s = hS.Load(int4((int)i.pos.x, (int)i.pos.y, (int)werteS.y, 0)).r;
    if (t < s - werteS.z) { discard; }
    return t;
}
)";

// rc610 LICHT1: das Ziel fuer eine Wuerfelseite (512 x 512, kleinere Wuerfel nutzen die Ecke oben links) samt Tiefe
bool atlasZielAnlegen(Zustand::Atlas& a) {
    ID3D11Device* d = geraet();
    D3D11_TEXTURE2D_DESC td{};
    td.Width = 512;
    td.Height = 512;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R16_FLOAT;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET;
    if (FAILED(d->CreateTexture2D(&td, nullptr, &a.ziel))) { return false; }
    d->CreateRenderTargetView(a.ziel, nullptr, &a.zielRtv);
    td.Format = DXGI_FORMAT_D32_FLOAT;
    td.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    d->CreateTexture2D(&td, nullptr, &a.tiefe);
    if (a.tiefe != nullptr) { d->CreateDepthStencilView(a.tiefe, nullptr, &a.dsv); }
    return a.zielRtv != nullptr && a.dsv != nullptr;
}

bool kartenAnlegen(Zustand::Karten& k, int groesse, int schichten) {
    ID3D11Device* d = geraet();
    k.groesse = groesse;
    k.schichten = schichten;
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(groesse);
    td.Height = static_cast<UINT>(groesse);
    td.MipLevels = 1;
    td.ArraySize = static_cast<UINT>(schichten);
    td.Format = DXGI_FORMAT_R32_FLOAT;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(d->CreateTexture2D(&td, nullptr, &k.texO)) || FAILED(d->CreateTexture2D(&td, nullptr, &k.texS))) { return false; }
    k.rtvO.assign(static_cast<std::size_t>(schichten), nullptr);
    k.rtvS.assign(static_cast<std::size_t>(schichten), nullptr);
    for (int i = 0; i < schichten; ++i) {
        D3D11_RENDER_TARGET_VIEW_DESC rd{};
        rd.Format = td.Format;
        rd.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
        rd.Texture2DArray.FirstArraySlice = static_cast<UINT>(i);
        rd.Texture2DArray.ArraySize = 1;
        d->CreateRenderTargetView(k.texO, &rd, &k.rtvO[static_cast<std::size_t>(i)]);
        d->CreateRenderTargetView(k.texS, &rd, &k.rtvS[static_cast<std::size_t>(i)]);
    }
    ::bhed::render::sichtAnlegen(d, k.texO, nullptr, &k.srvO);
    ::bhed::render::sichtAnlegen(d, k.texS, nullptr, &k.srvS);
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_D32_FLOAT;
    td.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    d->CreateTexture2D(&td, nullptr, &k.tiefe);
    if (k.tiefe != nullptr) { d->CreateDepthStencilView(k.tiefe, nullptr, &k.dsv); }
    return k.srvO != nullptr && k.srvS != nullptr && k.dsv != nullptr;
}

ID3D11Buffer* pufferAnlegen(UINT bytes, DXGI_FORMAT format, UINT elemente, ID3D11ShaderResourceView** srv) {
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = bytes;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ID3D11Buffer* b = nullptr;
    if (FAILED(geraet()->CreateBuffer(&bd, nullptr, &b))) { return nullptr; }
    D3D11_SHADER_RESOURCE_VIEW_DESC sv{};
    sv.Format = format;
    sv.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
    sv.Buffer.FirstElement = 0;
    sv.Buffer.NumElements = elemente;
    ::bhed::render::sichtAnlegen(geraet(), b, &sv, srv);
    return b;
}

// blendFunc der ersten Stufe (Stufe 9c): Zustand je Faktorenpaar, einmal angelegt
ID3D11BlendState* spielMischung(int q, int z) {
    const int schluessel = q * 16 + z;
    const auto it = g.spielMischen.find(schluessel);
    if (it != g.spielMischen.end()) { return it->second; }
    static const D3D11_BLEND faktoren[11] = {D3D11_BLEND_ONE,       D3D11_BLEND_ONE,           D3D11_BLEND_ZERO,          D3D11_BLEND_SRC_ALPHA,
                                             D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_DEST_COLOR, D3D11_BLEND_INV_DEST_COLOR, D3D11_BLEND_SRC_COLOR,
                                             D3D11_BLEND_INV_SRC_COLOR, D3D11_BLEND_DEST_ALPHA, D3D11_BLEND_INV_DEST_ALPHA};
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = faktoren[std::clamp(q, 0, 10)];
    bd.RenderTarget[0].DestBlend = faktoren[std::clamp(z, 0, 10)];
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ID3D11BlendState* b = nullptr;
    geraet()->CreateBlendState(&bd, &b);
    g.spielMischen[schluessel] = b;
    return b != nullptr ? b : g.blend;
}

bool bereit4() {
    if (!bereit3()) { return false; }
    if (g.vs4 != nullptr) { return true; }
    if (g.gescheitert4) { return false; }
    g.gescheitert4 = true;
    ID3D11Device* d = geraet();
    if (d->GetFeatureLevel() < D3D_FEATURE_LEVEL_10_1) { return false; }   // TextureCubeArray
    const bool sm5 = d->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0;      // firstbitlow
    const std::string faktor = lightmapFaktorText();
    const D3D_SHADER_MACRO ohne[] = {{"OHNE_FBL", "1"}, {"LM_FAKTOR", faktor.c_str()}, {nullptr, nullptr}};
    const D3D_SHADER_MACRO mit[] = {{"LM_FAKTOR", faktor.c_str()}, {nullptr, nullptr}};
    // NEBEL613: die Fassung fuer Karten mit Nebel (s und t je Ecke)
    const D3D_SHADER_MACRO ohneEcke[] = {{"OHNE_FBL", "1"}, {"LM_FAKTOR", faktor.c_str()}, {"NEBEL_ECKE", "1"}, {nullptr, nullptr}};
    const D3D_SHADER_MACRO mitEcke[] = {{"LM_FAKTOR", faktor.c_str()}, {"NEBEL_ECKE", "1"}, {nullptr, nullptr}};
    const char* const psZiel = sm5 ? "ps_5_0" : "ps_4_1";
    const char* const vsZiel = sm5 ? "vs_5_0" : "vs_4_1";
    // rc608 Teil 12: die neun Einstiege nebenlaeufig uebersetzen (D3DCompile ist dafuer gebaut; jeder Faden schreibt
    // nur seinen Platz). Nacheinander kostete das beim ersten Echtzeit-Licht rund 1 s auf dem Hauptfaden. Dieselben
    // Aufrufe, dieselben Ergebnisse; Meldungen erst danach in der alten Reihenfolge.
    const char* const einstiege[14][2] = {{"vs4", vsZiel},  {"ps4", psZiel},     {"vss", vsZiel},      {"pss", psZiel},     {"pssA", psZiel},
                                          {"psHimmel", psZiel}, {"psUnter", psZiel}, {"psUnterA", psZiel}, {"ps4Nebel", psZiel},
                                          {"vs4", vsZiel},  {"ps4", psZiel},     {"ps4Nebel", psZiel},   // NEBEL613: 9..11 mit NEBEL_ECKE
                                          {"ps4Durch", psZiel},                                           // NEBEL2: 12 mit NEBEL_ECKE
                                          {"ps4NebelNach", psZiel}};                                      // NEBEL3 Punkt 4: 13 mit NEBEL_ECKE
    ID3DBlob* b[14] = {};
    HRESULT ergebnis[14] = {};
    std::string meldung[14];
    // FIX3 / FIX4 P33: tcKette; NEBEL613: tr.fogImage (nebelBild)
    const std::string quelle4 = bhed::gpu::tcModHlsl() + bhed::gpu::nebelBildHlsl() + kShader4;
    arbeiter::verteilt(14, [&](std::size_t i) {
        ID3DBlob* fehler = nullptr;
        const D3D_SHADER_MACRO* makros = i >= 9 ? (sm5 ? mitEcke : ohneEcke) : (sm5 ? mit : ohne);
        ergebnis[i] = D3DCompile(quelle4.data(), quelle4.size(), "karte4", makros, nullptr, einstiege[i][0], einstiege[i][1],
                                 D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b[i], &fehler);
        if (fehler != nullptr && FAILED(ergebnis[i])) { meldung[i] = static_cast<const char*>(fehler->GetBufferPointer()); }
        los(fehler);
    }, 2);
    for (std::size_t i = 0; i < 14; ++i) {
        if (FAILED(ergebnis[i])) {
            if (!meldung[i].empty()) { diag::detail("Karten-Editor: Echtzeit-Licht-Shader: " + meldung[i]); }
            for (auto*& x : b) { los(x); }
            return false;
        }
    }
    d->CreateVertexShader(b[0]->GetBufferPointer(), b[0]->GetBufferSize(), nullptr, &g.vs4);
    d->CreatePixelShader(b[1]->GetBufferPointer(), b[1]->GetBufferSize(), nullptr, &g.ps4);
    d->CreateVertexShader(b[2]->GetBufferPointer(), b[2]->GetBufferSize(), nullptr, &g.vsSchatten);
    d->CreatePixelShader(b[3]->GetBufferPointer(), b[3]->GetBufferSize(), nullptr, &g.psSchatten);
    d->CreatePixelShader(b[4]->GetBufferPointer(), b[4]->GetBufferSize(), nullptr, &g.psSchattenA);
    d->CreatePixelShader(b[5]->GetBufferPointer(), b[5]->GetBufferSize(), nullptr, &g.psHimmel);
    d->CreatePixelShader(b[6]->GetBufferPointer(), b[6]->GetBufferSize(), nullptr, &g.psUnter);
    d->CreatePixelShader(b[7]->GetBufferPointer(), b[7]->GetBufferSize(), nullptr, &g.psUnterA);
    d->CreatePixelShader(b[8]->GetBufferPointer(), b[8]->GetBufferSize(), nullptr, &g.ps4Nebel);
    d->CreateVertexShader(b[9]->GetBufferPointer(), b[9]->GetBufferSize(), nullptr, &g.vs4Ecke);
    d->CreatePixelShader(b[10]->GetBufferPointer(), b[10]->GetBufferSize(), nullptr, &g.ps4Ecke);
    d->CreatePixelShader(b[11]->GetBufferPointer(), b[11]->GetBufferSize(), nullptr, &g.ps4NebelEcke);
    d->CreatePixelShader(b[12]->GetBufferPointer(), b[12]->GetBufferSize(), nullptr, &g.ps4DurchEcke);   // NEBEL2
    d->CreatePixelShader(b[13]->GetBufferPointer(), b[13]->GetBufferSize(), nullptr, &g.ps4NebelNachEcke);   // NEBEL3 Punkt 4
    for (auto*& x : b) { los(x); }
    D3D11_BUFFER_DESC cb{};
    cb.ByteWidth = (sizeof(Konstanten4) + 15U) & ~15U;
    cb.Usage = D3D11_USAGE_DYNAMIC;
    cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cb.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    d->CreateBuffer(&cb, nullptr, &g.cb4);
    cb.ByteWidth = sizeof(KonstantenSchatten);
    d->CreateBuffer(&cb, nullptr, &g.cbSchatten);
    cb.ByteWidth = sizeof(KonstantenNebel);
    d->CreateBuffer(&cb, nullptr, &g.cbNebel);
    g.lichtPlatz = 256;
    g.lichtBuf = pufferAnlegen(static_cast<UINT>(g.lichtPlatz * sizeof(LichtGpu)), DXGI_FORMAT_R32G32B32A32_FLOAT,
                               static_cast<UINT>(g.lichtPlatz * (sizeof(LichtGpu) / 16)), &g.lichtSrv);
    const bool pools = atlasZielAnlegen(g.atlas);
    const bool kask = kartenAnlegen(g.kaskaden, kKaskadeGroesse, 2);
    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    d->CreateSamplerState(&sd, &g.punktAbtaster);
    D3D11_RASTERIZER_DESC rs{};
    rs.FillMode = D3D11_FILL_SOLID;
    rs.CullMode = D3D11_CULL_NONE;   // Rueckseiten mitzeichnen (Stufe 9c: kein Lecken nach innen)
    rs.DepthClipEnable = TRUE;
    d->CreateRasterizerState(&rs, &g.rsSchatten);
    g.gescheitert4 = g.vs4 == nullptr || g.ps4 == nullptr || g.vsSchatten == nullptr || g.psSchatten == nullptr || g.psSchattenA == nullptr ||
                     g.psHimmel == nullptr || g.psUnter == nullptr || g.psUnterA == nullptr || g.cb4 == nullptr || g.cbSchatten == nullptr ||
                     g.lichtSrv == nullptr || !pools || !kask || g.punktAbtaster == nullptr || g.rsSchatten == nullptr || g.ps4Nebel == nullptr ||
                     g.cbNebel == nullptr || g.vs4Ecke == nullptr || g.ps4Ecke == nullptr || g.ps4NebelEcke == nullptr ||
                     g.ps4DurchEcke == nullptr || g.ps4NebelNachEcke == nullptr;
    if (!g.gescheitert4) { nebelSetzen({}, {}, -1, nullptr, 1, 0.0F); }   // Stufe 9d: ohne Nebel
    return !g.gescheitert4;
}

// Zeilenweise Matrizen (wie row_major im Shader: clip = p * M)
void achsen(const float* vorn, const float* oben, float* x, float* y, float* z) {
    const auto norm = [](float* v) {
        const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (l > 0) { v[0] /= l, v[1] /= l, v[2] /= l; }
    };
    z[0] = vorn[0];
    z[1] = vorn[1];
    z[2] = vorn[2];
    norm(z);
    x[0] = oben[1] * z[2] - oben[2] * z[1];
    x[1] = oben[2] * z[0] - oben[0] * z[2];
    x[2] = oben[0] * z[1] - oben[1] * z[0];
    norm(x);
    y[0] = z[1] * x[2] - z[2] * x[1];
    y[1] = z[2] * x[0] - z[0] * x[2];
    y[2] = z[0] * x[1] - z[1] * x[0];
}
void blickLH(const float* auge, const float* vorn, const float* oben, float* m) {
    float x[3];
    float y[3];
    float z[3];
    achsen(vorn, oben, x, y, z);
    const float m0[16] = {x[0], y[0], z[0], 0,
                          x[1], y[1], z[1], 0,
                          x[2], y[2], z[2], 0,
                          -(x[0] * auge[0] + x[1] * auge[1] + x[2] * auge[2]), -(y[0] * auge[0] + y[1] * auge[1] + y[2] * auge[2]),
                          -(z[0] * auge[0] + z[1] * auge[1] + z[2] * auge[2]), 1};
    std::memcpy(m, m0, sizeof(m0));
}
void mal(const float* a, const float* b, float* r) {   // r = a * b (zeilenweise)
    float t[16];
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            t[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + a[i * 4 + 3] * b[12 + j];
        }
    }
    std::memcpy(r, t, sizeof(t));
}

struct RtSicherung {
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    D3D11_VIEWPORT vp{};
    UINT vpAnzahl = 1;
    RtSicherung() {
        kontext()->OMGetRenderTargets(1, &rtv, &dsv);
        kontext()->RSGetViewports(&vpAnzahl, &vp);
    }
    ~RtSicherung() {
        ::bhed::render::zielSetzen(kontext(), 1, &rtv, dsv);
        if (vpAnzahl > 0) { kontext()->RSSetViewports(1, &vp); }
        los(rtv);
        los(dsv);
    }
    RtSicherung(const RtSicherung&) = delete;
    RtSicherung& operator=(const RtSicherung&) = delete;
};

// Wuerfelseite (Achse, Vorzeichen) vom Licht aus: der Kasten liegt (teilweise) im 90-Grad-Stumpf
bool seiteTrifft(const SchattenTeil& t, const float* seite) {
    if (seite == nullptr) { return true; }
    const int a = static_cast<int>(seite[3]);
    const float vz = seite[4];
    const float vorn = vz > 0 ? t.mx[a] - seite[a] : seite[a] - t.mn[a];
    if (vorn <= 0) { return false; }
    for (int i = 0; i < 3; ++i) {
        if (i == a) { continue; }
        const float m = seite[i] < t.mn[i] ? t.mn[i] - seite[i] : seite[i] > t.mx[i] ? seite[i] - t.mx[i] : 0.0F;
        if (m > vorn) { return false; }
    }
    return true;
}

bool kugelTrifft(const SchattenTeil& t, const float* kugel) {
    if (kugel == nullptr) { return true; }
    float d2 = 0;
    for (int i = 0; i < 3; ++i) {
        const float v = kugel[i] < t.mn[i] ? t.mn[i] - kugel[i] : kugel[i] > t.mx[i] ? kugel[i] - t.mx[i] : 0.0F;
        d2 += v * v;
    }
    return d2 <= kugel[3] * kugel[3];
}

// Die Teile der Arten in maske (Bit je Art) zeichnen; ps fuer deckende, psA fuer alphashadow.
void schattenZiehen(const KonstantenSchatten& k, ID3D11PixelShader* ps, ID3D11PixelShader* psA, unsigned maske, const std::vector<SchattenTeil>& teile,
                    const float* kugel, ID3D11DepthStencilState* tiefe, ID3D11ShaderResourceView* srvS, const float* seite = nullptr) {
    ID3D11DeviceContext* c = kontext();
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g.cbSchatten, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return; }
    std::memcpy(m.pData, &k, sizeof(k));
    c->Unmap(g.cbSchatten, 0);
    c->IASetInputLayout(g.layout3);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(g.vsSchatten, nullptr, 0);
    c->GSSetShader(nullptr, nullptr, 0);
    c->VSSetConstantBuffers(2, 1, &g.cbSchatten);
    c->PSSetConstantBuffers(2, 1, &g.cbSchatten);
    ID3D11ShaderResourceView* srv[2] = {nullptr, srvS};
    c->PSSetShaderResources(0, 2, srv);
    c->PSSetSamplers(0, 1, &g.abtaster);
    const float faktor[4] = {0, 0, 0, 0};
    c->OMSetBlendState(g.blendAus, faktor, 0xFFFFFFFFU);
    c->OMSetDepthStencilState(tiefe, 0);
    c->RSSetState(g.rsSchatten);
    ID3D11PixelShader* aktuell = nullptr;
    for (const SchattenTeil& t : teile) {
        if (t.puffer == nullptr || t.anzahl == 0 || ((1U << t.art) & maske) == 0U || !kugelTrifft(t, kugel) || !seiteTrifft(t, seite)) { continue; }
        ID3D11Buffer* vb = Zugriff3::vb(*t.puffer);
        if (vb == nullptr) { continue; }
        ID3D11PixelShader* soll = t.art == 3 ? psA : ps;
        if (soll != aktuell) {
            c->PSSetShader(soll, nullptr, 0);
            aktuell = soll;
        }
        if (t.art == 3) {
            ID3D11ShaderResourceView* b = static_cast<ID3D11ShaderResourceView*>(t.bild);
            c->PSSetShaderResources(0, 1, &b);
        }
        const UINT schritt = sizeof(Punkt3);
        const UINT versatz = 0;
        c->IASetVertexBuffers(0, 1, &vb, &schritt, &versatz);
        c->Draw(static_cast<UINT>(t.anzahl), static_cast<UINT>(t.erstes));
    }
    ID3D11ShaderResourceView* leer[2] = {nullptr, nullptr};
    c->PSSetShaderResources(0, 2, leer);
}

// Eine Sonnenkarte (S, dann O) fuer die Schicht schicht von k: richtung zur Sonne
bool sonnenKarte(Zustand::Karten& k, int schicht, const float* richtung, const float* mitte, float halb, float tiefe,
                 const std::vector<SchattenTeil>& teile, float* vpAus) {
    if (schicht < 0 || schicht >= k.schichten || halb <= 0 || tiefe <= 0) { return false; }
    ID3D11DeviceContext* c = kontext();
    RtSicherung sicher;
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(k.groesse);
    vp.Height = static_cast<float>(k.groesse);
    vp.MaxDepth = 1;
    c->RSSetViewports(1, &vp);
    const float auge[3] = {mitte[0] + richtung[0] * tiefe, mitte[1] + richtung[1] * tiefe, mitte[2] + richtung[2] * tiefe};
    const float vorn[3] = {-richtung[0], -richtung[1], -richtung[2]};
    const float oben[3] = {std::fabs(richtung[2]) > 0.99F ? 1.0F : 0.0F, 0.0F, std::fabs(richtung[2]) > 0.99F ? 0.0F : 1.0F};
    float blick[16];
    blickLH(auge, vorn, oben, blick);
    const float ortho[16] = {1.0F / halb, 0, 0, 0, 0, 1.0F / halb, 0, 0, 0, 0, 1.0F / (2.0F * tiefe), 0, 0, 0, 0, 1};
    KonstantenSchatten ks{};
    mal(blick, ortho, ks.vp);
    std::memcpy(vpAus, ks.vp, sizeof(ks.vp));
    for (int i = 0; i < 3; ++i) { ks.zurSonne[i] = richtung[i]; }
    ks.werte[1] = static_cast<float>(schicht);
    ks.werte[2] = 2.0F * halb / static_cast<float>(k.groesse) + 1.0F;
    // S: die Himmelsflaechen, die von der Sonne wegzeigen - die groesste Tiefe (die der Stelle naechste)
    ID3D11RenderTargetView* rs = k.rtvS[static_cast<std::size_t>(schicht)];
    ::bhed::render::zielSetzen(c, 1, &rs, k.dsv);
    const float keinHimmel[4] = {-1.0e30F, 0, 0, 0};
    ::bhed::render::leeren(c, rs, keinHimmel);
    c->ClearDepthStencilView(k.dsv, D3D11_CLEAR_DEPTH, 0.0F, 0);
    schattenZiehen(ks, g.psHimmel, g.psHimmel, 1U << 2, teile, nullptr, tiefenZustand(TiefenTest::Groesser, true), nullptr);
    // O: deckende Dreiecke, Volumen und alphashadow unter dem Himmel - die kleinste Tiefe
    ID3D11RenderTargetView* ro = k.rtvO[static_cast<std::size_t>(schicht)];
    ::bhed::render::zielSetzen(c, 1, &ro, k.dsv);
    const float nichts[4] = {1.0e30F, 0, 0, 0};
    ::bhed::render::leeren(c, ro, nichts);
    c->ClearDepthStencilView(k.dsv, D3D11_CLEAR_DEPTH, 1.0F, 0);
    schattenZiehen(ks, g.psUnter, g.psUnterA, (1U << 0) | (1U << 1) | (1U << 3), teile, nullptr, tiefenZustand(TiefenTest::Kleiner, true), k.srvS);
    return true;
}

}  // namespace

bool echtLichtVerfuegbar() { return verfuegbar() && bereit4(); }

bool nebelJeEcke() { return g.nebelEcke; }

void nebelSetzen(const std::vector<NebelEcht>& nebel, const std::vector<float>& ebenen, int global, const float* vorn, int drawfog,
                 float glDichte, const float* glLinear) {
    if (g.cbNebel == nullptr) { return; }
    ID3D11DeviceContext* c = kontext();
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g.cbNebel, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return; }
    auto* k = static_cast<KonstantenNebel*>(m.pData);
    std::memset(k, 0, sizeof(KonstantenNebel));
    const std::size_t n = std::min<std::size_t>(nebel.size(), kNebelMax);
    k->zahl[0] = static_cast<int>(n);
    k->zahl[1] = global >= 0 && static_cast<std::size_t>(global) < n ? global : -1;
    k->zahl[2] = drawfog;                          // NEBEL2: r_drawfog
    std::memcpy(&k->zahl[3], &glDichte, sizeof(float));   // NEBEL2: asfloat(nebelZahl.w)
    if (glLinear != nullptr) { std::memcpy(k->lin, glLinear, 3U * sizeof(float)); }   // NEBEL3 Punkt 5
    g.nebelEcke = n > 0;   // NEBEL613: die Fassung mit s und t je Ecke
    if (vorn != nullptr) { std::memcpy(k->vorn, vorn, sizeof(k->vorn)); }
    for (std::size_t i = 0; i < n; ++i) {
        std::memcpy(k->farbe[i], nebel[i].farbe, sizeof(k->farbe[i]));
        std::memcpy(k->flaeche[i], nebel[i].flaeche, sizeof(k->flaeche[i]));
        std::memcpy(k->info[i], nebel[i].info, sizeof(k->info[i]));
        // Ebenen ueber die Grenze: den Nebel weglassen
        if (nebel[i].info[0] + nebel[i].info[1] > static_cast<float>(kNebelEbenenMax)) { k->info[i][1] = 0; }
    }
    const std::size_t e = std::min<std::size_t>(ebenen.size() / 4, kNebelEbenenMax);
    if (e > 0) { std::memcpy(k->ebene, ebenen.data(), e * 4 * sizeof(float)); }
    c->Unmap(g.cbNebel, 0);
}

void lichtSetzen(const std::vector<LichtGpu>& lichter, int sonnen, const std::vector<float>& ecken, const std::vector<std::uint32_t>& kacheln,
                 int kachelnX, int kachelnY, int worte, const std::vector<std::uint32_t>& zbins, const float* umgebung, const float* minimum,
                 const float* minimumEcken) {
    if (!bereit4()) { return; }
    ID3D11DeviceContext* c = kontext();
    if (lichter.size() > g.lichtPlatz) {   // rc610 LICHT1: der Puffer waechst mit den Lichtern des Bilds
        los(g.lichtBuf);
        los(g.lichtSrv);
        g.lichtPlatz = std::max(lichter.size(), g.lichtPlatz * 2);
        g.lichtBuf = pufferAnlegen(static_cast<UINT>(g.lichtPlatz * sizeof(LichtGpu)), DXGI_FORMAT_R32G32B32A32_FLOAT,
                                   static_cast<UINT>(g.lichtPlatz * (sizeof(LichtGpu) / 16)), &g.lichtSrv);
        if (g.lichtBuf == nullptr) { g.lichtPlatz = 0; }
    }
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(c->Map(g.cb4, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return; }
    auto* k = static_cast<Konstanten4*>(m.pData);
    std::memset(k, 0, sizeof(Konstanten4));
    for (int i = 0; i < 3; ++i) {
        k->umgebung[i] = umgebung[i];
        k->minimum[i] = minimum[i];
        k->minimumEcken[i] = minimumEcken[i];
    }
    k->sonne[0] = g.kaskadeAn[0] ? 1.0F : 0.0F;
    k->sonne[1] = g.kaskadeAn[0] && g.kaskadeAn[1] ? 1.0F : 0.0F;
    k->sonne[2] = g.kaskadeTexel[0];
    k->sonne[3] = g.kaskadeTexel[1];
    k->himmelInfo[0] = g.himmelTexel;
    const std::size_t n = std::min(lichter.size(), g.lichtPlatz);
    g.lichtSonnen = sonnen;
    g.lichtKugeln.resize(n * 4U);
    for (std::size_t i = 0; i < n; ++i) {
        g.lichtKugeln[i * 4U + 0U] = lichter[i].pos[0];
        g.lichtKugeln[i * 4U + 1U] = lichter[i].pos[1];
        g.lichtKugeln[i * 4U + 2U] = lichter[i].pos[2];
        g.lichtKugeln[i * 4U + 3U] = lichter[i].werte[3];
    }
    k->anzahl[0] = static_cast<int>(n);
    k->anzahl[1] = kachelnX;
    k->anzahl[2] = kachelnY;
    k->anzahl[3] = kacheln.empty() ? 0 : worte;
    std::memcpy(k->kaskadeVp, g.kaskadeVp, sizeof(k->kaskadeVp));
    std::memcpy(k->kaskadeRichtung, g.kaskadeRichtung, sizeof(k->kaskadeRichtung));
    std::memcpy(k->himmelVp, g.himmelVp, sizeof(k->himmelVp));
    k->sonnen[0] = std::min(sonnen, static_cast<int>(n));
    k->zbinInfo[0] = kZbinNah;
    k->zbinInfo[1] = kZbinJeOktave;
    k->zbinInfo[2] = static_cast<float>(kZbins);
    for (std::size_t b = 0; b < static_cast<std::size_t>(kZbins) && b * 2 + 1 < zbins.size(); ++b) {
        k->zbin[b / 2][(b % 2) * 2] = std::min<std::uint32_t>(zbins[b * 2], static_cast<std::uint32_t>(n));
        k->zbin[b / 2][(b % 2) * 2 + 1] = std::min<std::uint32_t>(zbins[b * 2 + 1], static_cast<std::uint32_t>(n));
    }
    c->Unmap(g.cb4, 0);
    if (n > 0 && SUCCEEDED(c->Map(g.lichtBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        std::memcpy(m.pData, lichter.data(), n * sizeof(LichtGpu));
        c->Unmap(g.lichtBuf, 0);
    }
    // Ecken der Flaechenlichter (float4 je Ecke)
    const std::size_t eckenZahl = std::max<std::size_t>(1, ecken.size() / 3);
    if (g.eckenBuf == nullptr || g.eckenPlatz < eckenZahl) {
        los(g.eckenBuf);
        los(g.eckenSrv);
        g.eckenPlatz = std::max<std::size_t>(eckenZahl * 2, 1024);
        g.eckenBuf = pufferAnlegen(static_cast<UINT>(g.eckenPlatz * 16), DXGI_FORMAT_R32G32B32A32_FLOAT, static_cast<UINT>(g.eckenPlatz), &g.eckenSrv);
    }
    if (g.eckenBuf != nullptr && ecken.size() >= 3 && SUCCEEDED(c->Map(g.eckenBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        auto* f = static_cast<float*>(m.pData);
        for (std::size_t i = 0; i < ecken.size() / 3; ++i) {
            f[i * 4 + 0] = ecken[i * 3 + 0];
            f[i * 4 + 1] = ecken[i * 3 + 1];
            f[i * 4 + 2] = ecken[i * 3 + 2];
            f[i * 4 + 3] = 1.0F;
        }
        c->Unmap(g.eckenBuf, 0);
    }
    const std::size_t kz = std::max<std::size_t>(1, kacheln.size());
    if (g.kachelBuf == nullptr || g.kachelPlatz < kz) {
        los(g.kachelBuf);
        los(g.kachelSrv);
        g.kachelPlatz = std::max<std::size_t>(kz * 2, 4096);
        g.kachelBuf = pufferAnlegen(static_cast<UINT>(g.kachelPlatz * 4), DXGI_FORMAT_R32_UINT, static_cast<UINT>(g.kachelPlatz), &g.kachelSrv);
    }
    if (g.kachelBuf != nullptr && !kacheln.empty() && SUCCEEDED(c->Map(g.kachelBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        std::memcpy(m.pData, kacheln.data(), kacheln.size() * sizeof(std::uint32_t));
        c->Unmap(g.kachelBuf, 0);
    }
}

bool schattenAtlasSeiten(int seiten) {
    if (!bereit4()) { return false; }
    if (seiten == g.atlas.seiten) { return true; }
    if (seiten <= 0) {
        los(g.atlas.srv);
        los(g.atlas.tex);
        g.atlas.seiten = 0;
        return true;
    }
    ID3D11Device* d = geraet();
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(kAtlasBreite);
    td.Height = static_cast<UINT>(kAtlasHoehe);
    td.MipLevels = 1;
    td.ArraySize = static_cast<UINT>(seiten);
    td.Format = DXGI_FORMAT_R16_FLOAT;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    ID3D11Texture2D* neu = nullptr;
    if (FAILED(d->CreateTexture2D(&td, nullptr, &neu))) { return false; }
    ID3D11ShaderResourceView* srv = nullptr;
    ::bhed::render::sichtAnlegen(d, neu, nullptr, &srv);
    if (srv == nullptr) {
        los(neu);
        return false;
    }
    // was schon gerechnet ist, mitnehmen
    for (int s = 0; s < std::min(g.atlas.seiten, seiten) && g.atlas.tex != nullptr; ++s) {
        kontext()->CopySubresourceRegion(neu, static_cast<UINT>(s), 0, 0, 0, g.atlas.tex, static_cast<UINT>(s), nullptr);
    }
    los(g.atlas.srv);
    los(g.atlas.tex);
    g.atlas.tex = neu;
    g.atlas.srv = srv;
    g.atlas.seiten = seiten;
    return true;
}

std::size_t schattenAtlasBytes() { return static_cast<std::size_t>(g.atlas.seiten) * kAtlasSeitenBytes; }

std::size_t grafikBudget() {
    std::size_t r = 0;
    ID3D11Device* d = verfuegbar() ? geraet() : nullptr;
    IDXGIDevice* dx = nullptr;
    if (d == nullptr || FAILED(d->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&dx))) || dx == nullptr) { return 0; }
    IDXGIAdapter* ad = nullptr;
    if (SUCCEEDED(dx->GetAdapter(&ad)) && ad != nullptr) {
        IDXGIAdapter3* ad3 = nullptr;
        if (SUCCEEDED(ad->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&ad3))) && ad3 != nullptr) {
            DXGI_QUERY_VIDEO_MEMORY_INFO mi{};
            if (SUCCEEDED(ad3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &mi))) { r = static_cast<std::size_t>(mi.Budget); }
            ad3->Release();
        }
        ad->Release();
    }
    dx->Release();
    return r;
}

bool schattenWuerfel(int seite, int wuerfel, int groesse, const float* pos, float weite, const std::vector<SchattenTeil>& teile) {
    const int je = wuerfelJeSeite(groesse);
    if (seite < 0 || seite >= g.atlas.seiten || wuerfel < 0 || wuerfel >= je || groesse > 512 || !bereit4() || weite <= 1.0F ||
        g.atlas.zielRtv == nullptr) {
        return false;
    }
    ID3D11DeviceContext* c = kontext();
    RtSicherung sicher;
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(groesse);
    vp.Height = static_cast<float>(groesse);
    vp.MaxDepth = 1;
    c->RSSetViewports(1, &vp);
    // Seiten wie TextureCube: +X -X +Y -Y +Z -Z (Blickrichtung, oben)
    static const float vorn[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    static const float oben[6][3] = {{0, 1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}, {0, 1, 0}};
    const float nah = 1.0F;
    const float fern = weite;
    // perspektivisch, 90 Grad, Seitenverhaeltnis 1, D3D-Tiefe 0..1 (zeilenweise, LH)
    const float q = fern / (fern - nah);
    const float proj[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, q, 1, 0, 0, -q * nah, 0};
    KonstantenSchatten ks{};
    ks.licht[0] = pos[0];
    ks.licht[1] = pos[1];
    ks.licht[2] = pos[2];
    ks.licht[3] = weite;
    const float kugel[4] = {pos[0], pos[1], pos[2], weite};
    const UINT spalten = static_cast<UINT>(kAtlasBreite / groesse);
    for (int s = 0; s < 6; ++s) {
        ID3D11RenderTargetView* rtv = g.atlas.zielRtv;
        ::bhed::render::zielSetzen(c, 1, &rtv, g.atlas.dsv);
        const float eins[4] = {1, 1, 1, 1};
        ::bhed::render::leeren(c, rtv, eins);
        c->ClearDepthStencilView(g.atlas.dsv, D3D11_CLEAR_DEPTH, 1.0F, 0);
        float blick[16];
        blickLH(pos, vorn[s], oben[s], blick);
        mal(blick, proj, ks.vp);
        // Punkt-, Spot- und Flaechenlichter: TraceLine ohne testAll - auch feste Blaetter halten auf
        // die Himmelspinsel sind feste Blaetter (Art 2 und 4) - fuer Punktlichter halten sie auf
        const float seiteW[5] = {pos[0], pos[1], pos[2], static_cast<float>(s / 2), (s % 2) == 0 ? 1.0F : -1.0F};
        schattenZiehen(ks, g.psSchatten, g.psSchattenA, (1U << 0) | (1U << 1) | (1U << 2) | (1U << 3) | (1U << 4), teile, kugel,
                       tiefenZustand(TiefenTest::Kleiner, true), nullptr, seiteW);
        // in den Atlas: Seite s des Wuerfels liegt an Platz wuerfel * 6 + s (Zeile fuer Zeile)
        ID3D11RenderTargetView* keins = nullptr;
        ::bhed::render::zielSetzen(c, 1, &keins, nullptr);
        const UINT platz = static_cast<UINT>(wuerfel * 6 + s);
        const D3D11_BOX box{0, 0, 0, static_cast<UINT>(groesse), static_cast<UINT>(groesse), 1};
        c->CopySubresourceRegion(g.atlas.tex, static_cast<UINT>(seite), (platz % spalten) * static_cast<UINT>(groesse),
                                 (platz / spalten) * static_cast<UINT>(groesse), 0, g.atlas.ziel, 0, &box);
    }
    return true;
}

bool sonnenKaskade(int stufe, const float* richtung, const float* mitte, float halb, float tiefe, const std::vector<SchattenTeil>& teile) {
    if (stufe < 0 || stufe > 1 || !bereit4()) { return false; }
    float m[3] = {mitte[0], mitte[1], mitte[2]};
    const float texel = 2.0F * halb / static_cast<float>(kKaskadeGroesse);
    if (stufe == 1) {
        // auf ganze Texel der Sonnenebene runden (kein Flimmern beim Bewegen)
        const float vorn[3] = {-richtung[0], -richtung[1], -richtung[2]};
        const float oben[3] = {std::fabs(richtung[2]) > 0.99F ? 1.0F : 0.0F, 0.0F, std::fabs(richtung[2]) > 0.99F ? 0.0F : 1.0F};
        float x[3];
        float y[3];
        float z[3];
        achsen(vorn, oben, x, y, z);
        const float px = m[0] * x[0] + m[1] * x[1] + m[2] * x[2];
        const float py = m[0] * y[0] + m[1] * y[1] + m[2] * y[2];
        const float dx = std::round(px / texel) * texel - px;
        const float dy = std::round(py / texel) * texel - py;
        for (int i = 0; i < 3; ++i) { m[i] += x[i] * dx + y[i] * dy; }
    }
    if (!sonnenKarte(g.kaskaden, stufe, richtung, m, halb, tiefe, teile, g.kaskadeVp[stufe])) { return false; }
    for (int i = 0; i < 3; ++i) { g.kaskadeRichtung[i] = richtung[i]; }
    g.kaskadeTexel[stufe] = texel;
    g.kaskadeAn[stufe] = true;
    return true;
}

bool himmelsSonne(int schicht, const float* richtung, const float* mitte, float halb, float tiefe, const std::vector<SchattenTeil>& teile) {
    if (schicht < 0 || schicht >= kHimmelSonnenMax || !bereit4()) { return false; }
    if (g.himmelK.texO == nullptr && !kartenAnlegen(g.himmelK, 1024, kHimmelSonnenMax)) {
        kartenLoesen(g.himmelK);
        return false;
    }
    if (!sonnenKarte(g.himmelK, schicht, richtung, mitte, halb, tiefe, teile, g.himmelVp[schicht])) { return false; }
    g.himmelTexel = 2.0F * halb / 1024.0F;
    return true;
}

void sonnenSchattenAus() {
    g.kaskadeAn[0] = false;
    g.kaskadeAn[1] = false;
}



// --- Stufe 7 Punkt 5b: gebackene Flaechen ---------------------------------------------
namespace {

const char* const kShaderG = R"(
cbuffer B3 : register(b0) {
    float4x4 mvp; float4 farbe; float4 vpnLicht; float4 augeHimmel; float4 alpha; float4 versatz; float4 muster; float4 linie; float4 nebel;
};
Texture2D bild : register(t0);
Texture2D lightmap : register(t2);
SamplerState abtaster : register(s0);
SamplerState lmAbtaster : register(s1);
struct VIG { float3 pos : POSITION; float2 st : TEXCOORD0; float2 lm : TEXCOORD1; float3 n : NORMAL; float4 farbe : COLOR; };
struct VOG { float4 pos : SV_Position; float4 farbe : COLOR; float2 st : TEXCOORD0; float2 lm : TEXCOORD1; };
VOG vsg(VIG i) {
    VOG o;
    float4 c = mul(mvp, float4(i.pos, 1.0));
    c.z = (c.z + c.w) * 0.5;
    o.pos = c;
    o.farbe = i.farbe;
    o.st = i.st;
    o.lm = i.lm;
    return o;
}
float4 psg(VOG i) : SV_Target {
    float4 c = farbe;
    if (alpha.z > 0.5) { c *= bild.Sample(abtaster, i.st); }
    float3 licht = versatz.w > 0.5 ? lightmap.Sample(lmAbtaster, i.lm).rgb : i.farbe.rgb;
    c.rgb = saturate(c.rgb * licht * LM_FAKTOR);   // gpu::kSpielLightmapFaktor
    int f = (int)alpha.x;
    if (f == 3 && !(c.a > alpha.y)) { discard; }
    if (f == 2 && !(c.a < alpha.y)) { discard; }
    if (f == 5 && !(c.a >= alpha.y)) { discard; }
    return c;
}
)";

bool bereitG() {
    if (!bereit3()) { return false; }
    if (g.vsG != nullptr) { return true; }
    if (g.gescheitertG) { return false; }
    g.gescheitertG = true;
    ID3D11Device* d = geraet();
    ID3DBlob* b[2] = {nullptr, nullptr};
    ID3DBlob* fehler = nullptr;
    const std::string faktor = lightmapFaktorText();
    const D3D_SHADER_MACRO mit[] = {{"LM_FAKTOR", faktor.c_str()}, {nullptr, nullptr}};
    if (FAILED(D3DCompile(kShaderG, std::strlen(kShaderG), "karteG", mit, nullptr, "vsg", "vs_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b[0], &fehler)) ||
        FAILED(D3DCompile(kShaderG, std::strlen(kShaderG), "karteG", mit, nullptr, "psg", "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b[1], &fehler))) {
        los(fehler);
        for (auto*& x : b) { los(x); }
        return false;
    }
    los(fehler);
    d->CreateVertexShader(b[0]->GetBufferPointer(), b[0]->GetBufferSize(), nullptr, &g.vsG);
    d->CreatePixelShader(b[1]->GetBufferPointer(), b[1]->GetBufferSize(), nullptr, &g.psG);
    const D3D11_INPUT_ELEMENT_DESC e[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 28, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 40, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    d->CreateInputLayout(e, 5, b[0]->GetBufferPointer(), b[0]->GetBufferSize(), &g.layoutG);
    for (auto*& x : b) { los(x); }
    g.gescheitertG = g.vsG == nullptr || g.psG == nullptr || g.layoutG == nullptr;
    return !g.gescheitertG;
}

}  // namespace

struct ZugriffGebacken {
    static ID3D11Buffer* vb(const GebackenNetz& n) { return n.m_stand == render::texturStand() ? static_cast<ID3D11Buffer*>(n.m_vb) : nullptr; }
    static ID3D11Buffer* ib(const GebackenNetz& n) { return n.m_stand == render::texturStand() ? static_cast<ID3D11Buffer*>(n.m_ib) : nullptr; }
};

GebackenNetz::~GebackenNetz() { leeren(); }

void GebackenNetz::leeren() {
    // auch vom frueheren Geraet freigeben (siehe Puffer)
    if (freigebenErlaubt(m_stand)) {
        if (m_vb != nullptr) { static_cast<ID3D11Buffer*>(m_vb)->Release(); }
        if (m_ib != nullptr) { static_cast<ID3D11Buffer*>(m_ib)->Release(); }
    }
    m_vb = nullptr;
    m_ib = nullptr;
    m_stand = ~0U;
}

bool GebackenNetz::gueltig() const { return m_vb != nullptr && m_ib != nullptr && m_stand == render::texturStand(); }

bool GebackenNetz::setzen(const std::vector<GebackenPunkt>& punkte, const std::vector<std::uint32_t>& indizes) {
    leeren();
    if (!bereit() || punkte.empty() || indizes.empty()) { return false; }
    static_assert(sizeof(GebackenPunkt) == 44, "wie das Eingabeformat des Shaders");
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = static_cast<UINT>(punkte.size() * sizeof(GebackenPunkt));
    bd.Usage = D3D11_USAGE_IMMUTABLE;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = punkte.data();
    ID3D11Buffer* vb = nullptr;
    if (FAILED(geraet()->CreateBuffer(&bd, &sd, &vb))) { return false; }
    bd.ByteWidth = static_cast<UINT>(indizes.size() * sizeof(std::uint32_t));
    bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    sd.pSysMem = indizes.data();
    ID3D11Buffer* ib = nullptr;
    if (FAILED(geraet()->CreateBuffer(&bd, &sd, &ib))) {
        vb->Release();
        return false;
    }
    m_vb = vb;
    m_ib = ib;
    m_stand = render::texturStand();
    return true;
}

void* lightmapAnlegen(const std::uint8_t* rgb, int breite, int hoehe) {
    if (!bereit() || rgb == nullptr || breite <= 0 || hoehe <= 0) { return nullptr; }
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(breite) * static_cast<std::size_t>(hoehe) * 4);
    for (std::size_t i = 0; i < static_cast<std::size_t>(breite) * static_cast<std::size_t>(hoehe); ++i) {
        rgba[i * 4] = rgb[i * 3];
        rgba[i * 4 + 1] = rgb[i * 3 + 1];
        rgba[i * 4 + 2] = rgb[i * 3 + 2];
        rgba[i * 4 + 3] = 255;
    }
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(breite);
    td.Height = static_cast<UINT>(hoehe);
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_IMMUTABLE;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = rgba.data();
    sd.SysMemPitch = static_cast<UINT>(breite) * 4;
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(geraet()->CreateTexture2D(&td, &sd, &tex))) { return nullptr; }
    ID3D11ShaderResourceView* srv = nullptr;
    ::bhed::render::sichtAnlegen(geraet(), tex, nullptr, &srv);
    tex->Release();
    return srv;
}

void gebackenZeichnen(const GebackenNetz& netz, std::uint32_t erster, std::uint32_t anzahl, void* lightmap, const Zustand3& z) {
    ID3D11Buffer* vb = ZugriffGebacken::vb(netz);
    ID3D11Buffer* ib = ZugriffGebacken::ib(netz);
    if (vb == nullptr || ib == nullptr || anzahl == 0 || !bereitG()) { return; }
    Zustand3 zz = z;
    zz.echtLicht = false;
    zz.licht = false;
    zz.versatz = false;
    zz.versatzEinheiten = 1;
    if (!zustandSetzen(zz, false)) { return; }
    ID3D11DeviceContext* c = kontext();
    // versatz.w traegt hier "mit Lightmap" (Konstanten3 neu schreiben)
    D3D11_MAPPED_SUBRESOURCE m{};
    if (SUCCEEDED(c->Map(g.cb3, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        auto* k = static_cast<Konstanten3*>(m.pData);
        std::memset(k, 0, sizeof(Konstanten3));
        k->schnitt[3] = 1.0F;
        std::memcpy(k->mvp, zz.matrix, sizeof(k->mvp));
        std::memcpy(k->farbe, zz.farbe, sizeof(k->farbe));
        k->alpha[0] = static_cast<float>(zz.alphaFunktion);
        k->alpha[1] = zz.alphaRef;
        k->alpha[2] = zz.bild != nullptr ? 1.0F : 0.0F;
        k->versatz[3] = lightmap != nullptr ? 1.0F : 0.0F;
        c->Unmap(g.cb3, 0);
    }
    g.cb3Fuer = nullptr;   // BILDSPEICHER: cb3 traegt jetzt andere Konstanten als zustandSetzen zuletzt hochlud

    c->IASetInputLayout(g.layoutG);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(g.vsG, nullptr, 0);
    c->PSSetShader(g.psG, nullptr, 0);
    c->VSSetConstantBuffers(0, 1, &g.cb3);
    c->PSSetConstantBuffers(0, 1, &g.cb3);
    ID3D11ShaderResourceView* srv[3] = {static_cast<ID3D11ShaderResourceView*>(zz.bild), nullptr, static_cast<ID3D11ShaderResourceView*>(lightmap)};
    c->PSSetShaderResources(0, 3, srv);
    ID3D11SamplerState* sm[2] = {g.abtaster, g.wuerfelAbtaster};
    c->PSSetSamplers(0, 2, sm);
    const UINT schritt = sizeof(GebackenPunkt);
    const UINT versatz = 0;
    c->IASetVertexBuffers(0, 1, &vb, &schritt, &versatz);
    c->IASetIndexBuffer(ib, DXGI_FORMAT_R32_UINT, 0);
    c->DrawIndexed(anzahl, erster, 0);
}

// rc608 Teil 11: das Spielbild (gleich gross wie das Ziel) Bildpunkt fuer Bildpunkt ins Ziel, ohne Tiefe und Mischen.
namespace {
const char* const kShaderU = R"(
Texture2D bild : register(t0);
float4 vsu(uint i : SV_VertexID) : SV_Position {
    float2 p = float2((i << 1) & 2, i & 2);
    return float4(p * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}
float4 psu(float4 pos : SV_Position) : SV_Target { return float4(bild.Load(int3(pos.xy, 0)).rgb, 1.0); }
)";
bool bereitU() {
    if (g.vsU != nullptr) { return true; }
    if (g.gescheitertU || !bereit3()) { return false; }
    g.gescheitertU = true;
    ID3DBlob* b[2] = {nullptr, nullptr};
    ID3DBlob* fehler = nullptr;
    if (FAILED(D3DCompile(kShaderU, std::strlen(kShaderU), "karteU", nullptr, nullptr, "vsu", "vs_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b[0], &fehler)) ||
        FAILED(D3DCompile(kShaderU, std::strlen(kShaderU), "karteU", nullptr, nullptr, "psu", "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b[1], &fehler))) {
        los(fehler);
        for (auto*& x : b) { los(x); }
        return false;
    }
    los(fehler);
    geraet()->CreateVertexShader(b[0]->GetBufferPointer(), b[0]->GetBufferSize(), nullptr, &g.vsU);
    geraet()->CreatePixelShader(b[1]->GetBufferPointer(), b[1]->GetBufferSize(), nullptr, &g.psU);
    for (auto*& x : b) { los(x); }
    g.gescheitertU = g.vsU == nullptr || g.psU == nullptr;
    return !g.gescheitertU;
}
}  // namespace

namespace {
// rc610 R3: RB_DrawGlowOverlay - das weiche Bild (r_DynamicGlowWidth x Height) ueber das ganze Ziel, linear abgetastet
const char* const kShaderA = R"(
Texture2D bild : register(t0);
SamplerState abtaster : register(s0);
struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VO vsa(uint i : SV_VertexID) {
    VO o;
    float2 p = float2((i << 1) & 2, i & 2);
    o.pos = float4(p * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    o.uv = p;
    return o;
}
float4 psa(VO i) : SV_Target { return float4(bild.Sample(abtaster, i.uv).rgb, 1.0); }
)";
bool bereitA() {
    if (g.vsA != nullptr) { return true; }
    if (g.gescheitertA || !bereit3()) { return false; }
    g.gescheitertA = true;
    ID3DBlob* b[2] = {nullptr, nullptr};
    ID3DBlob* fehler = nullptr;
    if (FAILED(D3DCompile(kShaderA, std::strlen(kShaderA), "karteA", nullptr, nullptr, "vsa", "vs_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b[0], &fehler)) ||
        FAILED(D3DCompile(kShaderA, std::strlen(kShaderA), "karteA", nullptr, nullptr, "psa", "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b[1], &fehler))) {
        los(fehler);
        for (auto*& x : b) { los(x); }
        return false;
    }
    los(fehler);
    ID3D11Device* d = geraet();
    d->CreateVertexShader(b[0]->GetBufferPointer(), b[0]->GetBufferSize(), nullptr, &g.vsA);
    d->CreatePixelShader(b[1]->GetBufferPointer(), b[1]->GetBufferSize(), nullptr, &g.psA);
    for (auto*& x : b) { los(x); }
    // RB_DrawGlowOverlay: qglBlendFunc( GL_ONE, GL_ONE_MINUS_SRC_COLOR ) bzw. ( GL_ONE, GL_ONE ); Alpha des Ziels bleibt
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_COLOR;
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    d->CreateBlendState(&bd, &g.blendAuflegen[0]);
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    d->CreateBlendState(&bd, &g.blendAuflegen[1]);
    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    d->CreateSamplerState(&sd, &g.klemmAbtaster);
    g.gescheitertA = g.vsA == nullptr || g.psA == nullptr || g.blendAuflegen[0] == nullptr || g.blendAuflegen[1] == nullptr || g.klemmAbtaster == nullptr;
    return !g.gescheitertA;
}
}  // namespace

bool gluehenBeginnen() {
    if (g.aktiv < 0 || !bereitA()) { return false; }
    const Ziel& z = g.ziele[g.aktiv];
    if (z.dsv == nullptr) { return false; }
    ID3D11Device* d = geraet();
    ID3D11DeviceContext* c = kontext();
    if (g.glueh == nullptr || g.gluehBreite != z.breite || g.gluehHoehe != z.hoehe || g.gluehProben != z.msaa) {
        gluehLoesen();
        D3D11_TEXTURE2D_DESC td{};
        td.Width = static_cast<UINT>(z.breite);
        td.Height = static_cast<UINT>(z.hoehe);
        td.MipLevels = 1;
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = static_cast<UINT>(z.msaa);
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = z.msaa > 1 ? D3D11_BIND_RENDER_TARGET : (D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE);
        if (FAILED(d->CreateTexture2D(&td, nullptr, &g.glueh)) || FAILED(d->CreateRenderTargetView(g.glueh, nullptr, &g.gluehRtv))) {
            gluehLoesen();
            return false;
        }
        if (z.msaa > 1) {
            td.SampleDesc.Count = 1;
            td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            if (FAILED(d->CreateTexture2D(&td, nullptr, &g.gluehAuf))) {
                gluehLoesen();
                return false;
            }
        }
        if (FAILED(::bhed::render::sichtAnlegen(d, g.gluehAuf != nullptr ? g.gluehAuf : g.glueh, nullptr, &g.gluehSrv))) {
            gluehLoesen();
            return false;
        }
        g.gluehBreite = z.breite;
        g.gluehHoehe = z.hoehe;
        g.gluehProben = z.msaa;
    }
    // "Just clear colors, but leave the depth buffer intact so we can 'share' it."
    ::bhed::render::zielSetzen(c, 1, &g.gluehRtv, z.dsv);
    const float schwarz[4] = {0.0F, 0.0F, 0.0F, 0.0F};
    ::bhed::render::leeren(c, g.gluehRtv, schwarz);
    return true;
}

void* gluehenVoll(int& breite, int& hoehe) {
    if (g.aktiv < 0 || g.glueh == nullptr) { return nullptr; }
    const Ziel& z = g.ziele[g.aktiv];
    ID3D11DeviceContext* c = kontext();
    ::bhed::render::zielSetzen(c, 1, &z.rtv, z.dsv);
    if (g.gluehAuf != nullptr) { ::bhed::render::aufloesen(c, g.gluehAuf, 0, g.glueh, 0, DXGI_FORMAT_R8G8B8A8_UNORM); }
    breite = g.gluehBreite;
    hoehe = g.gluehHoehe;
    return g.gluehSrv;
}

void gluehenAuflegen(void* weich, bool soft) {
    if (g.aktiv < 0 || weich == nullptr || !bereitA()) { return; }
    const Ziel& z = g.ziele[g.aktiv];
    ID3D11DeviceContext* c = kontext();
    // der Weichzeichner hat Ziel, Viewport und Zustaende gesetzt
    ::bhed::render::zielSetzen(c, 1, &z.rtv, z.dsv);
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(z.breite);
    vp.Height = static_cast<float>(z.hoehe);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    const float faktor[4] = {0, 0, 0, 0};
    c->OMSetBlendState(g.blendAuflegen[soft ? 0 : 1], faktor, 0xFFFFFFFFU);
    c->OMSetDepthStencilState(tiefenZustand(TiefenTest::Aus, false), 0);   // GLS_DEPTHTEST_DISABLE
    c->RSSetState(g.rs3[z.msaa > 1 ? 2 : 0]);                              // GL_Cull( CT_TWO_SIDED )
    c->IASetInputLayout(nullptr);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(g.vsA, nullptr, 0);
    c->GSSetShader(nullptr, nullptr, 0);
    c->PSSetShader(g.psA, nullptr, 0);
    ID3D11ShaderResourceView* s = static_cast<ID3D11ShaderResourceView*>(weich);
    c->PSSetShaderResources(0, 1, &s);
    c->PSSetSamplers(0, 1, &g.klemmAbtaster);
    c->Draw(3, 0);
    ID3D11ShaderResourceView* nichts = nullptr;
    c->PSSetShaderResources(0, 1, &nichts);
}

void bildUnterlegen(void* srv) {
    if (g.aktiv < 0 || srv == nullptr || !bereitU()) { return; }
    ID3D11DeviceContext* c = kontext();
    const float faktor[4] = {0, 0, 0, 0};
    c->OMSetBlendState(g.blendAus, faktor, 0xFFFFFFFFU);
    c->OMSetDepthStencilState(tiefenZustand(TiefenTest::Aus, false), 0);
    c->RSSetState(g.rs3[0]);
    c->IASetInputLayout(nullptr);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(g.vsU, nullptr, 0);
    c->GSSetShader(nullptr, nullptr, 0);
    c->PSSetShader(g.psU, nullptr, 0);
    ID3D11ShaderResourceView* s = static_cast<ID3D11ShaderResourceView*>(srv);
    c->PSSetShaderResources(0, 1, &s);
    c->Draw(3, 0);
    ID3D11ShaderResourceView* nichts = nullptr;
    c->PSSetShaderResources(0, 1, &nichts);
}

namespace {
// NEBEL3 Punkt 1: gammaCorrectPxShader (md9 tr_arb.cpp:118-123) - der Text aus gpu:: (eine Rechnung fuer alle Ansichten), der
// Vertexshader ist das Vollbild-Dreieck von bildUnterlegen (vsu)
bool bereitGamma() {
    if (g.psGamma != nullptr) { return true; }
    if (g.gescheitertGamma || !bereitU()) { return false; }
    g.gescheitertGamma = true;
    const std::string text = gpu::spielGammaLadenPixelShaderHlsl();
    ID3DBlob* b = nullptr;
    ID3DBlob* fehler = nullptr;
    if (FAILED(D3DCompile(text.data(), text.size(), "karteGamma", nullptr, nullptr, "main", "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b, &fehler))) {
        los(fehler);
        los(b);
        return false;
    }
    los(fehler);
    ID3D11Device* d = geraet();
    d->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &g.psGamma);
    los(b);
    // "write colour only" (qglColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE ), tr_backend.cpp:1691): das Alpha des Ziels bleibt
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = FALSE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO;
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    d->CreateBlendState(&bd, &g.blendGamma);
    g.gescheitertGamma = g.psGamma == nullptr || g.blendGamma == nullptr;
    return !g.gescheitertGamma;
}
}  // namespace

void spielGammaAnwenden() {
    if (g.aktiv < 0 || !bereitGamma()) { return; }
    const Ziel& z = g.ziele[g.aktiv];
    if (z.tex == nullptr || z.rtv == nullptr) { return; }
    ID3D11Device* d = geraet();
    ID3D11DeviceContext* c = kontext();
    if (g.gammaTex == nullptr || g.gammaBreite != z.breite || g.gammaHoehe != z.hoehe) {
        gammaLoesen();
        D3D11_TEXTURE2D_DESC td{};
        td.Width = static_cast<UINT>(z.breite);
        td.Height = static_cast<UINT>(z.hoehe);
        td.MipLevels = 1;
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(d->CreateTexture2D(&td, nullptr, &g.gammaTex)) || FAILED(::bhed::render::sichtAnlegen(d, g.gammaTex, nullptr, &g.gammaSrv))) {
            gammaLoesen();
            return;
        }
        g.gammaBreite = z.breite;
        g.gammaHoehe = z.hoehe;
    }
    // qglCopyTexImage2D( GL_TEXTURE_RECTANGLE_ARB, ... ) aus dem Bildpuffer (tr.sceneImage): mit Mehrfachabtastung das aufgeloeste
    // Bild - danach hat jede Probe eines Bildpunkts denselben Wert, wie im Spiel nach dem Vollbild-Viereck
    ::bhed::render::zielSetzen(c, 0, nullptr, nullptr);
    if (z.msaa > 1) {
        ::bhed::render::aufloesen(c, g.gammaTex, 0, z.tex, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    } else {
        ::bhed::render::kopieren(c, g.gammaTex, z.tex);
    }
    ::bhed::render::zielSetzen(c, 1, &z.rtv, z.dsv);
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(z.breite);
    vp.Height = static_cast<float>(z.hoehe);
    vp.MaxDepth = 1.0F;
    c->RSSetViewports(1, &vp);
    const float faktor[4] = {0, 0, 0, 0};
    c->OMSetBlendState(g.blendGamma, faktor, 0xFFFFFFFFU);
    c->OMSetDepthStencilState(tiefenZustand(TiefenTest::Aus, false), 0);
    c->RSSetState(g.rs3[z.msaa > 1 ? 2 : 0]);
    c->IASetInputLayout(nullptr);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(g.vsU, nullptr, 0);
    c->GSSetShader(nullptr, nullptr, 0);
    c->PSSetShader(g.psGamma, nullptr, 0);
    c->PSSetShaderResources(0, 1, &g.gammaSrv);
    c->Draw(3, 0);
    ID3D11ShaderResourceView* nichts = nullptr;
    c->PSSetShaderResources(0, 1, &nichts);
    g.gammaZiel = g.aktiv;
}

void* spielGammaVorher(int kennung) {
    return (kennung >= 0 && g.gammaZiel == kennung && g.stand == render::texturStand()) ? g.gammaSrv : nullptr;
}

void ohneMischen(void* dl) {
    // Ein Mischzustand ohne Mischen, bis ImDrawCallback_ResetRenderState - gehoert zur Zeichenschicht der Oberflaeche
    // (Direct3D 11 oder 12, backend_win32.cpp).
    render::zeichneOhneMischen(static_cast<ImDrawList*>(dl));
}

namespace {
// BHED_KARTE_MIPS=spiel|treiber geht der Einstellung vor (Selbsttests und Vergleichsbilder).
int mipsAusUmgebung() {
    static const int wahl = [] {
        const char* v = std::getenv("BHED_KARTE_MIPS");
        if (v == nullptr) { return -1; }
        return std::strcmp(v, "spiel") == 0 ? 1 : std::strcmp(v, "treiber") == 0 ? 0 : -1;
    }();
    return wahl;
}
bool g_mipsWieSpiel = true;   // rc612: ab Werk wie das Spiel (karte_gpu.h)
}  // namespace

void mipsWieSpiel(bool an) { g_mipsWieSpiel = an; }
bool mipsWieSpiel() { return mipsAusUmgebung() >= 0 ? mipsAusUmgebung() == 1 : g_mipsWieSpiel; }

void* bildAnlegen(const unsigned char* rgba, int breite, int hoehe, int mipStufe) {
    if (!bereit() || rgba == nullptr || breite <= 0 || hoehe <= 0) { return nullptr; }
    ID3D11Device* d = geraet();
    if (mipsWieSpiel()) {
        // Alle Stufen wie das Spiel (R_MipMap: je vier Nachbarn zu einem, ungerade Kanten runden ab), fertig hochgeladen.
        TextureSet::Tex t;
        t.width = breite;
        t.height = hoehe;
        t.rgba.schreiben().assign(rgba, rgba + static_cast<std::size_t>(breite) * static_cast<std::size_t>(hoehe) * 4U);
        t.buildMips();
        std::vector<const unsigned char*> px{t.rgba.data()};
        std::vector<int> br{breite};
        std::vector<int> ho{hoehe};
        for (const TextureSet::Tex::Mip& m : t.mips) {
            px.push_back(m.rgba.data());
            br.push_back(m.width);
            ho.push_back(m.height);
        }
        return bildAnlegenStufen(px.data(), br.data(), ho.data(), static_cast<int>(px.size()), mipStufe);
    }
    // GL_GENERATE_MIPMAP: alle Stufen aus der ersten
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(breite);
    td.Height = static_cast<UINT>(hoehe);
    td.MipLevels = 0;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    td.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(d->CreateTexture2D(&td, nullptr, &tex))) { return nullptr; }
    ::bhed::render::hochladen(kontext(), tex, 0, nullptr, rgba, static_cast<UINT>(breite) * 4U, 0);
    ID3D11ShaderResourceView* voll = nullptr;   // fuer GenerateMips alle Stufen
    ::bhed::render::sichtAnlegen(d, tex, nullptr, &voll);
    if (voll != nullptr) { kontext()->GenerateMips(voll); }
    const int basis = karte::mipBasis(mipStufe, breite, hoehe);
    if (basis <= 0 || voll == nullptr) {
        tex->Release();
        return voll;
    }
    voll->Release();
    D3D11_SHADER_RESOURCE_VIEW_DESC sv{};   // GL_TEXTURE_BASE_LEVEL
    sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    sv.Texture2D.MostDetailedMip = static_cast<UINT>(basis);
    sv.Texture2D.MipLevels = static_cast<UINT>(-1);
    ID3D11ShaderResourceView* srv = nullptr;
    ::bhed::render::sichtAnlegen(d, tex, &sv, &srv);
    tex->Release();
    return srv;
}

// TEMPO6: der Teil von bildAnlegen mit mipsWieSpiel, der die fertigen Stufen hochlaedt (das Bildlager rechnet sie im Arbeitsfaden)
void* bildAnlegenStufen(const unsigned char* const* stufen, const int* breiten, const int* hoehen, int anzahl, int mipStufe) {
    if (!bereit() || stufen == nullptr || anzahl <= 0 || breiten[0] <= 0 || hoehen[0] <= 0) { return nullptr; }
    ID3D11Device* d = geraet();
    const int breite = breiten[0];
    const int hoehe = hoehen[0];
    {
        std::vector<D3D11_SUBRESOURCE_DATA> daten(static_cast<std::size_t>(anzahl));
        for (std::size_t i = 0; i < daten.size(); ++i) {
            daten[i].pSysMem = stufen[i];
            daten[i].SysMemPitch = static_cast<UINT>(breiten[i]) * 4U;
        }
        D3D11_TEXTURE2D_DESC td{};
        td.Width = static_cast<UINT>(breite);
        td.Height = static_cast<UINT>(hoehe);
        td.MipLevels = static_cast<UINT>(daten.size());
        td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_IMMUTABLE;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        ID3D11Texture2D* tex = nullptr;
        if (FAILED(d->CreateTexture2D(&td, daten.data(), &tex))) { return nullptr; }
        const int basis = karte::mipBasis(mipStufe, breite, hoehe);
        D3D11_SHADER_RESOURCE_VIEW_DESC sv{};   // GL_TEXTURE_BASE_LEVEL
        sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        sv.Texture2D.MostDetailedMip = static_cast<UINT>(std::max(0, basis));
        sv.Texture2D.MipLevels = static_cast<UINT>(-1);
        ID3D11ShaderResourceView* srv = nullptr;
        ::bhed::render::sichtAnlegen(d, tex, basis > 0 ? &sv : nullptr, &srv);
        tex->Release();
        return srv;
    }
}

const void* bildRessource(void* bild) {
    if (bild == nullptr) { return nullptr; }
    ID3D11Resource* res = nullptr;
    static_cast<ID3D11ShaderResourceView*>(bild)->GetResource(&res);
    if (res != nullptr) { res->Release(); }
    return res;
}

void* bildStufenAnlegen(const unsigned char* const* stufen, const int* breiten, const int* hoehen, int anzahl) {
    if (!bereit() || stufen == nullptr || anzahl <= 0 || breiten[0] <= 0 || hoehen[0] <= 0) { return nullptr; }
    // MR8 Punkt 2: dieselben Stufen wie die Vorschau (stufenWieUpload32) - eine Textur fuer beide (gpu::stufenBildGeteilt)
    return gpu::stufenBildGeteilt(stufen, breiten, hoehen, anzahl);
}

void abtasterSetzen(int modus, bool anisotropie) {
    if (!bereit()) { return; }
    D3D11_SAMPLER_DESC sd{};
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MaxAnisotropy = 1;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    switch (modus) {
    case 0: sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT; sd.MaxLOD = 0; break;           // GL_NEAREST
    case 1: sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT; break;                          // GL_NEAREST_MIPMAP_NEAREST
    case 2: sd.Filter = D3D11_FILTER_MIN_MAG_POINT_MIP_LINEAR; break;                   // GL_NEAREST_MIPMAP_LINEAR
    case 3: sd.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT; sd.MaxLOD = 0; break;    // GL_LINEAR
    case 4: sd.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT; break;                   // GL_LINEAR_MIPMAP_NEAREST
    default: sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; break;                        // GL_LINEAR_MIPMAP_LINEAR
    }
    if (anisotropie && modus == 5) {   // GL_TEXTURE_MAX_ANISOTROPY_EXT = maxAniso (D3D11: nur mit Trilinear)
        sd.Filter = D3D11_FILTER_ANISOTROPIC;
        sd.MaxAnisotropy = 16;
    }
    ID3D11SamplerState* neu = nullptr;
    if (SUCCEEDED(geraet()->CreateSamplerState(&sd, &neu)) && neu != nullptr) {
        if (g.abtaster != nullptr) { g.abtaster->Release(); }
        g.abtaster = neu;
    }
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;   // MR9 Punkt 4
    ID3D11SamplerState* klemm = nullptr;
    if (SUCCEEDED(geraet()->CreateSamplerState(&sd, &klemm)) && klemm != nullptr) {
        if (g.abtasterKlemm != nullptr) { g.abtasterKlemm->Release(); }
        g.abtasterKlemm = klemm;
    }
}

void* wuerfelAnlegen(const unsigned char* const seiten[6], int groesse) {
    if (!bereit() || groesse <= 0) { return nullptr; }
    ID3D11Device* d = geraet();
    D3D11_TEXTURE2D_DESC td{};
    td.Width = static_cast<UINT>(groesse);
    td.Height = static_cast<UINT>(groesse);
    td.MipLevels = 1;   // GL_TEXTURE_MAX_LEVEL 0
    td.ArraySize = 6;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    td.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;
    D3D11_SUBRESOURCE_DATA sd[6]{};
    for (int i = 0; i < 6; ++i) {
        sd[i].pSysMem = seiten[i];
        sd[i].SysMemPitch = static_cast<UINT>(groesse) * 4U;
    }
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(d->CreateTexture2D(&td, sd, &tex))) { return nullptr; }
    ID3D11ShaderResourceView* srv = nullptr;
    ::bhed::render::sichtAnlegen(d, tex, nullptr, &srv);
    tex->Release();
    return srv;
}

void bildFreigeben(void* bild) {
    if (bild != nullptr) { g_spaeter.emplace_back(static_cast<ID3D11ShaderResourceView*>(bild), ImGui::GetFrameCount()); }
}

void aufraeumen() {
    const int jetzt = ImGui::GetFrameCount();
    const auto ende = std::remove_if(g_spaeter.begin(), g_spaeter.end(), [jetzt](const auto& s) {
        if (s.second >= jetzt) { return false; }
        s.first->Release();
        return true;
    });
    g_spaeter.erase(ende, g_spaeter.end());
}

unsigned geraetStand() { return render::texturStand(); }

int abtastungen(int kennung) {
    const auto it = g.ziele.find(kennung);
    return it == g.ziele.end() ? 0 : it->second.msaa;
}

bool pixel(int kennung, int x, int y, unsigned char rgba[4]) {
    const auto it = g.ziele.find(kennung);
    if (it == g.ziele.end() || g.stand != render::texturStand() || it->second.aufgeloest == nullptr) { return false; }
    const Ziel& z = it->second;
    if (x < 0 || y < 0 || x >= z.breite || y >= z.hoehe) { return false; }
    D3D11_TEXTURE2D_DESC td{};
    td.Width = 1;
    td.Height = 1;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_STAGING;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(geraet()->CreateTexture2D(&td, nullptr, &tex))) { return false; }
    const D3D11_BOX box{static_cast<UINT>(x), static_cast<UINT>(y), 0, static_cast<UINT>(x) + 1, static_cast<UINT>(y) + 1, 1};
    ::bhed::render::kopierenBereich(kontext(), tex, 0, 0, 0, 0, z.aufgeloest, 0, &box);
    D3D11_MAPPED_SUBRESOURCE m{};
    const bool ok = SUCCEEDED(kontext()->Map(tex, 0, D3D11_MAP_READ, 0, &m));
    if (ok) {
        std::memcpy(rgba, m.pData, 4);
        kontext()->Unmap(tex, 0);
    }
    tex->Release();
    return ok;
}

// Stufe 9c: das ganze aufgeloeste Renderziel (RGBA, zeilenweise von oben) fuer die Lichtmessung
bool bildLesen(int kennung, std::vector<unsigned char>& rgba, int& breite, int& hoehe) {
    const auto it = g.ziele.find(kennung);
    if (it == g.ziele.end() || g.stand != render::texturStand() || it->second.aufgeloest == nullptr) { return false; }
    const Ziel& z = it->second;
    D3D11_TEXTURE2D_DESC td{};
    z.aufgeloest->GetDesc(&td);
    td.BindFlags = 0;
    td.MiscFlags = 0;
    td.Usage = D3D11_USAGE_STAGING;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if (td.Format != DXGI_FORMAT_R8G8B8A8_UNORM) { return false; }
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(geraet()->CreateTexture2D(&td, nullptr, &tex))) { return false; }
    ::bhed::render::kopieren(kontext(), tex, z.aufgeloest);
    D3D11_MAPPED_SUBRESOURCE m{};
    const bool ok = SUCCEEDED(kontext()->Map(tex, 0, D3D11_MAP_READ, 0, &m));
    if (ok) {
        breite = static_cast<int>(td.Width);
        hoehe = static_cast<int>(td.Height);
        rgba.resize(static_cast<std::size_t>(breite) * static_cast<std::size_t>(hoehe) * 4U);
        for (int y = 0; y < hoehe; ++y) {
            std::memcpy(rgba.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(breite) * 4U,
                        static_cast<const unsigned char*>(m.pData) + static_cast<std::size_t>(y) * m.RowPitch, static_cast<std::size_t>(breite) * 4U);
        }
        kontext()->Unmap(tex, 0);
    }
    tex->Release();
    return ok;
}

bool texturLesen(void* srv, int stufe, std::vector<unsigned char>& rgba, int& breite, int& hoehe, int& stufen) {
    if (!bereit() || srv == nullptr || stufe < 0) { return false; }
    ID3D11Resource* res = nullptr;
    static_cast<ID3D11ShaderResourceView*>(srv)->GetResource(&res);
    ID3D11Texture2D* quelle = nullptr;
    if (res == nullptr || FAILED(res->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&quelle))) || quelle == nullptr) {
        if (res != nullptr) { res->Release(); }
        return false;
    }
    res->Release();
    D3D11_TEXTURE2D_DESC td{};
    quelle->GetDesc(&td);
    stufen = static_cast<int>(td.MipLevels);
    if (td.Format != DXGI_FORMAT_R8G8B8A8_UNORM || stufe >= stufen || td.ArraySize != 1U) {
        quelle->Release();
        return false;
    }
    td.Width = std::max(1U, td.Width >> static_cast<UINT>(stufe));
    td.Height = std::max(1U, td.Height >> static_cast<UINT>(stufe));
    td.MipLevels = 1;
    td.BindFlags = 0;
    td.MiscFlags = 0;
    td.Usage = D3D11_USAGE_STAGING;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* tex = nullptr;
    if (FAILED(geraet()->CreateTexture2D(&td, nullptr, &tex)) || tex == nullptr) {
        quelle->Release();
        return false;
    }
    kontext()->CopySubresourceRegion(tex, 0, 0, 0, 0, quelle, static_cast<UINT>(stufe), nullptr);
    quelle->Release();
    D3D11_MAPPED_SUBRESOURCE m{};
    const bool ok = SUCCEEDED(kontext()->Map(tex, 0, D3D11_MAP_READ, 0, &m));
    if (ok) {
        breite = static_cast<int>(td.Width);
        hoehe = static_cast<int>(td.Height);
        rgba.resize(static_cast<std::size_t>(breite) * static_cast<std::size_t>(hoehe) * 4U);
        for (int y = 0; y < hoehe; ++y) {
            std::memcpy(rgba.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(breite) * 4U,
                        static_cast<const unsigned char*>(m.pData) + static_cast<std::size_t>(y) * m.RowPitch, static_cast<std::size_t>(breite) * 4U);
        }
        kontext()->Unmap(tex, 0);
    }
    tex->Release();
    return ok;
}

}  // namespace bhed::gui::kartegpu
