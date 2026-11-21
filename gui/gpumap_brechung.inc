// gpumap_brechung.inc - KAMPF a3b (21.11.2026): die Brechung des Machtstosses wie im Spiel (eingebunden in gpumap_win32.cpp nach
// zeichneKlingen, im Namensraum bhed::gpu).
//
// OpenJK zeichnet bei cg_renderToTextureFX "1" (Vorgabe, cg_main.cpp:358) solange ps.powerups[PW_FORCE_PUSH] laeuft die Halbkugel
// models/weaphits/testboom.md3 mit dem Shader effects/refraction (CG_ForcePushRefraction, cg_players.cpp:4040-4157). Der Renderer
// zeichnet Entities mit RF_DISTORTION zuletzt (RB_RenderDrawSurfList, tr_backend.cpp:700-725 OpenJK) und kopiert davor je Entity
// einen rad x rad grossen Ausschnitt des bisherigen Bildes um den Bildpunkt ihres Ursprungs nach tr.screenImage
// (qglCopyTexImage2D, :891-925); jede Stufe des Shaders bindet dann tr.screenImage statt ihres Bildes und zeichnet beidseitig
// (tr_shade.cpp:1988-1995). RF_ALPHA_FADE mit Alpha unter 255 mischt GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA mit dem Alpha der Entity
// (tr_shade.cpp:1906-1913), die Stufe schreibt keine Tiefe. Der Bildpuffer des Spiels hat kein Alpha (sdl_window.cpp setzt
// SDL_GL_ALPHA_SIZE nicht): die Kopie traegt Alpha 1, das Alpha kommt allein aus der Entity.
//
// Hier dasselbe mit den Befehlen der ID3D11-Schnittstelle (unter Direct3D 12 fuehrt sie der Abgeber aus): CopySubresourceRegion aus
// dem Ziel - mit Mehrfachabtastung aus dem aufgeloesten Bild, wie glCopyTexImage aus dem Bildpuffer -, dann die Dreiecke im
// Eckenformat der Klingen. Ecken, Texturkoordinaten (tcMod rotate/turb) und den Ausschnitt rechnet der Aufrufer
// (gui/app_macht.cpp, machtBrechungenBei).
// tr.screenImage ist EINE Textur, die jede Kopie neu anlegt (rad x rad); gelingt eine Kopie nicht (Ursprung hinter der Kamera),
// zeichnet die Entity mit dem, was zuletzt kopiert wurde - auch aus einem frueheren Bild. Deshalb je Groesse eine Textur, und die
// zuletzt beschriebene bleibt die gebundene. Abgetastet wie R_CreateImage("*screen", ..., GL_REPEAT) ohne Mipmaps (tr_image.cpp:1330):
// GL_LINEAR, wiederholt, ohne Anisotropie (Upload32 gibt Bildern ohne Mipmaps keine).

namespace {

ID3D11Texture2D* g_brechTex[4] = {};
ID3D11ShaderResourceView* g_brechSrv[4] = {};
int g_brechZuletzt = -1;   // die zuletzt beschriebene Groesse (tr.screenImage)
ID3D11PixelShader* g_brechPs = nullptr;
bool g_brechVersucht = false;
ID3D11SamplerState* g_brechSampler = nullptr;
ID3D11Buffer* g_brechVb = nullptr;
std::size_t g_brechVbEcken = 0;
int g_brechKopien = 0;
int g_brechAufrufe = 0;

// 256, 128, 64, 32 -> 0..3; andere Groessen gibt CG_ForcePushRefraction nicht
int brechStufe(int rad) {
    switch (rad) {
    case 256: return 0;
    case 128: return 1;
    case 64: return 2;
    case 32: return 3;
    default: return -1;
    }
}

bool brechAnlegen(ID3D11Device* d, std::string* fehler) {
    if (g_brechPs != nullptr && g_brechSampler != nullptr) { return true; }
    if (g_brechVersucht) {
        if (fehler != nullptr) { *fehler = "Brechung: Shader nicht uebersetzbar"; }
        return false;
    }
    g_brechVersucht = true;
    ID3DBlob* ps = uebersetze(brechungPixelShaderHlsl(), "ps_4_0", "brechung", fehler);
    if (ps == nullptr) { return false; }
    d->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &g_brechPs);
    ps->Release();
    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MaxAnisotropy = 1;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    d->CreateSamplerState(&sd, &g_brechSampler);
    return g_brechPs != nullptr && g_brechSampler != nullptr;
}

