// app_karte_cam.cpp - Karten-Editor: die 3D-Kamera (CamWnd).
//
// Portiert aus NetRadiant-Custom 20260114: radiant/camwindow.cpp (CamWnd:
// Cam_Draw, die Darstellungsarten, Freelook mit FreezePointer, Rechtsklick-
// Uhr und Kontextmenue-Versuch, Mausrad, Camera_keyMove, die KeyEvents und
// diskreten Befehle, CameraFocusOnSelected, CenterView, Up/DownFloor, Cubic
// Clip, CameraModeNext/Prev, CameraSpeedInc/Dec, ShowStats, ShowWorkzone3d,
// ShowSize3d, das Fadenkreuz im Freelook, CamDrawSize), radiant/renderstate.cpp
// (die Zustaende $CAM_HIGHLIGHT, $CAM_OVERLAY, $CAM_WIRE, $CAM_WORKZONE und
// die aus Shadern: qer_trans, qer_alphafunc, cull, skyparms; die
// Sortierung), radiant/textures.cpp (LoadTextureRGBA: Durchschnittsfarbe,
// Mipmaps, anisotrop; die Skybox als Wuerfel), radiant/texmanip.cpp
// (R_ResampleTexture), plugins/shaders/shaders.cpp (notex.png /
// shadernotex.png), libs/gtkutil/cursor.h (FreezePointer),
// libs/gtkutil/accelerator.cpp (PressedKeys) und
// plugins/entity/namedentity.h (Namen in 3D bis 512 Einheiten).
// Die Rechnung steht in bhed/karte/kamera.h und kameraszene.h.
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
#include "karteneditor.h"

#include "app_internal.h"
#include "karte_tempo6.h"   // TEMPO6: Schalter und Zaehler (Bildlager)
#include "karte_tempo7.h"   // TEMPO7: Schalter und Zaehler (Bildlager: Zeitbudget beim Anlegen)
#include "bhed/efxvorrat.h"   // EFXGRENZE Teil 4 (app_karte_echtfx.inc)
#include "bhed/grasflaechen.h"
#include "bhed/himmelbox.h"
#include "bhed/karte/bewegung.h"
#include "bhed/karte/echtlicht.h"
#include "bhed/image.h"
#include "bhed/dxt.h"
#include "bhed/karte/kameraszene.h"
#include "bhed/karte/manipulator.h"
#include "bhed/karte/modell.h"
#include "bhed/karte/patch.h"
#include "bhed/karte/pinsel.h"
#include "bhed/karte/spielkollision.h"
#include "bhed/saberspuren.h"
#include "bhed/shaderscript.h"
#include "karte_echtlicht.h"
#include "gpumap.h"
#include "karte_gpu.h"
#include "platform.h"
#include "tastatur.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <unordered_map>

namespace bhed::gui::karteneditor {

namespace {

// NEBEL2 Punkt C: adjustColorsForFog (bhed::nebelAnpassung) aus den Mischfaktoren der Stufe (Codes wie ShaderSkript::mischQuelle:
// 1 ONE, 2 ZERO, 3 SRC_ALPHA, 4 ONE_MINUS_SRC_ALPHA, 5 DST_COLOR, 6 ONE_MINUS_DST_COLOR, 7 SRC_COLOR, 8 ONE_MINUS_SRC_COLOR,
// 9 DST_ALPHA, 10 ONE_MINUS_DST_ALPHA; 0 deckend). Ergebnis wie kartegpu::Zustand3::nebelAnpassung.
BlendFactor mischFaktor(int c) {
    switch (c) {
        case 2: return BlendFactor::Zero;
        case 3: return BlendFactor::SrcAlpha;
        case 4: return BlendFactor::OneMinusSrcAlpha;
        case 5: return BlendFactor::DstColor;
        case 6: return BlendFactor::OneMinusDstColor;
        case 7: return BlendFactor::SrcColor;
        case 8: return BlendFactor::OneMinusSrcColor;
        case 9: return BlendFactor::DstAlpha;
        case 10: return BlendFactor::OneMinusDstAlpha;
        default: return BlendFactor::One;
    }
}
int nebelAnpassungCode(int quelle, int ziel, bool ersteGemischt) {
    if (quelle == 0) { return 0; }
    return static_cast<int>(nebelAnpassung(mischFaktor(quelle), mischFaktor(ziel), ersteGemischt));
}
// NEBEL3 Punkt 4: die Farbe des GL-Nebels einer weiteren Stufe im globalen Nebel mit r_drawfog 2 (mGLFogColorOverride aus
// FinishShader, tr_shader.cpp:3184-3229 OpenJK - bhed::glNebelFarbe) als Zahl fuer kartegpu::Zustand3::glNebelStufe: 1 die
// Farbe des Nebels, 2 schwarz, 3 weiss. stufe: die Nummer der Stufe im Shader (hinter der Grundstufe ab 1). Die weiteren
// Stufen des Echtzeit-Lichts sind Bildstufen (keine Lightmap; alphaGen lightingSpecular zeichnet der Editor nicht eigens).
int glNebelStufenCode(int quelle, int ziel, std::size_t stufe) {
    const BlendFactor q = quelle == 0 ? BlendFactor::One : mischFaktor(quelle);
    const BlendFactor z = quelle == 0 ? BlendFactor::Zero : mischFaktor(ziel);
    switch (glNebelFarbe(q, z, false, false, stufe, false)) {
        case GlNebelFarbe::Schwarz: return 2;
        case GlNebelFarbe::Weiss: return 3;
        default: return 1;
    }
}

using karte::Farbe;
using karte::Kasten;
using karte::Vektor3f;

Editor& e() { return editor(); }

std::string klein(const std::string& s) {
    std::string r = s;
    for (char& c : r) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return r;
}

// --- Bilder (qtexture_t) ---------------------------------------------------------

struct Bild {
    bool fertig = false;
    void* srv = nullptr;        // texture_number
    void* himmel = nullptr;     // m_textureSkyBox (0 = nicht geladen)
    std::array<float, 3> farbe{1, 1, 1};   // qtexture_t::color
    bool ersatz = false;        // notex.png / shadernotex.png statt des Bildes (Selbsttest, Stufe 7 Punkt 6f)
    std::size_t bytes = 0;      // REST2 P3 (Messung): die Bildpunkte aller hochgeladenen Stufen, RGBA
};

struct Auftrag {
    std::string schluessel;
    std::string bildName;   // m_textureName (qer_editorimage oder der Name)
    std::string himmel;     // m_skyBox
    bool standard = false;  // IsDefault: keine Shaderdefinition
    unsigned generation = 0;
    std::vector<std::string> spielDateien;   // MERGE4: mit spiel die Dateien, die R_LoadImage versucht (textureCandidates)
    bool spiel = false;     // P57: die Fassung des Spiels (Pyramide wie Upload32, ohne Gamma und Basisstufe des Editors)
    bool dxt = false;       // MR7 P40: ... und jede Stufe DXT5 unter JKA/JK2 (spielLaden)
    bool keinMip = false;   // MR8 Punkt 1: in der Fassung des Spiels nur Stufe 0 (der Erste lud das Bild mit nomipmaps)
    // TEMPO6: die Fassung des Editors bereitet der Arbeitsfaden vor (Gamma der Einstellung, mit mipsWieSpiel die Stufen) - mit den
    // Einstellungen beim Anfordern; abholen prueft sie und fordert neu an, wenn sie sich inzwischen geaendert haben
    bool vorbereiten = false;
    float gamma = 1.0F;
    bool mipsSelbst = false;
};

struct Ergebnis {
    std::string schluessel;
    unsigned generation = 0;
    image::Image bild;
    std::array<float, 3> farbe{1, 1, 1};
    int himmelGroesse = 0;
    std::array<std::vector<unsigned char>, 6> seiten;
    bool ersatz = false;
    TextureSet::Tex stufen;   // MR7 P40 / P57: in der Fassung des Spiels die fertigen Stufen (stufenWieUpload32), sonst leer
    // TEMPO6: die Fassung des Editors, im Arbeitsfaden vorbereitet: bild mit Gamma, mit mipsSelbst die Stufen in editorStufen
    bool vorbereitet = false;
    TextureSet::Tex editorStufen;
    Auftrag auftrag;                       // zum neu Anfordern, wenn sich Gamma oder mipsWieSpiel geaendert haben
    std::vector<unsigned char> probeRoh;   // BHED_TEMPO5_PROBE=1: das Bild vor dem Gamma (Vergleich mit dem Weg im Hauptfaden)
    bool verschoben = false;               // TEMPO7: wartete schon auf ein spaeteres Bild (Zeitbudget; Zaehler aufgeschoben)
};

// MR7 P40: das Echtzeit-Licht zeichnet die Karte wie das Spiel - unter Jedi Academy / Jedi Outcast geht jedes Bild einer Stufe
// ohne noTC als DXT5 hoch (Upload32, rd-vanilla tr_image.cpp:629-689; Movie Duels r_ext_compress_textures 0), Stufe fuer Stufe
// wie die Vorschau (TextureSet::Tex::stufenWieUpload32). Der Editor selbst (Radiant) zeigt die Bilder weiter unkomprimiert.
// MR8 Punkt 1: ein Bild je Name wie im Spiel (bhed/bildregister.h) - das Echtzeit-Licht zeigt die Karte, wie das Spiel sie
// laedt, also gilt fuer jedes Bild der Shader, der es zuerst geladen hat. Ist die Karte "wie im Spiel" gebaut (Spielbild), dessen
// Register in der Reihenfolge der .bsp; danach kommt jeder Shader beim ersten Zeichnen dazu. Neu bei anderem Spiel, nach
// "Flush & Reload Shaders" und mit jedem neuen Spielbild.
// REST2 4b: ein Spielbild dieser Karte gibt es nur mit "Built map as in the game" (backen) - ein frueheres (auch einer anderen
// Karte) zaehlt sonst nicht. Ohne Spielbild nimmt eine aus einer .bsp geoeffnete Karte die Reihenfolge dieser .bsp (das Original im
// Arbeitsordner), denn ihre Flaechen stehen dort in der Folge, die das Spiel laedt; eine .map hat keine solche Folge (q3map2
// ordnet beim Bauen um: Patches, Pinselseiten, Modelle, Decals, mit -meta neu) - dort entscheidet weiter, wer zuerst zeichnet.
bool g_echtRegisterNeu = false;
BildRegister& echtRegister() {
    static BildRegister reg;
    static const void* spiel = nullptr;
    static std::size_t neu = static_cast<std::size_t>(-1);
    static std::uint64_t nummer = 0;
    static std::string quelle;
    std::uint64_t sbNummer = 0;
    const BildRegister* sb = e().echtLicht.backen ? spielbildRegister(sbNummer) : nullptr;
    const BspHerkunft& h = e().bspHerkunft;
    const std::string bsp = sb == nullptr && h.aktiv ? h.ordner + "/" + h.stamm + "_original.bsp" : std::string();
    if (g_echtRegisterNeu || spiel != e().karteSpiel.get() || neu != e().neuGeladen || nummer != sbNummer || quelle != bsp) {
        g_echtRegisterNeu = false;
        spiel = e().karteSpiel.get();
        neu = e().neuGeladen;
        nummer = sbNummer;
        quelle = bsp;
        reg = sb != nullptr ? *sb : BildRegister{};
        if (sb == nullptr && !bsp.empty()) { (void)bspBildRegisterBauen(bsp, reg); }
    }
    return reg;
}

// Der Name des Bildes, das lager().holen(name) im Spiel meint: "?" + Pfad, sonst das Bild des Shaders (seine Bildstufe bzw.
// ohne Skript der Name selbst, R_FindShader tr_shader.cpp:3502).
std::string spielBildName(const std::string& name) {
    if (!name.empty() && name[0] == '?') { return name.substr(1); }
    const ShaderInfo* si = echtShaderInfo(name);
    if (si != nullptr && !si->skyBox.empty() && si->image.empty()) { return si->skyBox + "_rt"; }
    return si != nullptr && !si->image.empty() ? si->image : name;
}

// Die Werte, mit denen das Spiel das Bild `bild` des Shaders `shader` hochlaedt (der Erste entscheidet); ohne Eintrag die
// eigenen (keinTc der Stufe).
struct SpielLaden {
    bool dxt = false;
    bool keinMip = false;
    bool klammern = false;   // MR9 Punkt 4: GL_CLAMP des Ersten
};
// P57: Movie Duels laedt ohne Kompression (r_ext_compress_textures 0), aber mit derselben Pyramide (Upload32 -> R_MipMap) und
// ohne die Gamma-Tabelle und Basisstufe des Editors - das Spielbild nimmt in jedem Regelwerk die Fassung des Spiels.
SpielLaden spielLaden(const std::string& shader, const std::string& bild, bool keinTc) {
    BildRegister& reg = echtRegister();
    if (!shader.empty()) {
        reg.shader(shader, [](const std::string& n) { return echtShaderInfo(n); });
    }
    const BildWahl* w = reg.wahl(spielBildName(bild));
    SpielLaden l;
    l.dxt = (w != nullptr ? w->tc : !keinTc) && !regelwerkMovieDuels();
    l.keinMip = w != nullptr && !w->mip;
    l.klammern = w != nullptr && w->klammern;
    return l;
}

// R_ResampleTexture (texmanip.cpp:39-214), 4 Bytes je Punkt.
void lerpZeile(const unsigned char* in, unsigned char* out, int inB, int outB) {
    int alt = 0;
    const int schritt = static_cast<int>(static_cast<float>(inB) * 65536.0F / static_cast<float>(outB));
    const int ende = inB - 1;
    for (int j = 0, f = 0; j < outB; ++j, f += schritt) {
        const int xi = f >> 16;
        if (xi != alt) {
            in += (xi - alt) * 4;
            alt = xi;
        }
        if (xi < ende) {
            const int lerp = f & 0xFFFF;
            for (int k = 0; k < 4; ++k) { *out++ = static_cast<unsigned char>((((in[4 + k] - in[k]) * lerp) >> 16) + in[k]); }
        } else {   // last pixel of the line has no pixel to lerp to
            for (int k = 0; k < 4; ++k) { *out++ = in[k]; }
        }
    }
}

std::vector<unsigned char> neuAbtasten(const unsigned char* in, int inB, int inH, int outB, int outH) {
    std::vector<unsigned char> out(static_cast<std::size_t>(outB) * static_cast<std::size_t>(outH) * 4U);
    std::vector<unsigned char> z1(static_cast<std::size_t>(outB) * 4U);
    std::vector<unsigned char> z2(static_cast<std::size_t>(outB) * 4U);
    const int ende = inH - 1;
    const int b4 = inB * 4;
    const int schritt = static_cast<int>(static_cast<float>(inH) * 65536.0F / static_cast<float>(outH));
    const unsigned char* zeile = in;
    int alt = 0;
    lerpZeile(zeile, z1.data(), inB, outB);
    lerpZeile(zeile + (inH > 1 ? b4 : 0), z2.data(), inB, outB);
    unsigned char* o = out.data();
    for (int i = 0, f = 0; i < outH; ++i, f += schritt) {
        const int yi = f >> 16;
        if (yi < ende) {
            const int lerp = f & 0xFFFF;
            if (yi != alt) {
                zeile = in + (static_cast<std::ptrdiff_t>(b4) * yi);
                if (yi == alt + 1) {
                    z1 = z2;
                } else {
                    lerpZeile(zeile, z1.data(), inB, outB);
                }
                lerpZeile(zeile + b4, z2.data(), inB, outB);
                alt = yi;
            }
            for (int k = 0; k < outB * 4; ++k) {
                *o++ = static_cast<unsigned char>((((z2[static_cast<std::size_t>(k)] - z1[static_cast<std::size_t>(k)]) * lerp) >> 16) +
                                                  z1[static_cast<std::size_t>(k)]);
            }
        } else {
            if (yi != alt) {
                zeile = in + (static_cast<std::ptrdiff_t>(b4) * yi);
                if (yi == alt + 1) {
                    z1 = z2;
                } else {
                    lerpZeile(zeile, z1.data(), inB, outB);
                }
                alt = yi;
            }
            std::copy(z1.begin(), z1.end(), o);
            o += outB * 4;
        }
    }
    return out;
}

// QERApp_LoadImage: Bildmodule alphabetisch (jpg, png, tga), das erste
// gefundene gilt - am Namen ohne Endung (eine Endung bis 4 Zeichen hinter dem letzten Punkt, nicht in einem Ordnernamen).
image::Image bildLaden(const karte::Dateisystem& fs, const std::string& name) {
    std::string rumpf = name;
    const std::size_t punkt = rumpf.find_last_of('.');
    if (punkt != std::string::npos && punkt + 5 >= rumpf.size() && rumpf.find('/', punkt) == std::string::npos) { rumpf.resize(punkt); }
    for (const char* typ : {"jpg", "png", "tga"}) {
        std::string daten;
        if (fs.dateiLesen(rumpf + '.' + typ, daten)) {
            return image::decode(reinterpret_cast<const unsigned char*>(daten.data()), daten.size());
        }
    }
    return {};
}

// MERGE4: die Fassung des Spiels sucht wie R_LoadImage des Regelwerks - die Dateien aus textureCandidates (OpenJK/Movie Duels die
// genannte Endung zuerst, dann jpg, png, tga; Jedi Outcast 1.04 nur jpg, tga - FIX6 P54), im Hauptfaden bestimmt (holen).
image::Image spielBildDatei(const karte::Dateisystem& fs, const std::vector<std::string>& dateien) {
    for (const std::string& k : dateien) {
        std::string daten;
        if (fs.dateiLesen(k, daten)) { return image::decode(reinterpret_cast<const unsigned char*>(daten.data()), daten.size()); }
    }
    return {};
}

image::Image dateiLaden(const std::string& pfad) {
    std::FILE* f = std::fopen(pfad.c_str(), "rb");
    if (f == nullptr) { return {}; }
    std::vector<unsigned char> d;
    unsigned char puffer[65536];
    std::size_t n = 0;
    while ((n = std::fread(puffer, 1, sizeof(puffer), f)) > 0) { d.insert(d.end(), puffer, puffer + n); }
    std::fclose(f);
    return image::decode(d.data(), d.size());
}

class Bildlager {
public:
    ~Bildlager() { anhalten(); }

    // Den Shader anfordern; nullptr, solange kein Spiel geladen ist. MR7 P40 / P57: mit `spiel` die Fassung des Spiels
    // (spielLaden), ein eigener Eintrag neben dem des Editors.
    const Bild* holen(const std::string& shader, bool spiel = false, bool dxt = false, bool keinMip = false) {
        Editor& ed = e();
        if (!ed.karteSpiel) { return nullptr; }
        pruefen();
        dxt = dxt && spiel;
        keinMip = keinMip && spiel;
        const std::string schl = klein(shader) + (spiel ? "\n" : "") + (dxt ? "\t" : "") + (keinMip ? "\r" : "");
        const auto it = m_bilder.find(schl);
        if (it != m_bilder.end()) { return &it->second; }
        Bild& b = m_bilder[schl];
        // Stufe 9c: "?" + Pfad - das Bild selbst (die erste Stufe eines Shaders), nicht der Shader
        const bool roh = !shader.empty() && shader[0] == '?';
        const karte::ShaderEintrag* s = roh ? nullptr : ed.karteSpiel->inventar.shaderFinden(shader);
        Auftrag a;
        a.schluessel = schl;
        a.bildName = roh ? shader.substr(1) : s != nullptr ? s->texturName : shader;
        a.himmel = s != nullptr ? s->himmel : std::string();
        a.standard = s == nullptr;
        a.spiel = spiel;
        if (spiel) { a.spielDateien = textureCandidates(a.bildName); }
        a.dxt = dxt;
        a.keinMip = keinMip;
        a.vorbereiten = !spiel && !tempo6::vorher('b');
        a.gamma = ed.texQual.gamma;
        a.mipsSelbst = kartegpu::mipsWieSpiel();
        {
            std::lock_guard<std::mutex> l(m_sperre);
            a.generation = m_generation;
            m_auftraege.push_back(std::move(a));
            ++m_offen;
        }
        starten();
        m_cv.notify_one();
        return &b;
    }
    const Bild* holen(const std::string& shader, const SpielLaden& l) { return holen(shader, true, l.dxt, l.keinMip); }

    // Fertige Bilder auf die Grafikkarte (nur im Hauptfaden).
    void abholen() {
        pruefen();
        {   // SetTexParameters / SetTexAnisotropy nach den Einstellungen (auch nach einem neuen Geraet)
            Editor& ed = e();
            static std::size_t geraet = static_cast<std::size_t>(-1);
            if (!ed.abtasterGesetzt || geraet != kartegpu::geraetStand()) {
                kartegpu::abtasterSetzen(ed.texQual.modus, ed.texQual.anisotropie);
                ed.abtasterGesetzt = true;
                geraet = kartegpu::geraetStand();
            }
        }
        std::vector<Ergebnis> fertig;
        {
            std::lock_guard<std::mutex> l(m_sperre);
            fertig.swap(m_ergebnisse);
        }
        static const int verzugMs = [] {
            const char* v = std::getenv("BHED_TEMPO_BILDVERZUG");
            return v != nullptr ? std::atoi(v) : 0;
        }();
        if (verzugMs > 0) {
            const auto jetzt = std::chrono::steady_clock::now();
            for (Ergebnis& r : fertig) { m_verzug.emplace_back(jetzt, std::move(r)); }
            fertig.clear();
            std::size_t n = 0;
            while (n < m_verzug.size() && jetzt - m_verzug[n].first >= std::chrono::milliseconds(verzugMs)) { ++n; }
            for (std::size_t i = 0; i < n; ++i) { fertig.push_back(std::move(m_verzug[i].second)); }
            m_verzug.erase(m_verzug.begin(), m_verzug.begin() + static_cast<std::ptrdiff_t>(n));
        }
        // TEMPO7: fertige Bilder warten in m_bereit in der Folge, in der sie fertig wurden; angelegt wird je Bild (Frame) ueber alle
        // Aufrufe hoechstens ein Zeitbudget lang und mindestens eines - der Rest kommt im naechsten Bild dran, fertig() bleibt bis dahin
        // falsch (die Hauptschleife bleibt wach; jeder Aufrufer ruft je Bild). Das Budget: ein halbes Bild des Bildschirms, zwischen 4 und
        // 8 ms (60 Hz: 8 ms, ab 120 Hz: 4 ms) - als Abstand des Bildschirms gilt das kuerzeste der letzten 120 Bilder (ImGuiIO::DeltaTime),
        // damit lange Bilder (auch die des Anlegens selbst) das Budget nicht heben. BHED_TEMPO7_ANLEGEN_MS setzt es fest. Bis TEMPO7 alle im
        // selben Bild (BHED_TEMPO7_VORHER=a). BHED_TEMPO7_ANLEGEN_LOG=1: eine Zeile je angelegtem Bild (Messung).
        for (Ergebnis& r : fertig) { m_bereit.push_back(std::move(r)); }
        fertig.clear();
        static const bool aVorher = tempo7::vorher('a');
        static const double festMs = [] {
            const char* v = std::getenv("BHED_TEMPO7_ANLEGEN_MS");
            return v != nullptr && std::atof(v) > 0.0 ? std::atof(v) : 0.0;
        }();
        tempo7::Zahlen& z7 = tempo7::zahlen();
        if (const int bildNr = ImGui::GetFrameCount(); bildNr != m_anlegenBild) {
            m_anlegenBild = bildNr;
            m_anlegenMs = 0.0;
            m_anlegenZahl = 0;
            m_abstaende[m_abstandNr++ % m_abstaende.size()] = 1000.0F * ImGui::GetIO().DeltaTime;
            const float kuerzest = *std::min_element(m_abstaende.begin(), m_abstaende.end());
            m_budgetMs = festMs > 0.0 ? festMs : std::clamp(0.5 * static_cast<double>(kuerzest), 4.0, 8.0);
        }
        const double budgetMs = m_budgetMs;
        z7.budgetMs = budgetMs;
        ++z7.abholenAufrufe;
        while (!m_bereit.empty()) {
            if (!aVorher && m_anlegenZahl > 0 && m_anlegenMs >= budgetMs) {
                for (Ergebnis& w : m_bereit) {
                    if (!w.verschoben) {
                        w.verschoben = true;
                        ++z7.aufgeschoben;
                    }
                }
                break;
            }
            Ergebnis r = std::move(m_bereit.front());
            m_bereit.pop_front();
            struct Uhr {   // die Zeit dieses Ergebnisses, auch bei continue
                Bildlager& l;
                tempo7::Zahlen& z;
                std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
                const Ergebnis& r;
                ~Uhr() {
                    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
                    const double vorher = l.m_anlegenMs;
                    static const bool log = [] {
                        const char* v = std::getenv("BHED_TEMPO7_ANLEGEN_LOG");
                        return v != nullptr && v[0] == '1';
                    }();
                    if (log) {
                        char t[240];
                        std::snprintf(t, sizeof(t), "TEMPO7 anlegen: Bild %d Nr %zu, %d x %d, %.2f ms, im Bild %.2f ms, warten %zu: %s", l.m_anlegenBild, l.m_anlegenZahl,
                                      r.bild.width > 0 ? r.bild.width : r.editorStufen.width > 0 ? r.editorStufen.width : r.stufen.width,
                                      r.bild.height > 0 ? r.bild.height : r.editorStufen.height > 0 ? r.editorStufen.height : r.stufen.height, ms, vorher + ms,
                                      l.m_bereit.size(), r.schluessel.c_str());
                        diag::detail(t);
                    }
                    l.m_anlegenMs += ms;
                    z.anlegenMsSumme += ms;
                    z.anlegenMsMeistJeBild = std::max(z.anlegenMsMeistJeBild, l.m_anlegenMs);
                    for (std::size_t i = 0; i < z.bilderUeber.size(); ++i) {   // das Bild ueberschreitet gerade 4, 8, 16 ms Anlegen
                        const double grenze = 4.0 * static_cast<double>(1U << i);
                        if (vorher < grenze && l.m_anlegenMs >= grenze) { ++z.bilderUeber[i]; }
                    }
                }
            } uhr{*this, z7, std::chrono::steady_clock::now(), r};
            if (r.generation != m_generation) { continue; }
            const auto it = m_bilder.find(r.schluessel);
            if (it == m_bilder.end()) { continue; }
            Bild& b = it->second;
            b.farbe = r.farbe;
            b.ersatz = r.ersatz;
            if (!r.stufen.rgba.empty()) {   // MR7 P40: die Stufen wie die Vorschau, ohne Gamma und Basisstufe des Editors
                std::vector<const unsigned char*> px{r.stufen.rgba.data()};
                std::vector<int> br{r.stufen.width};
                std::vector<int> ho{r.stufen.height};
                for (const TextureSet::Tex::Mip& m : r.stufen.mips) {
                    px.push_back(m.rgba.data());
                    br.push_back(m.width);
                    ho.push_back(m.height);
                }
                b.srv = kartegpu::bildStufenAnlegen(px.data(), br.data(), ho.data(), static_cast<int>(px.size()));
                for (std::size_t i = 0; i < br.size(); ++i) { b.bytes += static_cast<std::size_t>(br[i]) * static_cast<std::size_t>(ho[i]) * 4U; }
            } else if (r.vorbereitet) {   // TEMPO6: Gamma und Stufen aus dem Arbeitsfaden - dieselbe Rechnung wie unten
                const Editor& ed = e();
                if (r.auftrag.gamma != ed.texQual.gamma || r.auftrag.mipsSelbst != kartegpu::mipsWieSpiel()) {
                    // inzwischen andere Einstellungen (unten gilt die von jetzt): neu anfordern, das Bild bleibt bis dahin offen
                    Auftrag neu = std::move(r.auftrag);
                    neu.gamma = ed.texQual.gamma;
                    neu.mipsSelbst = kartegpu::mipsWieSpiel();
                    ++tempo6::zahlen().bildlagerNeuAngefordert;
                    {
                        std::lock_guard<std::mutex> l(m_sperre);
                        m_auftraege.push_back(std::move(neu));
                    }
                    m_cv.notify_one();
                    continue;
                }
                if (r.auftrag.mipsSelbst) {
                    std::vector<const unsigned char*> px{r.editorStufen.rgba.data()};
                    std::vector<int> br{r.editorStufen.width};
                    std::vector<int> ho{r.editorStufen.height};
                    for (const TextureSet::Tex::Mip& m : r.editorStufen.mips) {
                        px.push_back(m.rgba.data());
                        br.push_back(m.width);
                        ho.push_back(m.height);
                    }
                    b.srv = kartegpu::bildAnlegenStufen(px.data(), br.data(), ho.data(), static_cast<int>(px.size()), ed.texQual.mipStufe);
                    ++tempo6::zahlen().bildlagerStufenFaden;
                } else {
                    b.srv = kartegpu::bildAnlegen(r.bild.rgba.data(), r.bild.width, r.bild.height, ed.texQual.mipStufe);
                }
                b.bytes = static_cast<std::size_t>(r.bild.width) * static_cast<std::size_t>(r.bild.height) * 4U;
                if (!r.probeRoh.empty()) { probeVergleichen(b.srv, std::move(r.probeRoh), r.bild.width, r.bild.height); }
            } else if (r.bild.ok) {   // LoadTextureRGBA: Gamma der Einstellung, GL_TEXTURE_BASE_LEVEL
                const Editor& ed = e();
                if (kartegpu::mipsWieSpiel()) { ++tempo6::zahlen().bildlagerStufenHaupt; }
                if (ed.texQual.gamma != 1.0F) {
                    const auto tabelle = karte::gammaTabelle(ed.texQual.gamma);
                    auto& p = r.bild.rgba;
                    for (std::size_t i = 0; i + 3 < p.size(); i += 4) {
                        for (std::size_t j = 0; j < 3; ++j) { p[i + j] = tabelle[p[i + j]]; }
                    }
                }
                b.srv = kartegpu::bildAnlegen(r.bild.rgba.data(), r.bild.width, r.bild.height, ed.texQual.mipStufe);
                b.bytes = r.bild.rgba.size();
            }
            if (r.himmelGroesse > 0) {
                const unsigned char* s[6];
                for (int i = 0; i < 6; ++i) { s[i] = r.seiten[static_cast<std::size_t>(i)].data(); }
                b.himmel = kartegpu::wuerfelAnlegen(s, r.himmelGroesse);
            }
            b.fertig = true;
            ++m_ankuenfte;   // 3b-Fix
            if (m_anlegenZahl++ == 0) { ++z7.bilderMitAnlegen; }
            ++z7.angelegt;
            z7.meistJeBild = std::max(z7.meistJeBild, m_anlegenZahl);
            std::lock_guard<std::mutex> l(m_sperre);
            if (m_offen > 0) { --m_offen; }
        }
    }

