#include <cstdlib>
#include "bhed/shaderscript.h"

#include "bhed/num.h"
#include "bhed/pk3.h"
#include "bhed/regelwerk.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace bhed {

namespace {

// NameToSrcBlendMode (tr_shader.cpp:314) und NameToDstBlendMode (:361).
// Die Engine hat zwei getrennte Tabellen, weil OpenGL nicht jeden Faktor auf
// beiden Seiten erlaubt; fuer uns genuegt eine, weil wir ohnehin nur rechnen.
BlendFactor faktor(const std::string& name, BlendFactor wenn_unbekannt) {
    if (name == "gl_one") { return BlendFactor::One; }
    if (name == "gl_zero") { return BlendFactor::Zero; }
    if (name == "gl_src_color") { return BlendFactor::SrcColor; }
    if (name == "gl_one_minus_src_color") {
        return BlendFactor::OneMinusSrcColor;
    }
    if (name == "gl_src_alpha") { return BlendFactor::SrcAlpha; }
    if (name == "gl_one_minus_src_alpha") {
        return BlendFactor::OneMinusSrcAlpha;
    }
    if (name == "gl_dst_color") { return BlendFactor::DstColor; }
    if (name == "gl_one_minus_dst_color") {
        return BlendFactor::OneMinusDstColor;
    }
    if (name == "gl_dst_alpha") { return BlendFactor::DstAlpha; }
    if (name == "gl_one_minus_dst_alpha") {
        return BlendFactor::OneMinusDstAlpha;
    }
    if (name == "gl_src_alpha_saturate") {
        return BlendFactor::SrcAlphaSaturate;
    }
    return wenn_unbekannt;
}

}  // namespace
namespace {

// Eine Zahl aus einem Wort wie `(float)atof(token)` im Shaderleser der Engine (ParseWaveForm, ParseDeform, ... tr_shader.cpp):
// atof ist strtod (C-Locale, das Programm setzt keine andere), in double gelesen und erst beim Ablegen auf float gerundet - nicht
// strtof/from_chars<float> (MERGE3 Punkt 5: doppelte Rundung, "+0.5", Hex-Zahlen). Kein Wert heisst null.
float readNum(const std::string& w) {
    return static_cast<float>(std::strtod(w.c_str(), nullptr));
}

// REST8: stage->constantColor ist im Spiel ein byte (tr_local.h:388 OpenJK, :376 MD9, JK2 :367); ParseStage weist ihm 255 * Wert zu.
// Die Wandlung schneidet zur Null hin ab und behaelt das untere Byte der 32-Bit-Ganzzahl (MSVC x64: cvttss2si/cvttsd2si); ausserhalb
// des Ganzzahlbereichs und bei NaN liefert der Befehl 0x80000000, also 0. Beispiele: 0.125 -> 31 (nicht 31,875), 0.752941 -> 191.
float spielKonstantByte(double v) {
    if (!(v > -2147483649.0 && v < 2147483648.0)) { return 0.0F; }
    const auto ganz = static_cast<std::int32_t>(v);
    return static_cast<float>(static_cast<std::uint32_t>(ganz) & 0xFFU);
}

// Die Woerter einer Zeile (COM_ParseExt mit allowLineBreaks = qfalse).
std::vector<std::string> ssWoerter(const std::string& rest) {
    std::vector<std::string> w;
    std::string cur;
    for (const char c : rest) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (!cur.empty()) { w.push_back(cur); cur.clear(); }
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) { w.push_back(cur); }
    return w;
}

std::string ssKlein(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

// ParseSurfaceSprites, tr_shader.cpp:706-838 (Movie Duels rd-vanilla).
void lesSurfaceSprites(const std::string& rest, SurfaceSprite& ss) {
    const std::vector<std::string> w = ssWoerter(rest);
    if (w.empty()) { return; }                       // :716 missing params
    int typ = 0;
    const std::string t = ssKlein(w[0]);
    if (t == "vertical") { typ = 1; }                // :722 SURFSPRITE_VERTICAL
    else if (t == "oriented") { typ = 2; }           // :726
    else if (t == "effect") { typ = 3; }             // :730
    else if (t == "flattened") { typ = 5; }          // :734
    else { return; }                                 // :738 invalid type
    if (w.size() < 2) { return; }
    const float width = readNum(w[1]);               // atof
    if (width <= 0.0F) { return; }                   // :754
    if (w.size() < 3) { return; }
    const float height = readNum(w[2]);
    if (height <= 0.0F) { return; }                  // :770
    if (w.size() < 4) { return; }
    const float density = readNum(w[3]);
    if (density <= 0.0F) { return; }                 // :786
    if (w.size() < 5) { return; }
    const float fadedist = readNum(w[4]);
    if (fadedist < 32.0F) { return; }                // :802 fadedist < 32
    // :814-837 - die Zeile setzt alles, auch was ss*-Zeilen davor setzten.
    ss.typ = typ;
    ss.width = width;
    ss.height = height;
    ss.density = density;
    ss.fadeDist = fadedist;
    ss.fadeMax = static_cast<float>(fadedist * 1.33);   // :821
    ss.fadeScale = 0.0F;
    ss.wind = 0.0F;
    ss.windIdle = 0.0F;
    ss.variance[0] = 0.0F;
    ss.variance[1] = 0.0F;
    ss.facing = 0;                                   // SURFSPRITE_FACING_NORMAL
    ss.vertSkew = 0.0F;
    ss.fxDuration = 1000.0F;                         // :833 "1 second"
    ss.fxGrow[0] = 0.0F;
    ss.fxGrow[1] = 0.0F;
    ss.fxAlphaStart = 1.0F;
    ss.fxAlphaEnd = 0.0F;
}

// ParseSurfaceSpritesOptional, tr_shader.cpp:863-1158 (MD). Eine fehlende
// oder ungueltige Zahl bricht ab - was davor gesetzt wurde, bleibt.
void lesSurfaceSpritesZusatz(const std::string& name, const std::string& rest, SurfaceSprite& ss) {
    const std::vector<std::string> w = ssWoerter(rest);
    const auto zahl = [&](std::size_t i, float& v) {
        if (i >= w.size()) { return false; }
        v = readNum(w[i]);
        return true;
    };
    float v = 0.0F;
    if (name == "ssfademax") {                       // :876
        if (!zahl(0, v) || v <= ss.fadeDist) { return; }
        ss.fadeMax = v;
    } else if (name == "ssfadescale") {              // :897
        if (!zahl(0, v)) { return; }
        ss.fadeScale = v;
    } else if (name == "ssvariance") {               // :913
        if (!zahl(0, v) || v < 0.0F) { return; }
        ss.variance[0] = v;
        if (!zahl(1, v) || v < 0.0F) { return; }
        ss.variance[1] = v;
    } else if (name == "sshangdown") {               // :948
        if (ss.facing != 0) { return; }
        ss.facing = 2;                               // SURFSPRITE_FACING_DOWN
    } else if (name == "ssanyangle") {               // :962
        if (ss.facing != 0) { return; }
        ss.facing = 3;                               // SURFSPRITE_FACING_ANY
    } else if (name == "ssfaceup") {                 // :976
        if (ss.facing != 0) { return; }
        ss.facing = 1;                               // SURFSPRITE_FACING_UP
    } else if (name == "sswind") {                   // :990
        if (!zahl(0, v) || v < 0.0F) { return; }
        ss.wind = v;
        if (ss.windIdle <= 0.0F) { ss.windIdle = v; }   // :1005
    } else if (name == "sswindidle") {               // :1015
        if (!zahl(0, v) || v < 0.0F) { return; }
        ss.windIdle = v;
    } else if (name == "ssvertskew") {               // :1036
        if (!zahl(0, v) || v < 0.0F) { return; }
        ss.vertSkew = v;
    } else if (name == "ssfxduration") {             // :1057
        if (!zahl(0, v) || v <= 0.0F) { return; }
        ss.fxDuration = v;
    } else if (name == "ssfxgrow") {                 // :1078
        if (!zahl(0, v) || v < 0.0F) { return; }
        ss.fxGrow[0] = v;
        if (!zahl(1, v) || v < 0.0F) { return; }
        ss.fxGrow[1] = v;
    } else if (name == "ssfxalpharange") {           // :1113
        if (!zahl(0, v) || v < 0.0F || v > 1.0F) { return; }
        ss.fxAlphaStart = v;
        if (!zahl(1, v) || v < 0.0F || v > 1.0F) { return; }
        ss.fxAlphaEnd = v;
    } else if (name == "ssfxweather") {              // :1148
        if (ss.typ != 3) { return; }                 // nur SURFSPRITE_EFFECT
        ss.typ = 4;                                  // SURFSPRITE_WEATHERFX
    }
}

}  // namespace

namespace {

std::string trim(const std::string& s) {
    std::size_t a = 0;
    std::size_t b = s.size();
    auto sp = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (a < b && sp(s[a])) { ++a; }
    while (b > a && sp(s[b - 1])) { --b; }
    return s.substr(a, b - a);
}

std::string lower(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

// Erstes Wort einer Zeile.
std::string firstWord(const std::string& s) {
    const std::size_t sp = s.find_first_of(" \t");
    return sp == std::string::npos ? s : s.substr(0, sp);
}

std::string secondWord(const std::string& s) {
    const std::size_t sp = s.find_first_of(" \t");
    if (sp == std::string::npos) {
        return {};
    }
    return trim(s.substr(sp + 1));
}

}  // namespace

void parseFogParms(const std::string& text, NebelMap& out) {
    std::string name;
    int depth = 0;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t eol = text.find('\n', at);
        if (eol == std::string::npos) {
            eol = text.size();
        }
        std::string line = trim(text.substr(at, eol - at));
        at = eol + 1;
        const std::size_t slash = line.find("//");
        if (slash != std::string::npos) {
            line = trim(line.substr(0, slash));
        }
        if (line.empty()) {
            continue;
        }
        // Klammern koennen am Zeilenende oder allein stehen.
        if (line == "{") { ++depth; continue; }
        if (line == "}") { depth = std::max(0, depth - 1); continue; }
        if (depth == 0) {
            if (line.back() == '{') {
                name = trim(line.substr(0, line.size() - 1));
                depth = 1;
            } else {
                name = line;
            }
            continue;
        }
        if (depth == 1 && lower(firstWord(line)) == "fogparms") {
            std::string zahlen = secondWord(line);
            for (char& c : zahlen) {
                if (c == '(' || c == ')') { c = ' '; }
            }
            NebelParms p;
            float v[4] = {1.0F, 0.0F, 0.0F, 250.0F};
            int n = 0;
            std::size_t pos = 0;
            while (n < 4 && pos < zahlen.size()) {
                const char* anfang = zahlen.c_str() + pos;
                char* ende = nullptr;
                const auto x = static_cast<float>(std::strtod(anfang, &ende));   // atof (ParseVector)
                if (ende == anfang) {
                    ++pos;
                    continue;
                }
                v[n++] = x;
                pos = static_cast<std::size_t>(ende - zahlen.c_str());
            }
            if (n == 4 && !name.empty()) {
                p.farbe[0] = v[0];
                p.farbe[1] = v[1];
                p.farbe[2] = v[2];
                p.tiefe = v[3];
                out[lower(name)] = p;
            }
        }
        if (line.back() == '{') { ++depth; }
        if (line.front() == '}') { depth = std::max(0, depth - 1); }
    }
}