bool brechTextur(ID3D11Device* d, int stufe) {
    if (g_brechTex[stufe] != nullptr) { return true; }
    D3D11_TEXTURE2D_DESC td{};
    td.Width = 256U >> static_cast<unsigned>(stufe);
    td.Height = td.Width;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;   // wie das Ziel; GL_RGBA16 haelt dieselben 8-Bit-Werte
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(d->CreateTexture2D(&td, nullptr, &g_brechTex[stufe]))) { return false; }
    if (FAILED(::bhed::render::sichtAnlegen(d, g_brechTex[stufe], nullptr, &g_brechSrv[stufe]))) {
        g_brechTex[stufe]->Release();
        g_brechTex[stufe] = nullptr;
        return false;
    }
    return true;
}

void gibBrechungFrei() {
    for (int i = 0; i < 4; ++i) {
        if (g_brechSrv[i] != nullptr) { g_brechSrv[i]->Release(); g_brechSrv[i] = nullptr; }
        if (g_brechTex[i] != nullptr) { g_brechTex[i]->Release(); g_brechTex[i] = nullptr; }
    }
    if (g_brechPs != nullptr) { g_brechPs->Release(); g_brechPs = nullptr; }
    if (g_brechSampler != nullptr) { g_brechSampler->Release(); g_brechSampler = nullptr; }
    if (g_brechVb != nullptr) { g_brechVb->Release(); g_brechVb = nullptr; }
    g_brechVbEcken = 0;
    g_brechVersucht = false;
    g_brechZuletzt = -1;
}

}  // namespace