    [[nodiscard]] bool fertig() const {
        std::lock_guard<std::mutex> l(m_sperre);
        return m_offen == 0;
    }

    // TEMPO6: zaehlt jedes Vergessen aller Bilder (pruefen: anderes Spiel, Geraet, neu laden) - solange gleich, gelten Zeiger aus holen()
    [[nodiscard]] unsigned generation() const { return m_generation; }

    // REST2 P3 (Messung): die Eintraege des Editors und die der Fassung des Spiels (Schluessel mit "\n"), fertig, mit Bildpunkten
    void zaehlen(std::size_t& editor, std::size_t& editorBytes, std::size_t& spiel, std::size_t& spielBytes) const {
        editor = editorBytes = spiel = spielBytes = 0;
        for (const auto& [schl, b] : m_bilder) {
            if (!b.fertig) { continue; }
            const bool sp = schl.find('\n') != std::string::npos;
            (sp ? spiel : editor) += 1;
            (sp ? spielBytes : editorBytes) += b.bytes;
        }
    }

    // RefreshShaders: die Bilder neu laden (unrealise/realise der Texturen).
    void neuLaden() {
        m_neu = true;
        pruefen();
    }

    // Die Faeden beenden (Destruktor; P56: texturBilderAnhalten vor dem Ende von wWinMain).
    void anhalten() {
        {
            std::lock_guard<std::mutex> l(m_sperre);
            m_ende = true;
        }
        m_cv.notify_all();
        for (std::thread& t : m_faeden) { t.join(); }
        m_faeden.clear();
    }

private:
    // TEMPO6 (BHED_TEMPO5_PROBE=1): dasselbe Bild auf dem Weg wie bis TEMPO6 anlegen (Gamma hier, kartegpu::bildAnlegen) und jede Stufe
    // mit der aus dem Arbeitsfaden vergleichen - die ersten 48 Bilder (jedes Lesen wartet auf die Grafikkarte)
    void probeVergleichen(void* srv, std::vector<unsigned char> roh, int breite, int hoehe) {
        tempo6::Zahlen& z = tempo6::zahlen();
        if (z.bildlagerProbe >= 48) { return; }
        const Editor& ed = e();
        if (ed.texQual.gamma != 1.0F) {
            const auto tabelle = karte::gammaTabelle(ed.texQual.gamma);
            for (std::size_t i = 0; i + 3 < roh.size(); i += 4) {
                for (std::size_t j = 0; j < 3; ++j) { roh[i + j] = tabelle[roh[i + j]]; }
            }
        }
        void* alt = kartegpu::bildAnlegen(roh.data(), breite, hoehe, ed.texQual.mipStufe);
        ++z.bildlagerProbe;
        bool gleich = alt != nullptr && srv != nullptr;
        for (int s = 0; gleich; ++s) {
            std::vector<unsigned char> pa;
            std::vector<unsigned char> pn;
            int ab = 0, ah = 0, as = 0, nb = 0, nh = 0, ns = 0;
            const bool la = kartegpu::texturLesen(alt, s, pa, ab, ah, as);
            const bool ln = kartegpu::texturLesen(srv, s, pn, nb, nh, ns);
            gleich = la == ln && (!la || (pa == pn && ab == nb && ah == nh && as == ns));
            if (!la || s + 1 >= as) { break; }
        }
        if (!gleich) { ++z.bildlagerProbeAbweichungen; }
        kartegpu::bildFreigeben(alt);
    }

    // Neues Spiel oder neues Grafikgeraet: alles vergessen.
    void pruefen() {
        Editor& ed = e();
        // MERGE4: auch nach einem Wechsel von/zu Jedi Outcast - dessen R_LoadImage sucht andere Dateien (textureCandidates)
        if (!m_neu && ed.karteSpiel == m_spiel && kartegpu::geraetStand() == m_geraet && regelwerkJediOutcast() == m_jk2) { return; }
        m_neu = false;
        // Auch die Bilder eines frueheren Geraets freigeben (vorher vergessen: ein Leck je Geraeteverlust; der Abgeber von
        // Direct3D 12 gibt Objekte eines frueheren Geraets nur selbst frei, Direct3D 11 erlaubt es ohnehin).
        for (auto& [n, b] : m_bilder) {
            (void)n;
            kartegpu::bildFreigeben(b.srv);
            kartegpu::bildFreigeben(b.himmel);
        }
        m_bilder.clear();
        m_bereit.clear();
        std::lock_guard<std::mutex> l(m_sperre);
        ++m_generation;
        m_auftraege.clear();
        m_ergebnisse.clear();
        m_offen = 0;
        m_spiel = ed.karteSpiel;
        m_geraet = kartegpu::geraetStand();
        m_jk2 = regelwerkJediOutcast();
        m_ersatzOrdner = directoryOf(g_app->dataDir) + "/karte/bitmaps/";
    }

    void starten() {
        if (!m_faeden.empty()) { return; }
        const unsigned n = std::clamp(std::thread::hardware_concurrency(), 2U, 4U) - 1U;
        for (unsigned i = 0; i < n; ++i) {
            m_faeden.emplace_back([this] { arbeiten(); });
        }
    }

    void arbeiten() {
        for (;;) {
            Auftrag a;
            std::shared_ptr<Spielkontext> spiel;
            std::string ersatz;
            {
                std::unique_lock<std::mutex> l(m_sperre);
                m_cv.wait(l, [this] { return m_ende || !m_auftraege.empty(); });
                if (m_ende) { return; }
                a = std::move(m_auftraege.front());
                m_auftraege.pop_front();
                spiel = m_spiel;
                ersatz = m_ersatzOrdner;
            }
            Ergebnis r;
            r.schluessel = a.schluessel;
            r.generation = a.generation;
            if (spiel) {
                r.bild = a.spiel ? spielBildDatei(spiel->fs, a.spielDateien) : bildLaden(spiel->fs, a.bildName);
                if (!r.bild.ok || r.bild.width <= 0 || r.bild.height <= 0) {
                    // shaders.cpp:953-962: notex.png ohne Definition, sonst shadernotex.png
                    r.bild = dateiLaden(ersatz + (a.standard ? "notex.png" : "shadernotex.png"));
                    r.ersatz = true;
                }
                if (r.bild.ok) {
                    // LoadTextureRGBA: Durchschnitt vor der Gamma-Korrektur
                    double summe[3] = {0, 0, 0};
                    const std::size_t n = static_cast<std::size_t>(r.bild.width) * static_cast<std::size_t>(r.bild.height);
                    for (std::size_t i = 0; i < n; ++i) {
                        for (std::size_t j = 0; j < 3; ++j) { summe[j] += r.bild.rgba[(i * 4) + j]; }
                    }
                    for (std::size_t j = 0; j < 3; ++j) { r.farbe[j] = static_cast<float>(summe[j] / (static_cast<double>(n) * 255.0)); }
                }
                // TEMPO6: die Fassung des Editors hier vorbereiten wie bisher abholen im Hauptfaden (LoadTextureRGBA: Gamma der
                // Einstellung; mit mipsWieSpiel die Stufen wie kartegpu::bildAnlegen, TextureSet::Tex::buildMips)
                if (a.vorbereiten && r.bild.ok) {
                    static const bool probe = [] {
                        const char* p = std::getenv("BHED_TEMPO5_PROBE");
                        return p != nullptr && p[0] == '1';
                    }();
                    if (probe) { r.probeRoh = r.bild.rgba; }
                    if (a.gamma != 1.0F) {
                        const auto tabelle = karte::gammaTabelle(a.gamma);
                        auto& p = r.bild.rgba;
                        for (std::size_t i = 0; i + 3 < p.size(); i += 4) {
                            for (std::size_t j = 0; j < 3; ++j) { p[i + j] = tabelle[p[i + j]]; }
                        }
                    }
                    if (a.mipsSelbst) {
                        r.editorStufen.width = r.bild.width;
                        r.editorStufen.height = r.bild.height;
                        r.editorStufen.rgba = std::move(r.bild.rgba);
                        r.editorStufen.buildMips();
                    }
                    r.vorbereitet = true;
                    r.auftrag = a;
                }
                // MR7 P40 / P57: im Arbeitsfaden die Stufen wie Upload32 (das Ersatzbild ist kein Bild des Spiels). P55: das Bild
                // wandert in die Stufen (abholen braucht r.bild dann nicht mehr), DXT ohne die gemeinsame Mannschaft - die
                // Bildlager-Faeden laufen schon nebeneinander.
                if (a.spiel && r.bild.ok && !r.ersatz) {
                    r.stufen.width = r.bild.width;
                    r.stufen.height = r.bild.height;
                    r.stufen.rgba = std::move(r.bild.rgba);
                    r.stufen.keinMip = a.keinMip;
                    r.stufen.stufenWieUpload32(a.dxt, false);
                }
                if (!a.himmel.empty()) {
                    // qtexture_realise: _ft _bk _up _dn _rt _lf = +X -X +Y -Y +Z -Z,
                    // alle sechs noetig, auf die groesste Seite gebracht.
                    static const char* const endung[6] = {"_ft", "_bk", "_up", "_dn", "_rt", "_lf"};
                    std::array<image::Image, 6> s;
                    bool alle = true;
                    int groesse = 0;
                    for (std::size_t i = 0; i < 6; ++i) {
                        s[i] = bildLaden(spiel->fs, a.himmel + endung[i]);
                        alle = alle && s[i].ok && s[i].width > 0 && s[i].height > 0;
                        if (s[i].ok) { groesse = std::max({groesse, s[i].width, s[i].height}); }
                    }
                    if (alle) {
                        r.himmelGroesse = groesse;
                        for (std::size_t i = 0; i < 6; ++i) {
                            if (s[i].width != groesse || s[i].height != groesse) {
                                r.seiten[i] = neuAbtasten(s[i].rgba.data(), s[i].width, s[i].height, groesse, groesse);
                            } else {
                                r.seiten[i] = std::move(s[i].rgba);
                            }
                            // MR7 P40: ParseSkyParms laedt die Seiten mit allowTC (tr_shader.cpp:1970) - eine Stufe, DXT5 wie
                            // gpumap holeHimmel
                            if (a.dxt) { dxt::dxt5Rundlauf(r.seiten[i].data(), groesse, groesse, false); }
                        }
                    }
                }
            }
            std::lock_guard<std::mutex> l(m_sperre);
            if (r.generation == m_generation) {
                m_ergebnisse.push_back(std::move(r));
            }
        }
    }