void parseShaderScript(const std::string& text, ShaderMap& out) {
    std::vector<std::string> lines;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t eol = text.find('\n', at);
        if (eol == std::string::npos) {
            eol = text.size();
        }
        std::string line = trim(text.substr(at, eol - at));
        at = eol + 1;
        // Kommentare abschneiden. // kommt in .shader-Dateien haeufig vor.
        const std::size_t slash = line.find("//");
        if (slash != std::string::npos) {
            line = trim(line.substr(0, slash));
        }
        if (!line.empty()) {
            lines.push_back(std::move(line));
        }
    }

    std::string name;
    int depth = 0;
    std::string found;
    // tcMod scroll der Stufe, aus der auch das Bild stammt. Weitere Stufen
    // zeichnen wir ohnehin nicht, also interessiert ihre Bewegung nicht.
    TexMod texMods[kMaxTexMods];
    int numTexMods = 0;
    // Sind wir gerade IN der Stufe, aus der das Bild kam?
    bool inImageStage = false;
    // Das tcMod DIESER Stufe, gesammelt bis zu ihrem Ende.
    TexMod stageTexMods[kMaxTexMods];
    int stageNumTexMods = 0;
    std::vector<std::string> stageAnim;
    float stageAnimFreq = 0.0F;
    bool stageAnimOneShot = false;
    std::vector<std::string> animImages;
    float animFreq = 0.0F;
    bool animOneShot = false;
    BlendMode blend = BlendMode::Opaque;
    BlendFactor stageSrc = BlendFactor::One;
    BlendFactor stageDst = BlendFactor::Zero;
    BlendFactor srcFactor = BlendFactor::One;
    BlendFactor dstFactor = BlendFactor::Zero;
    // Wie viele Bildstufen dieser Shader hat - siehe ShaderInfo::imageStages.
    int stufen = 0;
    AlphaTest alphaTest = AlphaTest::None;
    AlphaTest stageAlpha = AlphaTest::None;
    float stageAlphaConst = -1.0F;   // alphaGen const, negativ = nicht gesetzt
    float alphaConst = -1.0F;
    bool autosprite = false;
    // Die einzelne Stufe im Bau, und die fertige Liste - siehe
    // ShaderInfo::stages.
    // Hat DIESE Stufe das gemeldete Bild geliefert? Nur dann gelten ihre
    // Einzelfelder - siehe beim Stufenende.
    bool stageHatFound = false;
    // REST3b Punkt 5: ein Shader ohne Bildstufe, aber mit "map $whiteimage" (tr.whiteImage, tr_shader.cpp:1236-1255 OpenJK):
    // die erste solche Stufe liefert die Einzelfelder (Mischart, rgbGen ...) wie sonst die Bildstufe
    bool weissBasis = false;
    std::string stageImage;
    std::string stageVideo;   // Menue-Editor M2: videoMap (RoQ in einer Stufe)
    bool stageLightmap = false;
    bool stageWeiss = false;   // rc603 Durchsicht: map $whiteimage
    std::vector<ShaderInfo::Stage> stages;
    BlendMode stageBlend = BlendMode::Opaque;
    CullMode cull = CullMode::Front;
    Wave rgbWave;
    Wave stageRgb;
    Wave alphaWave;
    Wave stageAlphaWave;
    float portalWeite = 0.0F;
    float stagePortalWeite = 0.0F;
    bool istPortal = false;
    Wave deformWave;
    float deformSpread = 0.0F;
    DeformZusatz deform2;
    int deformAnzahl = 0;   // MERGE3 P44: shader.numDeforms
    bool polygonOffset = false;
    // MR4 Punkt 7 / MR7 P43: noTC, wie es GERADE steht (shader.noTC, tr_shader.cpp:2324) - die Stufen und skyParms nehmen den
    // Wert beim Lesen (ParseStage :1263/1288/1329, ParseSkyParms :1970), nicht den am Ende des Shaders.
    bool noTC = false;
    bool bildKeinTc = false;
    bool himmelKeinTc = false;
    // MR8 Punkt 1: nomipmaps (setzt auch nopicmip) und nopicmip, ebenso in der Reihenfolge des Skripts (tr_shader.cpp:2301-2311)
    bool noMip = false;
    bool noPicmip = false;
    std::size_t himmelVorStufe = 0;
    std::string skyBox;
    float wolkenHoehe = 0.0F;
    bool hatSonne = false;
    float sonne[3]{};
    // `glow` dieser Stufe, und ob irgendeine Stufe des Shaders es traegt.
    bool stageGlow = false;
    bool glow = false;
    bool hasGlow = false;
    // tcGen dieser Stufe und der Bildstufe - siehe TexGen.
    TexGen stageTexGen = TexGen::Base;
    TexGen texGen = TexGen::Base;
    float stageTcGenVec[6]{0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F};   // rc605: tcGen vector
    float tcGenVec[6]{0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F};
    AlphaGen stageAlphaGen = AlphaGen::FromImage;
    bool stageAlphaEntity = false;   // rc604: alphaGen entity
    float stageRgbConst[3]{-1.0F, -1.0F, -1.0F};
    float rgbConst[3]{-1.0F, -1.0F, -1.0F};
    // rgbGen vertex/exactVertex/... - siehe ShaderInfo::rgbVertex.
    bool stageRgbVertex = false;
    RgbGenArt stageRgbArt = RgbGenArt::Keins;   // rc602
    bool rgbVertexImage = false;
    RgbGenArt rgbArtImage = RgbGenArt::Keins;   // REST6
    bool stageClamp = false;
    bool clampImage = false;
    bool stageDepthWrite = false;
    DepthFunc stageDepthFunc = DepthFunc::LEqual;
    SurfaceSprite stageSS;   // rc604: surfaceSprites der Stufe
    bool depthWriteImage = false;
    DepthFunc depthFuncImage = DepthFunc::LEqual;
    AlphaGen alphaGenImage = AlphaGen::FromImage;
    bool alphaEntityImage = false;   // rc604

    for (std::size_t i = 0; i < lines.size(); ++i) {
        const std::string& line = lines[i];

        if (line == "{") {
            ++depth;
            if (depth == 2) {
                stageNumTexMods = 0;
                stageAnim.clear();
                stageAnimFreq = 0.0F;
                stageAnimOneShot = false;
                stageBlend = BlendMode::Opaque;
                stageAlpha = AlphaTest::None;
                stageRgb = Wave{};
                stageAlphaWave = Wave{};
                stagePortalWeite = 0.0F;
                // rc604: jede Stufe beginnt ohne surfaceSprites
                // (shaderStage_t::ss ist NULL, tr_shader.cpp ParseStage).
                stageSS = SurfaceSprite{};
            }
            continue;
        }
        if (line == "}") {
            --depth;
            if (depth == 1) {
                // Stufenende. Hat DIESE Stufe das Bild geliefert, gilt ihr
                // tcMod - egal, ob es vor oder nach dem map-Befehl stand.
                // Deshalb wird es die ganze Stufe lang gesammelt und erst
                // hier uebernommen.
                // Die EINZELFELDER nur aus der Stufe, die auch `found`
                // geliefert hat.
                //
                // Beim Oeffnen des Lesers fuer alle Stufen war das zuerst
                // nicht so - und zwei bestehende Zusicherungen haben es
                // sofort gemeldet ("tcMod einer anderen Stufe gilt nicht",
                // "der Test ueberlebt die spaeteren Stufen"). Sie halten
                // genau richtig fest, dass eine spaetere Stufe den
                // Alphatest und das Scrollen der Bildstufe nicht
                // ueberschreiben darf.
                //
                // Die Stufenliste sammelt trotzdem ALLE - sie ist der neue
                // Weg, die Einzelfelder sind der alte, und beide bleiben
                // fuer sich richtig.
                // ZWEI verschiedene Dinge, und sie duerfen nicht
                // dieselbe Bedingung haben.
                //
                // Die EINZELFELDER (`blend`, `alphaTest`, `scroll`) gelten
                // nur aus der Stufe, die auch das gemeldete Bild geliefert
                // hat - sonst ueberschreibt eine spaetere Stufe sie, und
                // genau das haben in rc342 zwei bestehende Proben gemeldet.
                const bool weissAlsBasis = inImageStage && stageWeiss && found.empty() && !weissBasis;
                if (weissAlsBasis) { weissBasis = true; }
                if (inImageStage && (stageHatFound || weissAlsBasis)) {
                    bildKeinTc = noTC;
                    for (int k = 0; k < stageNumTexMods; ++k) {
                        texMods[k] = stageTexMods[k];
                    }
                    numTexMods = stageNumTexMods;
                    animImages = stageAnim;
                    animFreq = stageAnimFreq;
                    animOneShot = stageAnimOneShot;
                    blend = stageBlend;
                    alphaTest = stageAlpha;
                    rgbWave = stageRgb;
                    alphaWave = stageAlphaWave;
                    portalWeite = stagePortalWeite;
                    alphaConst = stageAlphaConst;
                    glow = stageGlow;
                    texGen = stageTexGen;
                    std::copy(stageTcGenVec, stageTcGenVec + 6, tcGenVec);
                    srcFactor = stageSrc;
                    dstFactor = stageDst;
                    for (int k = 0; k < 3; ++k) {
                        rgbConst[k] = stageRgbConst[k];
                    }
                    rgbVertexImage = stageRgbVertex;
                    rgbArtImage = stageRgbArt;
                    clampImage = stageClamp;
                    depthWriteImage = stageDepthWrite;
                    depthFuncImage = stageDepthFunc;
                    alphaGenImage = stageAlphaGen;
                    alphaEntityImage = stageAlphaEntity;
                }
                // Die STUFENLISTE sammelt dagegen ALLE.
                //
                // In rc342 stand das Sammeln im Block darueber - also mit
                // derselben Bedingung. Damit kam nur noch EINE Stufe in die
                // Liste, und `table_blue` meldete 1 statt 3.
                //
                // Sichtbar wurde es erst daran, dass in deinem Protokoll
                // die Zeile "N zusaetzliche Stufe(n) geladen" fehlte: die
                // Liste war leer, also lud nichts, also zeichnete nichts.
                // Der Tiefentest, den ich verdaechtigt hatte, kam gar nicht
                // erst an die Reihe.
                if (inImageStage) {
                    ShaderInfo::Stage st;
                    st.image = stageImage;
                    st.video = stageVideo;
                    st.lightmap = stageLightmap;
                    st.weiss = stageWeiss;
                    st.blend = stageBlend;
                    st.alphaTest = stageAlpha;
                    st.alphaConst = stageAlphaConst;
                    for (int k = 0; k < stageNumTexMods; ++k) {
                        st.texMods[k] = stageTexMods[k];
                    }
                    st.numTexMods = stageNumTexMods;
                    st.animImages = stageAnim;
                    st.animFreq = stageAnimFreq;
                    st.animOneShot = stageAnimOneShot;
                    st.rgbWave = stageRgb;
                    st.alphaWave = stageAlphaWave;
                    st.portalWeite = stagePortalWeite;
                    st.glow = stageGlow;
                    st.texGen = stageTexGen;
                    std::copy(stageTcGenVec, stageTcGenVec + 6, st.tcGenVec);
                    st.alphaGen = stageAlphaGen;
                    st.alphaEntity = stageAlphaEntity;
                    st.srcFactor = stageSrc;
                    st.dstFactor = stageDst;
                    for (int k = 0; k < 3; ++k) {
                        st.rgbConst[k] = stageRgbConst[k];
                    }
                    st.rgbVertex = stageRgbVertex;
                    st.rgbArt = stageRgbArt;
                    st.clamp = stageClamp;
                    st.depthWrite = stageDepthWrite;
                    st.depthFunc = stageDepthFunc;
                    st.ss = stageSS;
                    st.keinTc = noTC;
                    st.keinMip = noMip;
                    st.keinPicmip = noPicmip;
                    stages.push_back(std::move(st));
                }
                if (stageGlow) {
                    // Auch eine Stufe ohne eigenes Bild zaehlt fuer
                    // hasGlow - die Engine fragt beim Ueberspringen der
                    // FLAECHE nur, ob irgendeine Stufe glueht.
                    hasGlow = true;
                }
                stageImage.clear();
                stageVideo.clear();
                stageLightmap = false;
                stageWeiss = false;
                stageHatFound = false;
                inImageStage = false;
                stageNumTexMods = 0;
                stageAnim.clear();
                stageAnimFreq = 0.0F;
                stageAnimOneShot = false;
                stageBlend = BlendMode::Opaque;
                stageAlpha = AlphaTest::None;
                stageAlphaConst = -1.0F;
                stageGlow = false;
                stageTexGen = TexGen::Base;
                std::fill(stageTcGenVec, stageTcGenVec + 6, 0.0F);
                stageAlphaGen = AlphaGen::FromImage;
                stageAlphaEntity = false;
                stageRgbVertex = false;
                stageRgbArt = RgbGenArt::Keins;
                stageSrc = BlendFactor::One;
                stageDst = BlendFactor::Zero;
                for (int k = 0; k < 3; ++k) {
                    stageRgbConst[k] = -1.0F;
                }
                stageClamp = false;
                stageDepthWrite = false;
                stageDepthFunc = DepthFunc::LEqual;
            }
            if (depth == 0) {
                // --- Ein Shader OHNE Bildstufe ist trotzdem einer -------
                //
                // Hier stand `!found.empty()`: ohne ein Bild wurde der
                // Shader gar nicht abgelegt.
                //
                // Fuer einen Himmelsshader ist das falsch. Er hat keine
                // Stufe:
                //
                //     textures/skies/pmus
                //     {
                //         surfaceparm sky
                //         q3map_nolightmap
                //         skyParms textures/skies/pmus 2048 -
                //     }
                //
                // Genau dieser stand in md_am_sith. Weil er nie abgelegt
                // wurde, sah der Texturensucher nur den Namen, fand keine
                // Datei und meldete "keine Textur fuer
                // textures/skies/pmus" - so stand es im Protokoll des
                // Nutzers. Der Himmel fehlte also nicht am Zeichner, er
                // fehlte am LESER.
                //
                // Ich hatte zuerst ein Leerzeichen hinter der schliessenden
                // Klammer im Verdacht (`} ` steht wirklich in der Datei).
                // Das war es nicht - trim() nimmt es laengst weg. Erst der
                // Blick auf die Bedingung selbst hat es gezeigt.
                // Menue-Editor M2: auch ein Shader nur aus videoMap-Stufen (gfx/menus/videologo)
                const bool nurVideo = std::any_of(stages.begin(), stages.end(), [](const ShaderInfo::Stage& s) { return !s.video.empty(); });
                // REST3 Punkt 6: auch ein Shader nur aus "map $whiteimage"-Stufen (gfx/effects/solidWhite_cull, die Huelle eines
                // liegenden Lichtschwerts, CG_Item cg_ents.cpp:1075-1100 OpenJK) - ParseStage bindet tr.whiteImage
                // (tr_shader.cpp:1236-1255), der Shader ist gueltig. Bis REST3 fehlte er in der Tabelle.
                const bool nurWeiss = std::any_of(stages.begin(), stages.end(), [](const ShaderInfo::Stage& s) { return s.weiss; });
                if (!name.empty() && (!found.empty() || !skyBox.empty() || nurVideo || nurWeiss)) {
                    ShaderInfo info;
                    info.image = found;
                    for (int k = 0; k < numTexMods; ++k) {
                        info.texMods[k] = texMods[k];
                    }
                    info.numTexMods = numTexMods;
                    info.animImages = animImages;
                    info.animFreq = animFreq;
                    info.animOneShot = animOneShot;
                    info.skyBox = skyBox;
                    info.wolkenHoehe = wolkenHoehe;
                    info.hatSonne = hatSonne;
                    for (int k = 0; k < 3; ++k) { info.sonne[k] = sonne[k]; }
                    info.blend = blend;
                info.imageStages = stufen;
                info.alphaConst = alphaConst;
                info.autosprite = autosprite;
                info.stages = stages;
                    info.alphaTest = alphaTest;
                    info.cull = cull;
                    info.rgbWave = rgbWave;
                    info.alphaWave = alphaWave;
                    info.portalWeite = portalWeite;
                    info.istPortal = istPortal;
                    info.deformWave = deformWave;
                    info.deformSpread = deformSpread;
                    info.deform2 = deform2;
                    info.polygonOffset = polygonOffset;
                    info.bildKeinTc = bildKeinTc;
                    info.himmelKeinTc = himmelKeinTc;
                    info.himmelVorStufe = himmelVorStufe;
                    info.glow = glow;
                    info.hasGlow = hasGlow;
                    info.texGen = texGen;
                    std::copy(tcGenVec, tcGenVec + 6, info.tcGenVec);
                    info.srcFactor = srcFactor;
                    info.dstFactor = dstFactor;
                    for (int k = 0; k < 3; ++k) {
                        info.rgbConst[k] = rgbConst[k];
                    }
                    info.rgbVertex = rgbVertexImage;
                    info.rgbArt = rgbArtImage;
                    info.lightmapStufe = false;
                    for (const ShaderInfo::Stage& s : stages) {
                        if (s.lightmap) { info.lightmapStufe = true; }
                    }
                    info.clamp = clampImage;
                    info.alphaGen = alphaGenImage;
                    info.alphaEntity = alphaEntityImage;
                    info.depthWrite = depthWriteImage;
                    info.depthFunc = depthFuncImage;
                    out[lower(name)] = info;
                }
                name.clear();
                found.clear();
                numTexMods = 0;
                animImages.clear();
                animFreq = 0.0F;
                animOneShot = false;
                skyBox.clear();
                hatSonne = false;
                wolkenHoehe = 0.0F;
                // Auch die Stufenzahl - sonst zaehlt sie ueber alle Shader
                // der Datei hinweg weiter, und die Zahl im Protokoll waere
                // schlimmer als keine.
                stufen = 0;
                alphaConst = -1.0F;
                autosprite = false;
                stages.clear();
                stageImage.clear();
                stageVideo.clear();
                stageLightmap = false;
                stageWeiss = false;
                stageHatFound = false;
                weissBasis = false;
                blend = BlendMode::Opaque;
                cull = CullMode::Front;
                stageGlow = false;
                glow = false;
                hasGlow = false;
                stageTexGen = TexGen::Base;
                texGen = TexGen::Base;
                std::fill(stageTcGenVec, stageTcGenVec + 6, 0.0F);
                std::fill(tcGenVec, tcGenVec + 6, 0.0F);
                stageAlphaGen = AlphaGen::FromImage;
                stageAlphaEntity = false;
                stageSrc = BlendFactor::One;
                stageDst = BlendFactor::Zero;
                srcFactor = BlendFactor::One;
                dstFactor = BlendFactor::Zero;
                for (int k = 0; k < 3; ++k) {
                    stageRgbConst[k] = -1.0F;
                    rgbConst[k] = -1.0F;
                }
                stageClamp = false;
                clampImage = false;
                alphaGenImage = AlphaGen::FromImage;
                alphaEntityImage = false;
                stageDepthWrite = false;
                stageDepthFunc = DepthFunc::LEqual;
                depthWriteImage = false;
                depthFuncImage = DepthFunc::LEqual;
            }
            continue;
        }

        // deformVertexes wave <div> <func> <base> <amp> <phase> <freq>
        //
        // Steht auf der obersten Ebene und gilt fuer die ganze Flaeche.
        if (depth == 1) {
            const std::string key = lower(firstWord(line));
            if (key == "deformvertexes") {
                // MERGE3 P44: ParseDeform (tr_shader.cpp:1814-1990 OpenJK, MD9 :1777 gleich). Ohne Art ("missing deform parm")
                // zaehlt die Zeile nicht; sonst zaehlt jede - auch projectionShadow, text0..7 und unbekannte Arten - gegen
                // MAX_SHADER_DEFORMS (3, tr_local.h), die vierte wird mit Warnung verworfen. Fehlt ein Wert von bulge, normal,
                // move (Richtung) oder der div von wave, bleibt der Eintrag DEFORM_NONE; ParseWaveForm (:446) hoert beim ersten
                // fehlenden Wert auf, der Eintrag wirkt trotzdem.
                const std::vector<std::string> dw = ssWoerter(secondWord(line));
                if (dw.empty()) { continue; }
                if (deformAnzahl == kMaxShaderDeforms) { continue; }
                ++deformAnzahl;
                const auto welleAus = [&](std::size_t i) {
                    Wave w;
                    if (i >= dw.size()) { return w; }
                    w.func = waveFuncFromName(dw[i]);
                    float* werte[4] = {&w.base, &w.amplitude, &w.phase, &w.frequency};
                    for (std::size_t k = 0; k < 4 && i + 1 + k < dw.size(); ++k) { *werte[k] = readNum(dw[i + 1 + k]); }
                    return w;
                };
                // autosprite: jedes Viereck wird durch ein kamerazugewandtes Plaettchen um seinen Mittelpunkt ersetzt
                // (AutospriteDeform, tr_shade_calc.cpp:377) - gemeldet: eine grosse blaue Scheibe quer durchs Bild (Holo-
                // Flaechen als grosse Rechtecke, die zur Laufzeit zu Sprites zusammenklappen). `autosprite2` ist NICHT dasselbe,
                // es dreht das Viereck um seine lange Achse (siehe DeformZusatz) - Vergleich auf Gleichheit (Q_stricmp).
                const std::string art = lower(dw[0]);
                // DEF1 P44: jeder Eintrag mit seinen eigenen Werten an seiner Stelle (deform2.eintraege); die Einzelfelder fassen je
                // Art zusammen (der letzte wirksame Eintrag - ein wirkungsloser zweiter loescht das Merkmal nicht).
                DeformEintrag e;
                if (art == "autosprite") {
                    autosprite = true;
                    e.art = kFolgeSprite;
                } else if (art == "autosprite2") {
                    deform2.autosprite2 = true;
                    e.art = kFolgeSprite2;
                } else if (art == "bulge") {
                    if (dw.size() < 4) { continue; }
                    e.art = kFolgeBeule;
                    for (std::size_t k = 0; k < 3; ++k) { e.werte[k] = readNum(dw[1 + k]); }
                    if (e.werte[1] != 0.0F) { std::copy(e.werte, e.werte + 3, deform2.bulge); }
                } else if (art == "move") {
                    if (dw.size() < 4) { continue; }
                    e.art = kFolgeWeg;
                    for (std::size_t k = 0; k < 3; ++k) { e.werte[k] = readNum(dw[1 + k]); }
                    e.welle = welleAus(4);
                    if (e.welle.active()) {
                        std::copy(e.werte, e.werte + 3, deform2.move);
                        deform2.moveWave = e.welle;
                    }
                } else if (art == "normal") {
                    if (dw.size() < 3) { continue; }
                    e.art = kFolgeNormal;
                    for (std::size_t k = 0; k < 2; ++k) { e.werte[k] = deform2.normal[k] = readNum(dw[1 + k]); }
                } else if (art == "wave") {
                    if (dw.size() < 2) { continue; }
                    e.art = kFolgeWelle;
                    // tr_shader.cpp:1888-1895: deformationSpread = 1.0f / atof(token), bei 0 nimmt die Engine 100 mit einer
                    // Warnung. FIX5: atof ist double, 1.0f / double rechnet in double und rundet erst beim Ablegen auf float.
                    const double div = std::strtod(dw[1].c_str(), nullptr);
                    e.spread = (div != 0.0) ? static_cast<float>(1.0F / div) : 100.0F;
                    e.welle = welleAus(2);
                    if (e.welle.active()) {
                        deformSpread = e.spread;
                        deformWave = e.welle;
                    }
                } else {
                    continue;
                }
                deform2.dazu(e);
                continue;
            }
        }

        // rgbGen wave <func> <base> <amp> <phase> <freq>
        //
        // Steht in einer STUFE. Genommen wird die der Stufe, aus der auch
        // das Bild kommt - dieselbe Regel wie bei tcMod und blendFunc.
        if (depth >= 2) {
            const std::string key = lower(firstWord(line));
            if (key == "rgbgen") {
                std::string rest = secondWord(line);
                {
                    // rc602: die Art merken (ParseStage, tr_shader.cpp).
                    const std::string art = lower(firstWord(rest));
                    static const std::pair<const char*, RgbGenArt> kArten[] = {
                        {"identity", RgbGenArt::Identity}, {"identitylighting", RgbGenArt::IdentityLighting},
                        {"lightingdiffuse", RgbGenArt::LightingDiffuse},
                        {"lightingdiffuseentity", RgbGenArt::LightingDiffuseEntity}, {"vertex", RgbGenArt::Vertex},
                        {"exactvertex", RgbGenArt::ExactVertex}, {"oneminusvertex", RgbGenArt::OneMinusVertex},
                        {"entity", RgbGenArt::Entity}, {"oneminusentity", RgbGenArt::OneMinusEntity},
                        {"const", RgbGenArt::Const}, {"wave", RgbGenArt::Wave},
                    };
                    for (const auto& [wort, wert] : kArten) {
                        if (art == wort) { stageRgbArt = wert; }
                    }
                }
                if (lower(firstWord(rest)) == "const") {
                    // rgbGen const ( 0.85 0.65 0.65 )
                    //
                    // REST8: wie ParseStage (tr_shader.cpp:1466-1478 OpenJK, :1443-1455 MD9, JK2 :1291-1300): VectorClear, dann
                    // ParseVector (:108-134) - erst ein eigenes Wort "(", dann je Wert atof (float), ein fehlendes Wort bricht ab;
                    // ohne "(" bleibt die Farbe schwarz (Jedi Outcast laesst sie uninitialisiert, hier wie OpenJK 0). In den Daten
                    // von Movie Duels stehen alle 683 mit "(". Dann constantColor = 255 * Wert als byte (spielKonstantByte).
                    const std::vector<std::string> w = ssWoerter(secondWord(rest));
                    float farbe[3] = {0.0F, 0.0F, 0.0F};
                    if (!w.empty() && w[0] == "(") {
                        for (std::size_t k = 0; k < 3 && k + 1 < w.size(); ++k) { farbe[k] = readNum(w[k + 1]); }
                    }
                    for (int k = 0; k < 3; ++k) { stageRgbConst[k] = spielKonstantByte(255.0F * farbe[k]) / 255.0F; }
                } else if (lower(firstWord(rest)) == "vertex" ||
                           lower(firstWord(rest)) == "exactvertex" ||
                           lower(firstWord(rest)) == "oneminusvertex" ||
                           lower(firstWord(rest)) == "lightingdiffuse" ||
                           lower(firstWord(rest)) == "lightingdiffuseentity") {
                    // Die Farbe kommt aus den Ecken (bzw. dem Licht, das
                    // behaved in die Ecken legt). Nur DANN gilt die
                    // Eckenfarbe einer geskripteten Stufe - ComputeColors,
                    // tr_shade.cpp. Ohne rgbGen gilt identity.
                    stageRgbVertex = true;
                } else if (lower(firstWord(rest)) == "wave") {
                    rest = secondWord(rest);
                    stageRgb.func = waveFuncFromName(lower(firstWord(rest)));
                    rest = secondWord(rest);
                    stageRgb.base = readNum(firstWord(rest));
                    rest = secondWord(rest);
                    stageRgb.amplitude = readNum(firstWord(rest));
                    rest = secondWord(rest);
                    stageRgb.phase = readNum(firstWord(rest));
                    rest = secondWord(rest);
                    stageRgb.frequency = readNum(firstWord(rest));
                }
                continue;
            }
        }

        // "cull" steht auf der OBERSTEN Ebene des Shaders, nicht in einer
        // Stufe - es gilt fuer die ganze Flaeche.
        if (depth == 1) {
            const std::string key = lower(firstWord(line));
            if (key == "skyparms") {
                // skyParms <aussenbox> <wolkenhoehe> <innenbox>
                //
                // Nur der erste Wert wird gebraucht. `-` heisst: keine
                // Aussenbox. Die Innenbox unterstuetzt JKA nicht (die
                // Engine warnt selbst), und ohne Wolkenschichten ist die
                // Hoehe ohne Wirkung - siehe ShaderInfo::skyBox.
                const std::string box = firstWord(secondWord(line));
                if (!box.empty() && box != "-") {
                    skyBox = box;
                }
                himmelKeinTc = noTC;
                himmelVorStufe = stages.size();   // MR8 Punkt 1: ParseSkyParms laedt die Seiten nach den Stufen davor
                // Die Wolkenhoehe (rc592): `if (!cloudHeight) cloudHeight
                // = 512` - auch bei "-". FEHLT die Zahl, kehrt ParseSkyParms
                // vorher zurueck: dann keine Wolken (Code-Pruefung).
                const std::string hoehe = firstWord(secondWord(secondWord(line)));
                if (hoehe.empty()) {
                    wolkenHoehe = 0.0F;
                } else {
                    wolkenHoehe = readNum(hoehe);
                    if (wolkenHoehe == 0.0F || !std::isfinite(wolkenHoehe)) {
                        wolkenHoehe = 512.0F;
                    }
                }
                continue;
            }
            if (key == "sun" || key == "q3map_sun" || key == "q3map_sunext") {
                // <r> <g> <b> <staerke> <grad> <hoehe>: tr.sunDirection aus den letzten beiden.
                std::string rest = secondWord(line);
                for (int k = 0; k < 4; ++k) { rest = secondWord(rest); }
                const float a = readNum(firstWord(rest)) / 180.0F * 3.14159265358979F;
                const float b = readNum(firstWord(secondWord(rest))) / 180.0F * 3.14159265358979F;
                sonne[0] = std::cos(a) * std::cos(b);
                sonne[1] = std::sin(a) * std::cos(b);
                sonne[2] = std::sin(b);
                hatSonne = true;
                continue;
            }
            if (key == "polygonoffset") {
                polygonOffset = true;
                continue;
            }
            // MR4 Punkt 7: noTC - die Bilder des Shaders werden nicht komprimiert (ParseShader, tr_shader.cpp:2324)
            if (key == "notc") {
                noTC = true;
                continue;
            }
            // MR8 Punkt 1: ParseShader (tr_shader.cpp:2301-2311) - nomipmaps setzt noMipMaps und noPicMip, nopicmip nur noPicMip; die
            // Stufen danach laden ihre Bilder mit mipmap = !noMipMaps, allowPicmip = !noPicMip (ParseStage :1261-1262)
            if (key == "nomipmaps") {
                noMip = true;
                noPicmip = true;
                continue;
            }
            if (key == "nopicmip") {
                noPicmip = true;
                continue;
            }
            // `portal` / `sort portal` (rc593): Spiegel- oder Portalflaeche.
            if (key == "portal" ||
                (key == "sort" && lower(firstWord(secondWord(line))) == "portal")) {
                istPortal = true;
                continue;
            }
            if (key == "cull") {
                const std::string what = lower(firstWord(secondWord(line)));
                if (what == "none" || what == "twosided" || what == "disable") {
                    cull = CullMode::Two;
                } else if (what == "back" || what == "backside" ||
                           what == "backsided") {
                    cull = CullMode::Back;
                }
                // Alles andere laesst die Engine mit einer Warnung stehen -
                // also bleibt es bei der Vorgabe.
                continue;
            }
        }

        if (depth == 0) {
            // Der Name steht allein auf einer Zeile vor der Klammer.
            name = line;
            found.clear();
            numTexMods = 0;
            blend = BlendMode::Opaque;
            cull = CullMode::Front;
            rgbWave = Wave{};
            stageRgb = Wave{};
            alphaWave = Wave{};
            stageAlphaWave = Wave{};
            portalWeite = 0.0F;
            stagePortalWeite = 0.0F;
            istPortal = false;
            rgbVertexImage = false;
            rgbArtImage = RgbGenArt::Keins;
            stageRgbVertex = false;
            stageRgbArt = RgbGenArt::Keins;
            deformWave = Wave{};
            deformSpread = 0.0F;
            deform2 = DeformZusatz{};
            deformAnzahl = 0;
            polygonOffset = false;
            noTC = false;
            bildKeinTc = false;
            himmelKeinTc = false;
            noMip = false;
            noPicmip = false;
            himmelVorStufe = 0;
            inImageStage = false;
            continue;
        }

        // tcMod scroll <s> <t> - die Bewegung DER Stufe, aus der auch das
        // Bild kommt. Kommt sie vor dem map-Befehl, gilt sie trotzdem: in
        // einer Stufe ist die Reihenfolge der Zeilen frei.
        {
            const std::string key = lower(firstWord(line));
            // Gueltig ist das tcMod DER Stufe, aus der das Bild stammt -
            // und in dieser Stufe darf es vor ODER nach dem map-Befehl
            // stehen. Meine erste Fassung nahm es nur VOR dem Bild an, und
            // damit fand sie in 678 Shadern kein einziges: die Lava schreibt
            //     map textures/plasma_mustafar/lava
            //     ...
            //     tcMod scroll 0.04 0.04
            // also genau andersherum.
            // blendFunc der Stufe. Die Kurzformen add/filter/blend stehen
            // in tr_shader.cpp gleichwertig neben den GL_-Namen.
            // alphaFunc: der Bildpunkt wird VERWORFEN, wenn er die
            // Schwelle nicht erreicht. Die Namen stehen in
            // NameToAFunc (tr_shader.cpp:285 ff.).
            //
            // Anders als blendFunc gilt das AUCH fuer eine Stufe, die sonst
            // deckend ist - genau daran ist der schwarze Kasten um den
            // Geonosianer entstanden.
            // --- glow -----------------------------------------------
            //
            // Steht allein auf einer Zeile innerhalb einer Stufe. In der
            // Engine setzt es stage->glow und darueber shader.hasGlow;
            // gezeichnet wird es nicht hier, sondern in einem zweiten
            // Durchgang - siehe ShaderInfo::Stage::glow.
            // tcGen / texgen. Nur `environment` aendert etwas; die
            // uebrigen drei Formen (lightmap, texture/base, vector) liefern
            // entweder genau das, was ohnehin in der .bsp steht, oder sind
            // so selten, dass ein Raten schlechter waere als das Bekannte.
            if ((key == "tcgen" || key == "texgen") && depth >= 2) {
                const std::string art = lower(firstWord(secondWord(line)));
                if (art == "environment") {
                    stageTexGen = TexGen::Environment;
                } else if (art == "lightmap") {
                    stageTexGen = TexGen::Lightmap;   // REST3c: ParseStage TCGEN_LIGHTMAP (tr_shader.cpp:1591-1594 OpenJK)
                } else if (art == "vector") {
                    // rc605: `tcGen vector ( sx sy sz ) ( tx ty tz )` - ParseStage
                    // (code/rd-vanilla/tr_shader.cpp:1611-1617 MD) liest zwei
                    // Vektoren mit ParseVector (Klammern als eigene Token) und
                    // setzt TCGEN_VECTOR. Die Klammern hier einfach als Trenner.
                    std::string rest = trim(secondWord(trim(secondWord(line))));
                    for (char& c : rest) {
                        if (c == '(' || c == ')') { c = ' '; }
                    }
                    float v[6]{0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F};
                    for (float& x : v) {
                        rest = trim(rest);
                        if (rest.empty() || !parseFloat(rest, x)) { break; }
                        rest = secondWord(rest);
                    }
                    std::copy(v, v + 6, stageTcGenVec);
                    stageTexGen = TexGen::Vector;
                }
                continue;
            }
            // --- depthWrite und depthFunc ---------------------------
            //
            // Die Engine LOESCHT die Tiefenmaske fuer jede Stufe mit
            // blendFunc (tr_shader.cpp:1444) - ausser `depthwrite` stand
            // ausdruecklich da. Und dann hat es eine zweite Wirkung: der
            // Shader wird als SS_SEE_THROUGH einsortiert
            // (tr_shader.cpp:3165), also gleich hinter das Deckende. Der
            // Quelltext nennt den Fall beim Namen - "a grill or grate".
            if (key == "depthwrite" && depth >= 2) {
                stageDepthWrite = true;
                continue;
            }
            if (key == "depthfunc" && depth >= 2) {
                const std::string w = lower(firstWord(secondWord(line)));
                if (w == "equal") {
                    stageDepthFunc = DepthFunc::Equal;
                } else if (w == "disable") {
                    stageDepthFunc = DepthFunc::Disable;
                } else {
                    stageDepthFunc = DepthFunc::LEqual;
                }
                continue;
            }
            if (key == "glow" && depth >= 2) {
                stageGlow = true;
                continue;
            }
            // --- surfaceSprites <typ> <breite> <hoehe> <dichte> <fadedist> --
            //
            // ParseSurfaceSprites (tr_shader.cpp:706 MD, gleich in OpenJK):
            // jede ungueltige Angabe bricht mit einer Warnung ab, OHNE die
            // Stufe zu aendern - sie bleibt dann eine gewoehnliche Schicht.
            if (key == "surfacesprites" && depth >= 2) {
                lesSurfaceSprites(secondWord(line), stageSS);
                continue;
            }
            // ss<Name> ... - tr_shader.cpp:1689 MD vergleicht nur die
            // ersten zwei Buchstaben ("NOTE ONLY COMPARING FIRST TWO
            // LETTERS"), ParseSurfaceSpritesOptional:863 den Rest.
            if (depth >= 2 && key.size() >= 2 && key[0] == 's' && key[1] == 's') {
                lesSurfaceSpritesZusatz(key, secondWord(line), stageSS);
                continue;
            }
            if (key == "alphafunc" && depth >= 2) {
                const std::string w = lower(secondWord(line));
                AlphaTest atTest = AlphaTest::None;
                if (w == "gt0") { atTest = AlphaTest::Gt0; }
                else if (w == "lt128") { atTest = AlphaTest::Lt128; }
                else if (w == "ge128") { atTest = AlphaTest::Ge128; }
                else if (w == "ge192") { atTest = AlphaTest::Ge192; }
                if (atTest != AlphaTest::None) {
                    stageAlpha = atTest;
                }
                continue;
            }

            // alphaGen const <wert>: ein FESTER Alphawert fuer die ganze
            // Stufe, unabhaengig vom Bild (RB_CalcAlphaFromConst).
            //
            // Seit rc592 auch wave (pulsend, RB_CalcWaveAlpha), entity
            // (eins: Weltflaechen und Effekte tragen shaderRGBA 255) und
            // oneMinusVertex. Offen bleiben portal und dot - eine falsch
            // geratene Form waere schlimmer als keine.
            if (key == "alphagen" && depth >= 2) {
                const std::string rest = lower(secondWord(line));
                stageAlphaEntity = false;   // rc604: das letzte alphaGen gilt
                // Das LETZTE alphaGen einer Stufe gilt - Reste eines frueheren
                // (Welle, fester Wert) duerfen nicht stehen bleiben.
                stageAlphaWave = Wave{};
                stageAlphaConst = -1.0F;
                if (firstWord(rest) == "const") {
                    // REST8: ParseStage (tr_shader.cpp:1553-1558 OpenJK, :1530-1535 MD9, JK2 :1360-1365): das naechste Wort der
                    // Zeile, constantColor[3] = 255 * atof (double) als byte, AGEN_CONST auch ohne Wort (atof("") = 0)
                    const std::vector<std::string> w = ssWoerter(secondWord(rest));
                    stageAlphaConst = spielKonstantByte(255.0 * std::strtod(w.empty() ? "" : w[0].c_str(), nullptr)) / 255.0F;
                    stageAlphaGen = AlphaGen::Const;
                } else if (lower(firstWord(rest)) == "lightingspecular") {
                    stageAlphaGen = AlphaGen::LightingSpecular;
                } else if (lower(firstWord(rest)) == "vertex") {
                    stageAlphaGen = AlphaGen::Vertex;
                } else if (lower(firstWord(rest)) == "identity") {
                    stageAlphaGen = AlphaGen::Identity;
                } else if (firstWord(rest) == "oneminusvertex") {
                    stageAlphaGen = AlphaGen::OneMinusVertex;
                } else if (firstWord(rest) == "portal") {
                    // ParseStage: ohne Zahl nimmt die Engine 256.
                    const std::string w = firstWord(secondWord(rest));
                    stagePortalWeite = w.empty() ? 256.0F : readNum(w);
                    if (!(stagePortalWeite > 0.0F)) { stagePortalWeite = 256.0F; }
                    stageAlphaGen = AlphaGen::Portal;
                } else if (firstWord(rest) == "entity") {
                    stageAlphaConst = 1.0F;
                    stageAlphaGen = AlphaGen::Const;
                    // rc604: AGEN_ENTITY (ParseStage, tr_shader.cpp OpenJK) liest
                    // backEnd.currentEntity->e.shaderRGBA[3] (RB_CalcAlphaFromEntity,
                    // tr_shade_calc.cpp). Ohne Entity bleibt es die 1 von oben;
                    // ein Effektteilchen setzt die Ansicht auf seinen Alphawert
                    // (effektAlphaEntity, bhed/mapview.h).
                    stageAlphaEntity = true;
                } else if (firstWord(rest) == "wave") {
                    std::string w = secondWord(rest);
                    Wave wv;
                    wv.func = waveFuncFromName(firstWord(w));
                    w = secondWord(w);
                    wv.base = readNum(firstWord(w));
                    w = secondWord(w);
                    wv.amplitude = readNum(firstWord(w));
                    w = secondWord(w);
                    wv.phase = readNum(firstWord(w));
                    w = secondWord(w);
                    wv.frequency = readNum(firstWord(w));
                    if (wv.active()) {
                        stageAlphaWave = wv;
                        // Platzhalter bis zum ersten Bild - batchStateAus
                        // setzt den Wert der Welle ein.
                        stageAlphaConst = std::clamp(wv.base, 0.0F, 1.0F);
                        stageAlphaGen = AlphaGen::Const;
                    } else {
                        stageAlphaGen = AlphaGen::Unsupported;
                    }
                } else if (!firstWord(rest).empty()) {
                    // dot, skyalpha ... - nicht nachgebaut.
                    // Siehe AlphaGen: gemerkt wird es trotzdem, damit die
                    // Stufe weggelassen statt falsch gezeichnet werden kann.
                    stageAlphaGen = AlphaGen::Unsupported;
                }
                continue;
            }
            if (key == "blendfunc" && depth >= 2) {
                const std::string rest = lower(secondWord(line));
                const std::string a = firstWord(rest);
                const std::string bb = lower(secondWord(rest));
                // Die Vorgabe ist DURCHSCHEINEND, nicht deckend.
                //
                // Wer ein blendFunc schreibt, will mischen - welche Art
                // genau, sagen die Faelle darunter. Was keiner davon
                // trifft, ist jedenfalls keine deckende Flaeche, und sie
                // deckend zu zeichnen ist der sichtbarste Fehler.
                //
                // So herum geschrieben, weil clang-tidy die alte Fassung zu
                // Recht als bugprone-branch-clone gemeldet hat: der Zweig
                // fuer "blend" und der Zweig fuer alles Uebrige taten
                // dasselbe. Als Vorgabe steht es nur noch einmal da, und
                // "blend" braucht gar keinen eigenen Zweig mehr.
                // Die Faktoren einzeln merken - damit laesst sich der
                // lange Schwanz seltener Kombinationen rechnen, statt ihn
                // in eine der fuenf Schubladen zu zwingen. Die Kurzformen
                // stehen so in tr_shader.cpp:1391 ff.
                if (a == "add") {
                    stageSrc = BlendFactor::One;
                    stageDst = BlendFactor::One;
                } else if (a == "filter") {
                    stageSrc = BlendFactor::DstColor;
                    stageDst = BlendFactor::Zero;
                } else if (a == "blend") {
                    stageSrc = BlendFactor::SrcAlpha;
                    stageDst = BlendFactor::OneMinusSrcAlpha;
                } else {
                    // Unbekannte Namen: lieber deckend als geraten. Die
                    // Engine meldet an dieser Stelle einen Fehler und nimmt
                    // GL_ONE (tr_shader.cpp:354).
                    stageSrc = faktor(a, BlendFactor::One);
                    stageDst = faktor(bb, BlendFactor::Zero);
                }
                stageBlend = BlendMode::Alpha;
                if (a == "add" || (a == "gl_one" && bb == "gl_one")) {
                    stageBlend = BlendMode::Add;
                } else if (a == "gl_src_alpha" && bb == "gl_one") {
                    // Additiv, aber mit dem Alphakanal gewichtet. Fiel
                    // bisher auf `Alpha` durch und wurde damit daempfend
                    // gezeichnet statt leuchtend - siehe BlendMode.
                    stageBlend = BlendMode::AddAlpha;
                } else if (a == "filter" ||
                           (a == "gl_dst_color" &&
                            (bb.empty() || bb == "gl_zero")) ||
                           (a == "gl_zero" && bb == "gl_src_color")) {
                    stageBlend = BlendMode::Filter;
                } else if (a == "gl_one" && (bb.empty() || bb == "gl_zero")) {
                    // "implicitly assume that a GL_ONE GL_ZERO blend mask
                    // disables blending" - tr_shader.cpp, Zeile 1761.
                    stageBlend = BlendMode::Opaque;
                }
            }

            if (key == "tcmod" && depth >= 2) {
                // --- Die ganze Kette, in der Reihenfolge der Datei -------
                //
                // Bis rc353 wurde nur `scroll` gelesen und in zwei
                // Einzelfelder gelegt. Damit ging die REIHENFOLGE verloren,
                // und die entscheidet: `scroll` dann `scale` staucht den
                // schon verschobenen Wert, `scale` dann `scroll` verschiebt
                // den gestauchten. Beides kommt vor (80- gegen 57-mal).
                //
                // Zu den Zahlen: parseFloat, nicht std::from_chars von Hand.
                //
                // Mein erster Versuch rief from_chars direkt auf - und fand
                // danach KEIN einziges tcMod mehr. Der Grund steht in
                // bhed/num.h: from_chars ueberspringt fuehrende Leerzeichen
                // ausdruecklich NICHT, anders als das std::stof, das vorher
                // hier stand. Die .shader-Dateien sind aber mit Tabulatoren
                // eingerueckt. Die Probe hat es sofort gemeldet.
                //
                // Und keine Ausnahme fuer einen erwarteten Fall: dass hinter
                // `tcMod` Unsinn steht, ist bei fremden Dateien der
                // Normalfall.
                if (stageNumTexMods >= kMaxTexMods) {
                    continue;   // TR_MAX_TEXMODS - mehr nimmt die Engine auch nicht
                }
                const std::string rest = trim(secondWord(line));
                const std::string art = lower(firstWord(rest));
                std::string zahlen = trim(secondWord(rest));
                auto zahl = [&zahlen](float& out) {
                    if (zahlen.empty()) {
                        return false;
                    }
                    const bool ok = parseFloat(zahlen, out);
                    zahlen = trim(secondWord(zahlen));
                    return ok;
                };
                TexMod m;
                bool gut = false;
                if (art == "scroll") {
                    m.kind = TexModKind::Scroll;
                    gut = zahl(m.a[0]) && zahl(m.a[1]);
                } else if (art == "scale") {
                    m.kind = TexModKind::Scale;
                    gut = zahl(m.a[0]) && zahl(m.a[1]);
                } else if (art == "rotate") {
                    m.kind = TexModKind::Rotate;
                    gut = zahl(m.a[0]);
                } else if (art == "transform") {
                    m.kind = TexModKind::Transform;
                    gut = zahl(m.a[0]) && zahl(m.a[1]) && zahl(m.a[2]) &&
                          zahl(m.a[3]) && zahl(m.a[4]) && zahl(m.a[5]);
                } else if (art == "stretch" || art == "turb") {
                    m.kind = (art == "stretch") ? TexModKind::Stretch
                                                : TexModKind::Turb;
                    // stretch traegt eine Wellenform, turb nicht:
                    //
                    //     tcMod stretch <func> <base> <amp> <phase> <freq>
                    //     tcMod turb            <base> <amp> <phase> <freq>
                    //
                    // ParseTexMod (tr_shader.cpp:498) liest bei `turb` KEIN
                    // Funktionswort. Steht dort trotzdem eines, wird es als
                    // Zahl gelesen und ergibt null - das ist das Verhalten
                    // der Engine und wird hier nicht "verbessert".
                    if (m.kind == TexModKind::Stretch) {
                        m.wave.func = waveFuncFromName(lower(firstWord(zahlen)));
                        zahlen = trim(secondWord(zahlen));
                    } else {
                        m.wave.func = WaveFunc::Sin;
                    }
                    gut = zahl(m.wave.base) && zahl(m.wave.amplitude) &&
                          zahl(m.wave.phase) && zahl(m.wave.frequency);
                }
                if (gut) {
                    stageTexMods[stageNumTexMods] = m;
                    ++stageNumTexMods;
                }
            }
        }

        // --- ALLE Stufen ansehen, nicht nur bis zur ersten ---------------
        //
        // Hier stand `if (found.empty())`: sobald ein Bild gefunden war,
        // sah der Leser keine weitere Stufe mehr an.
        //
        // Das erklaert alle Messungen der letzten Runden: ein Shader mit
        // zwei Stufen meldete eine, `table_blue` mit drei meldete zwei -
        // immer die ERSTE, danach Schluss.
        //
        // Und es erklaert das helle Viereck am Holotisch: von
        //
        //     { map $lightmap }
        //     { map table_blue   blendFunc GL_DST_COLOR GL_ZERO }
        //     { map table_blue   blendFunc GL_ONE GL_ONE   glow }
        //
        // kam nie mehr als die erste Stufe an.
        //
        // `found` behaelt weiterhin das ERSTE echte Bild - alles, was heute
        // damit arbeitet, arbeitet unveraendert weiter. Nur schaut der
        // Leser jetzt zu Ende.
        {
            const std::string key = lower(firstWord(line));
            if (key == "map" || key == "clampmap" || key == "diffusemap") {
                const std::string value = secondWord(line);
                // $lightmap und $whiteimage sind keine Dateien.
                // Eine `$lightmap`-Stufe bringt kein Bild mit, belegt aber
                // einen Platz in der Reihenfolge - und die entscheidet
                // beim Uebereinanderlegen.
                if (!value.empty() && value[0] == '$') {
                    stageLightmap = (lower(value) == "$lightmap");
                    stageWeiss = (lower(value) == "$whiteimage");   // rc603 Durchsicht
                    inImageStage = true;
                }
                if (!value.empty() && value[0] != '$') {
                    // clampmap: GL_CLAMP statt GL_REPEAT - siehe tapLevel.
                    stageClamp = (key == "clampmap");
                    if (found.empty()) {
                        found = value;
                        stageHatFound = true;
                    }
                    stageImage = value;
                    inImageStage = true;
                    // Gezaehlt wird HIER, am Bildbefehl selbst.
                    //
                    // Erst stand das Zaehlen am Stufenende - und lieferte
                    // fuer einen Shader mit zwei Stufen eine Eins.
                    // Gepruefte Zahl statt vermuteter: bei `map` und
                    // `animmap` gibt es genau eine Bildstufe, das laesst
                    // sich nicht verzaehlen.
                    ++stufen;
                }
            } else if (key == "videomap") {
                // tr_shader.cpp ParseStage: CIN_PlayCinematic(token, ..., CIN_loop | CIN_silent | CIN_shader)
                stageVideo = secondWord(line);
                inImageStage = !stageVideo.empty();
            } else if (key == "animmap" || key == "clampanimmap" ||
                       key == "oneshotanimmap") {
                // animMap <freq> <bild1> <bild2> ... - das erste Bild nehmen.
                //
                // `clampanimMap` und `oneshotanimMap` sind dieselbe Stufe
                // (OpenJK tr_shader.cpp, ParseStage: ein gemeinsamer
                // Zweig). clampanimMap laedt die Bilder mit GL_CLAMP,
                // oneshotanimMap laesst die Folge einmal laufen und auf dem
                // letzten Bild stehen.
                //
                // Bis rc568 kannte dieser Leser nur `animMap`: die Stufe
                // fiel ganz weg. Der Abgleich ueber alle Shader von JKA und
                // Movie Duels (tests/shaderabgleich.cpp) fand so 72
                // Gluehstufen, die bei uns nicht leuchteten - etwa das
                // Tor in textures/byss/byss_gate_onoff.
                //
                // --- Hier standen drei Fehler, alle vom selben Ursprung ---
                //
                // Dieser Zweig war NICHT wie der von `map` gebaut, und
                // deshalb fehlten ihm drei Dinge:
                //
                // 1. `found` wurde ohne `if (found.empty())` ueberschrieben.
                //    Eine spaetere animMap-Stufe hat damit das Bild des
                //    Shaders geklaut. Bei
                //    textures/asjc_coruscant/rail_1 - Lightmap, dann das
                //    Gelaender, dann eine animMap mit sieben Leuchtbildern -
                //    wurde `image` zu `rail_1_glw1`. Das Gelaender selbst
                //    war weg, uebrig blieb sein Leuchten.
                //
                // 2. `stageImage` wurde nicht gesetzt. Damit hatte die Stufe
                //    kein Bild, kam nie in `stages` an und konnte auch
                //    keine Zusatzstufe werden - die Bildfolge wurde also
                //    nicht nur nicht bewegt, sie fehlte ganz.
                //
                // 3. `stageHatFound` wurde nicht gesetzt. Mischart, Alpha
                //    und `glow` dieser Stufe kamen deshalb nie bei den
                //    Einzelfeldern an, auch wenn sie die erste war.
                //
                // Und seit rc355 werden ALLE Bilder behalten, nicht nur das
                // erste - sonst steht die Folge still.
                //
                // Gemessen: 186 Shader der neun pk3 benutzen animMap.
                std::string rest = trim(secondWord(line));
                const std::string freq = firstWord(rest);
                rest = trim(secondWord(rest));
                std::vector<std::string> bilder;
                while (!rest.empty()) {
                    const std::string b = firstWord(rest);
                    if (b.empty()) {
                        break;
                    }
                    bilder.push_back(b);
                    const std::string weiter = trim(secondWord(rest));
                    if (weiter == rest) {
                        break;   // kein Fortschritt - lieber abbrechen
                    }
                    rest = weiter;
                }
                if (!bilder.empty()) {
                    if (found.empty()) {
                        found = bilder[0];
                        stageHatFound = true;
                    }
                    stageImage = bilder[0];
                    stageAnim = bilder;
                    stageAnimFreq = readNum(freq);
                    stageAnimOneShot = (key == "oneshotanimmap");
                    stageClamp = (key == "clampanimmap");
                    ++stufen;
                    inImageStage = true;
                }
            }
        }
    }
}