int zeichneBrechung(const std::vector<BrechungsKugel>& kugeln, const float* viewProj, std::string* fehler) {
    g_brechKopien = 0;
    g_brechAufrufe = 0;
    if (kugeln.empty()) { return 0; }
    ID3D11Device* d = dev();
    ID3D11DeviceContext* c = ctx();
    if (d == nullptr || c == nullptr || viewProj == nullptr || g_zielRtv == nullptr || g_zielTex == nullptr || g_tiefeDsv == nullptr ||
        g_cbBild == nullptr || g_menueZielAktiv) {
        if (fehler != nullptr) { *fehler = "Brechung: kein Ziel"; }
        return 0;
    }
    setzeSchritt("Brechung");
    ShaderPaar* sp = holeKlingeShader(fehler);
    if (sp == nullptr || !brechAnlegen(d, fehler)) { return 0; }
    std::size_t alle = 0;
    for (const BrechungsKugel& k : kugeln) { alle += k.ecken.size() / 5U; }
    if (alle == 0) { return 0; }
    std::vector<KlingenEcke> ecken;
    ecken.reserve(alle);
    for (const BrechungsKugel& k : kugeln) {
        for (std::size_t i = 0; i + 4 < k.ecken.size(); i += 5) {
            KlingenEcke e{};
            for (int a = 0; a < 3; ++a) { e.pos[a] = k.ecken[i + static_cast<std::size_t>(a)]; }
            e.uv[0] = k.ecken[i + 3];
            e.uv[1] = k.ecken[i + 4];
            for (int a = 0; a < 4; ++a) { e.farbe[a] = k.farbe[a]; }
            ecken.push_back(e);
        }
    }
    if (g_brechVb == nullptr || g_brechVbEcken < ecken.size()) {
        if (g_brechVb != nullptr) { g_brechVb->Release(); g_brechVb = nullptr; }
        D3D11_BUFFER_DESC bd{};
        g_brechVbEcken = std::max<std::size_t>(ecken.size() * 2U, 384U);
        bd.ByteWidth = static_cast<UINT>(g_brechVbEcken * sizeof(KlingenEcke));
        bd.Usage = D3D11_USAGE_DYNAMIC;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(d->CreateBuffer(&bd, nullptr, &g_brechVb))) {
            g_brechVbEcken = 0;
            if (fehler != nullptr) { *fehler = "Brechung: Eckenpuffer nicht anlegbar"; }
            return 0;
        }
    }
    {
        D3D11_MAPPED_SUBRESOURCE m{};
        if (FAILED(c->Map(g_brechVb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { return 0; }
        std::memcpy(m.pData, ecken.data(), ecken.size() * sizeof(KlingenEcke));
        c->Unmap(g_brechVb, 0);
    }
    std::memcpy(g_bildDaten, viewProj, 16U * sizeof(float));
    {
        D3D11_MAPPED_SUBRESOURCE mb{};
        if (SUCCEEDED(c->Map(g_cbBild, 0, D3D11_MAP_WRITE_DISCARD, 0, &mb))) {
            std::memcpy(mb.pData, g_bildDaten, sizeof(g_bildDaten));
            c->Unmap(g_cbBild, 0);
        }
    }
    D3D11_VIEWPORT vp{};
    vp.Width = static_cast<float>(g_zielW);
    vp.Height = static_cast<float>(g_zielH);
    vp.MaxDepth = 1.0F;
    const UINT schritt = sizeof(KlingenEcke);
    const UINT versatz = 0;
    int n = 0;
    UINT start = 0;
    for (const BrechungsKugel& k : kugeln) {
        const UINT zahl = static_cast<UINT>(k.ecken.size() / 5U);
        const int stufe = brechStufe(k.rad);
        // Die Kopie (tr_backend.cpp:891-925): nur wenn R_WorldCoordToScreenCoord den Ort fand und der Ausschnitt im Bild liegt.
        if (k.kopieren && stufe >= 0 && k.x >= 0 && k.y >= 0 && k.x + k.rad <= g_zielW && k.y + k.rad <= g_zielH && brechTextur(d, stufe)) {
            ID3D11Texture2D* quelle = g_zielTex;
            if (g_zielProben > 1) {
                zielAufloesen();
                quelle = g_zielAufTex;
            }
            if (quelle != nullptr) {
                const D3D11_BOX kasten{static_cast<UINT>(k.x), static_cast<UINT>(k.y), 0U, static_cast<UINT>(k.x + k.rad),
                                       static_cast<UINT>(k.y + k.rad), 1U};
                ::bhed::render::kopierenBereich(c, g_brechTex[stufe], 0, 0, 0, 0, quelle, 0, &kasten);
                g_brechZuletzt = stufe;
                ++g_brechKopien;
            }
        }
        if (g_brechZuletzt >= 0 && zahl > 0) {
            ::bhed::render::zielSetzen(c, 1, &g_zielRtv, g_tiefeDsv);
            g_zielVeraendert = true;
            c->RSSetViewports(1, &vp);
            c->IASetVertexBuffers(0, 1, &g_brechVb, &schritt, &versatz);
            c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            c->IASetInputLayout(sp->layout);
            c->VSSetShader(sp->vs, nullptr, 0);
            c->PSSetShader(g_brechPs, nullptr, 0);
            c->VSSetConstantBuffers(0, 1, &g_cbBild);
            c->PSSetSamplers(0, 1, &g_brechSampler);
            ID3D11BlendState* bs = holeBlend(Blend::AlphaBlend);
            if (bs != nullptr) {
                const float faktor[4] = {0.0F, 0.0F, 0.0F, 0.0F};
                c->OMSetBlendState(bs, faktor, 0xFFFFFFFFU);
            }
            PipelineState p;
            p.blend = Blend::AlphaBlend;
            p.depthWrite = false;
            ID3D11DepthStencilState* ds = holeTiefe(p);
            if (ds != nullptr) { c->OMSetDepthStencilState(ds, 0); }
            ID3D11RasterizerState* rs = holeRaster(kCullNone);
            if (rs != nullptr) { c->RSSetState(rs); }
            c->PSSetShaderResources(0, 1, &g_brechSrv[g_brechZuletzt]);
            c->Draw(zahl, start);
            ++g_brechAufrufe;
            ++n;
        }
        start += zahl;
    }
    ID3D11ShaderResourceView* nichts = nullptr;
    c->PSSetShaderResources(0, 1, &nichts);
    return n;
}

void brechungZahlen(int& kopien, int& aufrufe) {
    kopien = g_brechKopien;
    aufrufe = g_brechAufrufe;
}