    std::map<std::string, Bild> m_bilder;
    std::deque<Ergebnis> m_bereit;   // TEMPO7: fertig, noch nicht angelegt (Zeitbudget je Bild)
    int m_anlegenBild = -1;          // TEMPO7: das Bild (ImGui::GetFrameCount), dem m_anlegenMs/m_anlegenZahl gelten
    double m_anlegenMs = 0.0;
    std::size_t m_anlegenZahl = 0;
    double m_budgetMs = 4.0;         // TEMPO7: das Budget dieses Bilds (ms)
    // TEMPO7: die Abstaende der letzten 120 Bilder (ms), ihr kleinster gilt als Abstand des Bildschirms
    std::array<float, 120> m_abstaende = [] {
        std::array<float, 120> a{};
        a.fill(1.0e9F);
        return a;
    }();
    std::size_t m_abstandNr = 0;
    std::shared_ptr<Spielkontext> m_spiel;
    unsigned m_geraet = ~0U;
    std::string m_ersatzOrdner;
    mutable std::mutex m_sperre;
    std::condition_variable m_cv;
    std::deque<Auftrag> m_auftraege;
    std::vector<Ergebnis> m_ergebnisse;
    // TEMPO3 (Selbsttest BHED_TEMPO_BILDVERZUG=<ms>): fertige Bilder erst so viel spaeter abholen - das Rennen "Licht vor den Bildern"
    // haengt so nicht vom Zufall ab
    std::vector<std::pair<std::chrono::steady_clock::time_point, Ergebnis>> m_verzug;
public:
    std::size_t m_ankuenfte = 0;   // 3b-Fix: fertig gewordene Bilder (kameraBildAnkuenfte)
private:
    std::size_t m_offen = 0;
    unsigned m_generation = 0;
    std::vector<std::thread> m_faeden;
    bool m_ende = false;
    bool m_neu = false;
    bool m_jk2 = false;   // MERGE4: Regelwerk Jedi Outcast beim letzten pruefen (andere Endungsfolge)
};

Bildlager& lager() {
    static Bildlager l;
    return l;
}
}  // namespace

// P56: die Faeden des Bildlagers enden, bevor wWinMain zurueckkehrt - nicht erst im Destruktor der statischen Variable, nach
// Mannschaft (bhed/arbeiter.h) und Laufzeitresten, die in umgekehrter Anlagereihenfolge abgebaut werden.
void texturBilderAnhalten() {
    lager().anhalten();
    assetVorschauAnhalten();   // TEMPO6: der Faden der Vorschauen des Asset-Browsers
    modellBrowserAnhalten();   // TEMPO6: der Faden, der die Modelle eines Ordners liest
    texturMassLaderAnhalten();   // TEMPO8: die Faeden, die die Bildmasse der Verzeichnisse des Texturbrowsers lesen
}

namespace {

}  // namespace

#include "app_karte_echtfx.inc"   // Stufe 9d: fx_runner in der Echtzeit-Ansicht
#include "app_karte_echtgras.inc"   // rc610 R2a: surfaceSprites (Gras) in der Echtzeit-Ansicht

namespace {

// --- Szene auf der Grafikkarte ----------------------------------------------------

struct Bereich {
    std::size_t erstes = 0;
    std::size_t anzahl = 0;
};

struct Stapel3 {
    karte::StapelArt art = karte::StapelArt::Shader;
    std::string shader;
    Farbe farbe = 0xFFFFFFFFU;
    Bereich dreiecke;
    Bereich kanten;
    Bereich kantenGewaehlt;
    Bereich linien;
    std::size_t objekte = 0;      // ShowStats
    std::size_t transforms = 0;
    int nebelZwang = -1;          // NEBEL2 Punkt E: karte::KameraStapel::nebelZwang
    bool welt = true;             // ECHTGLOW: !karte::KameraStapel::laufzeit (stufenFarbe) - die bewegten Teile sind Entities
    // TEMPO6: Shaderdefinition und Bild des Editors, gemerkt fuer alle Durchgaenge und Bilder, solange Spiel, Bildlager (Generation:
    // anderes Spiel, Geraet, RefreshShaders) und Shader (neuGeladen) dieselben sind - bis TEMPO6 je Stapel, Durchgang und Bild gesucht
    mutable const karte::ShaderEintrag* merkSe = nullptr;
    mutable const Bild* merkBild = nullptr;
    mutable const void* merkSpiel = nullptr;
    mutable unsigned merkGeneration = ~0U;
    mutable std::size_t merkNeuGeladen = static_cast<std::size_t>(-1);
    mutable bool merkSeDa = false;
};

struct Szene3 {
    std::size_t stand = static_cast<std::size_t>(-1);
    bool mitKanten = false;
    std::size_t nebelStand = 0;   // NEBEL613: nebelTeilerFuer (0: Pinselflaechen nicht an Nebeln geteilt)
    std::uint64_t bewegtSchl = 0;   // TESTER1811: der Satz bewegter Entities, die nicht in dieser Szene stehen (0: keiner)
    std::vector<Stapel3> stapel;
    std::vector<kartegpu::Punkt3> dreieckDaten;
    std::vector<kartegpu::LinienPunkt> linienDaten;
    kartegpu::Puffer3 dreiecke;
    kartegpu::Puffer3 linien;
    bool gpuAktuell = false;
    std::vector<kartegpu::Punkt3> tint;               // $CAM_HIGHLIGHT
    std::vector<kartegpu::LinienPunkt> tintKanten;    // ... im Drahtmodus (Polygon als Linien)
    std::vector<kartegpu::LinienPunkt> tintLinien;    // ... GL_LINES
    std::vector<kartegpu::LinienPunkt> overlay;       // $CAM_OVERLAY
    std::vector<karte::KameraName> namen;
    std::size_t dreieckAnzahl = 0;
    std::size_t linienPunkte = 0;     // hochgeladene Linienpunkte (die Kopie ist danach frei)
    std::size_t tintObjekte = 0;      // ShowStats
    std::size_t tintTransforms = 0;
    std::size_t overlayObjekte = 0;
    std::size_t overlayTransforms = 0;
    std::size_t wahlPrimitive = 0;
};
// Punkt 12: zwei Teile - die Geometrie (Pinsel und Patches, nur bei einer
// Aenderung der Karte neu) und der Rest (Punktentitaeten, Namen, Auswahl).
Szene3 g_geo;
Szene3 g_szene;
// TEMPO: der Stand des Ladens (Editor::ladeZaehler), mit dem die Geometrie zuletzt auf die Grafikkarte ging
std::size_t g_geoLadung = static_cast<std::size_t>(-1);
// WETTER615: das letzte gezeichnete Bild sollte das Echtzeit-Licht zeigen, wartete aber auf die eben hochgeladene Geometrie einer neu
// geladenen Karte - das naechste Bild kommt ohne Eingabe (ZeichenAnlass 4096)
bool g_echtNachholen = false;
// WETTER615 Teil 2: im letzten gezeichneten Bild liefen Effekte (fx_runner im Bild, nicht weggeschnitten) bzw. standen Halme, die an
// der Zeit haengen (ssWind/ssWindIdle, Effekt-Halme); false, wenn das Bild sie nicht zeichnete (ZeichenAnlass 32 und 512)
bool g_effekteImBild = false;
bool g_grasImBild = false;
// TEMPO Teil 3: der Plan des letzten vollen Neubaus der Geometrie (karte::kameraSzeneTeil) und was ausser den Primitiven an ihm haengt
karte::KameraPlan g_geoPlan;
std::uint64_t g_geoGlobal = 0;
// TEMPO Teil 3 (Selbsttest): die Ecken der Geometrie bleiben im Speicher (Probe, Pruefsumme) - sonst gehen sie nach dem Hochladen
std::vector<kartegpu::Punkt3> g_geoSchatten;

// Darf das Echtzeit-Licht in diesem Bild laufen? Mit der Geometrie auf der Grafikkarte immer; im Bild mit neuer Geometrie (sie geht
// weiter unten in diesem Bild hoch) waehrend eines Ziehens (ECHTZIEHEN) und - TEMPO - nach einer Aenderung derselben geladenen Karte,
// wenn alle angeforderten Bilder fertig sind. Nicht im ersten Bild einer neu geladenen Karte und nicht, solange Bilder laden: die Farbe
// der Flaechenlichter kommt aus dem geladenen Bild (kameraLichtFarbe) und gilt bis zur naechsten Aenderung - dort bleibt es beim Bild
// danach wie bisher.
bool echtMitNeuerGeometrie() {
    if (!g_geo.dreiecke.gueltig()) { return false; }
    return g_geo.gpuAktuell || echtLichtZiehenLaeuft() || (g_geoLadung == e().ladeZaehler && lager().fertig());
}
// NEBEL2 Punkt E: Patches, die einen Nebel beruehren - wie im Spiel das Gitter aus R_SubdividePatchToGrid (bhed::spielPatchGitter, derselbe
// Kern wie die Vorschau) und je Bild die Spalten und Zeilen von RB_SurfaceGrid (patchLodWahl/patchLodTabellen, r_lodCurveError 250).
// Die Stuecke kommen aus kameraSzeneBauen (geteilt wie q3map2 ChopPatchSurfaceByBrush); ihre Dreiecke stehen in g_spielPatch, neu,
// sobald sich die Wahl eines Stuecks aendert.
struct SpielPatch3 {
    std::string shader;
    int nebel = -1;
    std::vector<BspVertex> ecken;
    BspMesh::PatchGitter gitter;
    bool umlaufDrehen = false;   // der Umlauf des Spiel-Gitters gegen den des Editors
    std::uint32_t wahl = 0xFFFFFFFFU;
};
std::vector<SpielPatch3> g_spielPatchListe;
Szene3 g_spielPatch;

// Aus den Stuecken der Szene die Gitter (einmal je Bau der Geometrie)
void spielPatchesBauen(const std::vector<karte::KameraSpielPatch>& roh) {
    g_spielPatchListe.clear();
    for (const karte::KameraSpielPatch& sp : roh) {
        if (sp.breite < 1 || sp.hoehe < 1 || sp.kontrolle.size() != static_cast<std::size_t>(sp.breite * sp.hoehe)) { continue; }
        std::vector<BspVertex> kontrolle(sp.kontrolle.size());
        float lod[2][3] = {{1.0e30F, 1.0e30F, 1.0e30F}, {-1.0e30F, -1.0e30F, -1.0e30F}};
        for (std::size_t i = 0; i < sp.kontrolle.size(); ++i) {
            const karte::KameraPunkt& q = sp.kontrolle[i];
            for (int k = 0; k < 3; ++k) {
                kontrolle[i].xyz[k] = q.pos[static_cast<std::size_t>(k)];
                lod[0][k] = std::min(lod[0][k], kontrolle[i].xyz[k]);
                lod[1][k] = std::max(lod[1][k], kontrolle[i].xyz[k]);
            }
            kontrolle[i].st[0] = q.st[0];
            kontrolle[i].st[1] = q.st[1];
            for (std::uint8_t& c : kontrolle[i].colour) { c = 255; }
        }
        SpielPatch3 z;
        z.shader = sp.shader;
        z.nebel = sp.nebel;
        // q3map2 schreibt die Grenzen der Kontrollpunkte in lightmapVecs[0..1] (lodOrigin, lodRadius: ParseMesh)
        z.gitter = spielPatchGitter(sp.breite, sp.hoehe, kontrolle.data(), lod, z.ecken);
        if (z.gitter.breite < 2 || z.gitter.hoehe < 2) { continue; }
        // Ausrichten wie der Editor: die Normalen (MakeMeshNormals) zur Seite, die der Editor beleuchtet, und der Umlauf der Dreiecke
        // (RB_SurfaceGrid) so zu den Normalen wie in seiner Tessellierung
        float summe[3] = {0, 0, 0};
        for (const BspVertex& v : z.ecken) {
            for (int k = 0; k < 3; ++k) { summe[k] += v.normal[k]; }
        }
        const float d = summe[0] * sp.editorNormale[0] + summe[1] * sp.editorNormale[1] + summe[2] * sp.editorNormale[2];
        if (d < 0.0F) {
            for (BspVertex& v : z.ecken) {
                for (float& n : v.normal) { n = -n; }
            }
        }
        std::vector<int> spalten(static_cast<std::size_t>(z.gitter.breite));
        std::vector<int> zeilen(static_cast<std::size_t>(z.gitter.hoehe));
        for (int i = 0; i < z.gitter.breite; ++i) { spalten[static_cast<std::size_t>(i)] = i; }
        for (int i = 0; i < z.gitter.hoehe; ++i) { zeilen[static_cast<std::size_t>(i)] = i; }
        std::vector<std::uint32_t> idx;
        patchLodIndizes(z.gitter, spalten, zeilen, idx);
        int umlauf = 0;
        for (std::size_t i = 0; i + 2 < idx.size() && umlauf == 0; i += 3) {
            const BspVertex& a = z.ecken[idx[i]];
            const BspVertex& b = z.ecken[idx[i + 1]];
            const BspVertex& c = z.ecken[idx[i + 2]];
            const float u[3] = {b.xyz[0] - a.xyz[0], b.xyz[1] - a.xyz[1], b.xyz[2] - a.xyz[2]};
            const float w[3] = {c.xyz[0] - a.xyz[0], c.xyz[1] - a.xyz[1], c.xyz[2] - a.xyz[2]};
            const float n[3] = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
            const float s = n[0] * a.normal[0] + n[1] * a.normal[1] + n[2] * a.normal[2];
            if (std::fabs(s) > 1e-6F) { umlauf = s > 0 ? 1 : -1; }
        }
        z.umlaufDrehen = sp.editorUmlauf != 0 && umlauf != 0 && umlauf != sp.editorUmlauf;
        g_spielPatchListe.push_back(std::move(z));
    }
    g_spielPatch.stapel.clear();
    g_spielPatch.dreieckDaten.clear();
    g_spielPatch.stand = static_cast<std::size_t>(-1);
    g_spielPatch.gpuAktuell = false;
}

// Je Bild: RB_SurfaceGrid waehlt Spalten und Zeilen nach dem Abstand (LodErrorForVolume); aendert sich eine Wahl, die Dreiecke neu
void spielPatchesJetzt(const float auge[3], const float vorn[3]) {
    bool neu = g_spielPatch.stand == static_cast<std::size_t>(-1);
    for (SpielPatch3& sp : g_spielPatchListe) {
        const std::uint32_t w = patchLodWahl(sp.gitter, sp.gitter.lodOrt, auge, vorn, kRLodCurveError);
        if (w != sp.wahl) {
            sp.wahl = w;
            neu = true;
        }
    }
    if (!neu) { return; }
    g_spielPatch.stapel.clear();
    g_spielPatch.dreieckDaten.clear();
    std::vector<int> spalten;
    std::vector<int> zeilen;
    std::vector<std::uint32_t> idx;
    for (const SpielPatch3& sp : g_spielPatchListe) {
        patchLodTabellen(sp.gitter, sp.gitter.lodOrt, auge, vorn, kRLodCurveError, spalten, zeilen);
        idx.clear();
        patchLodIndizes(sp.gitter, spalten, zeilen, idx);
        Stapel3 st;
        st.art = karte::StapelArt::Shader;
        st.shader = sp.shader;
        st.nebelZwang = sp.nebel;
        st.objekte = 1;
        st.dreiecke.erstes = g_spielPatch.dreieckDaten.size();
        for (std::size_t i = 0; i + 2 < idx.size(); i += 3) {
            const std::uint32_t folge[3] = {idx[i], sp.umlaufDrehen ? idx[i + 2] : idx[i + 1], sp.umlaufDrehen ? idx[i + 1] : idx[i + 2]};
            for (const std::uint32_t j : folge) {
                const BspVertex& v = sp.ecken[j];
                kartegpu::Punkt3 q{};
                for (int k = 0; k < 3; ++k) {
                    q.pos[k] = v.xyz[k];
                    q.normale[k] = v.normal[k];
                }
                q.st[0] = v.st[0];
                q.st[1] = v.st[1];
                q.farbe = 0xFFFFFFFFU;
                g_spielPatch.dreieckDaten.push_back(q);
            }
        }
        st.dreiecke.anzahl = g_spielPatch.dreieckDaten.size() - st.dreiecke.erstes;
        g_spielPatch.stapel.push_back(std::move(st));
    }
    g_spielPatch.dreieckAnzahl = g_spielPatch.dreieckDaten.size() / 3;
    g_spielPatch.stand = 0;
    g_spielPatch.gpuAktuell = false;
}

kartegpu::Punkt3 punkt3(const karte::KameraPunkt& p, bool weiss) {
    kartegpu::Punkt3 q{};
    q.pos[0] = p.pos[0];
    q.pos[1] = p.pos[1];
    q.pos[2] = p.pos[2];
    q.normale[0] = p.normale[0];
    q.normale[1] = p.normale[1];
    q.normale[2] = p.normale[2];
    q.st[0] = p.st[0];
    q.st[1] = p.st[1];
    q.farbe = weiss ? 0xFFFFFFFFU : p.farbe;
    return q;
}

void kanteDazu(const karte::KameraKante& k, bool weiss, std::vector<kartegpu::LinienPunkt>& aus) {
    kartegpu::LinienPunkt a{};
    a.pos[0] = k.a[0];
    a.pos[1] = k.a[1];
    a.pos[2] = k.a[2];
    a.farbe = weiss ? 0xFFFFFFFFU : k.fa;
    a.extra[0] = k.c[0];
    a.extra[1] = k.c[1];
    a.extra[2] = k.c[2];
    a.extra[3] = k.polygon ? 1.0F : 0.0F;
    kartegpu::LinienPunkt b = a;
    b.pos[0] = k.b[0];
    b.pos[1] = k.b[1];
    b.pos[2] = k.b[2];
    b.farbe = weiss ? 0xFFFFFFFFU : k.fb;
    aus.push_back(a);
    aus.push_back(b);
}

bool bewegtIst(const karte::Entitaet& en);   // app_karte_bewegt.inc

// TEMPO: Pruefsumme der Geometrie einer Szene (Ecken, Linien und Stapel) - nur fuer den Selbsttest (kameraSzeneSumme)
bool g_szeneSumme = false;
std::uint64_t szenePruefsumme(const Szene3& s) {
    std::uint64_t h = 1469598103934665603ULL;
    const auto dazu = [&h](const void* p, std::size_t n) {
        const auto* b = static_cast<const unsigned char*>(p);
        std::size_t i = 0;
        for (; i + 8 <= n; i += 8) {
            std::uint64_t w = 0;
            std::memcpy(&w, b + i, 8);
            h = (h ^ w) * 1099511628211ULL;
        }
        for (; i < n; ++i) { h = (h ^ b[i]) * 1099511628211ULL; }
    };
    dazu(s.dreieckDaten.data(), s.dreieckDaten.size() * sizeof(kartegpu::Punkt3));
    dazu(s.linienDaten.data(), s.linienDaten.size() * sizeof(kartegpu::LinienPunkt));
    for (const Stapel3& st : s.stapel) {
        const std::uint64_t w[12] = {static_cast<std::uint64_t>(st.art), st.farbe, st.dreiecke.erstes, st.dreiecke.anzahl, st.kanten.erstes, st.kanten.anzahl,
                                     st.kantenGewaehlt.erstes, st.kantenGewaehlt.anzahl, st.linien.erstes, st.linien.anzahl,
                                     static_cast<std::uint64_t>(st.nebelZwang + 1), (st.welt ? 1U : 0U) | (st.objekte << 1U) | (st.transforms << 33U)};
        dazu(w, sizeof(w));
        dazu(st.shader.data(), st.shader.size());
    }
    return h;
}

karte::KameraSzenenOptionen szenenOptionen(karte::KameraTeil teil, bool mitKanten, karte::NebelTeiler* nebel, bool ohneBewegte);
void szeneAusRoh(Szene3& s, karte::KameraSzene& roh, karte::KameraTeil teil, bool mitKanten);

// TEMPO Teil 3: was ausser den Primitiven an der Geometrie haengt - aendert es sich, baut die Kamera alles neu
std::uint64_t geoGlobal(bool mitKanten, std::size_t nebelStand, std::uint64_t bewegtSchl) {
    const Editor& ed = e();
    std::uint64_t h = 1469598103934665603ULL;
    for (const std::uint64_t w : {static_cast<std::uint64_t>(ed.ladeZaehler), static_cast<std::uint64_t>(ed.sichtStand),
                                  static_cast<std::uint64_t>(karte::farbeAus(ed.farben.pinsel[0], ed.farben.pinsel[1], ed.farben.pinsel[2])), static_cast<std::uint64_t>(ed.neuGeladen),
                                  static_cast<std::uint64_t>(mitKanten ? 1U : 0U), static_cast<std::uint64_t>(nebelStand), bewegtSchl,
                                  static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(&ed.karte))}) {
        h = (h ^ w) * 1099511628211ULL;
    }
    return h;
}

bool tempoProbe() {
    static const bool an = [] {
        const char* v = std::getenv("BHED_TEMPO_PROBE");
        return v != nullptr && v[0] == '1';
    }();
    return an;
}
bool g_teilAus = false;   // Selbsttest: kameraGeometrieTeilAus - immer voll neu bauen (wie bis TEMPO Teil 3)

void szeneBauen(Szene3& s, karte::KameraTeil teil, bool mitKanten, karte::NebelTeiler* nebel = nullptr, bool ohneBewegte = false, bool probe = false) {
    Editor& ed = e();
    karte::KameraSzenenOptionen o = szenenOptionen(teil, mitKanten, nebel, ohneBewegte);
    // TEMPO Teil 3: der volle Neubau der Geometrie zeichnet seinen Plan auf (nicht die Probe)
    if (teil == karte::KameraTeil::Geometrie && !probe) { o.plan = &g_geoPlan; }
    karte::KameraSzene roh = karte::kameraSzeneBauen(ed.karte, o);
    if (teil == karte::KameraTeil::Geometrie && !probe) { spielPatchesBauen(roh.spielPatches); }   // NEBEL2 Punkt E
    szeneAusRoh(s, roh, teil, mitKanten);
}

karte::KameraSzenenOptionen szenenOptionen(karte::KameraTeil teil, bool mitKanten, karte::NebelTeiler* nebel, bool ohneBewegte) {
    Editor& ed = e();
    karte::KameraSzenenOptionen o;
    o.teil = teil;
    // TESTER1811: die Entities, die sich gerade von selbst bewegen, stehen in ihrer eigenen Szene (g_bewegt)
    if (ohneBewegte) {
        o.entitaetWahl = [](const karte::Entitaet& x) { return !bewegtIst(x); };
    }
    o.kanten = mitKanten;
    o.winkel = ed.anzeige.winkel;
    o.namen = ed.anzeige.namen;
    o.lichtRadien = ed.anzeige.lichtRadien;
    o.zielnamen = ed.ent.zielnamen;
    // NEBEL613: mit Echtzeit-Licht und Nebelpinseln die Pinselflaechen wie q3map2 an den Nebeln teilen (s und t je Ecke)
    o.nebel = nebel;
    if (nebel != nullptr) {
        o.keinNebel = [](const std::string& sh) { return shaderOhneNebel(sh); };
        o.nebelSeiteVerdeckt = [](const karte::Flaeche& fl) { return nebelSeiteVerdeckt(fl); };
    }
    // ECHTGLOW: ein Shader mit rgbGen lightingDiffuse (u. a.) zeichnet auf der Welt anders als an einer Entity - deren Flaechen in
    // einen eigenen Stapel (gefragt wird nur fuer Flaechen von Entities, die das Spiel zur Laufzeit zeichnet)
    o.weltEigen = [](const std::string& sh) { return shaderWeltEigen(sh); };
    if (nebel != nullptr) { o.nebelPinsel = [](const karte::Pinsel& p) { return nebelPinselIst(p); }; }   // TEMPO Teil 3
    // TEMPO3: die Aenderungsstaende fuer den Plan aus dem gemeinsamen Lauf ueber alle Flaechen (in der Folge der Karte)
    if (teil == karte::KameraTeil::Geometrie) {
        struct Suche {
            std::size_t stelle = 0;
            const AenderungsLauf* lauf = nullptr;
        };
        auto suche = std::make_shared<Suche>();
        o.primitivStand = [suche](const karte::Primitiv& p, const karte::Entitaet& ent) { return kameraStandAusLauf(p, ent, suche->stelle, suche->lauf); };
    }
    return o;
}

void szeneAusRoh(Szene3& s, karte::KameraSzene& roh, karte::KameraTeil teil, bool mitKanten) {
    Editor& ed = e();
    s.stapel.clear();
    s.dreieckDaten.clear();
    s.linienDaten.clear();
    s.mitKanten = mitKanten;
    // TEMPO: wie oft die Ecken der Geometrie beim Umkopieren umzogen (Zaehler ohne Uhr)
    const bool zaehlen = teil == karte::KameraTeil::Geometrie;
    if (zaehlen) {
        ed.tempo.szeneUmzuege = 0;
        ed.tempo.szeneUmzugBytes = 0;
    }
    // TEMPO: die Ziele vorab in voller Groesse - ohne zogen die Ecken beim Wachsen rund 30-mal um (duel_mos_espa: 1,7 Mio. Ecken,
    // ~120 MB kopiert je Neubau); dieselben Ecken in derselben Folge
    {
        std::size_t ecken = 0;
        std::size_t linien = 0;
        for (const karte::KameraStapel& st : roh.stapel) {
            ecken += st.dreiecke.size();
            linien += 2 * (st.kanten.size() + st.kantenGewaehlt.size() + st.linien.size());
        }
        s.dreieckDaten.reserve(ecken);
        s.linienDaten.reserve(linien);
    }
    for (karte::KameraStapel& st : roh.stapel) {
        Stapel3 z;
        z.art = st.art;
        z.shader = st.shader;
        z.farbe = st.farbe;
        z.objekte = st.objekte;
        z.transforms = st.transforms;
        z.nebelZwang = st.nebelZwang;   // NEBEL2 Punkt E
        z.welt = !st.laufzeit;          // ECHTGLOW
        z.dreiecke.erstes = s.dreieckDaten.size();
        for (const karte::KameraPunkt& p : st.dreiecke) {
            const kartegpu::Punkt3* vorher = s.dreieckDaten.data();
            s.dreieckDaten.push_back(punkt3(p, false));
            if (zaehlen && s.dreieckDaten.data() != vorher && vorher != nullptr) {
                ++ed.tempo.szeneUmzuege;
                ed.tempo.szeneUmzugBytes += (s.dreieckDaten.size() - 1) * sizeof(kartegpu::Punkt3);
            }
        }
        z.dreiecke.anzahl = s.dreieckDaten.size() - z.dreiecke.erstes;
        const auto bereich = [&](const std::vector<karte::KameraKante>& v, Bereich& b) {
            b.erstes = s.linienDaten.size();
            for (const karte::KameraKante& k : v) { kanteDazu(k, false, s.linienDaten); }
            b.anzahl = s.linienDaten.size() - b.erstes;
        };
        bereich(st.kanten, z.kanten);
        bereich(st.kantenGewaehlt, z.kantenGewaehlt);
        bereich(st.linien, z.linien);
        s.stapel.push_back(std::move(z));
        st.dreiecke = {};
        st.kanten = {};
        st.kantenGewaehlt = {};
    }
    s.tint.clear();
    for (const karte::KameraPunkt& p : roh.wahlDreiecke) { s.tint.push_back(punkt3(p, true)); }
    s.tintKanten.clear();
    s.overlay.clear();
    for (const karte::KameraKante& k : roh.wahlKanten) {
        kanteDazu(k, true, s.overlay);
        if (k.polygon) { kanteDazu(k, true, s.tintKanten); }
    }
    s.tintLinien.clear();
    for (const karte::KameraKante& k : roh.wahlTintLinien) { kanteDazu(k, true, s.tintLinien); }
    s.namen = std::move(roh.namen);
    s.dreieckAnzahl = roh.dreieckAnzahl;
    s.linienPunkte = s.linienDaten.size();
    s.tintObjekte = roh.tintObjekte;
    s.tintTransforms = roh.tintTransforms;
    s.overlayObjekte = roh.overlayObjekte;
    s.overlayTransforms = roh.overlayTransforms;
    s.wahlPrimitive = roh.wahlPrimitive;
    s.gpuAktuell = false;
    if (zaehlen && g_szeneSumme) { ed.tempo.szeneSumme = szenePruefsumme(s); }
}

// TEMPO Teil 3: nur die Ecken der seit dem letzten vollen Neubau geaenderten Pinsel und Patches ersetzen - in der Grafikkarte (und in
// der Kopie fuer Probe und Pruefsumme). false: voll neu bauen. Mit der Probe danach ein voller Neubau zum Vergleich (Pruefsumme).
bool geoTeilErsetzen(karte::NebelTeiler* nebel, bool ohneBewegte) {
    Editor& ed = e();
    const karte::KameraSzenenOptionen o = szenenOptionen(karte::KameraTeil::Geometrie, false, nebel, ohneBewegte);
    std::vector<karte::KameraTeilErsatz> ersatz;
    std::size_t neu = 0;
    if (!karte::kameraSzeneTeil(ed.karte, o, g_geoPlan, ersatz, neu)) {
        ++ed.tempo.szeneTeilAbgelehnt;
        return false;
    }
    const bool kopie = tempoProbe() || g_szeneSumme;
    if (kopie && g_geoSchatten.empty() && g_geo.dreieckAnzahl > 0) {
        g_geoPlan.gueltig = false;   // ohne Kopie ist die Probe nicht moeglich - einmal voll
        return false;
    }
    std::vector<kartegpu::Punkt3> punkte;
    std::size_t ecken = 0;
    for (const karte::KameraTeilErsatz& z : ersatz) {
        if (z.stapel >= g_geo.stapel.size()) {
            g_geoPlan.gueltig = false;
            return false;
        }
        const std::size_t ab = g_geo.stapel[z.stapel].dreiecke.erstes + z.erstes;
        punkte.clear();
        for (const karte::KameraPunkt& p : z.punkte) { punkte.push_back(punkt3(p, false)); }
        if (!g_geo.dreiecke.teilSetzen(ab * sizeof(kartegpu::Punkt3), punkte.data(), punkte.size() * sizeof(kartegpu::Punkt3))) {
            g_geoPlan.gueltig = false;
            return false;
        }
        if (kopie && ab + punkte.size() <= g_geoSchatten.size()) { std::copy(punkte.begin(), punkte.end(), g_geoSchatten.begin() + static_cast<std::ptrdiff_t>(ab)); }
        ecken += punkte.size();
    }
    ++ed.tempo.szeneTeilNeubauten;
    ed.tempo.szeneTeilPrimitive = neu;
    ed.tempo.szeneTeilEcken = ecken;
    if (kopie) {
        Szene3 jetzt;
        jetzt.stapel = g_geo.stapel;
        jetzt.dreieckDaten = g_geoSchatten;
        if (tempoProbe()) {
            Szene3 voll;
            szeneBauen(voll, karte::KameraTeil::Geometrie, false, nebel, ohneBewegte, true);
            ++ed.tempo.probeVergleiche;
            const bool gleich = szenePruefsumme(voll) == szenePruefsumme(jetzt);
            if (!gleich) { ++ed.tempo.probeAbweichungen; }
            diag::detail("TEMPO Probe Kamera-Geometrie: Vergleich " + std::to_string(ed.tempo.probeVergleiche) + ", " + std::to_string(neu) + " Primitive neu, " +
                         (gleich ? "gleich" : "ABWEICHUNG") + " (bisher " + std::to_string(ed.tempo.probeAbweichungen) + " Abweichungen)");
        }
        if (g_szeneSumme) { ed.tempo.szeneSumme = szenePruefsumme(jetzt); }
    }
    return true;
}

}  // namespace

#include "app_karte_bewegt.inc"   // TESTER1811: bewegte Entities in der Echtzeit-Ansicht
#include "app_karte_echtwetter.inc"   // TESTER1811: das Wetter der Karte in der Echtzeit-Ansicht

void kameraSzeneSumme(bool an) { g_szeneSumme = an; }
void kameraGeometrieTeilAus(bool aus) { g_teilAus = aus; }
void echtGrasTeilAus(bool aus) { g_grasTeilAus = aus; }   // TEMPO3

std::string kameraSzeneMass() {
    char z[400];
    const auto mb = [](const Szene3& s) {
        return (s.dreieckDaten.capacity() * sizeof(kartegpu::Punkt3) + s.linienDaten.capacity() * sizeof(kartegpu::LinienPunkt)) /
               (1024 * 1024);
    };
    std::snprintf(z, sizeof(z),
                  "Kamera-Szene: Geometrie %zu Dreiecke, %zu Linienpunkte, %zu Stapel; Rest %zu Dreiecke, %zu Stapel; im Speicher %zu MB",
                  g_geo.dreieckAnzahl, g_geo.linienPunkte, g_geo.stapel.size(), g_szene.dreieckAnzahl, g_szene.stapel.size(),
                  mb(g_geo) + mb(g_szene));
    return z;
}

namespace {

// FloorHeightWalker: alle sichtbaren Knoten ausser Wurzel und Gruppen.
std::vector<karte::EtagenKandidat> etagenKandidaten() {
    Editor& ed = e();
    std::vector<karte::EtagenKandidat> v;
    const karte::Kontext& k = ed.karte.kontext;
    for (const auto& ent : ed.karte.entitaeten()) {
        for (const auto& p : ent->kinder()) {
            const bool gew = ed.karte.auswahl.gewaehlt(ent.get(), p.get());
            if (p->art() == karte::Primitiv::Art::Pinsel) {
                v.push_back({static_cast<const karte::Pinsel&>(*p).grenzen(k), gew});
            } else {
                v.push_back({static_cast<const karte::Patch&>(*p).grenzen(), gew});
            }
        }
        if (!ent->istBehaelter()) {
            const karte::EntitaetsKlasse* kl = ent->klasse();
            Vektor3f o(0, 0, 0);
            (void)std::sscanf(ent->wert("origin").c_str(), "%f %f %f", &o[0], &o[1], &o[2]);
            const Vektor3f mn = kl != nullptr ? kl->mins : Vektor3f(-8, -8, -8);
            const Vektor3f mx = kl != nullptr ? kl->maxs : Vektor3f(8, 8, 8);
            v.push_back({karte::kastenAusMinMax(o + mn, o + mx), ed.karte.auswahl.gewaehlt(ent.get())});
        }
    }
    return v;
}

// --- KeyEvents (camwindow.cpp:1332-1433) ------------------------------------------

struct TastenEreignis {
    const char* name;
    unsigned flag;
    bool frei;   // CamWnd_Add_Handlers_FreeMove, sonst CamWnd_Move_Enable (nicht diskret)
};
const TastenEreignis kTastenEreignisse[] = {
    {"CameraForward", karte::kBewegVor, false},          {"CameraBack", karte::kBewegZurueck, false},
    {"CameraLeft", karte::kBewegDrehLinks, false},       {"CameraRight", karte::kBewegDrehRechts, false},
    {"CameraStrafeRight", karte::kBewegRechts, false},   {"CameraStrafeLeft", karte::kBewegLinks, false},
    {"CameraUp", karte::kBewegHoch, false},              {"CameraDown", karte::kBewegRunter, false},
    {"CameraAngleUp", karte::kBewegNeigHoch, false},     {"CameraAngleDown", karte::kBewegNeigRunter, false},
    {"CameraFreeMoveForward", karte::kBewegVor, true},   {"CameraFreeMoveBack", karte::kBewegZurueck, true},
    {"CameraFreeMoveLeft", karte::kBewegLinks, true},    {"CameraFreeMoveRight", karte::kBewegRechts, true},
    {"CameraFreeMoveForward2", karte::kBewegVor, true},  {"CameraFreeMoveBack2", karte::kBewegZurueck, true},
    {"CameraFreeMoveLeft2", karte::kBewegLinks, true},   {"CameraFreeMoveRight2", karte::kBewegRechts, true},
    {"CameraFreeMoveUp", karte::kBewegHoch, true},       {"CameraFreeMoveDown", karte::kBewegRunter, true},
    {"CameraFreeFocus", karte::kBewegFokus, true},
};

bool ereignisVerbunden(const TastenEreignis& t) {
    const Editor& ed = e();
    return t.frei ? ed.kamFenster.frei : (!ed.kamFenster.frei && !ed.kameraE.diskret);
}

// Das verbundene KeyEvent zur Taste key ohne Zusatztasten (nullptr: keins).
const TastenEreignis* ereignisFuer(int key) {
    Editor& ed = e();
    befehle::TastenBelegung kb;
    bool ziffernblock = false;
    bool erweitert = false;
    if (!tastenBelegung(key, kb, ziffernblock, erweitert) || ziffernblock) { return nullptr; }
    const std::vector<befehle::Taste> moeglich = befehle::moeglicheTasten(kb, 0, erweitert);
    for (const TastenEreignis& t : kTastenEreignisse) {
        if (!ereignisVerbunden(t)) { continue; }
        const befehle::Taste taste = ed.belegung.taste(t.name);
        if (taste == 0) { continue; }
        if (std::find(moeglich.begin(), moeglich.end(), taste) != moeglich.end()) { return &t; }
    }
    return nullptr;
}

void tasteRunter(const TastenEreignis& t) {
    Editor& ed = e();
    if (ed.kamera.flagsSetzen(t.flag)) { ed.kamFenster.tastenUhr = ImGui::GetTime(); }
    if (t.flag == karte::kBewegFokus) { ed.kamera.fokusVersatz = 0; }   // Camera_Focus_KeyDown
}

void tasteHoch(const TastenEreignis& t) {
    Editor& ed = e();
    if (ed.kamera.flagsLoeschen(t.flag)) { ed.kamFenster.tastenUhr = -1.0; }
    if (t.flag == karte::kBewegFokus) { ed.kamera.fokusVersatz = 0; }   // Camera_Focus_KeyUp
}

// --- Freelook (camwindow.cpp:1097-1177, 1768-1803) --------------------------------

ImVec2 fensterMitte() {
    // FreezePointer::getCenter: rect().center() in logischen Punkten
    const KameraFenster& f = e().kamFenster;
    const float qt = qtFaktor();
    const int b = static_cast<int>(std::lround(static_cast<float>(f.breite) / qt));
    const int h = static_cast<int>(std::lround(static_cast<float>(f.hoehe) / qt));
    return ImVec2{f.bildX + (static_cast<float>((b - 1) / 2) * qt), f.bildY + (static_cast<float>((h - 1) / 2) * qt)};
}

void freelookBeginnen() {
    Editor& ed = e();
    KameraFenster& f = ed.kamFenster;
    f.frei = true;
    if (ed.kamera.flagsLoeschen(karte::kBewegAlle)) { f.tastenUhr = -1.0; }
    zeigerSetzen(fensterMitte());   // QCursor::setPos( getCenter() )
    f.restX = 0.0F;
    f.restY = 0.0F;
}

// context_menu_show (camwindow.cpp:1097-1102): das Entitaetenmenue der
// aktiven 2D-Ansicht (ActiveXY()->OnContextMenu()), g_bCamEntityMenu = true.
void kontextmenueZeigen() {
    e().kamFenster.kontextmenue = true;
    entitaetenMenueOeffnen(true);
}

// camera_orbit_init (camwindow.cpp:1112-1123): Drehpunkt unter dem Zeiger.
// Scene_Intersect mit Treffer (BestPointSelector) kommt mit der Auswahl
// (Punkt 7); ohne Treffer 256 vor der Nahebene.
void orbitBeginnen(float x, float y) {   // camera_orbit_init
    Editor& ed = e();
    karte::Kamera& k = ed.kamera;
    const karte::Vektor2f p = k.geraetePunkt(x, y);
    const karte::GeraeteVektor eps(8.F / static_cast<float>(k.breite), 8.F / static_cast<float>(k.hoehe));   // device epsilon
    k.orbitBeginnen(karte::szeneSchnitt(ed.karte, ed.blicke[3], p, eps));   // Scene_Intersect
}

void zahlText(char* z, std::size_t n, float f) { std::snprintf(z, n, "%g", static_cast<double>(f)); }

}  // namespace