namespace {

// COM_Compress (q_shared.cpp:205-297 MD9, :212-279 OpenJK): Kommentare weg, Leerraum zu einem Zeichen, Zeilenwechsel
// zu einem "\n", Anfuehrungszeichen unveraendert.
std::string comCompress(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    bool zeile = false;
    bool leer = false;
    std::size_t i = 0;
    const std::size_t n = in.size();
    while (i < n) {
        const char c = in[i];
        if (c == '/' && i + 1 < n && in[i + 1] == '/') {
            while (i < n && in[i] != '\n') { ++i; }
        } else if (c == '/' && i + 1 < n && in[i + 1] == '*') {
            while (i < n && (in[i] != '*' || i + 1 >= n || in[i + 1] != '/')) { ++i; }
            if (i < n) { i += 2; }
        } else if (c == '\n' || c == '\r') {
            zeile = true;
            ++i;
        } else if (c == ' ' || c == '\t') {
            leer = true;
            ++i;
        } else {
            if (zeile) {
                out += '\n';
                zeile = false;
                leer = false;
            }
            if (leer) {
                out += ' ';
                leer = false;
            }
            if (c == '"') {
                out += c;
                ++i;
                while (i < n && in[i] != '"') { out += in[i++]; }
                if (i < n) { out += in[i++]; }
            } else {
                out += c;
                ++i;
            }
        }
    }
    return out;
}

// COM_ParseExt(&p, qtrue) (q_shared.cpp:299-405 MD9): das naechste Wort ab p; p danach dahinter, npos am Ende.
// anfang: wo das Wort beginnt. MAX_TOKEN_CHARS (1024) kuerzt das Wort.
struct Wort {
    std::string text;
    std::size_t anfang = std::string::npos;
};
Wort comParse(const std::string& t, std::size_t& p) {
    Wort w;
    const std::size_t n = t.size();
    if (p == std::string::npos) { return w; }
    for (;;) {
        while (p < n && static_cast<unsigned char>(t[p]) <= ' ') { ++p; }   // SkipWhitespace (auch das Ende: 0)
        if (p >= n) {
            p = std::string::npos;
            return w;
        }
        if (t[p] == '/' && p + 1 < n && t[p + 1] == '/') {
            while (p < n && t[p] != '\n') { ++p; }
        } else if (t[p] == '/' && p + 1 < n && t[p + 1] == '*') {
            p += 2;
            while (p < n && (t[p] != '*' || p + 1 >= n || t[p + 1] != '/')) { ++p; }
            if (p < n) { p += 2; }
        } else {
            break;
        }
    }
    constexpr std::size_t kMaxToken = 1024;
    w.anfang = p;
    if (t[p] == '"') {
        ++p;
        while (p < n && t[p] != '"') {
            if (w.text.size() < kMaxToken - 1) { w.text += t[p]; }
            ++p;
        }
        if (p < n) { ++p; }
        return w;
    }
    while (p < n && static_cast<unsigned char>(t[p]) > ' ') {
        if (w.text.size() < kMaxToken - 1) { w.text += t[p]; }
        ++p;
    }
    return w;
}

// SkipBracedSection (q_shared.cpp:510-534 MD9): nach einem schon gelesenen "{" bis zur passenden "}"
void skipBraced(const std::string& t, std::size_t& p, const std::string& gelesen) {
    int tiefe = !gelesen.empty() && gelesen[0] == '{' ? 1 : 0;
    do {
        const Wort w = comParse(t, p);
        if (w.text.size() == 1) {   // token[1] == 0
            if (w.text[0] == '{') { ++tiefe; }
            else if (w.text[0] == '}') { --tiefe; }
        }
    } while (tiefe != 0 && p != std::string::npos);
}

}  // namespace

