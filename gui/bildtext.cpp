// bildtext.cpp - der Text eines fertigen Bilds aus den Zeichenlisten von ImGui (siehe bildtext.h, REST613)
//
// Herkunft: eigener Code (siehe bildtext.h).
#include "bildtext.h"

#include "imgui.h"
#include "imgui_internal.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>

namespace bildtext {
namespace {

struct Glyphe {
    const ImFontGlyph* g = nullptr;
    float groesse = 0.0F;   // ImFontBaked::Size: die Schriftgroesse in Bildpunkten, in der ImGui die Glyphe zeichnet
};

std::uint64_t schluessel(float u, float v) {
    std::uint32_t a = 0;
    std::uint32_t b = 0;
    std::memcpy(&a, &u, sizeof a);
    std::memcpy(&b, &v, sizeof b);
    return (static_cast<std::uint64_t>(a) << 32U) | b;
}

void utf8(std::string& s, unsigned int c) {
    if (c < 0x80U) {
        s += static_cast<char>(c);
    } else if (c < 0x800U) {
        s += static_cast<char>(0xC0U | (c >> 6U));
        s += static_cast<char>(0x80U | (c & 0x3FU));
    } else if (c < 0x10000U) {
        s += static_cast<char>(0xE0U | (c >> 12U));
        s += static_cast<char>(0x80U | ((c >> 6U) & 0x3FU));
        s += static_cast<char>(0x80U | (c & 0x3FU));
    } else {
        s += static_cast<char>(0xF0U | (c >> 18U));
        s += static_cast<char>(0x80U | ((c >> 12U) & 0x3FU));
        s += static_cast<char>(0x80U | ((c >> 6U) & 0x3FU));
        s += static_cast<char>(0x80U | (c & 0x3FU));
    }
}

}  // namespace

std::vector<Zeichen> lesen(bool nurHaupt) {
    std::vector<Zeichen> aus;
    const ImFontAtlas* atlas = ImGui::GetIO().Fonts;
    if (atlas == nullptr || atlas->Builder == nullptr) { return aus; }
    // Alle gebackenen Groessen aller Schriften liegen im selben Atlas; ein Rechteck gehoert genau einer Glyphe.
    std::unordered_map<std::uint64_t, Glyphe> glyphen;
    const ImStableVector<ImFontBaked, 32>& vorrat = atlas->Builder->BakedPool;
    for (int i = 0; i < vorrat.Size; ++i) {
        const ImFontBaked& b = vorrat[i];
        for (const ImFontGlyph& g : b.Glyphs) {
            if (g.Visible != 0U && g.U1 > g.U0 && g.V1 > g.V0) { glyphen[schluessel(g.U0, g.V0)] = Glyphe{&g, b.Size}; }
        }
    }
    if (glyphen.empty()) { return aus; }
    for (const ImGuiViewport* vp : ImGui::GetPlatformIO().Viewports) {
        if (nurHaupt && vp != ImGui::GetMainViewport()) { continue; }
        const ImDrawData* d = vp->DrawData;
        if (d == nullptr || !d->Valid) { continue; }
        for (const ImDrawList* l : d->CmdLists) {
            const ImVector<ImDrawVert>& v = l->VtxBuffer;
            bool erste = true;
            for (int i = 0; i + 3 < v.Size;) {
                const auto it = glyphen.find(schluessel(v[i].uv.x, v[i].uv.y));
                const ImFontGlyph* g = it != glyphen.end() ? it->second.g : nullptr;
                if (g == nullptr || v[i + 1].uv.x != g->U1 || v[i + 1].uv.y != g->V0 || v[i + 2].uv.x != g->U1 || v[i + 2].uv.y != g->V1 ||
                    v[i + 3].uv.x != g->U0 || v[i + 3].uv.y != g->V1) {
                    ++i;
                    continue;
                }
                Zeichen z;
                z.code = g->Codepoint;
                z.x0 = v[i].pos.x;
                z.y0 = v[i].pos.y;
                z.x1 = v[i + 2].pos.x;
                z.y1 = v[i + 2].pos.y;
                z.groesse = std::max(it->second.groesse, 1.0F);
                z.versatz = g->X0;
                z.vorschub = g->AdvanceX;
                z.neueListe = erste;
                erste = false;
                aus.push_back(z);
                i += 4;
            }
        }
    }
    return aus;
}

std::string text(const std::vector<Zeichen>& z, float x0, float y0, float x1, float y1) {
    std::string t;
    const Zeichen* vorher = nullptr;
    for (const Zeichen& c : z) {
        const float mx = (c.x0 + c.x1) * 0.5F;
        const float my = (c.y0 + c.y1) * 0.5F;
        if (mx < x0 || mx > x1 || my < y0 || my > y1) {
            continue;
        }
        if (vorher != nullptr) {
            // Wo die Glyphe ohne Luecke stuende: der Stift der vorigen plus ihr Vorschub (ImFont::RenderText: x + X0, dann
            // x += AdvanceX; die Masse des gebackenen Glyphen gelten in der Groesse, in der er gezeichnet wird).
            const float erwartet = vorher->x0 - vorher->versatz + vorher->vorschub + c.versatz;
            // Die Oberkanten einer Zeile liegen weniger als eine Schriftgroesse auseinander (Unterstrich gegen T); eine neue Zeile
            // beginnt mit einer neuen Zeichenliste, weiter links oder eine Zeile tiefer. Ein Zehntel Schriftgroesse mehr ist ein
            // Leerzeichen.
            if (c.neueListe || c.x0 < vorher->x0 || std::fabs(c.y0 - vorher->y0) > c.groesse) {
                t += '\n';
            } else if (c.x0 - erwartet > c.groesse * 0.1F) {
                t += ' ';
            }
        }
        utf8(t, c.code);
        vorher = &c;
    }
    return t;
}

}  // namespace bildtext