void freelookBeenden() {
    Editor& ed = e();
    KameraFenster& f = ed.kamFenster;
    if (!f.frei) { return; }
    f.frei = false;
    if (ed.kamera.flagsLoeschen(karte::kBewegAlle)) { f.tastenUhr = -1.0; }
    zeigerSetzen(fensterMitte());   // unfreeze_pointer( true )
}

ZeigerSim& zeigerSim() {
    static ZeigerSim z;
    return z;
}

// --- Der Zeiger fuer FreezePointer (Stufe 7 Punkt 6c) ------------------------------
//
// Vorher: Delta aus io.MousePos, zurueck mit ImGui::TeleportMousePos. Das setzt
// den Zeiger erst im naechsten ImGui_ImplWin32_NewFrame, und ImGui verwirft in
// dem Bild alle Lagen aus der Warteschlange (imgui.cpp UpdateInputEvents: "if
// (g.IO.WantSetMousePos) continue"). Der Weg zwischen den beiden Bildern ging
// verloren - jedes zweite Bild, etwa die Haelfte der Drehung, je nach Bildrate
// mehr oder weniger (Selbsttest: 15 statt 30 Grad bei 30 und 144 fps, 20 bei
// 500 fps). Das war "terribly low mouse sensitivity"; eine Einstellung war es
// nicht (die Vorgaben sind NRCs, auch beim ersten Start).
// Jetzt wie FreezePointer::eventFilter (NRC, Qt): die Lage sofort lesen
// (GetCursorPos), das Delta zur Mitte, sofort zurueck (SetCursorPos). Was unter
// einem logischen Qt-Punkt bleibt, wird mitgenommen statt gerundet - so dreht
// derselbe Mausweg gleich weit, egal in wie vielen Bildern er ankommt.

float qtFaktor() {
    const float dpi = freelookDpiErsatz > 0.0F ? freelookDpiErsatz : g_app->dpiScale;
    return std::max(1.0F, std::round(dpi));
}

namespace {

bool imSelbsttest() {
    static const bool imTest = std::getenv("BHED_EDITORTEST") != nullptr;
    return imTest;
}

// Im Selbsttest ohne ZeigerSim: ein Zeiger, der den Lagen der Testmaus folgt
// (setzeMaus) - die Tests der Stufen 1-6 bewegen die Maus so.
struct TestZeiger {
    ImVec2 lage{0.0F, 0.0F};
    ImVec2 io{0.0F, 0.0F};
    bool an = false;
};
TestZeiger g_testZeiger;

void* hauptfenster() { return ImGui::GetMainViewport()->PlatformHandleRaw; }

// dock1: mit eigenen Fenstern (ImGuiConfigFlags_ViewportsEnable) rechnet ImGui
// in Bildschirmpunkten - fuer die Kamera in jedem Fenster, auch auf einem
// zweiten Bildschirm. Ohne sie in Punkten des Hauptfensters.
bool bildschirmPunkte() { return (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0; }

}  // namespace

bool zeigerHolen(ImVec2& p) {
    const ZeigerSim& z = zeigerSim();
    if (z.an) {
        p = ImVec2{z.x, z.y};
        return true;
    }
    if (imSelbsttest()) {
        if (!ImGui::IsMousePosValid()) { return false; }
        const ImVec2 jetzt = ImGui::GetIO().MousePos;
        if (!g_testZeiger.an) {
            g_testZeiger.an = true;
            g_testZeiger.lage = jetzt;
            g_testZeiger.io = jetzt;
        }
        g_testZeiger.lage = ImVec2{g_testZeiger.lage.x + jetzt.x - g_testZeiger.io.x, g_testZeiger.lage.y + jetzt.y - g_testZeiger.io.y};
        g_testZeiger.io = jetzt;
        p = g_testZeiger.lage;
        return true;
    }
    int x = 0;
    int y = 0;
    if (!(bildschirmPunkte() ? platform::zeigerLage(x, y) : platform::zeigerImFenster(hauptfenster(), x, y))) { return false; }
    p = ImVec2{static_cast<float>(x), static_cast<float>(y)};
    return true;
}

void zeigerSetzen(ImVec2 p) {
    ZeigerSim& z = zeigerSim();
    if (z.an) {
        z.x = std::floor(p.x);
        z.y = std::floor(p.y);
        ++z.gesetzt;
        return;
    }
    if (imSelbsttest()) {   // der echte Zeiger des Anwenders bleibt
        g_testZeiger.an = true;
        g_testZeiger.lage = p;
        g_testZeiger.io = ImGui::GetIO().MousePos;
        return;
    }
    if (bildschirmPunkte()) {
        (void)platform::zeigerSetzen(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)));
    } else {
        (void)platform::zeigerImFensterSetzen(hauptfenster(), static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.y)));
    }
}

bool zeigerDelta(ImVec2 anker, float qt, float& restX, float& restY, int& dx, int& dy) {
    dx = 0;
    dy = 0;
    ImVec2 p;
    if (!zeigerHolen(p)) { return false; }
    const float ddx = p.x - anker.x;
    const float ddy = p.y - anker.y;
    if (ddx == 0.0F && ddy == 0.0F) { return false; }
    restX += ddx;
    restY += ddy;
    dx = static_cast<int>(std::trunc(restX / qt));
    dy = static_cast<int>(std::trunc(restY / qt));
    restX -= static_cast<float>(dx) * qt;
    restY -= static_cast<float>(dy) * qt;
    zeigerSetzen(anker);
    return dx != 0 || dy != 0;
}

// Wie ImGui_ImplWin32_UpdateMouseData: ein io.WantSetMousePos setzt den Zeiger
// (SetCursorPos, ganze Punkte) vor dem naechsten ImGui::NewFrame - hier den
// simulierten; der echte Zeiger des Anwenders bleibt, wo er ist.
void zeigerSimVorBackend() {
    ZeigerSim& z = zeigerSim();
    ImGuiIO& io = ImGui::GetIO();
    if (!z.an || !io.WantSetMousePos) { return; }
    z.x = std::floor(io.MousePos.x);
    z.y = std::floor(io.MousePos.y);
    ++z.gesetzt;
    z.setzenOffen = true;
    io.WantSetMousePos = false;
}

// WM_MOUSEMOVE der Nachrichtenschleife: die Lage des simulierten Zeigers. Ein
// eben abgefangenes WantSetMousePos gilt fuer ImGui::NewFrame weiter (ImGui
// verwirft dann die Lagen aus der Warteschlange, imgui.cpp UpdateInputEvents).
void zeigerSimVorBild() {
    ZeigerSim& z = zeigerSim();
    if (!z.an) { return; }
    ImGuiIO& io = ImGui::GetIO();
    if (z.setzenOffen) {
        io.WantSetMousePos = true;
        z.setzenOffen = false;
    }
    io.AddMousePosEvent(z.x, z.y);
}

bool tastenEreignisNachgebaut(const std::string& name) {
    return std::any_of(std::begin(kTastenEreignisse), std::end(kTastenEreignisse),
                       [&name](const TastenEreignis& t) { return name == t.name; });
}

bool befehlVerbunden(const std::string& name) {
    const befehle::Befehl* b = befehle::finden(name);
    if (b == nullptr || (b->art & befehle::kKeyEvent) == 0U) { return true; }
    // CamWnd_Move_Discrete_Enable: die diskreten Befehle nur ausserhalb des
    // Freelooks und bei "Discrete movement"; reine KeyEvents nie als Befehl.
    if ((b->art & befehle::kCommand) != 0U) { return e().kameraE.diskret && !e().kamFenster.frei; }
    return false;
}

bool kameraTasteVerbraucht(int key) {
    Editor& ed = e();
    KameraFenster& f = ed.kamFenster;
    const auto k = static_cast<ImGuiKey>(key);
    bool verbraucht = false;
    if (ImGui::IsKeyPressed(k, true)) {
        // PressedKeys_key_press: nur ohne Zusatztasten (auch ohne KeypadModifier)
        if (qtZusatztasten() == 0) {
            const TastenEreignis* t = ereignisFuer(key);
            const bool neu = std::find(f.tasten.begin(), f.tasten.end(), key) == f.tasten.end();
            if (neu && ImGui::IsKeyPressed(k, false)) {
                f.tasten.push_back(key);
                if (t != nullptr) { tasteRunter(*t); }
            }
            verbraucht = t != nullptr;   // auch bei der Wiederholung
        }
    }
    if (ImGui::IsKeyReleased(k)) {
        // PressedKeys_key_release: unabhaengig von Zusatztasten
        const auto it = std::find(f.tasten.begin(), f.tasten.end(), key);
        if (it != f.tasten.end()) {
            f.tasten.erase(it);
            if (const TastenEreignis* t = ereignisFuer(key)) {
                tasteHoch(*t);
                verbraucht = true;
            }
        }
    }
    return verbraucht;
}

void kameraTastenLoslassen() {
    Editor& ed = e();
    KameraFenster& f = ed.kamFenster;
    // Keys_releaseAll
    for (const int key : f.tasten) {
        if (const TastenEreignis* t = ereignisFuer(key)) { tasteHoch(*t); }
    }
    f.tasten.clear();
}

bool kameraBrauchtBilder() {
    const Editor& ed = e();
    // TEMPO6: auch, solange der Asset-Browser Vorschauen im Arbeitsfaden liest (wie die Bilder: fertige kommen je Bild herein)
    // TEMPO8: und solange ein Verzeichnis des Texturbrowsers auf seine Bildmasse wartet
    // WETTER615: und solange die Kamera zeigt, was die Echtzeit-Ansicht aus der Zeit rechnet (ZeichenAnlass im letzten Bild): Effekte
    // im Bild (32), Halme im Wind (512), bewegte Entities (1024), Wetter (2048). Ruhte die Hauptschleife (nach einer Sekunde ohne
    // Eingabe vier Bilder je Sekunde), sprang all das nur noch alle 250 ms weiter. Nur, wenn die Kamera im letzten Programmbild an der
    // Reihe war (ein nicht gezeigtes Kamerafenster haelt nichts wach); ohne solche Inhalte ruht das Programm wie bisher.
    constexpr unsigned kZeit = 32U | 512U | 1024U | 2048U;
    const bool zeit = (ed.kamFenster.anlass.laeuft & kZeit) != 0U && ed.kamFenster.programmBild + 1 >= ImGui::GetFrameCount();
    return ed.kamera.bewegung != 0U || ed.kamFenster.frei || !lager().fertig() || assetVorschauLaeuft() || modellBrowserLaedt() ||
           texturenLaden() || zeit;
}

bool kameraBilderFertig() {
    lager().abholen();
    return lager().fertig() && !texturenLaden();   // TEMPO8: auch die Verzeichnisse des Texturbrowsers, die auf ihre Bildmasse warten
}

bool kameraPixel(int x, int y, unsigned char rgba[4]) { return kartegpu::pixel(200, x, y, rgba); }
bool kameraBild(std::vector<unsigned char>& rgba, int& breite, int& hoehe) { return kartegpu::bildLesen(200, rgba, breite, hoehe); }

// QERApp_LoadImage ueber das Dateisystem des Spiels (jpg, png, tga)
bool kartenBildRgba(const std::string& name, std::vector<unsigned char>& rgba, int& breite, int& hoehe) {
    const Editor& ed = e();
    if (!ed.karteSpiel) { return false; }
    image::Image b = bildLaden(ed.karteSpiel->fs, name);
    if (!b.ok) { return false; }
    rgba = std::move(b.rgba);
    breite = b.width;
    hoehe = b.height;
    return true;
}

void* texturBild(const std::string& shader) {
    const Bild* b = lager().holen(shader);
    return b != nullptr && b->fertig ? b->srv : nullptr;
}

void texturBilderAbholen() { lager().abholen(); }

bool echtBildStufen(const std::string& bild, bool keinTc, std::vector<std::vector<unsigned char>>& stufen, std::vector<std::array<int, 2>>& groessen) {
    const SpielLaden l = spielLaden(std::string(), bild, keinTc);   // MR8 Punkt 1
    const Bild* b = lager().holen(bild, l);
    if (b == nullptr || !b->fertig || b->srv == nullptr) { return false; }
    stufen.clear();
    groessen.clear();
    int anzahl = 1;
    for (int i = 0; i < anzahl; ++i) {
        std::vector<unsigned char> px;
        int w = 0;
        int h = 0;
        if (!kartegpu::texturLesen(b->srv, i, px, w, h, anzahl)) { return false; }
        stufen.push_back(std::move(px));
        groessen.push_back({w, h});
    }
    return true;
}

int kameraBildErsatz(const std::string& shader) {
    const Bild* b = lager().holen(shader);
    if (b == nullptr || !b->fertig) { return -1; }
    return b->ersatz ? 1 : 0;
}

bool shaderZustand(const std::string& shader, kartegpu::Zustand3& z, bool& durchsichtig) {   // OpenGLShader::construct (Textured)
    const Bild* b = lager().holen(shader);
    if (b == nullptr || !b->fertig) { return false; }
    Editor& ed = e();
    const karte::ShaderEintrag* se = ed.karteSpiel ? ed.karteSpiel->inventar.shaderFinden(shader) : nullptr;
    const unsigned flags = se != nullptr ? se->flags : 0U;
    durchsichtig = (flags & karte::QER_TRANS) != 0U;
    z.licht = true;
    z.wegschneiden = (flags & karte::QER_CULL) == 0U || se->cull == 1;   // eCullBack
    if ((flags & karte::QER_ALPHATEST) != 0U) {
        z.alphaFunktion = se->alphaFunc;
        z.alphaRef = se->alphaRef;
    }
    if (durchsichtig) {
        z.mischen = kartegpu::Mischen::Alpha;
        z.tiefe = kartegpu::TiefenTest::KleinerGleich;
        z.tiefeSchreiben = false;
    }
    z.bild = b->srv;
    z.farbe[0] = 1;
    z.farbe[1] = 1;
    z.farbe[2] = 1;
    z.farbe[3] = durchsichtig ? se->trans : 1.0F;
    return true;
}

void echtBildlagerZahlen(std::size_t& editor, std::size_t& editorBytes, std::size_t& spiel, std::size_t& spielBytes) {
    lager().zaehlen(editor, editorBytes, spiel, spielBytes);
}

// REST2 P2: das Bild, das das Spielbild des Echtzeit-Lichts fuer die Grundstufe des Shaders laedt - mit alphaFunc/blendFunc das
// Bild der ersten Stufe (Stufe 9c), sonst das der Bildstufe; ohne beides (kein Skript: R_FindShader nimmt das Bild des Namens,
// tr_shader.cpp:3502) der Shader selbst
std::string spielGrundBild(const std::string& shader, const SpielDarstellung& sd) {
    return !sd.bild.empty() ? sd.bild : !sd.grundBild.empty() ? sd.grundBild : shader;
}
std::string echtSpielbildName(const std::string& shader) { return spielGrundBild(shader, spielDarstellung(shader)); }

// MR8 Punkt 1 (Selbsttest): das Register des Echtzeit-Lichts neu anfangen (wie nach einem neuen Spielbild; REST2 4b: mit der
// Reihenfolge des Spielbilds bzw. der geoeffneten .bsp, sonst leer).
void echtRegisterNeu() {
    g_echtRegisterNeu = true;
    (void)echtRegister();
}

bool echtBildKlammern(const std::string& shader, const std::string& bild) { return spielLaden(shader, bild, false).klammern; }

bool echtBildStufenFuer(const std::string& shader, const std::string& bild, bool keinTc, std::vector<std::vector<unsigned char>>& stufen,
                        std::vector<std::array<int, 2>>& groessen) {
    (void)spielLaden(shader, bild, keinTc);   // R_FindShader des Shaders, falls noch nicht geschehen
    return echtBildStufen(bild, keinTc, stufen, groessen);
}

const void* echtBildTextur(const std::string& bild, bool keinTc) {
    const Bild* b = lager().holen(bild, spielLaden(std::string(), bild, keinTc));
    if (b == nullptr || !b->fertig || b->srv == nullptr) { return nullptr; }
    return kartegpu::bildRessource(b->srv);
}

void texturBilderNeuLaden() { lager().neuLaden(); }

// Stufe 7 (Schnell-Backen): das Bild eines Shaders fuer die gebackenen Flaechen (MR7 P40: wie im Spiel, spielLaden)
void* kameraTexturBild(const std::string& shader) {
    const ShaderInfo* si = echtShaderInfo(shader);
    const SpielLaden l = spielLaden(shader, shader, si != nullptr && si->bildKeinTc);
    const Bild* b = lager().holen(shader, l);
    return (b != nullptr && b->fertig) ? b->srv : nullptr;
}

bool kameraTexturFarbe(const std::string& shader, float rgb[3]) {
    const Bild* b = lager().holen(shader);
    if (b == nullptr || !b->fertig) { return false; }
    rgb[0] = b->farbe[0];
    rgb[1] = b->farbe[1];
    rgb[2] = b->farbe[2];
    return true;
}

// Stufe 9c: die Farbe, die q3map2 einem Flaechenlicht gibt (si.color aus dem Shaderbild);
// fehlt das Bild (notex/shadernotex), nimmt q3map2 "*default" - weiss (image.cpp:255).
std::size_t kameraBildAnkuenfte() { return lager().m_ankuenfte; }

bool kameraLichtFarbe(const std::string& shader, float rgb[3]) {
    const Bild* b = lager().holen(shader);
    if (b == nullptr || !b->fertig) { return false; }
    for (int i = 0; i < 3; ++i) { rgb[i] = b->ersatz ? 1.0F : b->farbe[static_cast<std::size_t>(i)]; }
    return true;
}

// --- Befehle --------------------------------------------------------------------

void kameraBefehl(const std::string& name) {
    Editor& ed = e();
    karte::Kamera& k = ed.kamera;
    karte::KameraEinstellungen& c = ed.kameraE;
    if (name == "CenterView") {
        k.winkelZuruecksetzen();
    } else if (name == "CameraFocusOnSelected") {
        k.setzeUrsprung(k.fokusPosition(ed.workzone));
    } else if (name == "ToggleCubicClip") {
        c.kubisch = !c.kubisch;   // Camera_SetFarClip
        k.projektionAktualisieren(c);
        einstellungenSpeichern();
    } else if (name == "CubicClipZoomIn") {
        karte::kubikHinein(c);
        k.projektionAktualisieren(c);
        einstellungenSpeichern();
    } else if (name == "CubicClipZoomOut") {
        karte::kubikHinaus(c);
        k.projektionAktualisieren(c);
        einstellungenSpeichern();
    } else if (name == "UpFloor" || name == "DownFloor") {
        (void)k.etageWechseln(name == "UpFloor", etagenKandidaten());
    } else if (name == "CameraModeNext") {
        c.modus = karte::naechsterModus(c.modus);
        einstellungenSpeichern();
    } else if (name == "CameraModePrev") {
        c.modus = karte::vorherigerModus(c.modus);
        einstellungenSpeichern();
    } else if (name == "CameraSpeedInc" || name == "CameraSpeedDec") {
        // CameraSpeed_increase/_decrease (camwindow.cpp:2474-2485): Text als
        // Ausgabe, die Zahl als Warnung - auf einer Zeile
        if (name == "CameraSpeedInc") {
            karte::tempoHoeher(c);
            konsoleSchreiben(KonsolenZeile::Art::Ausgabe, " ++Camera Move Speed: ");
        } else {
            karte::tempoNiedriger(c);
            konsoleSchreiben(KonsolenZeile::Art::Ausgabe, " --Camera Move Speed: ");
        }
        konsoleSchreiben(KonsolenZeile::Art::Warnung, std::to_string(c.tempo) + "\n");
        einstellungenSpeichern();
    } else if (name == "ShowStats") {
        c.zeigeStatistik = !c.zeigeStatistik;
        einstellungenSpeichern();
    } else if (name == "ShowWorkzone3d") {
        c.zeigeWorkzone = !c.zeigeWorkzone;
        einstellungenSpeichern();
    } else if (name == "ShowSize3d") {
        c.zeigeGroesse = !c.zeigeGroesse;
        einstellungenSpeichern();
    } else if (name == "CameraForward") {
        k.vorDiskret();
    } else if (name == "CameraBack") {
        k.zurueckDiskret();
    } else if (name == "CameraLeft") {
        k.drehLinksDiskret();
    } else if (name == "CameraRight") {
        k.drehRechtsDiskret();
    } else if (name == "CameraStrafeRight") {
        k.rechtsDiskret();
    } else if (name == "CameraStrafeLeft") {
        k.linksDiskret();
    } else if (name == "CameraUp") {
        k.hochDiskret();
    } else if (name == "CameraDown") {
        k.runterDiskret();
    } else if (name == "CameraAngleUp") {
        k.neigHochDiskret();
    } else if (name == "CameraAngleDown") {
        k.neigRunterDiskret();
    }
}

// --- Zeichnen und Bedienen ----------------------------------------------------------