std::string shaderEintragText(const std::string& name, std::string_view block) {
    std::string e = name;
    e += '\n';
    // jede Klammer, die ein eigenes Wort ist (ausserhalb von Anfuehrungszeichen), auf eine eigene Zeile
    bool zitat = false;
    for (std::size_t i = 0; i < block.size(); ++i) {
        const char c = block[i];
        if (c == '"') { zitat = !zitat; }
        const bool allein = !zitat && (c == '{' || c == '}') && (i == 0 || static_cast<unsigned char>(block[i - 1]) <= ' ') &&
                            (i + 1 >= block.size() || static_cast<unsigned char>(block[i + 1]) <= ' ');
        if (allein) {
            e += '\n';
            e += c;
            e += '\n';
        } else {
            e += c;
        }
    }
    e += '\n';
    return e;
}

std::size_t maxShaderDateien(int spiel) noexcept {
    return spiel == kRegelwerkMovieDuels ? 8192 : spiel == kRegelwerkJediOutcast ? 1024 : 4096;
}

ShaderTextWieSpiel shaderTextWieSpiel(const std::vector<std::string>& texte, int spiel) {
    const bool jk2 = spiel == kRegelwerkJediOutcast;
    std::string ganz;
    std::size_t summe = 0;
    for (const std::string& t : texte) { summe += t.size() + 1; }
    ganz.reserve(summe);
    for (auto it = texte.rbegin(); it != texte.rend(); ++it) {
        const std::size_t null = it->find('\0');   // strcat
        if (jk2) { ganz += '\n'; }
        ganz.append(*it, 0, null == std::string::npos ? it->size() : null);
        if (!jk2) { ganz += '\n'; }
    }
    if (!jk2) { ganz = comCompress(ganz); }
    // SetupShaderEntryPtrs
    ShaderTextWieSpiel aus;
    std::set<std::string> gesehen;
    std::size_t p = 0;
    for (;;) {
        const Wort w = comParse(ganz, p);
        if (w.text.empty()) { break; }   // auch "" (leere Anfuehrungszeichen) beendet die Suche wie im Spiel
        if (w.text[0] == '{') {
            skipBraced(ganz, p, w.text);
            if (p == std::string::npos) { break; }
            continue;
        }
        std::string name = w.text;
        for (char& c : name) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        const std::size_t nachName = p;
        if (p != std::string::npos) {   // SkipRestOfLine
            const std::size_t e = ganz.find('\n', p);
            p = e == std::string::npos ? ganz.size() : e + 1;
        }
        if (!gesehen.insert(name).second) {
            ++aus.verdeckt;
            if (p == std::string::npos || p >= ganz.size()) { break; }
            continue;
        }
        ++aus.namen;
        // ParseShader ab dem Namen: das erste Wort muss mit "{" beginnen, sonst ist der Shader fehlerhaft (defaultShader) -
        // die Vorschau legt dann keinen Eintrag an
        std::size_t q = nachName;
        const Wort auf = comParse(ganz, q);
        if (!auf.text.empty() && auf.text[0] == '{') {
            skipBraced(ganz, q, auf.text);
            const std::size_t ende = q == std::string::npos ? ganz.size() : q;
            aus.eintraege.push_back(shaderEintragText(name, std::string_view(ganz).substr(auf.anfang, ende - auf.anfang)));
        }
        if (p == std::string::npos || p >= ganz.size()) { break; }
    }
    return aus;
}

ShaderTextWieSpiel shaderTextAusOrdnern(const std::vector<GamePath>& ordner, int spiel, bool dirVorPak) {
    std::vector<std::string> liste = fsListFiles(ordner, "shaders", ".shader", dirVorPak);
    if (liste.size() > maxShaderDateien(spiel)) { liste.resize(maxShaderDateien(spiel)); }
    std::vector<std::string> texte(liste.size());
    for (std::size_t i = 0; i < liste.size(); ++i) {
        // FS_ReadFile("shaders/<name>"): dieselbe Suche wie jede Datei (fehlt sie, bricht das Spiel mit ERR_DROP ab - eine
        // gelistete Datei fehlt nie)
        (void)liesWieSpiel(ordner, "shaders/" + liste[i], dirVorPak, texte[i]);
    }
    return shaderTextWieSpiel(texte, spiel);
}

SkriptOhneBild skriptStufenZaehlen(const std::string& eintrag, std::string& name) {
    // Zeilen wie parseShaderScript (shaderEintragText stellt jede Klammer, die ein eigenes Wort ist, auf eine eigene Zeile)
    SkriptOhneBild z;
    name.clear();
    int tiefe = 0;
    bool lightmapHier = false;
    std::size_t at = 0;
    while (at < eintrag.size()) {
        std::size_t eol = eintrag.find('\n', at);
        if (eol == std::string::npos) { eol = eintrag.size(); }
        std::string zeile = trim(eintrag.substr(at, eol - at));
        at = eol + 1;
        const std::size_t slash = zeile.find("//");
        if (slash != std::string::npos) { zeile = trim(zeile.substr(0, slash)); }
        if (zeile.empty()) { continue; }
        if (zeile == "{") {
            ++tiefe;
            if (tiefe == 2) { lightmapHier = false; }
            continue;
        }
        if (zeile == "}") {
            if (tiefe == 2) {
                ++z.stufen;
                if (lightmapHier) { ++z.lightmapStufen; }
            }
            tiefe = std::max(0, tiefe - 1);
            continue;
        }
        if (tiefe == 0 && name.empty()) {
            name = lower(zeile);
            continue;
        }
        if (tiefe == 2) {
            const std::string w = lower(firstWord(zeile));
            if ((w == "map" || w == "clampmap") && lower(secondWord(zeile)) == "$lightmap") { lightmapHier = true; }
        }
    }
    return z;
}