void kameraZeichnen() {
    assetAblageZiel();   // Stufe 9 Punkt 11: aus dem Asset-Browser ablegen
    Editor& ed = e();
    karte::Kamera& k = ed.kamera;
    const karte::KameraEinstellungen& c = ed.kameraE;
    KameraFenster& f = ed.kamFenster;
    const auto beginn = std::chrono::steady_clock::now();
    // ECHTRUCKLER: das Fenster war im vorigen Bild des Programms nicht da (anderer Tab, geschlossen) - die Ansicht faengt neu an.
    // Nach dem Programmbild, nicht nach gezeichneten Bildern: ein ruhendes Fenster zeichnet nach Bedarf, ist aber da.
    const int programmBild = ImGui::GetFrameCount();
    if (programmBild > f.programmBild + 1) { f.neuAnfang = true; }
    f.programmBild = programmBild;
    const ImVec2 o = ImGui::GetWindowPos();
    const ImVec2 groesse = ImGui::GetWindowSize();
    f.bildX = o.x;
    f.bildY = o.y;
    f.breite = std::max(1, static_cast<int>(f.messBreite > 0 ? static_cast<float>(f.messBreite) : groesse.x));
    f.hoehe = std::max(1, static_cast<int>(f.messHoehe > 0 ? static_cast<float>(f.messHoehe) : groesse.y));
    k.breite = f.breite;
    k.hoehe = f.hoehe;
    k.projektionAktualisieren(c);
    k.modelviewAktualisieren();
    const double jetzt = ImGui::GetTime();
    // Selection_UpdateWorkzone: Select_GetBounds = getBoundsSelected
    if (ed.karte.auswahl.anzahl() != 0) {
        const Kasten b = karte::auswahlGrenzenPivot(ed.karte);
        if (karte::kastenGueltig(b)) { ed.workzone = b; }
    }
    ed.bearbeitung.arbeitsbereich = ed.workzone;
    // m_view (Camera_updateProjection/-Modelview) und onSizeChanged
    ed.blicke[3].bauen(k.projektion, k.modelview, static_cast<std::size_t>(f.breite), static_cast<std::size_t>(f.hoehe));
    beobachterGroesse(3, f.breite, f.hoehe);
    ++f.bilder;
    // Camera_keyMove: ein Schritt je Durchlauf mit gemessener Zeit
    if (k.bewegung != 0U) {
        float dt = f.tastenUhr >= 0.0 ? static_cast<float>(jetzt - f.tastenUhr) : 0.0F;
        if (dt == 0.0F) { dt = 0.008F; }   // some reasonable move at the very start
        f.tastenUhr = jetzt;
        k.tastenSteuern(dt, c, ed.workzone);
    }

    // --- Szene
    lager().abholen();
    const bool mitKanten = c.modus == karte::KameraModus::Draht || c.modus == karte::KameraModus::TexturDraht;
    const std::size_t stand = szeneStand();
    const std::size_t geoStand = geometrieStand();
    const auto t0 = std::chrono::steady_clock::now();
    bool neu = false;
    // NEBEL613: mit Echtzeit-Licht teilt die Geometrie die Pinselflaechen an den Nebelpinseln (ChopFaceSurfaceByBrush); ohne
    // Nebelpinsel oder ohne Echtzeit-Licht bleibt sie, wie sie war
    std::size_t nebelStand = 0;
    karte::NebelTeiler* nebelTeiler = echtLichtAktiv() ? nebelTeilerFuer(geoStand, nebelStand) : nullptr;
    const auto tNebel = std::chrono::steady_clock::now();
    // TESTER1811: was sich im Spiel von selbst bewegt, bewegt sich im Echtzeit-Licht (Schalter Show motion) - nicht, solange die
    // gebaute Karte gezeigt wird (dort stehen die Pinsel nicht im Bild)
    const bool ohneBewegung = t1811Vorher("bewegung");   // Selbsttest: die Schalter gelten als aus (BHED_T1811_OHNE)
    const bool ohneWetter = t1811Vorher("wetter");
    const std::uint64_t bewegtSchl =
        bewegungPflegen(geoStand, mitKanten, echtLichtAktiv() && ed.echtLicht.bewegung && !ohneBewegung && !ed.echtLicht.gebackenZeigen && !lumpSpielbildGezeigt());
    const auto tBewegt = std::chrono::steady_clock::now();
    auto tGeo = tBewegt;
    if (g_geo.stand != geoStand || g_geo.mitKanten != mitKanten || g_geo.nebelStand != nebelStand || g_geo.bewegtSchl != bewegtSchl) {
        // TEMPO Teil 3: nach einer Aenderung derselben Karte nur die geaenderten Pinsel und Patches (dieselben Ecken wie ein voller Neubau)
        const std::uint64_t global = geoGlobal(mitKanten, nebelStand, bewegtSchl);
        const bool teil = !g_teilAus && !mitKanten && g_geo.mitKanten == mitKanten && g_geo.nebelStand == nebelStand && g_geo.bewegtSchl == bewegtSchl &&
                          global == g_geoGlobal && g_geoPlan.gueltig && g_geo.gpuAktuell && g_geo.dreiecke.gueltig() && geoTeilErsetzen(nebelTeiler, bewegtSchl != 0);
        if (!teil) {
            szeneBauen(g_geo, karte::KameraTeil::Geometrie, mitKanten, nebelTeiler, bewegtSchl != 0);
            g_geoGlobal = global;
            g_geoSchatten.clear();
        }
        tGeo = std::chrono::steady_clock::now();
        g_geo.stand = geoStand;
        g_geo.nebelStand = nebelStand;
        g_geo.bewegtSchl = bewegtSchl;
        ++ed.geoNeubauten;
        neu = true;
    }
    if (g_szene.stand != stand || g_szene.mitKanten != mitKanten) {
        szeneBauen(g_szene, karte::KameraTeil::Rest, mitKanten);
        g_szene.stand = stand;
        ++ed.restNeubauten;
        neu = true;
    }
    if (neu) {
        const auto tEnde = std::chrono::steady_clock::now();
        const auto ms = [](std::chrono::steady_clock::time_point a, std::chrono::steady_clock::time_point b) {
            return std::chrono::duration<double, std::milli>(b - a).count();
        };
        ed.kameraNeubauMs = ms(t0, tEnde);
        // ECHTZIEHEN: Nebel teilen, Bewegtes, Geometrie (0 ohne Neubau), Rest
        ed.kameraNeubauTeile = {ms(t0, tNebel), ms(tNebel, tBewegt), ms(tBewegt, tGeo), ms(tGeo, tEnde)};
    }
    Szene3& s = g_szene;

    // --- Schrift wie die 2D-Ansichten (Myriad Pro 8 pt -> Segoe UI)
    ImFont* ansichtSchrift = glSchrift();   // GlobalOpenGL().m_font
    const float schriftPx = glSchriftPx();
    ImGui::PushFont(ansichtSchrift, schriftPx / std::max(0.01F, g_app->dpiScale * g_app->uiScale));
    const float schriftHoehe = std::round(ImGui::GetFontSize());

    const karte::Matrix4 vp = k.sicht();
    if (!g_spielPatchListe.empty()) {
        // NEBEL2 Punkt E: RB_SurfaceGrid mit viewParms.ori (Auge, axis[0]) - die Blickrichtung wie nebelBildSetzen aus der w-Zeile
        float vorn[3] = {vp[3], vp[7], vp[11]};
        const float l = std::sqrt(vorn[0] * vorn[0] + vorn[1] * vorn[1] + vorn[2] * vorn[2]);
        if (l > 0.0F) {
            for (float& x : vorn) { x /= l; }
        }
        const float auge[3] = {k.ursprung[0], k.ursprung[1], k.ursprung[2]};
        spielPatchesJetzt(auge, vorn);
    }
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const auto& hg = ed.farben.kameraHinten;
    const float hinten[4] = {hg[0], hg[1], hg[2], 0.0F};
    // Renderer_GetStats: Objekte, Zustaende, Matrix-Wechsel dieses Bilds
    std::size_t prims = 0;
    std::size_t zustaende = 0;
    std::size_t transforms = 0;
    const auto zaehlen = [&](std::size_t objekte, std::size_t wechsel) {
        if (objekte == 0) { return; }
        prims += objekte;
        transforms += wechsel;
        ++zustaende;
    };
    // Stufe 7 Punkt 5: Echtzeit-Licht (eigene Funktion) - Lichter und Schatten vor dem Bild.
    // Erst, wenn die Geometrie auf der Grafikkarte liegt (sonst merkte sich ein
    // Schattenwuerfel den alten Stand).
    // rc608 Teil 11: "Built map as in the game" - die gebaute Karte durch den Zeichner der Vorschau, vor beginnen()
    // (er braucht das Geraet fuer sich). Mit dem Schnell-Backen ersetzt es die Pinsel ganz, das Echtzeit-Licht ruht.
    const bool texturModus = c.modus == karte::KameraModus::Textur || c.modus == karte::KameraModus::TexturDraht;
    // rc610 R1: nur neu zeichnen, wenn sich etwas geaendert hat (ZeichenAnlass, NRC queueDraw). An der Zeit haengen die
    // Kamerafahrt und der Freelook, ladende Texturen, das gezeigte Spielbild (Shader und Modelle nach der Zeit), die Effekte der
    // Echtzeit-Ansicht, "Im Editor spielen" und die ausstehenden Schattenwuerfel des Echtzeit-Lichts.
    const unsigned laeuft = (k.bewegung != 0U ? 2U : 0U) | (f.frei ? 4U : 0U) | (!lager().fertig() ? 8U : 0U) |
                            ((texturModus && ed.echtLicht.spielbildGezeigt) ? 16U : 0U) |
                            // WETTER615 Teil 2: nur, wenn das letzte Bild Effekte zeigte (bis rc614 mit eingeschalteten Effekten immer, auch
                            // ohne fx_runner oder mit allen ausserhalb des Bilds - jedes Bild der Schleife zeichnete die Kamera neu)
                            ((echtLichtAktiv() && ed.echtLicht.effekte && g_effekteImBild) ? 32U : 0U) |
                            (spielenAktiv() ? 64U : 0U) | (bauLaeuft() ? 128U : 0U) |
                            ((echtLichtAktiv() && ed.echtLicht.wuerfelAusstehend > 0) ? 256U : 0U) |   // rc610 LICHT1: Schattenwuerfel ausstehend
                            ((echtLichtAktiv() && g_grasImBild) ? 512U : 0U) |   // rc610 R2a: Halme mit ssWindIdle oder Effekt-Halme (im letzten Bild)
                            (ed.echtLicht.bewegteTeile > 0 ? 1024U : 0U) |                // TESTER1811: etwas bewegt sich
                            // TESTER1811: Wetter im Bild; WETTER615: auch, solange seine Kollision nach einer Aenderung aussteht
                            ((echtLichtAktiv() && ed.echtLicht.wetter && (ed.echtLicht.wetterTeilchen > 0 || g_wetterWartet)) ? 2048U : 0U) |
                            (g_echtNachholen ? 4096U : 0U);   // WETTER615: das Echtzeit-Licht wartete auf die Geometrie einer neuen Karte
    std::vector<float> lage(&vp[0], &vp[0] + 16);
    for (const float x : {static_cast<float>(f.breite), static_cast<float>(f.hoehe), static_cast<float>(c.msaa), hinten[0], hinten[1], hinten[2],
                          ed.farben.auswahl3d[0], ed.farben.auswahl3d[1], ed.farben.auswahl3d[2]}) {
        lage.push_back(x);
    }
    for (const float x : testfigurLage()) { lage.push_back(x); }   // CW-IMPORT Punkt 1
    const bool zeichnen = !kartegpu::verfuegbar() || ansichtZeichnen(f.anlass, std::move(lage), laeuft, kartegpu::textur(200));
    void* spielbildSrv = nullptr;
    if (zeichnen && kartegpu::verfuegbar() && texturModus) {
        // NEBEL3 Punkt 1: folgt in diesem Bild das Echtzeit-Licht (dieselbe Bedingung wie echtJetzt unten, ohne das Schnell-Backen),
        // kommt die Tabelle von r_gammaShaders einmal am Ende ueber alles - das Spielbild darunter laesst seine dann aus
        const bool echtFolgt = echtLichtAktiv() && echtMitNeuerGeometrie();
        spielbildSrv = spielbildFuerKamera(k, f.breite, f.hoehe, echtFolgt);
    }
    // rc609 J: die bearbeitete fertige Karte im Spielbild ersetzt die Pinsel wie das Schnell-Backen
    const bool lumpBild = lumpSpielbildGezeigt();
    const bool spielGebacken = spielbildSrv != nullptr && (ed.echtLicht.gebackenZeigen || lumpBild);
    if (zeichnen) { ed.echtLicht.spielbildGezeigt = spielbildSrv != nullptr; }
    // ECHTRUCKLER: soll die Kamera das Echtzeit-Licht nach einem Bild ohne zeigen (eingeschaltet, Textur-Modus, gebackene Ansicht
    // vorbei), faengt die Ansicht neu an. Ohne das Bild mit neuer Geometrie (darin ruht das Echtzeit-Licht, die Geometrie liegt
    // noch nicht auf der Grafikkarte). Bleibt das Bild stehen, faengt nichts neu an.
    if (zeichnen) {
        const bool echtSoll = !spielGebacken && echtLichtAktiv();
        if (echtSoll && !f.echtSoll) { f.neuAnfang = true; }
        f.echtSoll = echtSoll;
    } else {
        f.neuAnfang = false;
    }
    bool echtJetzt = !zeichnen && f.echtGezeigt;
    // ECHTZIEHEN (Variante 2): waehrend eines Ziehens auch im Bild mit neuer Geometrie - die Schattengeometrie hat seit Stufe 9c ihren
    // eigenen Puffer (die Bedingung g_geo.gpuAktuell stammt aus Stufe 7, als die Wuerfel aus g_geo gezeichnet wurden); g_geo geht weiter
    // unten in diesem Bild auf die Grafikkarte. TEMPO: ebenso ausserhalb eines Ziehens - nach jedem Klick setzte das Echtzeit-Licht ein
    // Bild aus (Editor-Schattierung) und baute Lichter und Schatten erst im Bild danach; jetzt im selben Bild, dasselbe Bild danach.
    if (zeichnen && !spielGebacken && echtLichtAktiv() && echtMitNeuerGeometrie()) {
        if (f.neuAnfang) {
            echtLichtNeuAnfang();
            f.neuAnfang = false;
        }
        // Stufe 9c: die Schattengeometrie nach den Regeln von q3map2 baut echtlicht selbst
        echtLichtBildVorbereiten(k.ursprung, &vp[0], f.breite, f.hoehe, geoStand);
        echtJetzt = true;
    }
    const bool gebacken = zeichnen ? (ed.echtLicht.gebackenZeigen || lumpBild) : f.gebackenGezeigt;
    f.echtGezeigt = echtJetzt;
    f.gebackenGezeigt = gebacken;
    if (!zeichnen) {
        // Das zuletzt gezeichnete Bild bleibt stehen (dasselbe Bild, kein neues im ruhenden Fenster).
        dl->AddImage(reinterpret_cast<ImTextureID>(kartegpu::textur(200)), o, ImVec2{o.x + groesse.x, o.y + groesse.y});
    } else if (kartegpu::verfuegbar() && kartegpu::beginnen(200, f.breite, f.hoehe, c.msaa, hinten, true)) {
        for (Szene3* q : {&g_geo, &g_szene, &g_spielPatch, &g_bewegt.szene}) {
            if (q->gpuAktuell && ((!q->dreiecke.gueltig() && q->dreieckAnzahl > 0) || (!q->linien.gueltig() && q->linienPunkte > 0))) {
                q->stand = static_cast<std::size_t>(-1);   // Grafikgeraet neu: im naechsten Bild neu bauen
            }
            if (!q->gpuAktuell) {
                q->dreiecke.setzen(q->dreieckDaten.data(), q->dreieckDaten.size() * sizeof(kartegpu::Punkt3));
                q->linien.setzen(q->linienDaten.data(), q->linienDaten.size() * sizeof(kartegpu::LinienPunkt));
                q->gpuAktuell = true;
                if (q == &g_geo) {
                    g_geoLadung = ed.ladeZaehler;   // TEMPO (echtMitNeuerGeometrie)
                    if (tempoProbe() || g_szeneSumme) { g_geoSchatten = q->dreieckDaten; }   // TEMPO Teil 3 (Selbsttest)
                }
                // Punkt 12: die Daten liegen jetzt auf der Grafikkarte - die Kopien
                // im Speicher freigeben (duel_mos_espa: rund 190 MB).
                std::vector<kartegpu::Punkt3>().swap(q->dreieckDaten);
                std::vector<kartegpu::LinienPunkt>().swap(q->linienDaten);
            }
        }
        // WETTER615: das erste Bild einer neu geladenen Karte zeichnet ohne Echtzeit-Licht (echtMitNeuerGeometrie: ihre Geometrie geht
        // eben erst hoch) - das naechste zeigt es samt Wetter, auch ohne Eingabe. Bis rc614 blieb das Bild ohne Echtzeit-Licht und
        // Wetter stehen, wenn keine Bilder mehr luden (dieselben Texturen wie die vorige Karte). Genau ein Bild mehr.
        g_echtNachholen = !echtJetzt && !spielGebacken && echtLichtAktiv() && g_geo.gpuAktuell && g_geo.dreiecke.gueltig();
        const bool fuellen = c.modus != karte::KameraModus::Draht;
        const bool texturen = c.modus == karte::KameraModus::Textur || c.modus == karte::KameraModus::TexturDraht;
        kartegpu::Zustand3 basis;
        basis.matrix = &vp[0];
        basis.vpn[0] = k.vpn[0];
        basis.vpn[1] = k.vpn[1];
        basis.vpn[2] = k.vpn[2];
        basis.auge[0] = k.ursprung[0];
        basis.auge[1] = k.ursprung[1];
        basis.auge[2] = k.ursprung[2];
        const auto farbeSetzen = [](kartegpu::Zustand3& z, float r, float g, float b, float a) {
            z.farbe[0] = r;
            z.farbe[1] = g;
            z.farbe[2] = b;
            z.farbe[3] = a;
        };
        // Ein Shader-Stapel: der Zustand aus OpenGLShader::construct (Shader)
        // UND der globale Zustand der Darstellungsart.
        // Stufe 9c: mit Echtzeit-Licht oder gebacken "wie im Spiel": nodraw-Flaechen
        // fehlen, Alpha-Test und blendFunc kommen aus der ersten Stufe des Shaders
        // (statt qer_trans / qer_alphafunc des Editors).
        const bool spielBild = (echtJetzt || gebacken) && texturen && fuellen;
        void* portalBild = nullptr;   // Stufe 9d: misc_skyportal (Zielbild 201)
        void* spiegelBild = nullptr;  // rc609 P: Spiegel- oder Portalsicht (Zielbild 202)
        bool imSpiegel = false;       // rc609 P: gerade im Durchgang der Spiegel-/Portalsicht
        // rc610 R3: die Stapel mit leuchtenden Stufen im Hauptbild des Echtzeit-Lichts (fuer das Gluehen danach)
        struct GluehStapel {
            const Szene3* q;
            const Stapel3* st;
            bool wegschneiden;
            const float* matrix;   // TESTER1811: die Sicht mal Lage eines bewegten Teils (sonst die Sicht des Durchgangs)
            // ECHTGLOW: was die Stufen im Gluehdurchgang wie im Hauptbild brauchen - der Nebel der Flaeche (RB_StageIteratorGeneric
            // laeuft im Gluehdurchgang ganz: adjustColorsForFog einer gemischten ersten Stufe, RB_FogPass nach den Stufen, der GL-Nebel
            // im globalen Nebel schwarz), das Licht eines bewegten Teils fuer Stufen mit Licht je Bildpunkt
            bool trans = false;
            bool nebelNach = false;
            bool keinNebel = false;
            int nebelZwang = -1;
            bool eckLicht = false;
            bool alleLichter = false;
            float lichtKasten[6]{0, 0, 0, 0, 0, 0};
        };
        std::vector<GluehStapel> gluehStapel;
        // TESTER1811: die Wolkenschichten der Himmelsshader erst nach allem Deckenden des Durchgangs (wolkenZiehen). Jede Stufe
        // testet die Tiefe gegen die ihrer Himmelsflaeche (GL_LEQUAL, ohne zu schreiben): was Deckendes spaeter verdeckt, kostet so
        // keinen Bildpunkt mehr - das Bild bleibt dasselbe.
        struct WolkenSpaeter {
            const Szene3* q;
            const Stapel3* st;
            kartegpu::Zustand3 z;
        };
        std::vector<WolkenSpaeter> wolkenSpaeter;
        const auto wolkenZiehen = [&] {
            for (const WolkenSpaeter& w : wolkenSpaeter) {
                kartegpu::dreiecke(w.q->dreiecke, w.st->dreiecke.erstes, w.st->dreiecke.anzahl, w.z);
                ++ed.echtLicht.wolkenStufen;
            }
            wolkenSpaeter.clear();
        };
        ed.echtLicht.weitereStufen = 0;
        ed.echtLicht.nebelDurchgaenge = 0;
        ed.echtLicht.bewegteStufen = 0;
        ed.echtLicht.wolkenStufen = 0;   // TESTER1811
        ed.echtLicht.gluehAufrufe = 0;
        ed.echtLicht.gluehNebel = 0;   // ECHTGLOW
        // TEMPO6: Shaderdefinition und Bild des Editors je Stapel gemerkt (Stapel3::merk*), solange Spiel, Bildlager und Shader dieselben
        // sind; BHED_TEMPO6_VORHER=k sucht wie bisher je Stapel, Durchgang und Bild, BHED_TEMPO5_PROBE=1 vergleicht das Gemerkte
        static const bool kVorher = tempo6::vorher('k');
        static const bool kProbe = [] {
            const char* p = std::getenv("BHED_TEMPO5_PROBE");
            return p != nullptr && p[0] == '1';
        }();
        const auto merkGueltig = [&ed](const Stapel3& st) {
            return !kVorher && st.merkSpiel == ed.karteSpiel.get() && st.merkGeneration == lager().generation() && st.merkNeuGeladen == ed.neuGeladen;
        };
        const auto merkStand = [&ed](const Stapel3& st) {
            if (st.merkSpiel != ed.karteSpiel.get() || st.merkGeneration != lager().generation() || st.merkNeuGeladen != ed.neuGeladen) {
                st.merkSeDa = false;
                st.merkBild = nullptr;
            }
            st.merkSpiel = ed.karteSpiel.get();
            st.merkGeneration = lager().generation();
            st.merkNeuGeladen = ed.neuGeladen;
        };
        const auto shaderSuchen = [&](const Stapel3& st) -> const karte::ShaderEintrag* {
            tempo6::Zahlen& tz = tempo6::zahlen();
            if (merkGueltig(st) && st.merkSeDa) {
                ++tz.kameraShaderGemerkt;
                if (kProbe) {
                    ++tz.kameraProbe;
                    if (st.merkSe != (ed.karteSpiel ? ed.karteSpiel->inventar.shaderFinden(st.shader) : nullptr)) { ++tz.kameraProbeAbweichungen; }
                }
                return st.merkSe;
            }
            ++tz.kameraShaderGesucht;
            const karte::ShaderEintrag* se = ed.karteSpiel ? ed.karteSpiel->inventar.shaderFinden(st.shader) : nullptr;
            if (!kVorher) {
                merkStand(st);
                st.merkSe = se;
                st.merkSeDa = true;
            }
            return se;
        };
        const auto bildHolen = [&](const Stapel3& st) -> const Bild* {
            if (merkGueltig(st) && st.merkBild != nullptr) {
                if (kProbe) {
                    ++tempo6::zahlen().kameraProbe;
                    if (st.merkBild != lager().holen(st.shader)) { ++tempo6::zahlen().kameraProbeAbweichungen; }
                }
                return st.merkBild;
            }
            const Bild* b = lager().holen(st.shader);
            if (!kVorher && b != nullptr) {
                merkStand(st);
                st.merkBild = b;
            }
            return b;
        };
        const auto shaderZiehen = [&](const Szene3& q, const Stapel3& st, bool durchsichtig) {
            const karte::ShaderEintrag* se = shaderSuchen(st);
            const unsigned flags = se != nullptr ? se->flags : 0U;
            static const SpielDarstellung kOhneSpielbild;
            const SpielDarstellung& sd = spielBild ? spielDarstellung(st.shader) : kOhneSpielbild;
            // REST2 P3 (P55 Rest): im Spielbild braucht die Flaeche nur die Fassung des Spiels - die des Editors (ein zweites Lesen
            // und Entpacken je Bild) nur fuer den Himmel (Farbe und Wuerfel des Editors) und als Ersatz, wenn die Datei fehlt
            const bool nurSpiel = spielBild && (se == nullptr || se->himmel.empty()) && !(portalBild != nullptr && sd.himmel);
            const Bild* b = nullptr;
            const Bild* sb = nullptr;
            SpielLaden sl;
            if (nurSpiel) {
                sl = spielLaden(st.shader, spielGrundBild(st.shader, sd), sd.keinTc);   // MR8 Punkt 1
                sb = lager().holen(spielGrundBild(st.shader, sd), sl);
                if (sb == nullptr || !sb->fertig) { return; }
                if (sb->ersatz || sb->srv == nullptr) { sb = nullptr; }
            }
            if (sb == nullptr) {
                b = bildHolen(st);
                if (b == nullptr || !b->fertig) { return; }
            }
            if (sd.unsichtbar) { return; }
            // rc609 P: wie die Vorschau - im Spiegeldurchgang die Portalflaechen selbst nicht (sie liegen auf der Ebene); sonst
            // liegt die Sicht unter ihnen (R_MirrorViewBySurface zeichnet sie vor der Hauptszene in dasselbe Bild), ihre erste
            // Stufe mischt sich darueber (alphaGen portal).
            if (sd.portal && imSpiegel) { return; }
            if (sd.portal && spiegelBild != nullptr && !durchsichtig) {
                kartegpu::Zustand3 z = basis;
                z.himmelPortal = spiegelBild;
                z.wegschneiden = (flags & karte::QER_CULL) == 0U || se->cull == 1;
                z.tiefe = kartegpu::TiefenTest::Kleiner;
                z.tiefeSchreiben = true;
                zaehlen(st.objekte, st.transforms);
                kartegpu::dreiecke(q.dreiecke, st.dreiecke.erstes, st.dreiecke.anzahl, z);
            }
            if (sd.nebelFlaeche) {
                // Stufe 9d: fogParms ohne Stufe - das Spiel zeichnet nur den Nebel (RB_FogPass, FP_LE, gemischt);
                // gebacken (ohne Nebel) bleibt die Flaeche unsichtbar
                if (!durchsichtig || !echtJetzt) { return; }
                kartegpu::Zustand3 z = basis;
                z.echtLicht = true;
                z.nebelNur = true;
                z.licht = true;
                z.mischen = kartegpu::Mischen::Alpha;
                z.tiefe = kartegpu::TiefenTest::KleinerGleich;
                z.tiefeSchreiben = false;
                z.wegschneiden = (flags & karte::QER_CULL) == 0U || se->cull == 1;
                // NEBEL613: q3map2 legt zu jeder Seite eines Nebels eine umgedrehte an ("make a back side for fog",
                // ClipSidesIntoTree, surface.cpp:1421-1430); nur sie liegt im Nebel ("coplanar infacing", FogDrawSurfaces) und
                // bekommt RB_FogPass - die Seite nach aussen hat keinen Nebel und keine Stufe, das Spiel zeichnet sie nicht.
                // Also die Flaeche von innen: umgekehrter Umlauf.
                z.wicklungUmkehren = !z.wicklungUmkehren;
                zaehlen(st.objekte, st.transforms);
                kartegpu::dreiecke(q.dreiecke, st.dreiecke.erstes, st.dreiecke.anzahl, z);
                return;
            }
            // TESTER1811: ein Himmelsshader (skyParms) zeichnet deckend, auch wenn seine erste Stufe - eine Wolkenschicht - mischt
            // (SS_ENVIRONMENT, RB_StageIteratorSky zeichnet die Box mit GL_State( 0 ))
            const bool trans = spielBild ? (sd.mischQuelle != 0 && sd.wolkenHoehe <= 0.0F) : (flags & karte::QER_TRANS) != 0U;
            if (trans != durchsichtig) { return; }
            kartegpu::Zustand3 z = basis;
            z.keinNebel = se != nullptr && se->q3KeinNebel;   // NEBEL2 Punkt D: q3map_noFog (q3map2: fogNum -1)
            z.nebelZwang = st.nebelZwang;                      // NEBEL2 Punkt E: Dreiecksflaeche bzw. Patchstueck ganz in diesem Nebel
            // m_shader->getSkyBox()->texture_number != 0; Stufe 9d: mit misc_skyportal jede Himmelsflaeche (RDF_SKYBOXPORTAL)
            const bool himmel = (b != nullptr && b->himmel != nullptr) || (spielBild && portalBild != nullptr && sd.himmel);
            const float alpha = (trans && !spielBild) ? se->trans : 1.0F;
            bool grundOhneLicht = false;   // ECHTGLOW: die deckende erste Stufe zeichnet ohne Licht (RB_FogPass folgt eigens)
            if (himmel) {
                // RENDER_FILL | CULLFACE | TEXTURE | DEPTHTEST | DEPTHWRITE | COLOURWRITE | PROGRAM
                z.wegschneiden = true;
                z.tiefe = kartegpu::TiefenTest::Kleiner;
                z.tiefeSchreiben = true;
                farbeSetzen(z, b->farbe[0], b->farbe[1], b->farbe[2], 1.0F);
                if (texturen) { z.himmel = b->himmel; }
                if (texturen && spielBild) {   // MR7 P40: die Seiten wie im Spiel
                    const SpielLaden l = spielLaden(st.shader, st.shader, sd.himmelKeinTc);   // MR8 Punkt 1
                    const Bild* hb = lager().holen(st.shader, l);
                    if (hb != nullptr && hb->fertig && hb->himmel != nullptr) { z.himmel = hb->himmel; }
                }
                // Stufe 9d: misc_skyportal - der Himmel zeigt das Bild aus dem Portalraum (CG_DrawSkyBoxPortal)
                if (texturen && portalBild != nullptr) { z.himmelPortal = portalBild; }
            } else {
                z.licht = true;
                z.echtLicht = echtJetzt && texturen;   // Stufe 7: Echtzeit-Licht statt Licht aus Blickrichtung
                z.wegschneiden = (flags & karte::QER_CULL) == 0U || se->cull == 1;   // eCullBack
                if (spielBild && sd.zweiseitig) { z.wegschneiden = false; }   // ECHTGLOW: cull twosided aus dem Eintrag des Spiels
                if (spielBild) {
                    z.alphaFunktion = sd.alphaFunktion;
                    z.alphaRef = sd.alphaRef;
                    z.eckLicht = sd.eckLicht;   // rc608 Teil 11: Mindestlicht _minvertexlight
                } else if ((flags & karte::QER_ALPHATEST) != 0U) {
                    z.alphaFunktion = se->alphaFunc;
                    z.alphaRef = se->alphaRef;
                }
                if (trans && spielBild) {
                    // blendFunc der ersten Stufe; ohne Lightmap wie die meisten Mischstufen im Spiel
                    if (sd.portal) { z.portalWeite = sd.portalWeite; }   // rc609 P: alphaGen portal
                    z.mischen = kartegpu::Mischen::Spiel;
                    z.mischQuelle = sd.mischQuelle;
                    z.mischZiel = sd.mischZiel;
                    z.tiefe = kartegpu::TiefenTest::KleinerGleich;
                    z.tiefeSchreiben = false;
                    z.echtLicht = false;
                    z.licht = false;
                    // TESTER1811 Punkt 1d: rgbGen vertex / exactVertex - im Spiel Bild mal Eckfarbe (das Licht aus q3map2 an den
                    // Ecken), im Echtzeit-Licht Bild mal Licht je Bildpunkt; vorher voll hell
                    if (echtJetzt && texturen && sd.ersteEckFarbe) {
                        z.licht = true;
                        z.echtLicht = true;
                    }
                    // NEBEL2 Punkt C: die erste Stufe ist gemischt - adjustColorsForFog (nur im Echtzeit-Licht, das den Nebel zeichnet)
                    if (echtJetzt && !z.keinNebel) { z.nebelAnpassung = nebelAnpassungCode(sd.mischQuelle, sd.mischZiel, true); }
                } else if (trans) {
                    z.mischen = kartegpu::Mischen::Alpha;
                    z.tiefe = kartegpu::TiefenTest::KleinerGleich;
                    z.tiefeSchreiben = false;
                }
                if (texturen) {
                    z.bild = b != nullptr ? b->srv : nullptr;
                    // MR7 P40, Stufe 9c, REST2 P2: das Bild der Grundstufe wie im Spiel hochgeladen (mit alphaFunc/blendFunc das der
                    // ersten Stufe samt Alpha, sonst das der Bildstufe); fehlt die Datei, bleibt das Bild des Editors
                    if (spielBild && sb == nullptr && !nurSpiel) {
                        sl = spielLaden(st.shader, spielGrundBild(st.shader, sd), sd.keinTc);   // MR8 Punkt 1
                        const Bild* x = lager().holen(spielGrundBild(st.shader, sd), sl);
                        if (x != nullptr && x->fertig && !x->ersatz && x->srv != nullptr) { sb = x; }
                    }
                    if (sb != nullptr) {
                        z.bild = sb->srv;
                        z.klammern = sl.klammern;   // MR9 Punkt 4
                    }
                    farbeSetzen(z, 1, 1, 1, alpha);
                    // TESTER1811 Punkt 1d: die feste Farbe der gemischten ersten Stufe (rgbGen const, alphaGen const)
                    if (spielBild && trans && sd.ersteFarbeDa) { farbeSetzen(z, sd.ersteFarbe[0], sd.ersteFarbe[1], sd.ersteFarbe[2], sd.ersteFarbe[3]); }
                    // ECHTGLOW: die erste Stufe eines Shaders ohne Lightmap mit ihrer eigenen Farbquelle (ComputeColors, tr_shade.cpp:
                    // 1369-1600 OpenJK): rgbGen identity, const und wave ohne Licht (deckend vorher immer mit dem Licht je Bildpunkt wie eine
                    // Lightmap), lightingDiffuse auf der Welt schwarz (tr.worldEntity), vertex und lightingDiffuse einer Entity mit Licht
                    if (spielBild && echtJetzt && sd.ersteDa) {
                        switch (stufenFarbe(sd.erste, st.welt)) {
                            case StufenFarbe::Fest:
                            case StufenFarbe::Null:
                                z.licht = false;
                                z.echtLicht = false;
                                if (!trans) {
                                    farbeSetzen(z, sd.erste.farbe[0], sd.erste.farbe[1], sd.erste.farbe[2], sd.erste.farbe[3]);
                                    grundOhneLicht = true;
                                }
                                if (stufenFarbe(sd.erste, st.welt) == StufenFarbe::Null) {
                                    z.farbe[0] = z.farbe[1] = z.farbe[2] = 0.0F;
                                    if (!sd.erste.alphaFest && !sd.erste.glanz) { z.farbe[3] = nullAlpha(sd.erste); }
                                }
                                z.glanz = sd.erste.glanz;   // nur auf der Welt (sonst StufenFarbe::Weg)
                                break;
                            case StufenFarbe::Licht:
                                z.licht = true;
                                z.echtLicht = true;
                                break;
                            case StufenFarbe::Weg: break;   // rgbGen entity an einer Entity: wie bisher
                        }
                    }
                    // p_render: die Bildstufe der Grundstufe bewegt sich (tcMod, tcGen, Welle, animMap) - im Echtzeit-Licht wie im
                    // Spiel ihre Koordinaten, ihre Farbe und ihr Bild dieser Zeit (das Bild der Stufe, nicht qer_editorimage: das
                    // Spiel zeichnet die Stufe; das Licht je Bildpunkt steht fuer die Lightmap)
                    if (spielBild && echtJetzt && sd.grundBewegt) {
                        stufeJetzt(sd.grund, spielbildZeit(), z, true);
                        const std::string an = stufeBildJetzt(sd.grund, spielbildZeit());
                        const SpielLaden l = spielLaden(st.shader, an, sd.grund.keinTc);   // MR8 Punkt 1
                        const Bild* ab = lager().holen(an, l);
                        if (ab != nullptr && ab->fertig && !ab->ersatz && ab->srv != nullptr) {
                            z.bild = ab->srv;
                            z.klammern = l.klammern;   // MR9 Punkt 4
                        }
                    }
                } else {
                    farbeSetzen(z, b->farbe[0], b->farbe[1], b->farbe[2], alpha);
                }
            }
            // NEBEL3 Punkt 4: hat der Shader weitere Stufen, kommt RB_FogPass im Spiel nach ALLEN Stufen (RB_StageIteratorGeneric,
            // tr_shade.cpp:2130-2154 OpenJK) - die Grundstufe mischt den Nebel der Pinsel dann nicht selbst (nebelSpaeter), er folgt
            // als eigener Durchgang nach der letzten Stufe; im globalen Nebel mit r_drawfog 2 bekommen die weiteren Stufen den
            // GL-Nebel wie die Grundstufe. Nur fuer Shader mit fogPass (bis SS_SEE_THROUGH: die Grundstufe mischt nicht) und nur,
            // wenn die Karte Nebel hat; sonst derselbe Weg wie bisher.
            // ECHTGLOW: ebenso, wenn die deckende erste Stufe ohne Licht zeichnet (grundOhneLicht: der Zeichner ohne Echtzeit-Licht
            // kennt den Nebel der Pinsel nicht) - dann dazu ihr GL-Nebel im globalen Nebel mit r_drawfog 2 (Stufe 0: die Nebelfarbe)
            const bool nebelNach = !nebel3Aus('4') && spielBild && echtJetzt && texturen && fuellen && !himmel && !trans && !sd.portal &&
                                   (!sd.weitere.empty() || grundOhneLicht) && !z.keinNebel && kartegpu::nebelJeEcke();
            z.nebelSpaeter = nebelNach;
            if (nebelNach && grundOhneLicht && drawfogJetzt() == 2) { z.glNebelStufe = glNebelStufenCode(sd.erste.mischQuelle, sd.erste.mischZiel, 0); }
            zaehlen(st.objekte, st.transforms);
            if (fuellen) {
                kartegpu::dreiecke(q.dreiecke, st.dreiecke.erstes, st.dreiecke.anzahl, z);
                // TESTER1811: die Wolkenschichten eines Himmelsshaders ueber der Box wie RB_StageIteratorSky (tr_sky.cpp:798-849):
                // jede Bildstufe mit ihrem blendFunc auf der Wolkenkuppel (R_BuildCloudData), ohne Tiefe zu schreiben. Mit
                // misc_skyportal zeichnet die Hauptszene keinen Himmel (:803-806: skyboxportal ohne RDF_SKYBOXPORTAL kehrt um) -
                // dort steht nur das Portalbild, die Wolken traegt die Portalszene.
                if (himmel && spielBild && echtJetzt && texturen && z.himmelPortal == nullptr) {
                    for (const SpielStufe& w : sd.wolken) {
                        const std::string wn = stufeBildJetzt(w, spielbildZeit());
                        const SpielLaden l = spielLaden(st.shader, wn, w.keinTc);
                        const Bild* wb = lager().holen(wn, l);
                        if (wb == nullptr || !wb->fertig || wb->ersatz || wb->srv == nullptr) { continue; }
                        kartegpu::Zustand3 zw = z;
                        zw.himmel = nullptr;
                        zw.wolkenHoehe = sd.wolkenHoehe / himmelWolkenRadius();   // Verhaeltnis zur Kugel des Regelwerks
                        zw.bild = wb->srv;
                        zw.klammern = l.klammern;
                        zw.licht = false;
                        zw.alphaFunktion = w.alphaFunktion;
                        zw.alphaRef = w.alphaRef;
                        zw.mischen = w.mischQuelle != 0 ? kartegpu::Mischen::Spiel : kartegpu::Mischen::Aus;
                        zw.mischQuelle = w.mischQuelle;
                        zw.mischZiel = w.mischZiel;
                        zw.tiefe = kartegpu::TiefenTest::KleinerGleich;
                        zw.tiefeSchreiben = false;
                        for (int c = 0; c < 4; ++c) { zw.farbe[c] = w.farbe[c]; }
                        stufeJetzt(w, spielbildZeit(), zw, true);
                        zw.tcGen = 0;   // die Koordinaten kommen aus der Blickrichtung (ps3)
                        wolkenSpaeter.push_back({&q, &st, zw});   // gezeichnet nach dem Deckenden dieses Durchgangs
                    }
                }
                // rc610 R2a: eine Portalflaeche mit allen Stufen ueber der Spiegel- bzw. Portalsicht (RB_StageIteratorGeneric), jede
                // auf der Tiefe der ersten (GL_LEQUAL), ohne Licht wie die erste gemischte Stufe. rc610 R3: im Echtzeit-Licht jeder
                // Shader mit seinen weiteren Stufen (spielDarstellung: nach der Grundstufe bzw. Lightmap und Bild)
                if (spielBild && texturen && (sd.portal || echtJetzt)) {
                    if (!sd.glueh.empty() && echtJetzt) {
                        GluehStapel gs{&q, &st, z.wegschneiden, basis.matrix};
                        gs.trans = trans;   // ECHTGLOW
                        gs.nebelNach = !nebel3Aus('4') && !trans && !z.keinNebel && kartegpu::nebelJeEcke();
                        gs.keinNebel = z.keinNebel;
                        gs.nebelZwang = z.nebelZwang;
                        gs.eckLicht = sd.eckLicht;
                        gs.alleLichter = basis.alleLichter;
                        std::copy(basis.lichtKasten, basis.lichtKasten + 6, gs.lichtKasten);
                        gluehStapel.push_back(gs);
                    }
                    std::size_t stufenNr = 0;   // NEBEL3 Punkt 4: die Nummer der Stufe hinter der Grundstufe (mGLFogColorOverride fragt sie)
                    for (const SpielStufe& w : sd.weitere) {
                        ++stufenNr;
                        // TESTER1811 Punkt 1d: { map $lightmap blendFunc ... } hinter den Bildstufen eines Shaders mit gemischter
                        // erster Stufe - das Licht je Bildpunkt (ohne Bild) mit dem blendFunc der Stufe ueber allem davor. Ohne Nebel:
                        // GL_DST_COLOR GL_ZERO passt adjustColorsForFog nicht an (FinishShader, tr_shader.cpp: ACFF_NONE).
                        if (w.lichtkarte) {
                            if (!echtJetzt) { continue; }
                            kartegpu::Zustand3 zw = z;
                            zw.bild = nullptr;
                            zw.licht = true;
                            zw.echtLicht = true;
                            zw.eckLicht = sd.eckLicht;
                            zw.alphaFunktion = 0;
                            zw.alphaRef = 0.0F;
                            zw.portalWeite = 0.0F;
                            zw.mischen = kartegpu::Mischen::Spiel;
                            zw.mischQuelle = w.mischQuelle;
                            zw.mischZiel = w.mischZiel;
                            zw.keinNebel = true;
                            zw.nebelAnpassung = 0;
                            zw.nebelSpaeter = false;   // NEBEL3 Punkt 4: weder Nebel der Pinsel noch GL-Nebel in diesem Durchgang
                            zw.glNebelStufe = 0;
                            zw.tiefe = kartegpu::TiefenTest::KleinerGleich;
                            zw.tiefeSchreiben = false;
                            zw.tcGen = 0;
                            for (float& c : zw.farbe) { c = 1.0F; }
                            kartegpu::dreiecke(q.dreiecke, st.dreiecke.erstes, st.dreiecke.anzahl, zw);
                            ++ed.echtLicht.weitereStufen;
                            continue;
                        }
                        // ECHTGLOW: die Farbquelle der Stufe (stufenFarbe) - ohne Portalflaechen; eine Stufe, die auf der Welt die Farbe 0 hat
                        // und mit GL_ONE ins Ziel mischt, ohne Tiefe zu schreiben, aendert nichts am Bild: sie bleibt weg
                        const StufenFarbe sf = (sd.portal || !echtJetzt) ? StufenFarbe::Fest : stufenFarbe(w, st.welt);
                        if (sf == StufenFarbe::Weg) { continue; }
                        if (sf == StufenFarbe::Null && w.mischZiel == 1 && !w.tiefeSchreiben) { continue; }
                        const std::string wn = stufeBildJetzt(w, spielbildZeit());
                        const SpielLaden l = spielLaden(st.shader, wn, w.keinTc);   // MR8 Punkt 1
                        const Bild* wb = lager().holen(wn, l);
                        if (wb == nullptr || !wb->fertig || wb->ersatz || wb->srv == nullptr) { continue; }
                        if (!sd.portal) { ++ed.echtLicht.weitereStufen; }
                        if (!sd.portal && w.bewegt()) { ++ed.echtLicht.bewegteStufen; }
                        kartegpu::Zustand3 zw = z;
                        zw.bild = wb->srv;
                        zw.klammern = l.klammern;   // MR9 Punkt 4
                        // TESTER1811 Punkt 1d: rgbGen vertex / exactVertex - Bild mal Licht; ECHTGLOW: in jedem Shader, dazu lightingDiffuse
                        // einer Entity (StufenFarbe::Licht)
                        zw.licht = sf == StufenFarbe::Licht && echtJetzt;
                        zw.echtLicht = sf == StufenFarbe::Licht && echtJetzt;
                        zw.eckLicht = false;
                        zw.glanz = w.glanz && !sd.portal && echtJetzt && !echtGlowVorher();   // ECHTGLOW: alphaGen lightingSpecular
                        zw.alphaFunktion = w.alphaFunktion;
                        zw.alphaRef = w.alphaRef;
                        zw.portalWeite = w.portalWeite;
                        zw.mischen = w.mischQuelle != 0 ? kartegpu::Mischen::Spiel : kartegpu::Mischen::Aus;
                        zw.mischQuelle = w.mischQuelle;
                        zw.mischZiel = w.mischZiel;
                        // NEBEL2 Punkt C: adjustColorsForFog nur in einem Shader mit gemischter erster Stufe (FinishShader)
                        zw.nebelAnpassung = (echtJetzt && trans && !z.keinNebel) ? nebelAnpassungCode(w.mischQuelle, w.mischZiel, true) : 0;
                        // NEBEL3 Punkt 4: der GL-Nebel der Stufe (RB_IterateStagesGeneric, tr_shade.cpp:1809-1857 und :1928-1943)
                        zw.nebelSpaeter = false;
                        zw.glNebelStufe = (nebelNach && drawfogJetzt() == 2) ? glNebelStufenCode(w.mischQuelle, w.mischZiel, stufenNr) : 0;
                        zw.tiefe = kartegpu::TiefenTest::KleinerGleich;
                        zw.tiefeSchreiben = w.tiefeSchreiben;
                        for (int c = 0; c < 4; ++c) { zw.farbe[c] = w.farbe[c]; }
                        stufeJetzt(w, spielbildZeit(), zw, true);
                        if (sf == StufenFarbe::Null) {   // ECHTGLOW: tr.worldEntity - Farbe 0, das Alpha nach nullAlpha
                            zw.farbe[0] = zw.farbe[1] = zw.farbe[2] = 0.0F;
                            if (!w.alphaFest && !w.glanz) { zw.farbe[3] = nullAlpha(w); }
                        }
                        // ECHTGLOW: eine Stufe mit Licht je Bildpunkt (Zeichner des Echtzeit-Lichts) bekommt den Nebel wie die anderen: den der
                        // Pinsel erst im Nebeldurchgang nach allen Stufen (nebelSpaeter), adjustColorsForFog und den GL-Nebel wie oben
                        if (zw.echtLicht && !echtGlowVorher() && !w.eckFarbe) { zw.nebelSpaeter = true; }
                        kartegpu::dreiecke(q.dreiecke, st.dreiecke.erstes, st.dreiecke.anzahl, zw);
                    }
                    if (nebelNach) {
                        // RB_FogPass (tr_shade.cpp:1333-1361): die Nebelfarbe mit tr.fogImage als Alpha ueber die fertige Flaeche,
                        // GLS_DEPTHFUNC_EQUAL (FP_EQUAL) - wo der Alpha-Test der Grundstufe nichts schrieb, auch kein Nebel
                        kartegpu::Zustand3 zn = z;
                        zn.nebelSpaeter = false;
                        zn.nebelNach = true;
                        zn.echtLicht = true;   // ECHTGLOW: auch nach einer Grundstufe ohne Licht (grundOhneLicht) der Zeichner des Nebels
                        zn.licht = true;
                        zn.glanz = false;
                        zn.mischen = kartegpu::Mischen::Alpha;
                        zn.tiefe = kartegpu::TiefenTest::Gleich;
                        zn.tiefeSchreiben = false;
                        zn.alphaFunktion = 0;
                        kartegpu::dreiecke(q.dreiecke, st.dreiecke.erstes, st.dreiecke.anzahl, zn);
                        ++ed.echtLicht.nebelDurchgaenge;
                    }
                }
            } else {
                // ohne RENDER_FILL: GL_LINE, ohne Licht und Textur
                z.licht = false;
                z.bild = nullptr;
                z.himmel = nullptr;
                farbeSetzen(z, b->farbe[0], b->farbe[1], b->farbe[2], alpha);
                kartegpu::linien(q.linien, st.kanten.erstes, st.kanten.anzahl, z);
                kartegpu::linien(q.linien, st.kantenGewaehlt.erstes, st.kantenGewaehlt.anzahl, z);
            }
        };
        // "(r g b)" und "{r g b}"
        const auto farbStapelZiehen = [&](const Szene3& q, const Stapel3& st) {
            kartegpu::Zustand3 z = basis;
            z.licht = fuellen;
            z.wegschneiden = true;
            if (st.art == karte::StapelArt::Additiv) {
                z.mischen = kartegpu::Mischen::Additiv;
                z.tiefeSchreiben = false;
            }
            if (fuellen) {
                kartegpu::dreiecke(q.dreiecke, st.dreiecke.erstes, st.dreiecke.anzahl, z);
            } else {
                kartegpu::linien(q.linien, st.kanten.erstes, st.kanten.anzahl, z);
                kartegpu::linien(q.linien, st.kantenGewaehlt.erstes, st.kantenGewaehlt.anzahl, z);
            }
            kartegpu::linien(q.linien, st.linien.erstes, st.linien.anzahl, z);   // GL_LINES (Pfeile)
            zaehlen(st.objekte, st.transforms);
        };
        const Szene3* const teile[3] = {&g_geo, &g_szene, &g_spielPatch};   // NEBEL2 Punkt E: die Patches im Nebel wie im Spiel
        // TESTER1811: die bewegten Entities, jede mit ihrer Lage in der Sicht des laufenden Durchgangs (basis.matrix). Das Licht
        // rechnet der Shader am Ort der Karte (die Ecken stehen dort) mit allen Lichtern des Bilds.
        const auto bewegteZiehen = [&](bool durchsichtig) {
            if (g_bewegt.teile.empty() || !g_bewegt.szene.gpuAktuell) { return; }
            const float* const sicht = basis.matrix;
            for (BewegtTeil& bt : g_bewegt.teile) {
                if (bt.bewegtJetzt) {
                    karte::Matrix4 m;
                    for (std::size_t i = 0; i < 16; ++i) { m[i] = sicht[i]; }
                    bt.clip = karte::multipliziert(m, bt.lage);
                    basis.matrix = &bt.clip[0];
                    basis.alleLichter = true;
                    std::copy(bt.kasten, bt.kasten + 6, basis.lichtKasten);
                }
                for (std::size_t i = bt.ersterStapel; i < bt.ersterStapel + bt.stapelZahl; ++i) {
                    const Stapel3& st = g_bewegt.szene.stapel[i];
                    if (st.art == karte::StapelArt::Shader) { shaderZiehen(g_bewegt.szene, st, durchsichtig); }
                }
                basis.matrix = sicht;
                basis.alleLichter = false;
            }
        };
        // Stufe 9d: misc_skyportal wie im Spiel (CG_DrawSkyBoxPortal, cg_view.cpp): erst die Szene vom Ort des
        // Portals aus - derselbe Blick, derselbe Bildwinkel, samt Himmelsbox -, dann die Hauptszene, deren
        // Himmel das Portalbild zeigt (RDF_SKYBOXPORTAL). Mit Echtzeit-Licht (Licht und Schatten fuer den
        // Portalblick eigens vorbereitet).
        // rc609 P: Spiegel und Portalkamera wie im Spiel (R_MirrorViewBySurface, bhed/portalsicht wie Vorschau und Spielbild):
        // erst die zweite Sicht - die Welt durch ihre Abbildung, Schnitt auf portalPlane, im Spiegel die Wicklung umgekehrt, Licht
        // und Schatten fuer diese Sicht eigens vorbereitet; dann zeigen die Portalflaechen sie an derselben Bildstelle.
        // p_render: das Gluehen eines Durchgangs (RB_DrawSurfs glueht jede Sicht: Hauptbild, Spiegel- bzw. Portalsicht, Himmelsportal -
        // R_MirrorViewBySurface und CG_DrawSkyBoxPortal rendern ihre Szene mit eigenem RB_DrawSurfs) in das gerade aktive Ziel
        const auto gluehenZeichnen = [&] {
            // ECHTGLOW: nur mit r_DynamicGlow wie Spielbild und Vorschau (g_app->showGlow: die Vorgabe des Regelwerks, Movie Duels 1,
            // OpenJK 0 - tr_init.cpp:1525 OpenJK, :1706 MD9; RB_DrawSurfs zeichnet den Durchgang nur damit, tr_backend.cpp:1335).
            // Bis ECHTGLOW immer.
            if (echtJetzt && texturen && fuellen && (echtGlowVorher() || g_app->showGlow) && (!gluehStapel.empty() || !echtEffekteGlueh().empty()) &&
                kartegpu::gluehenBeginnen()) {
                // ECHTGLOW: im Gluehdurchgang laeuft RB_StageIteratorGeneric ganz (g_bRenderGlowingObjects laesst nur die Stufen ohne glow
                // weg, tr_shade.cpp:1876-1880 OpenJK): ComputeColors mit derselben Farbquelle wie im Hauptbild (stufenFarbe), dazu
                // adjustColorsForFog einer gemischten ersten Stufe, im globalen Nebel mit r_drawfog 2 der GL-Nebel schwarz bzw. nach
                // mGLFogColorOverride (:1852-1856, bhed::stufenNebel), und nach den Stufen RB_FogPass mit der Farbe des Nebels (:2142-2147).
                // Bis ECHTGLOW: jede Stufe mit fester Farbe, ohne Nebel.
                const bool glowNeu = !echtGlowVorher();
                const bool glNebel2 = glowNeu && drawfogJetzt() == 2 && kartegpu::nebelJeEcke();
                for (const GluehStapel& gs : gluehStapel) {
                    const SpielDarstellung& sd = spielDarstellung(gs.st->shader);
                    const ShaderInfo* gi = glNebel2 && !gs.keinNebel ? echtShaderInfo(gs.st->shader) : nullptr;
                    bool stufeGezeichnet = false;
                    for (const SpielStufe& w : sd.glueh) {
                        const StufenFarbe sf = glowNeu ? stufenFarbe(w, gs.st->welt) : StufenFarbe::Fest;
                        if (sf == StufenFarbe::Weg) { continue; }
                        // Farbe 0 mit GL_ONE ins Ziel, ohne Tiefe: dasselbe Bild ohne den Aufruf
                        if (sf == StufenFarbe::Null && w.mischZiel == 1 && !w.tiefeSchreiben) { continue; }
                        const std::string wn = stufeBildJetzt(w, spielbildZeit());
                        const SpielLaden l = spielLaden(gs.st->shader, wn, w.keinTc);   // MR8 Punkt 1
                        const Bild* wb = lager().holen(wn, l);
                        if (wb == nullptr || !wb->fertig || wb->ersatz || wb->srv == nullptr) { continue; }
                        kartegpu::Zustand3 zg = basis;
                        zg.matrix = gs.matrix;   // TESTER1811: ein bewegtes Teil glueht an seiner Lage
                        zg.bild = wb->srv;
                        zg.klammern = l.klammern;   // MR9 Punkt 4
                        zg.licht = false;
                        zg.echtLicht = false;
                        zg.wegschneiden = gs.wegschneiden;
                        zg.alphaFunktion = w.alphaFunktion;
                        zg.alphaRef = w.alphaRef;
                        zg.mischen = w.mischQuelle != 0 ? kartegpu::Mischen::Spiel : kartegpu::Mischen::Aus;
                        zg.mischQuelle = w.mischQuelle;
                        zg.mischZiel = w.mischZiel;
                        zg.tiefe = kartegpu::TiefenTest::KleinerGleich;
                        zg.tiefeSchreiben = false;
                        for (int c4 = 0; c4 < 4; ++c4) { zg.farbe[c4] = w.farbe[c4]; }
                        stufeJetzt(w, spielbildZeit(), zg, true);
                        if (glowNeu) {
                            zg.nebelZwang = gs.nebelZwang;   // NEBEL2 Punkt E: die Flaeche ganz in diesem Nebel
                            zg.keinNebel = gs.keinNebel;
                            zg.glanz = w.glanz;
                            zg.nebelAnpassung = (gs.trans && !gs.keinNebel) ? nebelAnpassungCode(w.mischQuelle, w.mischZiel, true) : 0;
                            if (gi != nullptr) {
                                const GlNebelFarbe gf = stufenNebel(*gi, w.nummer).glNebelGlueh;
                                zg.glNebelStufe = gf == GlNebelFarbe::Schwarz ? 2 : gf == GlNebelFarbe::Weiss ? 3 : 1;
                            }
                            if (sf == StufenFarbe::Null) {
                                zg.farbe[0] = zg.farbe[1] = zg.farbe[2] = 0.0F;
                                if (!w.alphaFest && !w.glanz) { zg.farbe[3] = nullAlpha(w); }
                            } else if (sf == StufenFarbe::Licht) {
                                // Bild mal Licht je Bildpunkt; den Nebel der Pinsel bringt RB_FogPass danach
                                zg.licht = true;
                                zg.echtLicht = true;
                                zg.nebelSpaeter = true;
                                zg.eckLicht = gs.eckLicht;
                                zg.alleLichter = gs.alleLichter;
                                std::copy(gs.lichtKasten, gs.lichtKasten + 6, zg.lichtKasten);
                            }
                        }
                        kartegpu::dreiecke(gs.q->dreiecke, gs.st->dreiecke.erstes, gs.st->dreiecke.anzahl, zg);
                        ++ed.echtLicht.gluehAufrufe;
                        stufeGezeichnet = true;
                    }
                    if (glowNeu && stufeGezeichnet && gs.nebelNach) {
                        // RB_FogPass im Gluehdurchgang: die Farbe des Nebels ueber die leuchtenden Stufen (FP_EQUAL) - wie im Hauptbild
                        kartegpu::Zustand3 zn = basis;
                        zn.matrix = gs.matrix;
                        zn.licht = true;
                        zn.echtLicht = true;
                        zn.nebelNach = true;
                        zn.nebelZwang = gs.nebelZwang;
                        zn.keinNebel = false;
                        zn.wegschneiden = gs.wegschneiden;
                        zn.mischen = kartegpu::Mischen::Alpha;
                        zn.tiefe = kartegpu::TiefenTest::Gleich;
                        zn.tiefeSchreiben = false;
                        zn.alphaFunktion = 0;
                        kartegpu::dreiecke(gs.q->dreiecke, gs.st->dreiecke.erstes, gs.st->dreiecke.anzahl, zn);
                        ++ed.echtLicht.gluehNebel;
                    }
                }
                // p_render: die Effektteilchen mit glow (echtEffekteZeichnen hat sie gesammelt) wie RB_IterateStagesGeneric im Gluehdurchgang
                for (const EffektGlueh& eg : echtEffekteGlueh()) {
                    kartegpu::Zustand3 zg = eg.z;
                    zg.matrix = basis.matrix;
                    kartegpu::dreiecke(eg.ecken, zg);
                    ++ed.echtLicht.gluehAufrufe;
                }
                int gw = 0;
                int gh = 0;
                void* voll = kartegpu::gluehenVoll(gw, gh);
                kartegpu::gluehenAuflegen(gpu::gluehenWeichzeichnen(voll, gw, gh, gpu::kGluehBreite, gpu::kGluehHoehe, true), true);
            }
        };
        ed.echtLicht.spiegel = false;
        ed.echtLicht.spiegelPortal = false;
        if (echtJetzt && texturen && fuellen) {
            PortalSicht ps;
            if (echtPortalSicht(k, f.breite, f.hoehe, ed.kameraE.sichtfeld, geoStand, ps)) {
                kartegpu::beenden();
                // spaltenweise: clip = vp * welt * p (welt zeilenweise)
                std::array<float, 16> vpSpiegel{};
                for (int sp = 0; sp < 4; ++sp) {
                    for (int z = 0; z < 4; ++z) {
                        float summe = 0;
                        for (int i = 0; i < 4; ++i) { summe += vp[static_cast<std::size_t>(i * 4 + z)] * ps.welt[i * 4 + sp]; }
                        vpSpiegel[static_cast<std::size_t>(sp * 4 + z)] = summe;
                    }
                }
                const Vektor3f augeSpiegel(ps.auge[0], ps.auge[1], ps.auge[2]);
                echtLichtBildVorbereiten(augeSpiegel, vpSpiegel.data(), f.breite, f.hoehe, geoStand);
                if (kartegpu::beginnen(202, f.breite, f.hoehe, c.msaa, hinten, true)) {
                    const kartegpu::Zustand3 merk = basis;
                    basis.matrix = vpSpiegel.data();
                    for (int i = 0; i < 3; ++i) { basis.auge[i] = ps.auge[i]; }
                    for (int i = 0; i < 4; ++i) { basis.schnitt[i] = ps.schnitt[i]; }
                    basis.wicklungUmkehren = ps.umkehren;
                    imSpiegel = true;
                    gluehStapel.clear();
                    echtEffekteGluehLeeren();
                    for (const bool durch : {false, true}) {
                        for (const Szene3* q : teile) {
                            for (const Stapel3& st : q->stapel) {
                                if (st.art == karte::StapelArt::Shader) { shaderZiehen(*q, st, durch); }
                            }
                        }
                        bewegteZiehen(durch);   // TESTER1811
                        if (!durch) { wolkenZiehen(); }
                    }
                    if (!gluehenNurHauptbild()) { gluehenZeichnen(); }   // p_render: RB_DrawSurfs der Spiegel-/Portalsicht
                    ed.echtLicht.spiegelGlueh = gluehStapel.size();
                    imSpiegel = false;
                    basis = merk;
                    kartegpu::beenden();
                    spiegelBild = kartegpu::textur(202);
                    ed.echtLicht.spiegel = spiegelBild != nullptr;
                    ed.echtLicht.spiegelPortal = ed.echtLicht.spiegel && ps.portal;
                }
                echtLichtBildVorbereiten(k.ursprung, &vp[0], f.breite, f.hoehe, geoStand);
                (void)kartegpu::beginnen(200, f.breite, f.hoehe, c.msaa, hinten, true);
            }
        }
        ed.echtLicht.portal = false;
        if (echtJetzt && texturen && fuellen) {
            Vektor3f portalOrt(0, 0, 0);
            bool portal = false;
            for (const auto& en : ed.karte.entitaeten()) {
                if (en->klassenname() != "misc_skyportal") { continue; }
                portal = std::sscanf(en->wert("origin").c_str(), "%f %f %f", &portalOrt[0], &portalOrt[1], &portalOrt[2]) == 3;
                break;
            }
            if (portal) {
                kartegpu::beenden();
                karte::Kamera kp = k;
                kp.ursprung = portalOrt;
                kp.modelviewAktualisieren();
                const karte::Matrix4 vpPortal = kp.sicht();
                echtLichtBildVorbereiten(portalOrt, &vpPortal[0], f.breite, f.hoehe, geoStand);
                if (kartegpu::beginnen(201, f.breite, f.hoehe, c.msaa, hinten, true)) {
                    const kartegpu::Zustand3 merk = basis;
                    gluehStapel.clear();
                    echtEffekteGluehLeeren();
                    basis.matrix = &vpPortal[0];
                    basis.auge[0] = portalOrt[0];
                    basis.auge[1] = portalOrt[1];
                    basis.auge[2] = portalOrt[2];
                    for (const Szene3* q : teile) {
                        for (const Stapel3& st : q->stapel) {
                            if (st.art == karte::StapelArt::Shader) { shaderZiehen(*q, st, false); }
                        }
                    }
                    bewegteZiehen(false);   // TESTER1811
                    wolkenZiehen();
                    for (const Szene3* q : teile) {
                        for (const Stapel3& st : q->stapel) {
                            if (st.art == karte::StapelArt::Shader) { shaderZiehen(*q, st, true); }
                        }
                    }
                    bewegteZiehen(true);   // TESTER1811
                    if (!gluehenNurHauptbild()) { gluehenZeichnen(); }   // p_render: RB_DrawSurfs der Szene des Himmelsportals
                    basis = merk;
                    kartegpu::beenden();
                    portalBild = kartegpu::textur(201);
                    ed.echtLicht.portal = portalBild != nullptr;
                }
                echtLichtBildVorbereiten(k.ursprung, &vp[0], f.breite, f.hoehe, geoStand);
                (void)kartegpu::beginnen(200, f.breite, f.hoehe, c.msaa, hinten, true);
            }
        }
        // rc608 Teil 11: das Spielbild unter allem, dazu die Tiefe der gebauten Flaechen
        if (spielbildSrv != nullptr) {
            kartegpu::bildUnterlegen(spielbildSrv);
            spielbildTiefe(&vp[0]);
        }
        gluehStapel.clear();   // rc610 R3: was Himmelsportal und Spiegel gesammelt haben, gehoert nicht ins Hauptbild
        echtEffekteGluehLeeren();
        // eSortFullbright: deckende Shader, Himmel, Fuellungen
        for (const Szene3* q : teile) {
            for (const Stapel3& st : q->stapel) {
                if (st.art == karte::StapelArt::Shader) {
                    // Stufe 7 Punkt 5b: gebacken - die gebauten Flaechen statt der Pinsel und Patches
                    if (!(gebacken && fuellen && (q == &g_geo || q == &g_spielPatch))) {
                        shaderZiehen(*q, st, false);
                    } else if (const Bild* hb = lager().holen(st.shader); !spielGebacken && hb != nullptr && hb->himmel != nullptr) {
                        shaderZiehen(*q, st, false);   // Stufe 9c: der Himmel auch gebacken (wie im Spiel)
                    }
                } else if (st.art == karte::StapelArt::Fuellung) {
                    farbStapelZiehen(*q, st);
                }
            }
        }
        bewegteZiehen(false);   // TESTER1811: die bewegten Entities (deckend)
        wolkenZiehen();          //   ... und die Wolkenschichten des Himmels
        if (gebacken && fuellen && !spielGebacken) { (void)gebackenZeichnen(&vp[0]); }
        // Stufe 8a Punkt 5c: die fertige Karte als Vorlage (rc608 Teil 11: ohne Schnell-Backen steckt sie im Spielbild)
        if (fuellen && (spielbildSrv == nullptr || gebacken)) { (void)vorlageZeichnen(&vp[0]); }
        // Stufe 3 Punkt 5: CPointfile ($POINTFILE, eSortFullbright: Tiefe testen und schreiben)
        punktdateiKameraZeichnen(&vp[0]);
        pluginKameraVoll(&vp[0], fuellen);   // Stufe 4 Punkt 3: DBobView (eSortFullbright)
        // rc610 R2a: die Halme (surfaceSprites) nach dem Deckenden, wie das Spielbild (deckend nach der Karte)
        if (echtJetzt && texturen && fuellen) {
            echtGrasZeichnen(k, &vp[0], f.breite, f.hoehe, geoStand, basis);
            g_grasImBild = ed.echtLicht.grasZeit;   // WETTER615 Teil 2
        } else {
            g_grasImBild = false;
        }
        // eSortTranslucent: zuerst ohne Textur (Additiv), dann qer_trans
        for (const Szene3* q : teile) {
            for (const Stapel3& st : q->stapel) {
                if (st.art == karte::StapelArt::Additiv) { farbStapelZiehen(*q, st); }
            }
        }
        for (const Szene3* q : teile) {
            for (const Stapel3& st : q->stapel) {
                // K2 (NEBEL3): wie im deckenden Durchgang oben - gebacken stehen auch die Patchstuecke im Nebel (g_spielPatch, NEBEL2
                // Punkt E) schon in den gebauten Flaechen; mit durchscheinendem Shader kamen sie hier ein zweites Mal
                if (st.art == karte::StapelArt::Shader && !(gebacken && fuellen && (q == &g_geo || q == &g_spielPatch))) { shaderZiehen(*q, st, true); }
            }
        }
        bewegteZiehen(true);   // TESTER1811: die bewegten Entities (durchscheinend)
        // Stufe 9d: fx_runner (Effekte) in der Echtzeit-Ansicht, abschaltbar (Build > Real-time effects)
        // WETTER615 Teil 2: liefen Effekte im Bild (fx_runner, die nicht weggeschnitten sind - sie haengen an der Zeit)
        if (echtJetzt && texturen && fuellen && ed.echtLicht.effekte) {
            echtEffekteZeichnen(k, &vp[0], geoStand, basis);
            g_effekteImBild = ed.echtLicht.effektInstanzen > 0;
        } else {
            g_effekteImBild = false;
        }
        // TESTER1811 Punkt 2: das Wetter der Karte (fx_snow, fx_rain ...) nach allem anderen, wie das Spielbild - abschaltbar
        // (Show weather); die Texturansicht ohne Echtzeit-Licht bleibt, wie sie ist
        if (echtJetzt && texturen && fuellen && ed.echtLicht.wetter && !ohneWetter) {
            const auto tWetter = std::chrono::steady_clock::now();
            echtWetterZeichnen(k, f.breite, f.hoehe, geoStand, basis);
            ed.echtLicht.wetterMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tWetter).count();   // ECHTZIEHEN
        } else {
            ed.echtLicht.wetterMs = 0;
            ed.echtLicht.wetterTeilchen = 0;
            g_wetterWartet = false;
        }
        // rc610 R3: das Gluehen wie RB_DrawSurfs (tr_backend.cpp:1335-1389): die Stufen mit glow noch einmal in einen schwarzen
        // Puffer mit der Tiefe der Szene (g_bRenderGlowingObjects: RB_IterateStagesGeneric laesst Stufen ohne glow weg, jede mit
        // ihrem blendFunc, ohne Tiefe zu schreiben), weichzeichnen mit demselben Code wie das Spielbild (RB_BlurGlowTexture) und
        // mit r_DynamicGlowSoft 1 auflegen (RB_DrawGlowOverlay: GL_ONE GL_ONE_MINUS_SRC_COLOR). Vor Auswahl und Griffen (2D).
        gluehenZeichnen();
        // NEBEL3 Punkt 1: unter Movie Duels geht das fertige Bild durch die Tabelle von r_gammaShaders (Vorgabe "1", md9
        // tr_init.cpp:1720; RB_GammaCorrectRender am Ende des Bilds, tr_backend.cpp:1650-1727 und :1749-1753) - wie Spielbild und
        // Mission-Vorschau (gpu::spielGammaAnwenden). Nach dem Gluehen (RB_DrawSurfs), vor Auswahl, Griffen und Linien des Editors;
        // nur das Hauptbild (Spiegel-, Portalsicht und Himmelsportal stehen schon darin). Eine Vorlage, die als Spielbild unter den
        // Pinseln liegt, hat ihre Tabelle fuer dieses Bild ausgelassen (spielbildFuerKamera) - so gilt sie genau einmal.
        if (echtJetzt && texturen && fuellen && regelwerkMovieDuels()) { kartegpu::spielGammaAnwenden(); }
        const auto& sel = ed.farben.auswahl3d;
        // gewaehlte Flaechen (Komponenten): Polygone, Kanten, Schwerpunkte
        std::vector<kartegpu::Punkt3> flaechenTint;
        std::vector<kartegpu::LinienPunkt> flaechenDraht;
        for (const auto& fw : ed.karte.auswahl.flaechen()) {
            const auto pinsel = fw.pinsel.lock();
            const auto fl = fw.flaeche.lock();
            if (!pinsel || !fl || !pinsel->sichtbar()) { continue; }
            pinsel->bRep(ed.karte.kontext);
            if (!fl->traegtBei()) { continue; }
            const karte::Wicklung& w = fl->wicklung();
            const karte::Vektor3d& nd = fl->ebene().normal();
            const Vektor3f n(static_cast<float>(nd[0]), static_cast<float>(nd[1]), static_cast<float>(nd[2]));
            std::vector<karte::KameraPunkt> ecken;
            for (std::size_t i = 0; i < w.numpoints; ++i) {
                ecken.push_back({Vektor3f(w[i].vertex), n, w[i].texcoord, 0xFFFFFFFFU});
            }
            std::vector<karte::KameraPunkt> dreiecke;
            std::vector<karte::KameraKante> kanten;
            karte::polygonFuellung(ecken, dreiecke, &kanten);
            for (const auto& d : dreiecke) { flaechenTint.push_back(punkt3(d, true)); }
            for (const auto& kk : kanten) { kanteDazu(kk, true, flaechenDraht); }
        }
        // eSortHighlight: $CAM_HIGHLIGHT (color_selbrushes3d, 0.3)
        if (c.faerben) {
            kartegpu::Zustand3 z = basis;
            farbeSetzen(z, sel[0], sel[1], sel[2], 0.3F);
            z.mischen = kartegpu::Mischen::Alpha;
            z.tiefe = kartegpu::TiefenTest::KleinerGleich;
            z.tiefeSchreiben = false;
            z.wegschneiden = true;
            if (fuellen) {
                kartegpu::dreiecke(s.tint, z);
            } else {
                kartegpu::linien(s.tintKanten, z);
            }
            kartegpu::linien(s.tintLinien, z);
            zaehlen(s.tintObjekte, s.tintTransforms);
            if (fuellen) {
                kartegpu::dreiecke(flaechenTint, z);
            } else {
                kartegpu::linien(flaechenDraht, z);
            }
        }
        // Stufe 3 Punkt 5: prtview (solid_outline, solid; eSortOverlayFirst)
        portaleKameraZeichnen(&vp[0], vp, fuellen);
        pluginKameraUeber(&vp[0], fuellen);   // Stufe 4 Punkt 3: DTrainDrawer, DVisDrawer (eSortOverlayFirst)
        ansichtsmodiZeichnen(&vp[0], k.ursprung.data());   // Stufe 8b Punkt 5: Ansichtsmodi (nicht in NRC)
        testfigurKameraZeichnen(&vp[0], k.ursprung.data(), basis.vpn);   // CW-IMPORT Punkt 1: Testfigur (nicht in NRC)
        // eSortOverlayFirst: verdeckte Kanten gestrichelt grau
        {
            kartegpu::Zustand3 z = basis;
            farbeSetzen(z, 0.75F, 0.75F, 0.75F, 1.0F);
            z.tiefe = kartegpu::TiefenTest::Groesser;
            z.tiefeSchreiben = false;
            z.wegschneiden = true;
            z.versatz = true;
            z.muster = 0xAAAAU;
            z.musterFaktor = 2;
            kartegpu::linien(s.overlay, z);
            zaehlen(s.overlayObjekte, s.overlayTransforms);
        }
        // eSortOverlayFirst + 1: $CAM_WIRE (Textured+Wire), dann $CAM_OVERLAY
        if (c.modus == karte::KameraModus::TexturDraht) {
            kartegpu::Zustand3 z = basis;
            farbeSetzen(z, 0.75F, 0.75F, 0.75F, 1.0F);
            z.tiefe = kartegpu::TiefenTest::KleinerGleich;
            z.tiefeSchreiben = false;
            z.wegschneiden = true;
            std::size_t objekte = 0;
            for (const Szene3* q : teile) {
                for (const Stapel3& st : q->stapel) {
                    if (st.art == karte::StapelArt::Shader) {
                        // die weissen Eckenfarben der Pinselflaechen: grau aus dem Zustand
                        kartegpu::linien(q->linien, st.kanten.erstes, st.kanten.anzahl, z);
                        objekte += st.objekte;
                    }
                }
            }
            zaehlen(objekte - std::min(objekte, s.wahlPrimitive), 1);
        }
        {
            kartegpu::Zustand3 z = basis;
            farbeSetzen(z, 1, 1, 1, 1);
            z.tiefe = kartegpu::TiefenTest::KleinerGleich;
            z.tiefeSchreiben = true;
            z.wegschneiden = true;
            z.versatz = true;
            kartegpu::linien(s.overlay, z);
            zaehlen(s.overlayObjekte, s.overlayTransforms);
        }
        // $CAM_FACEWIRE ("Selected faces wire"): verdeckt (eSortOverlayFirst + 1,
        // GL_GREATER, ohne Strichel - nicht im globalstate), dann sichtbar (+ 2)
        if (c.flaechenDraht && !flaechenDraht.empty()) {
            kartegpu::Zustand3 z = basis;
            farbeSetzen(z, sel[0], sel[1], sel[2], 1.0F);
            z.wegschneiden = true;
            z.versatz = true;
            z.tiefe = kartegpu::TiefenTest::Groesser;
            z.tiefeSchreiben = false;
            kartegpu::linien(flaechenDraht, z);
            z.tiefe = kartegpu::TiefenTest::KleinerGleich;
            z.tiefeSchreiben = true;
            kartegpu::linien(flaechenDraht, z);
        }
        // Komponenten (BrushInstance::renderComponents/-Selected, PatchInstance):
        // $LATTICE und $POINT (eSortControlFirst), $DEEPPOINT mit der Abfrage,
        // ob ein Punkt verdeckt ist (colour_occluded), $SELPOINT (+ 1), ohne Tiefentest
        {
            const KomponentenZeichnung komp = komponentenZeichnung(ed.blicke[3]);
            kartegpu::zeichnen(komp.gitter, &vp[0], 1.0F);
            kartegpu::punkte(komp.punkte, &vp[0], 6.0F);
            std::vector<karte::Linie> verdeckt = komp.tiefPunkte;
            for (auto& l : verdeckt) { l.farbe = karte::farbeAus(74.0F / 255.0F, 150.0F / 255.0F, 75.0F / 255.0F); }
            kartegpu::punkte(verdeckt, &vp[0], 6.0F, kartegpu::TiefenTest::Groesser);
            kartegpu::punkte(komp.tiefPunkte, &vp[0], 6.0F, kartegpu::TiefenTest::KleinerGleich);
            kartegpu::punkte(komp.gewaehlt, &vp[0], 4.0F);
        }
        // eSortOverlayFirst + 3: $CAM_WORKZONE
        if (c.zeigeWorkzone && ed.karte.auswahl.anzahl() != 0) {
            Kasten b;
            if (auswahlGrenzen(b)) {
                std::vector<karte::KameraKante> rot;
                std::vector<karte::KameraKante> weiss;
                karte::workzone3d(b, ed.raster.groesse(), rot, weiss);
                std::vector<kartegpu::LinienPunkt> lr;
                std::vector<kartegpu::LinienPunkt> lw;
                for (const auto& x : rot) { kanteDazu(x, false, lr); }
                for (const auto& x : weiss) { kanteDazu(x, false, lw); }
                kartegpu::Zustand3 z = basis;
                z.mischen = kartegpu::Mischen::Alpha;
                z.tiefe = kartegpu::TiefenTest::KleinerGleich;
                z.tiefeSchreiben = true;
                z.wegschneiden = false;
                z.versatz = true;
                z.versatzFaktor = -2;   // glPolygonOffset( -2, 2 )
                z.versatzEinheiten = 2;
                kartegpu::linien(lr, z);
                z.versatzFaktor = 1;    // glPolygonOffset( 1, -1 )
                z.versatzEinheiten = -1;
                kartegpu::linien(lw, z);
                zaehlen(1, 1);
            }
        }
        // BrushClipPlane::render mit RENDER_FILL ($CLIPPER_OVERLAY, eSortOverlayFirst):
        // gefuellt in color_clipper, Wegschneiden, Tiefe schreiben ohne Tiefentest;
        // die Polygon-Strichel fehlen im globalstate der Kamera
        {
            std::vector<kartegpu::Punkt3> clip;
            const auto& fc = ed.farben.clipper;
            for (const ClipperFlaeche& cf : clipperFlaechen()) {
                for (std::size_t i = 1; i + 1 < cf.punkte.size(); ++i) {   // Winding_Draw als Faecher
                    for (const std::size_t j : {std::size_t{0}, i, i + 1}) {
                        kartegpu::Punkt3 q{};
                        q.pos[0] = cf.punkte[j][0];
                        q.pos[1] = cf.punkte[j][1];
                        q.pos[2] = cf.punkte[j][2];
                        q.normale[0] = cf.normale[0];
                        q.normale[1] = cf.normale[1];
                        q.normale[2] = cf.normale[2];
                        q.farbe = 0xFFFFFFFFU;
                        clip.push_back(q);
                    }
                }
            }
            kartegpu::Zustand3 zc = basis;
            farbeSetzen(zc, fc[0], fc[1], fc[2], 1.0F);
            zc.tiefe = kartegpu::TiefenTest::Aus;
            zc.tiefeSchreiben = true;
            zc.wegschneiden = true;
            kartegpu::dreiecke(clip, zc);
        }
        // GlobalSelectionSystem().renderSolid mit dem CamRenderer: die
        // Strichel-Paesse fehlen im globalstate der Kamera (RENDER_LINESTIPPLE,
        // RENDER_POLYGONSTIPPLE) - die verdeckten Teile erscheinen voll.
        {
            const karte::ManipZeichnung mz = manipulatorZeichnung(3);
            const auto farbe = [](const karte::ManipFarbe& m) {
                return karte::farbeAus(static_cast<float>(m.r) / 255.0F, static_cast<float>(m.g) / 255.0F,
                                       static_cast<float>(m.b) / 255.0F, static_cast<float>(m.a) / 255.0F);
            };
            const auto linie = [](const Vektor3f& a, const Vektor3f& b, Farbe fa, const Vektor3f* dritte,
                                  std::vector<kartegpu::LinienPunkt>& aus) {
                kartegpu::LinienPunkt p{};
                p.pos[0] = a[0];
                p.pos[1] = a[1];
                p.pos[2] = a[2];
                p.farbe = fa;
                if (dritte != nullptr) {   // Kante eines Polygons im Linienmodus
                    p.extra[0] = (*dritte)[0];
                    p.extra[1] = (*dritte)[1];
                    p.extra[2] = (*dritte)[2];
                    p.extra[3] = 1.0F;
                }
                kartegpu::LinienPunkt q = p;
                q.pos[0] = b[0];
                q.pos[1] = b[1];
                q.pos[2] = b[2];
                aus.push_back(p);
                aus.push_back(q);
            };
            // $POINT (eSortControlFirst): Linien ohne Tiefentest
            std::vector<kartegpu::LinienPunkt> ohne;
            for (const auto& l : mz.ohneTiefe) { linie(l.a, l.b, farbe(l.farbe), nullptr, ohne); }
            kartegpu::Zustand3 zo = basis;
            zo.tiefe = kartegpu::TiefenTest::Aus;
            zo.tiefeSchreiben = false;
            zo.wegschneiden = false;
            // UV-Werkzeug: $uvtool/patchtexture (eSortOverlayLast: RENDER_FILL, TEXTURE,
            // LIGHTING, SMOOTH, ohne Tiefentest) - der Patch mit seiner Textur im UV-Raum
            for (const auto& netz : mz.texturNetze) {
                const Bild* b = lager().holen(netz.shader);
                std::vector<kartegpu::Punkt3> dreiecke;
                for (std::size_t i = 0; i < netz.punkte.size(); ++i) {
                    kartegpu::Punkt3 q{};
                    q.pos[0] = netz.punkte[i][0];
                    q.pos[1] = netz.punkte[i][1];
                    q.pos[2] = netz.punkte[i][2];
                    q.normale[0] = netz.normale[0];
                    q.normale[1] = netz.normale[1];
                    q.normale[2] = netz.normale[2];
                    q.st[0] = netz.st[i][0];
                    q.st[1] = netz.st[i][1];
                    q.farbe = 0xFFFFFFFFU;
                    dreiecke.push_back(q);
                }
                kartegpu::Zustand3 zt = basis;
                zt.tiefe = kartegpu::TiefenTest::Aus;
                zt.tiefeSchreiben = false;
                zt.wegschneiden = false;
                zt.licht = true;
                zt.bild = (b != nullptr && b->fertig) ? b->srv : nullptr;
                kartegpu::dreiecke(dreiecke, zt);
            }
            kartegpu::linien(ohne, zo);
            // UV-Werkzeug: $BLENDLINE (eSortGUI0 - 1): mit Alpha gemischt, ohne Tiefentest
            {
                std::vector<kartegpu::LinienPunkt> blend;
                for (const auto& l : mz.blendLinien) { linie(l.a, l.b, farbe(l.farbe), nullptr, blend); }
                kartegpu::Zustand3 zb = zo;
                zb.mischen = kartegpu::Mischen::Alpha;
                kartegpu::linien(blend, zb);
            }
            // $WIRE_OVERLAY, $FLATSHADE_OVERLAY, $PLANE_WIRE_OVERLAY
            std::vector<kartegpu::LinienPunkt> draht;
            for (const auto& l : mz.draht) { linie(l.a, l.b, farbe(l.farbe), nullptr, draht); }
            std::vector<kartegpu::LinienPunkt> flachKanten;
            std::vector<kartegpu::Punkt3> flach;
            for (const auto& d : mz.flach) {
                if (fuellen) {
                    for (std::size_t i = 0; i < 3; ++i) {
                        kartegpu::Punkt3 q{};
                        q.pos[0] = d.p[i][0];
                        q.pos[1] = d.p[i][1];
                        q.pos[2] = d.p[i][2];
                        q.normale[0] = d.n[i][0];
                        q.normale[1] = d.n[i][1];
                        q.normale[2] = d.n[i][2];
                        q.farbe = farbe(d.farbe);
                        flach.push_back(q);
                    }
                } else {   // ohne RENDER_FILL: Dreieckskanten (GL_LINE) mit Wegschneiden
                    for (std::size_t i = 0; i < 3; ++i) { linie(d.p[i], d.p[(i + 1) % 3], farbe(d.farbe), &d.p[(i + 2) % 3], flachKanten); }
                }
            }
            const Farbe gelb = karte::farbeAus(1, 1, 0);   // $PLANE_WIRE_OVERLAY m_colour
            std::vector<kartegpu::LinienPunkt> ebenen;
            for (const auto& poly : mz.ebenen) {
                for (std::size_t i = 0; i < poly.size(); ++i) {
                    linie(poly[i], poly[(i + 1) % poly.size()], gelb, &poly[(i + 2) % poly.size()], ebenen);
                }
            }
            for (const auto& l : mz.ebenenLinien) { linie(l.a, l.b, gelb, nullptr, ebenen); }
            std::vector<kartegpu::LinienPunkt> pivot;   // $PIVOT (RenderablePivot des UV-Werkzeugs)
            for (const auto& l : mz.pivotLinien) { linie(l.a, l.b, farbe(l.farbe), nullptr, pivot); }
            // MiscModel::renderSolid: ausgewaehlt der RenderablePivot (16) im Weltraum
            // (Pivot2World_worldSpace: Weltachsen, bildschirmfeste Groesse)
            if (ed.karte.kontext.modelle != nullptr) {
                const karte::Blick& bk = ed.blicke[3];
                for (const auto& w : ed.karte.auswahl.elemente()) {
                    const auto ent = w.entitaet.lock();
                    if (!ent || !w.primitiv.expired() || ent->istBehaelter() || ent->klasse() == nullptr || !ent->klasse()->miscmodelIs ||
                        !ent->sichtbar()) {
                        continue;
                    }
                    karte::Matrix4 lz;
                    karte::pivotWeltRaum(lz, karte::verschiebungsMatrix(karte::entitaetUrsprung(*ent)), bk.modelview(), bk.projektion(), bk.bildfeld());
                    const karte::Vektor3f po = karte::transformierterPunkt(lz, karte::Vektor3f(0, 0, 0));
                    linie(po, karte::transformierterPunkt(lz, karte::Vektor3f(16, 0, 0)), karte::farbeAus(1, 0, 0), nullptr, pivot);
                    linie(po, karte::transformierterPunkt(lz, karte::Vektor3f(0, 16, 0)), karte::farbeAus(0, 1, 0), nullptr, pivot);
                    linie(po, karte::transformierterPunkt(lz, karte::Vektor3f(0, 0, 16)), karte::farbeAus(0, 0, 1), nullptr, pivot);
                }
            }
            for (const bool sichtbar : {false, true}) {   // eSortGUI0 (verdeckt), dann eSortGUI1
                {   // $PIVOT: glLineWidth( 2 ), GL_LEQUAL bzw. verdeckt GL_GREATER (Strichel nicht im globalstate)
                    kartegpu::Zustand3 zp = basis;
                    zp.tiefe = sichtbar ? kartegpu::TiefenTest::KleinerGleich : kartegpu::TiefenTest::Groesser;
                    zp.tiefeSchreiben = sichtbar;
                    zp.wegschneiden = false;
                    zp.breite = 2;
                    kartegpu::linien(pivot, zp);
                }
                kartegpu::Zustand3 z = basis;
                z.tiefe = sichtbar ? kartegpu::TiefenTest::KleinerGleich : kartegpu::TiefenTest::Groesser;
                z.tiefeSchreiben = true;
                z.wegschneiden = false;
                kartegpu::linien(draht, z);
                kartegpu::Zustand3 zf = z;
                zf.wegschneiden = true;   // RENDER_CULLFACE
                if (fuellen) {
                    zf.licht = true;   // RENDER_LIGHTING
                    kartegpu::dreiecke(flach, zf);
                } else {
                    kartegpu::linien(flachKanten, zf);
                }
                kartegpu::Zustand3 ze = z;
                if (sichtbar) {   // RENDER_OFFSETLINE, glLineWidth( 2 )
                    ze.versatz = true;
                    ze.breite = 2;
                }
                kartegpu::linien(ebenen, ze);
            }
            // $BIGPOINT (eSortGUI1 + 1): ohne Tiefentest, 6 Bildpunkte
            std::vector<karte::Linie> punkte;
            for (const auto& pk : mz.grossePunkte) { punkte.push_back(karte::Linie{pk.p, pk.p, farbe(pk.farbe)}); }
            kartegpu::punkte(punkte, &vp[0], 6.0F);
        }
        // Fadenkreuz im Freelook (camwindow.cpp:2080-2100): Ursprung links
        // oben, y nach unten; schwarz, dann weiss um (-1,-1) versetzt.
        if (f.frei) {
            const float bw = static_cast<float>(f.breite);
            const float bh = static_cast<float>(f.hoehe);
            karte::Matrix4 ortho = karte::kEinheitsMatrix;
            ortho[0] = 2.0F / bw;
            ortho[5] = -2.0F / bh;
            ortho[10] = -1.0F / 100.0F;
            ortho[12] = -1.0F;
            ortho[13] = 1.0F;
            const float cx = static_cast<float>((f.breite + 1) / 2) + 0.5F;
            const float cy = static_cast<float>((f.hoehe + 1) / 2) + 0.5F;
            constexpr float a = 6.5F;
            constexpr float bb = 2.5F;
            for (const float g : {0.0F, 1.0F}) {
                const Farbe col = karte::farbeAus(g, g, g);
                const std::vector<karte::Linie> l = {
                    {Vektor3f(cx - g, cy + a - g, 0), Vektor3f(cx - g, cy + bb - g, 0), col},
                    {Vektor3f(cx - g, cy - a - g, 0), Vektor3f(cx - g, cy - bb - g, 0), col},
                    {Vektor3f(cx + a - g, cy - g, 0), Vektor3f(cx + bb - g, cy - g, 0), col},
                    {Vektor3f(cx - a - g, cy - g, 0), Vektor3f(cx - bb - g, cy - g, 0), col}};
                kartegpu::zeichnen(l, &ortho[0], 1.0F);
            }
        }
        // XORRectangle::render nach dem Bild
        const karte::AuswahlRechteck& r = ed.beobachter[3].rechteck;
        kartegpu::auswahlRechteck(r.min[0], r.min[1], r.max[0], r.max[1], static_cast<int>(r.art));
        kartegpu::beenden();
        dl->AddImage(reinterpret_cast<ImTextureID>(kartegpu::textur(200)), o, ImVec2{o.x + groesse.x, o.y + groesse.y});
    } else {
        dl->AddRectFilled(o, ImVec2{o.x + groesse.x, o.y + groesse.y},
                          IM_COL32(static_cast<int>(hg[0] * 255), static_cast<int>(hg[1] * 255), static_cast<int>(hg[2] * 255), 255));
    }

    // --- Texte ($TEXT: Ursprung in der Fenstermitte, y nach oben; die linke
    // untere Ecke sitzt auf dem projizierten Punkt)
    dl->PushClipRect(o, ImVec2{o.x + groesse.x, o.y + groesse.y}, true);
    const karte::Matrix4 bf = k.bildfeld();
    const auto aufBild = [&](const Vektor3f& p, float& x, float& y) {
        const float w = (vp[3] * p[0]) + (vp[7] * p[1]) + (vp[11] * p[2]) + vp[15];
        if (w < 0.005F) { return false; }   // w < 0: behind nearplane
        const float nx = ((vp[0] * p[0]) + (vp[4] * p[1]) + (vp[8] * p[2]) + vp[12]) / w;
        const float ny = ((vp[1] * p[0]) + (vp[5] * p[1]) + (vp[9] * p[2]) + vp[13]) / w;
        x = o.x + (static_cast<float>(f.breite) / 2.0F) + (nx * bf[0]);
        y = o.y + (static_cast<float>(f.hoehe) / 2.0F) - (ny * bf[5]);
        return true;
    };
    const auto text = [&](float x, float y, ImU32 farbe, const std::string& t) {
        const ImVec2 at{x, y - schriftHoehe};
        dl->AddText(ImVec2{at.x + 1, at.y + 1}, IM_COL32(0, 0, 0, 255), t.c_str());
        dl->AddText(at, farbe, t.c_str());
    };
    {   // ClipperPoint::render: die Namen der Clipper-Punkte (drawChar)
        const karte::ManipZeichnung mzt = manipulatorZeichnung(3);
        for (const auto& t : mzt.texte) {
            float x = 0;
            float y = 0;
            if (aufBild(t.p, x, y)) { dl->AddText(ImVec2{x, y - schriftHoehe}, IM_COL32(t.farbe.r, t.farbe.g, t.farbe.b, t.farbe.a), t.text.c_str()); }
        }
    }
    // rc609 J: die gewaehlte Flaeche und die Flaechen des hervorgehobenen Shaders der fertigen Karte
    lumpEditKarteUeberlagerung([&](const float* w, ImVec2& out) {
        float x = 0;
        float y = 0;
        if (!aufBild(karte::Vektor3f(w[0], w[1], w[2]), x, y)) { return false; }
        out = ImVec2{x, y};
        return true;
    });
    // Namen (namedentity.h:119-160): normal bis g_showNamesDist (Vorgabe 512)
    const double weit = static_cast<double>(ed.ent.namenAbstand);
    for (const karte::KameraName& n : s.namen) {
        if (n.art == 0 && karte::laengeQuadrat(n.pos - k.ursprung) > weit * weit) { continue; }
        float x = 0;
        float y = 0;
        if (!aufBild(n.pos, x, y)) { continue; }
        const ImU32 farbe = n.art == 1 ? IM_COL32(255, 255, 0, 255) : n.art == 2 ? IM_COL32(255, 128, 0, 255) : n.farbe;
        text(x, y, farbe, n.text);
    }
    // Groessenanzeige (CamDrawSize): Mitte der Kanten auf der Minimum-Seite
    if (c.zeigeGroesse && ed.karte.auswahl.anzahl() != 0) {
        Kasten b;
        if (auswahlGrenzen(b) && (b.extents[0] != 0 || b.extents[1] != 0 || b.extents[2] != 0)) {
            const Vektor3f p[3] = {b.origin - karte::kAchsen[1] * b.extents - karte::kAchsen[2] * b.extents,
                                   b.origin - karte::kAchsen[0] * b.extents - karte::kAchsen[2] * b.extents,
                                   b.origin - karte::kAchsen[0] * b.extents - karte::kAchsen[1] * b.extents};
            const auto& ax = ed.farben.achseX;
            const auto& ay = ed.farben.achseY;
            const auto& az = ed.farben.achseZ;
            const Farbe farben[3] = {karte::farbeAus(ax[0], ax[1], ax[2]), karte::farbeAus(ay[0], ay[1], ay[2]),
                                     karte::farbeAus(az[0], 178.0F / 255.0F, az[2])};   // hack to make default blue visible better
            for (std::size_t i = 0; i < 3; ++i) {
                float x = 0;
                float y = 0;
                if (!aufBild(p[i], x, y)) { continue; }
                char z[32];
                zahlText(z, sizeof(z), b.extents[i] * 2);
                text(x, y, farben[i], z);
            }
        }
    }
    // Stufe 7: Echtzeit-Licht ist eine Vorschau - das steht in der Ecke (oben rechts)
    if (echtJetzt || gebacken) {
        const std::string hinweis = echtLichtHinweis();
        const float breiteText = ImGui::CalcTextSize(hinweis.c_str()).x;
        dl->AddText(ImVec2{o.x + groesse.x - breiteText - 6, o.y + 4}, IM_COL32(255, 220, 120, 255), hinweis.c_str());
        // EFXGRENZE Teil 4: darunter, wenn das Spiel Effekt-Teilchen streichen wuerde (Effects as in game, ohne PVS)
        if (!ed.echtLicht.effektVorratHinweis.empty()) {
            const std::string& h2 = ed.echtLicht.effektVorratHinweis;
            const float b2 = ImGui::CalcTextSize(h2.c_str()).x;
            dl->AddText(ImVec2{o.x + groesse.x - b2 - 6, o.y + 4 + schriftHoehe}, IM_COL32(255, 160, 90, 255), h2.c_str());
        }
    }
    ansichtsmodiAnzeige(dl, o.x + 6, o.y + 6);   // Stufe 8b Punkt 5
    // ShowStats: unten links
    if (c.zeigeStatistik) {
        // rc610 R1: die Werte des zuletzt gezeichneten Bilds (wie NRC: die Zeile entsteht beim Zeichnen)
        if (zeichnen) {
            const double f2f = f.letzteStatistik >= 0.0 ? (jetzt - f.letzteStatistik) * 1000.0 : 0.0;
            f.letzteStatistik = jetzt;
            char z[160];
            std::snprintf(z, sizeof(z), "prims: %zu | states: %zu | transforms: %zu | msec: %d | f2f: %d", prims, zustaende, transforms,
                          static_cast<int>(f.zeichenMs), static_cast<int>(f2f));
            f.statistik = z;
        }
        dl->AddText(ImVec2{o.x + 1, o.y + groesse.y - schriftHoehe}, IM_COL32(255, 255, 255, 255), f.statistik.c_str());
    }
    dl->PopClipRect();
    ImGui::PopFont();
    if (zeichnen) { f.zeichenMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - beginn).count(); }

    // Stufe 8b Punkt 3: Im Editor spielen - Eingabe, Pmove und Anzeige statt der Kamerasteuerung
    if (spielenAktiv()) {
        spielenBild(o, groesse);
        return;
    }
    // --- Maus (CamGLWidget: mousePressEvent / mouseMoveEvent / mouseReleaseEvent / wheelEvent)
    const ImGuiIO& io = ImGui::GetIO();
    const bool ueber = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                       !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    const bool keine = !io.KeyShift && !io.KeyCtrl && !io.KeyAlt;
    const bool nurAlt = io.KeyAlt && !io.KeyShift && !io.KeyCtrl;
    // Fokus verloren: der Freelook endet (FreezePointer: FocusOut)
    if (f.frei && (io.AppFocusLost || !aktiv())) { freelookBeenden(); }
    // Fensterpunkte der Maus; im Freelook die Mitte (windowvector_for_widget_centre)
    const int dpr = static_cast<int>(qtFaktor());   // QRect::center in logischen Punkten
    const float mausX = f.frei ? static_cast<float>(((f.breite / dpr - 1) / 2) * dpr) : io.MousePos.x - o.x;
    const float mausY = f.frei ? static_cast<float>(((f.hoehe / dpr - 1) / 2) * dpr) : io.MousePos.y - o.y;
    karte::Zusatz zusatz;   // modifiers_for_state
    zusatz.shift = io.KeyShift;
    zusatz.strg = io.KeyCtrl;
    zusatz.alt = io.KeyAlt;
    // Stufe 9 Punkt 9 (eigene Funktion): Gelaende formen - M1 formt statt zu waehlen
    const bool formen = ed.formen.an && !f.frei;
    if (formen || ed.formen.strich) { gelaendeFormenMaus(mausX, mausY, formen && ImGui::IsMouseDown(0) && (ueber || ed.formen.strich), io.DeltaTime); }
    // rc609 J: "Flaeche waehlen" im Fenster Shader und Flaechen - M1 trifft eine Flaeche der fertigen
    // Karte (Strahl durch den Geraetepunkt wie Scene_Intersect) statt zu waehlen.
    static bool lumpKlick = false;
    if (lumpEditKarteWahl() && !f.frei && ueber && keine && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        const karte::Vektor2f g = k.geraetePunkt(mausX, mausY);
        const karte::Vektor3f p = k.strahlOhneTreffer(g[0], g[1]);
        const karte::Vektor3f r = p - k.ursprung;
        const float l = std::sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
        if (l > 0.0F) {
            const float a[3] = {k.ursprung[0], k.ursprung[1], k.ursprung[2]};
            const float b[3] = {a[0] + r[0] / l * 131072.0F, a[1] + r[1] / l * 131072.0F, a[2] + r[2] / l * 131072.0F};
            lumpKlick = lumpEditKarteKlick(a, b);
        }
    }
    {
        const ImGuiMouseButton knoepfe[3] = {ImGuiMouseButton_Left, ImGuiMouseButton_Right, ImGuiMouseButton_Middle};
        for (int b = 0; b < 3; ++b) {
            if (formen && b == 0) { continue; }
            if (lumpKlick && b == 0) {
                if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) { lumpKlick = false; }
                continue;
            }
            // selection_button_press (ORBIT_EVENT: Alt+M2 nicht)
            if (ImGui::IsMouseClicked(knoepfe[b]) && (ueber || f.frei) && !(b == 1 && nurAlt)) {
                beobachterDruck(3, mausX, mausY, b, zusatz);
            }
            if (ImGui::IsMouseReleased(knoepfe[b]) && (ueber || f.frei || ed.beobachter[3].mausUnten)) {   // selection_button_release
                beobachterLoslassen(3, mausX, mausY, b, zusatz);
            }
        }
        // selection_motion (DeferredMotion2: einmal je Bild); im Freelook
        // selection_motion_freemove ueber FreezePointer
        if (!f.frei && (ueber || ed.beobachter[3].mausUnten) && (io.MouseDelta.x != 0.0F || io.MouseDelta.y != 0.0F)) {
            beobachterBewegung(3, mausX, mausY);
        }
    }
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && (ueber || f.frei)) {
        const bool m2 = keine;      // M2_EVENT
        const bool m2alt = nurAlt;  // ORBIT_EVENT
        const double vergangen = (jetzt - f.rechtsUhr) * 1000.0;
        if (!f.frei) {
            // enable_freelook_button_press
            if (m2 || m2alt) {
                f.freiBetreten = true;
                if (m2 && karte::kontextmenueVersuch(vergangen)) {
                    kontextmenueZeigen();
                } else {
                    if (m2alt) { orbitBeginnen(io.MousePos.x - o.x, io.MousePos.y - o.y); }
                    freelookBeginnen();
                    f.rechtsUhr = jetzt;
                    f.rechtsWeg = 0;
                }
            }
        } else {
            // disable_freelook_button_press
            if (m2 || m2alt) {
                f.freiBetreten = false;
                if (m2 && karte::kontextmenueVersuch(vergangen)) {
                    freelookBeenden();
                    kontextmenueZeigen();
                } else {
                    if (m2alt) { orbitBeginnen(io.MousePos.x - o.x, io.MousePos.y - o.y); }
                    f.rechtsUhr = jetzt;
                    f.rechtsWeg = 0;
                }
            }
        }
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Right) && f.frei && (keine || nurAlt)) {
        // disable_freelook_button_release
        k.orbit = false;
        if (karte::freelookEndetBeimLoslassen((jetzt - f.rechtsUhr) * 1000.0, f.rechtsWeg, f.freiBetreten)) { freelookBeenden(); }
    }
    if (f.frei) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_None);   // BlankCursor
        // FreezePointer: ganzzahlige Deltas in logischen Qt-Punkten,
        // DeferredMotionDelta2 sammelt sie je Durchlauf (zeigerDelta: sofort
        // gelesen und zurueckgesetzt, Stufe 7 Punkt 6c).
        int dx = 0;
        int dy = 0;
        if (zeigerDelta(fensterMitte(), qtFaktor(), f.restX, f.restY, dx, dy)) {
            k.strafeAusMaus(io.KeyAlt, io.KeyCtrl, io.KeyShift, ImGui::IsMouseDown(ImGuiMouseButton_Left),
                            ImGui::IsMouseDown(ImGuiMouseButton_Right), c.strafeModus);
            k.mausBewegen(dx, dy, c);
            f.rechtsWeg += std::sqrt(static_cast<double>((dx * dx) + (dy * dy)));   // selection_motion_freemove
            {   // incMouseMove + onMouseMotion( Mitte )
                FensterBeobachter& fb = ed.beobachter[3];
                // NRC: logische Deltas, Geraete-Breite
                const karte::GeraeteVektor d(static_cast<float>(dx) * 2.F / static_cast<float>(fb.breite),
                                             static_cast<float>(dy) * 2.F / static_cast<float>(fb.hoehe));
                fb.bewegEnde = fb.bewegEnde - d;
                if (fb.mausUnten) { fb.bewegStart = fb.bewegStart - d; }
                beobachterBewegung(3, mausX, mausY);
            }
        }
    }
    // Mausrad: ein Schritt je Ereignis
    if (ueber || f.frei) {
        for (const int r : radEreignisse()) {
            k.rad(r, io.MousePos.x - o.x, io.MousePos.y - o.y, f.frei, c);
        }
    }
}

}  // namespace bhed::gui::karteneditor