GlNebelFarbe glNebelFarbe(BlendFactor quelle, BlendFactor ziel, bool lightmap, bool glanzlicht, std::size_t stufe,
                          bool naechsteLightmap) noexcept {
    using B = BlendFactor;
    const bool ohne = quelle == B::One && ziel == B::Zero;   // keine Mischbits (ParseStage)
    // tr_shader.cpp:3184-3229 OpenJK, in derselben Reihenfolge
    if (quelle == B::One && ziel == B::One) { return GlNebelFarbe::Schwarz; }
    if (quelle == B::SrcAlpha && ziel == B::One && glanzlicht && stufe > 0) { return GlNebelFarbe::Schwarz; }
    if (quelle == B::Zero && ziel == B::Zero) { return GlNebelFarbe::Weiss; }
    // (GLS_SRCBLEND_ONE | GLS_DSTBLEND_ZERO) -> weiss: kommt aus einem Skript nie vor (ParseStage macht daraus keine Mischung)
    if (ohne && stufe > 0) { return GlNebelFarbe::Weiss; }
    if (ohne && lightmap && naechsteLightmap) { return GlNebelFarbe::Weiss; }   // "multiple light map blending"
    if (quelle == B::DstColor && ziel == B::Zero && lightmap) { return GlNebelFarbe::Weiss; }
    if (quelle == B::DstColor && ziel == B::Zero) { return GlNebelFarbe::Schwarz; }
    if (quelle == B::One && ziel == B::OneMinusSrcColor) { return GlNebelFarbe::Schwarz; }
    return GlNebelFarbe::Nebel;
}

NebelAnpassung nebelAnpassung(BlendFactor quelle, BlendFactor ziel, bool ersteGemischt) noexcept {
    using B = BlendFactor;
    if (!ersteGemischt || (quelle == B::One && ziel == B::Zero)) { return NebelAnpassung::Keine; }
    if ((quelle == B::One && ziel == B::One) || (quelle == B::Zero && ziel == B::OneMinusSrcColor)) { return NebelAnpassung::Rgb; }
    if (quelle == B::SrcAlpha && ziel == B::OneMinusSrcAlpha) { return NebelAnpassung::Alpha; }
    if (quelle == B::One && ziel == B::OneMinusSrcAlpha) { return NebelAnpassung::Rgba; }
    return NebelAnpassung::Keine;
}

StufenNebel stufenNebel(const ShaderInfo& info, std::size_t nr) noexcept {
    StufenNebel aus;
    const std::vector<ShaderInfo::Stage>& st = info.stages;
    if (nr >= st.size()) { return aus; }
    const auto farbe = [&st](std::size_t i) {
        const ShaderInfo::Stage& s = st[i];
        return glNebelFarbe(s.srcFactor, s.dstFactor, s.lightmap, s.alphaGen == AlphaGen::LightingSpecular, i, i + 1 < st.size() && st[i + 1].lightmap);
    };
    aus.glNebel = farbe(nr);
    bool geaendert = false;
    for (std::size_t i = 0; i <= nr; ++i) {
        if (!st[i].glow || st[i].ss.aktiv()) { continue; }
        const GlNebelFarbe f = farbe(i);
        if (f != GlNebelFarbe::Nebel) {
            aus.glNebelGlueh = f;
            geaendert = true;
        } else if (geaendert) {
            aus.glNebelGlueh = GlNebelFarbe::Nebel;
            geaendert = false;
        }
    }
    const bool ersteGemischt = !(st[0].srcFactor == BlendFactor::One && st[0].dstFactor == BlendFactor::Zero);
    aus.anpassung = nebelAnpassung(st[nr].srcFactor, st[nr].dstFactor, ersteGemischt);
    return aus;
}

void parseShaderTextWieSpiel(const ShaderTextWieSpiel& t, ShaderMap& out, NebelMap* nebel, SkriptOhneBildMap* ohneBild) {
    for (const std::string& e : t.eintraege) {
        const std::size_t vorher = out.size();
        parseShaderScript(e, out);
        if (nebel != nullptr) { parseFogParms(e, *nebel); }
        if (ohneBild != nullptr && out.size() == vorher) {
            // NEBEL2 Punkt A: der Eintrag gilt im Spiel, parseShaderScript hat ihn aber nicht abgelegt (kein Bild)
            std::string name;
            const SkriptOhneBild z = skriptStufenZaehlen(e, name);
            if (!name.empty() && out.find(name) == out.end()) { (*ohneBild)[name] = z; }
        }
    }
}

std::vector<std::string> textureCandidates(const std::string& name) {
    // MERGE2: die Dateien, die R_LoadImage fuer einen Namen der Reihe nach versucht (rd-common/tr_image_load.cpp:106-140
    // OpenJK, MD9 :678-716 gleich; R_FindImageFile ruft es mit dem Namen des Shaders bzw. der Stufe): die genannte Endung
    // zuerst, aber nur, wenn es fuer sie einen Leser gibt (FindImageLoader mit Q_stricmp), danach die Leser in der Folge von
    // R_ImageLoader_Init (jpg, png, tga, :90-98) ohne den schon versuchten, je am Namen ohne Endung (COM_GetExtension und
    // COM_StripExtension, q_shared.cpp:53-77: der letzte Punkt hinter dem letzten '/'). Vorher kam jede Endung zuerst und
    // zusaetzlich ".jpeg" - beides laedt das Spiel nicht.
    // FIX6 P54: Jedi Outcast 1.04 (jk2sp.exe) laedt nach seiner eigenen Quelle (Raven, codeJK2/renderer/tr_image.cpp
    // R_LoadImage, im OpenJK-Verlauf a09d4827) nur "name ohne Endung".jpg und danach .tga - kein png, die genannte Endung
    // nicht zuerst; COM_StripExtension (codeJK2/game/q_shared.cpp:43) schneidet am ERSTEN Punkt ab, auch in einem
    // Ordnernamen, COM_DefaultExtension haengt danach immer an. OpenJKs JK2-Ziel (rd-vanilla) haette die Folge oben.
    if (regelwerkJediOutcast()) {
        const std::string vorPunkt = name.substr(0, name.find('.'));
        return {vorPunkt + ".jpg", vorPunkt + ".tga"};
    }
    static constexpr const char* kLeser[3] = {"jpg", "png", "tga"};
    const std::size_t dot = name.find_last_of('.');
    const std::size_t slash = name.find_last_of('/');
    const bool hasExt = dot != std::string::npos && (slash == std::string::npos || dot > slash);
    std::string ext = hasExt ? name.substr(dot + 1) : std::string();
    for (char& ch : ext) { ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch))); }
    const std::string base = hasExt ? name.substr(0, dot) : name;
    std::size_t versucht = 3;
    for (std::size_t i = 0; i < 3; ++i) {
        if (ext == kLeser[i]) { versucht = i; }
    }
    std::vector<std::string> out;
    if (versucht < 3) { out.push_back(name); }
    for (std::size_t i = 0; i < 3; ++i) {
        if (i != versucht) { out.push_back(base + "." + kLeser[i]); }
    }
    return out;
}

}  // namespace bhed
