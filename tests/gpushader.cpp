// Probe fuer die Shadererzeugung.
//
// Was sie kann und was nicht
// --------------------------
// Sie kann NICHT pruefen, ob das HLSL uebersetzt - dafuer braucht es
// Direct3D, und das gibt es auf diesem Rechner nicht. Ein Tippfehler im
// Shader faellt erst auf shanks Rechner auf.
//
// Sie kann pruefen, ob jedes gesetzte Merkmal auch im Quelltext landet, und
// ob es OHNE das Merkmal wirklich fehlt. Das ist genau die Fehlerklasse, die
// in diesem Projekt am haeufigsten war:
//
//   rc383  deformVertexes wurde nur in den Basiseintrag kopiert
//   rc385  der Alphatest lief ohne die Bedingung
//   rc386  splitMap wurde geschrieben, aber nie gelesen
//
// Alle drei: ein Merkmal, das an einer von zwei Stellen fehlte.

#include "bhed/gpushader.h"
#include "bhed/gpustate.h"
#include "bhed/shaderscript.h"

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <cstdio>
#include <string>

using namespace bhed::gpu;

namespace {

int fehler = 0;

void erwarte(const char* was, bool ok) {
    std::printf("  %-4s  %s\n", ok ? "ok" : "FEHL", was);
    if (!ok) {
        ++fehler;
    }
}

bool enthaelt(const std::string& s, const char* teil) {
    return s.find(teil) != std::string::npos;
}

// Ein Merkmal ist richtig verdrahtet, wenn sein Kennzeichen MIT dem Bit
// auftaucht und OHNE das Bit fehlt. Nur die eine Haelfte zu pruefen reicht
// nicht - ein Shader, der alles immer enthaelt, bestuende sie.
void beideRichtungen(const char* name, std::uint32_t bit, const char* kennung,
                     bool imVertex) {
    const std::string mit = imVertex ? vertexShaderHlsl(bit, 1)
                                     : pixelShaderHlsl(bit);
    const std::string ohne = imVertex ? vertexShaderHlsl(kNichts, 0)
                                      : pixelShaderHlsl(kNichts);
    char z[160];
    std::snprintf(z, sizeof(z), "%s steht drin, wenn das Bit gesetzt ist", name);
    erwarte(z, enthaelt(mit, kennung));
    std::snprintf(z, sizeof(z), "%s fehlt, wenn es nicht gesetzt ist", name);
    erwarte(z, !enthaelt(ohne, kennung));
}

}  // namespace

int main() {
    std::printf("gpushader\n");

    // rc608 Teil 7: tess.normal wird nicht normiert, der Nebel ist das Bild *fog. REST3d: die Normale dreht nur der erste
    // Knochen der Ecke (G2_SkinSurface, tr_ghoul2.cpp:3799-3803 MD9), nicht die gewichtete Summe.
    erwarte("Figur: Normale behaelt ihre Laenge", figurVertexShaderHlsl(kNichts).find("nw / nl * length(nrm)") != std::string::npos);
    erwarte("Figur: Normale nur vom ersten Knochen (G2_SkinSurface)",
            figurVertexShaderHlsl(kNichts).find("int b0 = (int)(ein.bones[0] + 0.5) * 3;") != std::string::npos &&
                figurVertexShaderHlsl(kNichts).find("nrm += n * w;") == std::string::npos);
    // NEBEL613: das Bild steht in nebelBildHlsl (auch fuer das Echtzeit-Licht des Karten-Editors), der Nebel-Pixel-Shader liest es
    erwarte("Nebel: 256 x 32 linear gefiltert, je Texel R_FogFactor", nebelBildHlsl().find("st * float2(256.0, 32.0) - 0.5") != std::string::npos &&
                                                                         nebelBildHlsl().find("floor(255.0 * sqrt(floor(s * 255.0) / 255.0)) / 255.0") != std::string::npos &&
                                                                         nebelPixelShaderHlsl().find(nebelBildHlsl()) != std::string::npos &&
                                                                         nebelPixelShaderHlsl().find("nebelBild(ein.st)") != std::string::npos);

    // --- Jedes Merkmal, in beide Richtungen ------------------------------
    // FIX5: alle deformVertexes ueber verformeEcke (RB_DeformTessGeometry je Ecke, Tafeln des Spiels)
    beideRichtungen("deformVertexes", kDeform, "welt = verformeEcke(welt, nrm, ein.uv,", true);
    // REST3: autosprite/autosprite2 rechnet die CPU (verformeTess) - der Vertex-Shader reicht die Ecke durch.
    erwarte("autosprite/autosprite2: der Vertex-Shader ist der ohne Merkmal",
            vertexShaderHlsl(kAutosprite, 0) == vertexShaderHlsl(kNichts, 0));
    beideRichtungen("tcGen environment", kTexGenEnv, "nrm.x * d - 0.5 * v.x", true);
    // rc592: die uebrigen deformVertexes-Formen (RB_DeformTessGeometry).
    beideRichtungen("deformVertexes bulge", kBulge, "welt = verformeEcke(welt, nrm, ein.uv,", true);
    beideRichtungen("deformVertexes move", kDeformMove, "welt = verformeEcke(welt, nrm, ein.uv,", true);
    beideRichtungen("deformVertexes normal", kDeformNormal, "welt = verformeEcke(welt, nrm, ein.uv,", true);
    // Wolkenschicht (R_InitSkyTexCoords): Kuppel mit Radius 4096.
    beideRichtungen("Wolkenschicht", kWolke, "float h = gWolkenHoehe;", false);
    // rc608 Teil 7: Stufe 0 und halber Texel am Rand, sonst eine Haarlinie an der Kante zweier Himmelsseiten.
    beideRichtungen("Himmelswuerfel", kSky, "gHimmel.SampleLevel(gSampler, float3(huv, face), 0.0)", false);
    beideRichtungen("alphaGen portal", kAlphaPortal, "/ max(gPortalWeite", true);
    beideRichtungen("Spiegelbild", kSpiegelBild, "float4 c = float4(gPortal.Load(", false);
    // NICHT auf "gTcM0" pruefen: der Name steht ohnehin in der
    // Erklaerung des Konstantenpuffers, also auch ohne das Bit. Den Aufruf
    // der Kette gibt es nur im erzeugten Block (FIX4 P33).
    beideRichtungen("tcMod", kTexMod, "precise float2 r = aus.uv;", true);
    beideRichtungen("rgbGen const", kRgbConst, "aus.farbe.rgb = gRgb.rgb", true);
    // Seit rc440 ERSETZT auch die Welle die Eckenfarbe - dieselbe Zeile wie
    // rgbGen const, denn beide meinen dasselbe (mapview.cpp:1818).
    beideRichtungen("rgbGen wave", kRgbWave, "aus.farbe.rgb = gRgb.rgb", true);
    beideRichtungen("Lightmap (Vertex)", kLightmap, "aus.uvLm = ein.uvLm", true);
    beideRichtungen("alphaFunc", kAlphaTest, "clip(", false);
    beideRichtungen("Lightmap (Pixel)", kLightmap, "gLightmap.Sample", false);
    // Ohne Lightmap traegt die Eckenfarbe das Licht - und braucht denselben
    // Helligkeitsfaktor. Genau der fehlte, und die Lava kam schwarz heraus.
    erwarte("ohne Lightmap wird die Eckenfarbe aufgehellt",
            enthaelt(pixelShaderHlsl(kNichts), "c.rgb * gHelligkeit"));
    erwarte("mit Lightmap NICHT doppelt",
            !enthaelt(pixelShaderHlsl(kLightmap), "c.rgb * gHelligkeit"));
    // `kSpecular` erzeugt seit rc443 KEINEN Quelltext mehr.
    //
    // Die Zeile lautete `c.a = saturate(c.a * gRgb.a);` - und `gRgb.a` ist
    // eins, solange kein `alphaGen const` dasteht. Bei `lightingSpecular`
    // steht nie eines da (alphaGen hat einen Wert, nicht zwei), also war die
    // Zeile immer wirkungslos. Sie sah nur so aus, als waere das Glanzlicht
    // gerechnet.
    //
    // Der Rasterer rechnet es ebenfalls nicht (AlphaGen::Unsupported). Das
    // Bit bleibt - es haelt fest, dass diese Flaeche ein Glanzlicht WILL -
    // aber es taeuscht keine Rechnung mehr vor.
    erwarte("lightingSpecular erzeugt keinen Quelltext",
            pixelShaderHlsl(kSpecular) == pixelShaderHlsl(kNichts));
    beideRichtungen("Himmel", kSky, "gHimmel.Sample", false);

    // --- Der Figuren-Shader ----------------------------------------------
    //
    // Er ist ein eigener Shader, kein Merkmal des Karten-Shaders: andere
    // Eingabe, und die Verformung passiert VOR der Projektion.
    {
        const std::string f = figurVertexShaderHlsl(kNichts);
        erwarte("Figuren-Shader kennt die Knochen",
                enthaelt(f, "gKnochen["));
        erwarte("und die Gewichte", enthaelt(f, "BLENDWEIGHT"));
        erwarte("und die Knochennummern", enthaelt(f, "BLENDINDICES"));
        erwarte("er dreht die Normale OHNE Verschiebung",
                enthaelt(f, "dot(gKnochen[b0 + 0].xyz, ein.normal)"));
        erwarte("und nimmt fuer den Ort die vierte Spalte MIT",
                enthaelt(f, "dot(r0.xyz, ein.pos) + r0.w"));
        erwarte("die Stellung der Figur kommt danach",
                enthaelt(f, "mul(gFigurWelt"));
        erwarte("und zuletzt die Kamera", enthaelt(f, "mul(gViewProj"));
        // 128 Knochen x 3 Zeilen - passt zu kMaxKnochen in gpuskin.h.
        erwarte("der Knochenpuffer fasst 384 Zeilen",
                enthaelt(f, "gKnochen[384]"));
        erwarte("auch die Figurmatrix wird ZEILENweise gelesen",
                enthaelt(f, "row_major float4x4 gFigurWelt"));

        // Der Karten-Shader darf davon NICHTS enthalten - sonst schleppte
        // jeder Kartenstapel einen ungenutzten Knochenzweig mit.
        const std::string k = vertexShaderHlsl(kNichts, 0);
        erwarte("der Karten-Shader kennt keine Knochen",
                !enthaelt(k, "gKnochen"));
    }

    // --- Die Gluehdurchgaenge ---------------------------------------------
    {
        const std::string v = vollbildVertexShaderHlsl();
        erwarte("das Vollbild-Dreieck braucht keinen Puffer",
                enthaelt(v, "SV_VertexID"));
        // Ein Dreieck, kein Viereck: keine Naht in der Mitte, ein
        // Zeichenaufruf weniger.
        // ": POSITION" mit Doppelpunkt - SV_POSITION enthaelt das Wort
        // ebenfalls, und danach zu suchen prueft nichts.
        erwarte("und kommt ohne Eingabelayout aus",
                !enthaelt(v, ": POSITION") && !enthaelt(v, "NORMAL"));

        // Ueberlauf wie im Rasterer: alle Kanaele durch den groessten, nicht
        // einzeln abschneiden (sonst wird Orange bei 2,0x zu Gelb).
        erwarte("der Pixelshader rechnet Ueberlauf proportional herunter",
                enthaelt(pixelShaderHlsl(kNichts), "c.rgb /= spitze"));

        const std::string b = glowBlurPixelShaderHlsl();
        erwarte("der Weichzeichner hat den Vier-Punkt-Kern",
                enthaelt(b, "sy += 2") && enthaelt(b, "sx += 2"));
        erwarte("und rechnet mit dem Gewicht", enthaelt(b, "gGewicht"));
        erwarte("und mit dem wachsenden Abstand", enthaelt(b, "gAbstand"));

        const std::string k = glowCompositePixelShaderHlsl();
        // soft: g + s*(1-g), hart: g + s - woertlich aus glow.cpp:255.
        erwarte("das Auflegen kennt beide Formeln",
                enthaelt(k, "(g + s * (1.0 - g))") && enthaelt(k, "(g + s)"));
        erwarte("und den Schalter dafuer", enthaelt(k, "gWeich"));
        erwarte("es liest die Szene UND das Gluehen",
                enthaelt(k, "gGlow.Sample") && enthaelt(k, "gSzene.Sample"));
    }

    // --- Der Konstantenblock steht in BEIDEN Shadern ---------------------
    //
    // Reihenfolge und Groesse muessen zum Puffer im Backend passen. Zwei
    // Fassungen davon waeren ein verschobenes Bild, das man lange sucht.
    {
        const std::string v = vertexShaderHlsl(kNichts, 0);
        const std::string p = pixelShaderHlsl(kNichts);
        erwarte("Vertex kennt gViewProj", enthaelt(v, "gViewProj"));
        // Ohne row_major liest Direct3D die Matrix spaltenweise, also
        // transponiert - siehe die Notiz im Shader.
        erwarte("und liest sie ZEILENweise",
                enthaelt(v, "row_major float4x4 gViewProj"));
        erwarte("beide kennen gZeit",
                enthaelt(v, "gZeit") && enthaelt(p, "gZeit"));
        // Die Kameraachsen brauchen beide Shader nicht - aber der
        // Konstantenblock ist EINER, also stehen sie in beiden.
        erwarte("beide kennen gVorn",
                enthaelt(v, "gVorn") && enthaelt(p, "gVorn"));
        erwarte("beide kennen gFokus",
                enthaelt(v, "gFokus") && enthaelt(p, "gFokus"));
        erwarte("beide kennen gHelligkeit",
                enthaelt(v, "gHelligkeit") && enthaelt(p, "gHelligkeit"));
        erwarte("und gGrundlicht",
                enthaelt(v, "gGrundlicht") && enthaelt(p, "gGrundlicht"));
        erwarte("beide kennen gAlphaSchwelle",
                enthaelt(v, "gAlphaSchwelle") && enthaelt(p, "gAlphaSchwelle"));
    }

    // --- Ohne Lightmap wird uvLm trotzdem gesetzt ------------------------
    //
    // Sonst steht dort Muell, und je nach Grafikkarte sieht man es oder
    // nicht - der schlimmste Fall: es faellt auf einem Rechner auf und auf
    // dem anderen nicht.
    {
        const std::string v = vertexShaderHlsl(kNichts, 0);
        erwarte("uvLm wird auch ohne Lightmap gesetzt",
                enthaelt(v, "aus.uvLm = float2(0.0, 0.0)"));
    }

    // --- Die tcMod-Kette je Schritt (FIX4 P33) ------------------------------
    //
    // Bis rc442 eine Schleife ueber acht Schritte ohne transform, von rc443
    // bis FIX3 EINE zusammengerechnete Abbildung (rd-rend2). Seit FIX4 P33
    // vier feste Schritte (TR_MAX_TEXMODS) wie rd-vanilla, jeder mit seiner
    // Art - keine Schleife. FIX5 Tempo: nur so viele Schritte, wie die Stufe
    // hat (numTexMods im Shadernamen), und turb nur mit kTurb.
    {
        for (int n : {0, 1, 3, 8}) {
            const std::string v = vertexShaderHlsl(kTexMod, n);
            erwarte("keine tcMod-Schleife",
                    !enthaelt(v, "gTexMod[i]") && !enthaelt(v, "for (int i"));
        }
        const auto zahl = [](const std::string& v, const char* was) {
            int k = 0;
            for (std::size_t p = v.find(was); p != std::string::npos; p = v.find(was, p + 1)) { ++k; }
            return k;
        };
        erwarte("ein Schritt: einmal tcSchritt im Rumpf", zahl(vertexShaderHlsl(kTexMod, 1), "        r = tcSchritt(r, gTcArt.") == 1);
        erwarte("vier Schritte: viermal, der letzte mit gTcM3",
                zahl(vertexShaderHlsl(kTexMod, 4), "        r = tcSchritt(r, gTcArt.") == 4 &&
                    enthaelt(vertexShaderHlsl(kTexMod, 4), "r = tcSchritt(r, gTcArt.w, gTcM3, gTcO23.zw, ort, false);"));
        erwarte("mehr als TR_MAX_TEXMODS: vier", zahl(vertexShaderHlsl(kTexMod, 8), "        r = tcSchritt(r, gTcArt.") == 4);
        erwarte("turb nur mit kTurb",
                enthaelt(vertexShaderHlsl(kTexMod | kTurb, 2), "r = tcSchritt(r, gTcArt.y, gTcM1, gTcO01.zw, ort, true);") &&
                    !enthaelt(vertexShaderHlsl(kTexMod, 2), "ort, true);"));
        erwarte("kTurb aendert den Namen", shaderName(kTexMod, 1) != shaderName(kTexMod | kTurb, 1));
    }
    // REST6: jedes Merkmal, das den Quelltext aendert, aendert den Namen - holeShader legt die uebersetzten Shader nach Namen ab, ein
    // gemeinsamer Name hiess: der zuerst uebersetzte galt fuer beide (die Lightmap-Stufen mit tcGen lightmap zeichneten dann ohne ihre Lightmap).
    {
        const std::uint32_t f = kRgbConst | kRohEcke | kAlphaKonst;
        erwarte("kTexGenLm aendert den Quelltext und den Namen",
                vertexShaderHlsl(f | kTexGenLm, 0) != vertexShaderHlsl(f, 0) && shaderName(f | kTexGenLm, 0) != shaderName(f, 0));
        erwarte("kLightmapBild aendert den Quelltext und den Namen",
                pixelShaderHlsl(f | kLightmapBild) != pixelShaderHlsl(f) && shaderName(f | kLightmapBild, 0) != shaderName(f, 0) &&
                    shaderName(f | kLightmapBild, 0) != shaderName(f | kTexGenLm, 0));
        // REST7: die weitere $lightmap-Stufe nimmt das Alpha der Lightmap - extern (R_FindLightmap -> R_FindImageFile) so, wie es im
        // Bild steht (duel_exegol lm_0000.tga, im Mittel 24 von 255), aus der .bsp 255 (R_LoadLightmaps). Bis REST7 stand 1,0 fest da.
        erwarte("kLightmapBild: das Alpha kommt aus der Lightmap",
                enthaelt(pixelShaderHlsl(f | kLightmapBild), "float4 c = gLightmap.Sample(gLmAbtaster, ein.uv);"));
        // alle Merkmale ausser kGlow (aendert nur den Durchgang): verschiedener Quelltext -> verschiedener Name
        int gleich = 0;
        for (int b = 0; b < 32; ++b) {
            const std::uint32_t bit = 1U << static_cast<unsigned>(b);
            if (bit == kGlow) { continue; }
            const bool quelle = vertexShaderHlsl(bit, 0) != vertexShaderHlsl(kNichts, 0) || pixelShaderHlsl(bit) != pixelShaderHlsl(kNichts);
            if (quelle && shaderName(bit, 0) == shaderName(kNichts, 0)) { ++gleich; }
        }
        erwarte("kein quelltextwirksames Merkmal ohne Kuerzel", gleich == 0);
    }

    // --- Gleiche Bits, gleicher Quelltext --------------------------------
    //
    // Sonst kann das Backend Shader nicht wiederverwenden, und aus 24
    // Zustaenden wuerden 421 Uebersetzungen.
    {
        const std::uint32_t f = kLightmap | kTexMod | kAlphaTest;
        erwarte("gleiche Bits erzeugen denselben Quelltext",
                vertexShaderHlsl(f, 2) == vertexShaderHlsl(f, 2));
        erwarte("andere Bits erzeugen anderen Quelltext",
                vertexShaderHlsl(f, 2) != vertexShaderHlsl(f | kDeform, 2));
    }

    // --- Eckenfarbe und Lightmap schliessen einander AUS ------------------
    //
    // Der Rasterer nimmt entweder die Eckenfarbe oder die Lightmap
    // (mapview.cpp, `if (byVertex) ... else if (lm != nullptr)`), niemals
    // beides. Der Shader tat beides und war dadurch auf
    // lightmapbeleuchteten Flaechen um den Faktor 5 zu dunkel - an
    // md_am_sith.bsp nachgemessen: mittlere Eckenhelligkeit 46 von 255.
    {
        const std::string mitLm = pixelShaderHlsl(kLightmap);
        const std::string ohneLm = pixelShaderHlsl(kNichts);

        erwarte("mit Lightmap wird die Eckenfarbe NICHT auf rgb gerechnet",
                mitLm.find("ein.farbe.rgb") == std::string::npos);
        erwarte("mit Lightmap bleibt der Eckenalpha erhalten",
                mitLm.find("c.a *= ein.farbe.a;") != std::string::npos);
        erwarte("mit Lightmap wird die Lightmap aufgerechnet",
                mitLm.find("c.rgb *= lm;") != std::string::npos);

        // Seit rc443 in zwei Zeilen: die Farbe immer, der Alphawert nur
        // wenn alphaGen ihn zulaesst.
        erwarte("ohne Lightmap traegt die Eckenfarbe das Licht",
                ohneLm.find("c.rgb *= ein.farbe.rgb;") != std::string::npos);
        erwarte("und ihr Alphawert gilt ohne alphaGen ebenfalls",
                ohneLm.find("c.a *= ein.farbe.a;") != std::string::npos);
        erwarte("ohne Lightmap gibt es keine Lightmap-Abtastung",
                ohneLm.find("gLightmap.Sample") == std::string::npos);
    }

    // --- Rohe Eckenfarbe: kein Helligkeitsfaktor -------------------------
    //
    // Eine Effektfarbe kommt fertig aus dem rgb-Block der .efx. Der
    // Rasterer setzt dort den Faktor eins (`kVertexBoost = p.rohEcke
    // ? 1.0F : opt.brightness`); der GPU-Weg kannte den Unterschied nicht
    // und war bei shanks 2,0x doppelt so hell.
    {
        const std::string roh = pixelShaderHlsl(kRohEcke);
        const std::string normal = pixelShaderHlsl(kNichts);
        // Auf die VERWENDUNG pruefen, nicht auf das Wort: gHelligkeit
        // steht ohnehin in der Erklaerung des Konstantenpuffers. Die erste
        // Fassung dieser Probe suchte nach dem Wort und schlug fehl - zu
        // Recht.
        erwarte("rohe Eckenfarbe bekommt keinen Helligkeitsfaktor",
                roh.find("c.rgb * gHelligkeit") == std::string::npos);
        erwarte("gebackenes Licht in den Ecken schon",
                normal.find("c.rgb * gHelligkeit") != std::string::npos);
        erwarte("die Eckenfarbe wird in beiden Faellen benutzt",
                roh.find("c.rgb *= ein.farbe.rgb;") != std::string::npos &&
                normal.find("c.rgb *= ein.farbe.rgb;") != std::string::npos);
        erwarte("rohe Ecke hat einen EIGENEN Shadernamen",
                shaderName(kRohEcke, 0) != shaderName(kNichts, 0));
    }

    // --- rgbGen ERSETZT die Eckenfarbe, es multipliziert sie nicht -------
    //
    // Der Rasterer (mapview.cpp:1818): "rgbGen wave ERSETZT die
    // Vertexfarbe, sie multipliziert sie nicht." Der Shader hatte fuer die
    // Welle `*=` und fuer const `=`. An der Lava von md_am_sith gemessen:
    // Eckenhelligkeit 0,40, Welle 0,8 - der GPU-Weg rechnete 0,32 statt 0,8.
    {
        // Die rgbGen-Zeilen stehen im VERTEX-Shader.
        const std::string welle = vertexShaderHlsl(kRgbWave, 0);
        const std::string konst = vertexShaderHlsl(kRgbConst, 0);
        const std::string beides = vertexShaderHlsl(kRgbWave | kRgbConst, 0);
        const std::string ohne = vertexShaderHlsl(kNichts, 0);

        erwarte("rgbGen wave ersetzt",
                welle.find("aus.farbe.rgb = gRgb.rgb;") != std::string::npos);
        erwarte("rgbGen wave multipliziert NICHT",
                welle.find("aus.farbe.rgb *= gRgb.rgb;") == std::string::npos);
        erwarte("rgbGen const ersetzt",
                konst.find("aus.farbe.rgb = gRgb.rgb;") != std::string::npos);
        erwarte("ohne beides bleibt die Eckenfarbe unberuehrt",
                ohne.find("gRgb.rgb;") == std::string::npos);

        // Stehen beide, darf die Zeile nur EINMAL dastehen - sonst
        // ueberschriebe sie sich selbst, und bei einer kuenftigen Aenderung
        // liefe eine der beiden Fassungen davon.
        std::size_t n = 0;
        for (std::size_t i = beides.find("aus.farbe.rgb = gRgb.rgb;");
             i != std::string::npos;
             i = beides.find("aus.farbe.rgb = gRgb.rgb;", i + 1)) {
            ++n;
        }
        erwarte("bei beiden Bits steht die Zeile genau einmal", n == 1);
    }

    // --- Die Welle aus der Tafel des Spiels (FIX5) ------------------------
    //
    // Bis FIX5 kuerzte der Shader die Phase mit frac() und nahm sin(t * 2 pi) der Grafikkarte - fuer jede Form ein Sinus.
    // RB_CalcDeformVertexes nimmt WAVEVALUE: der Index Q_ftol((phase + off + floatTime * freq) * 1024) & 1023 in float, der Wert
    // aus der Tafel der Form (an der Lavaflaeche von md_am_sith mit einem Argument um 630 so grob wie im Spiel). Bitgleich geprueft
    // in tests/defgpu.cpp; hier nur, dass der Text diesen Weg nimmt.
    {
        const std::string d = vertexShaderHlsl(kDeform, 0);
        erwarte("deformVertexes: Index wie Q_ftol & 1023, Wert aus der Tafel",
                d.find("precise float x = (p + w.w) * 1024.0;") != std::string::npos &&
                    d.find("funcTafel(art, funcIndex(x))") != std::string::npos);
        erwarte("und kein sin der Grafikkarte mehr",
                d.find("sin(t * 6.2831853)") == std::string::npos && d.find("frac(gDeform[2]") == std::string::npos);

        // turb: FIX4 P33 der Index wie (int)(double) & FUNCTABLE_MASK (turbIndex), der Wert aus der Tafel des Spiels
        const std::string t = vertexShaderHlsl(kTexMod, 1);
        erwarte("tcMod turb: Index & 1023 aus der Tafel",
                t.find("turbVersatz(ort, m.x, m.y)") != std::string::npos && t.find("& 1023") != std::string::npos &&
                    t.find("kSinTafel[turbIndex(ort.x, q)]") != std::string::npos);
    }

    // --- alphaGen: was VOR dem Alphakanal der Textur steht ---------------
    {
        const std::string konst = pixelShaderHlsl(kAlphaKonst);
        const std::string eins = pixelShaderHlsl(kAlphaEins);
        const std::string vorgabe = pixelShaderHlsl(kNichts);

        erwarte("alphaGen const nimmt den festen Wert",
                konst.find("c.a *= gRgb.a;") != std::string::npos);
        erwarte("alphaGen const nimmt NICHT den Eckenwert",
                konst.find("c.a *= ein.farbe.a;") == std::string::npos);
        erwarte("alphaGen identity laesst den Eckenwert weg",
                eins.find("c.a *= ein.farbe.a;") == std::string::npos &&
                eins.find("c.a *= gRgb.a;") == std::string::npos);
        erwarte("ohne alphaGen gilt der Eckenwert",
                vorgabe.find("c.a *= ein.farbe.a;") != std::string::npos);
        // Die drei Faelle muessen sich unterscheiden - sonst waere einer
        // wirkungslos, so wie kSpecular es war.
        erwarte("die drei Faelle erzeugen drei verschiedene Shader",
                konst != eins && eins != vorgabe && konst != vorgabe);
        erwarte("und drei verschiedene Namen",
                shaderName(kAlphaKonst, 0) != shaderName(kAlphaEins, 0) &&
                shaderName(kAlphaKonst, 0) != shaderName(kNichts, 0));
    }

    // --- Die Figur wird beleuchtet ---------------------------------------
    //
    // Der Figurenshader drehte die Normale ueber die Knochen und warf sie
    // dann weg: `aus.farbe = float4(1, 1, 1, 1)`. Figuren waren damit
    // voellig flach - Textur mal Helligkeit, ohne Schattierung. Die
    // Battledroids in md_am_sith sahen deshalb wie schwarze Silhouetten aus
    // und mit Gluehen wie weisse.
    //
    // Die Formel muss die des Rasterers sein (mapview.cpp:3362):
    //     shade = 0.22 + 0.78 * |dot(normale, licht)|
    {
        const std::string f = figurVertexShaderHlsl(kNichts);
        // Auf die ZUWEISUNG pruefen, nicht auf die Zeichenkette: der
        // alte Ausdruck steht noch im Kommentar darueber, und ein Pruefer,
        // der Prosa mitzaehlt, prueft nichts. Genau daran ist
        // lint_merkmalsbits.py zweimal gescheitert.
        erwarte("die Figur wird nicht mehr pauschal weiss",
                f.find("    aus.farbe = float4(1, 1, 1, 1);") ==
                    std::string::npos);
        // rc602: weiss NUR fuer eine Leuchtstufe (gLichtRichtung.w = 2,
        // identityLighting), sonst Licht wie bisher.
        // rc603 Durchsicht: Glanz und Chrom der Figurstufen mit Q_rsqrt wie
        // RB_CalcSpecularAlpha / VectorNormalizeFast (q_math.c:375 MD), nicht
        // mit der genauen Laenge.
        erwarte("Figurstufen: 1/|viewer| ueber Q_rsqrt (0x5f3759df, eine Newton-Stufe)",
                f.find("float il = qRsqrt(dot(zumAuge, zumAuge));") != std::string::npos &&
                    f.find("0x5f3759df - (asint(zahl) >> 1)") != std::string::npos &&
                    f.find("length(zumAuge)") == std::string::npos);
        erwarte("Leuchtstufe der Figur: weiss nur mit gLichtRichtung.w > 1.5",
                f.find("if (gLichtRichtung.w > 1.5) {") != std::string::npos &&
                    f.find("} else if (gLichtRichtung.w > 0.5) {") != std::string::npos);
        erwarte("die gedrehte Normale wird benutzt - in die Welt gedreht",
                f.find("float3 nw = mul((float3x3)gFigurWelt, nrm);") != std::string::npos);
        erwarte("eine Normale der Laenge null gibt kein NaN",
                f.find("float3 n = (nl > 1e-6) ? nw / nl * length(nrm) : float3(0, 0, 0);") != std::string::npos);
        erwarte("mit Lichtgitter: Umgebung + max(0, n.l) * gerichtet",
                f.find("gLichtUmgebung.rgb + ein * gLichtGerichtet.rgb") != std::string::npos &&
                    f.find("float ein = max(0.0, dot(nLicht, gLichtRichtung.xyz));") != std::string::npos);
        // PTFIX3 P27: die Normale ungekuerzt (skalierte Achsen wie R_SetupEntityLighting), der Glanz einer skalierten Figur im
        // Raum des Modells (RB_CalcSpecularAlpha mit A^T l und dem Augpunkt aus R_RotateForEntity)
        erwarte("P27: gerichtetes Licht mit der ungekuerzten Weltnormale (skalierte Achsen)",
                f.find("float3 nLicht = nw;") != std::string::npos);
        erwarte("P27: Glanz einer skalierten Figur im Raum des Modells",
                f.find("float3 rE = nE * (2.0 * dot(nE, lE)) - lE;") != std::string::npos &&
                    f.find("float3 viewerE = eL - mE;") != std::string::npos);
        // MERGE2: die Umgebungs-Abbildung einer skalierten Figur ebenso im Raum des Modells (RB_CalcEnvironmentTexCoords mit
        // tess.normal und backEnd.ori.viewOrigin)
        erwarte("MERGE2: tcGen environment einer skalierten Figur im Raum des Modells",
                f.find("aus.uv = float2(nE.x * dM - 0.5 * vM.x, nE.y * dM - 0.5 * vM.y);") != std::string::npos);
        erwarte("ohne Lichtgitter die alte Formel",
                f.find("0.22 + 0.78 * abs(dot(n, licht))") !=
                    std::string::npos);
        // Der Betrag ist Absicht: eine Figur, die sich dreht, soll nicht
        // zur Haelfte schwarz werden.
        erwarte("mit BETRAG, nicht mit saturate",
                f.find("abs(dot(n, licht))") != std::string::npos);
    }

    // --- Der Pixelshader der Figuren hellt NICHT auf ---------------------
    //
    // Der Rasterer rechnet fuer eine Figur `Textur x shade`
    // (mapview.cpp:3382), ohne `opt.brightness`. Der Pixelshader mit
    // `kNichts` multipliziert mit `gHelligkeit` - bei 2,0 wird damit alles
    // ueber shade 0,5 auf Weiss geklemmt, und die Beleuchtung aus rc454
    // war unsichtbar.
    //
    // `kRohEcke` ist genau die Aussage "diese Eckenfarbe ist fertig".
    // NEBEL3 Punkt 2: der Figuren-Shader mit Nebel traegt die Glieder des Nebels wie der Pixelshader, der ohne bleibt ohne
    {
        const std::string ohne = figurVertexShaderHlsl(kNichts);
        const std::string mit = figurVertexShaderHlsl(kGlNebel | kNebelEcke);
        erwarte("Figuren-Shader ohne Nebel: keine Nebelglieder", ohne.find("nebelZ") == std::string::npos && ohne.find("nebelMod") == std::string::npos);
        erwarte("Figuren-Shader mit Nebel: nebelZ und nebelMod vor SV_ClipDistance0",
                mit.find("    float  nebelZ   : TEXCOORD2;\n    float2 nebelMod : TEXCOORD3;\n    float  clip   : SV_ClipDistance0;") != std::string::npos);
        erwarte("Figuren-Shader mit Nebel: die Rechnung steht vor dem Ende", mit.find("aus.nebelZ = aus.pos.w;") != std::string::npos &&
                                                                               mit.find("nebelFaktor(nebelStV(w4.xyz))") != std::string::npos);
        erwarte("Figuren-Shader mit Nebel: sonst derselbe Text", mit.size() > ohne.size() && mit.find("cbuffer JeNebel") != std::string::npos);
    }
    {
        const std::string figur = pixelShaderHlsl(kRohEcke);
        erwarte("mit kRohEcke wird die Eckenfarbe nicht aufgehellt",
                figur.find("c.rgb * gHelligkeit") == std::string::npos);
        erwarte("die Eckenfarbe wird aber benutzt",
                figur.find("c.rgb *= ein.farbe.rgb;") != std::string::npos);
    }

    // --- Der Name ist eindeutig und stabil -------------------------------
    {
        const std::uint32_t f = kLightmap | kAlphaTest;
        erwarte("Name ist stabil", shaderName(f, 1) == shaderName(f, 1));
        erwarte("Name enthaelt die Kuerzel",
                shaderName(f, 0) == std::string("fx_lm_at"));
        erwarte("Name unterscheidet die tcMod-Zahl",
                shaderName(kTexMod, 1) != shaderName(kTexMod, 2));
        erwarte("verschiedene Bits, verschiedene Namen",
                shaderName(kDeform, 0) != shaderName(kAutosprite, 0));
    }

    // r_gammaShaders von Movie Duels: 64 Stufen, GL_LINEAR, ohne Halbtexel-Ausgleich.
    const auto bytes = [](float b) { return bhed::gpu::spielGammaWert(b / 255.0F) * 255.0F; };
    erwarte("spielGammaWert 0", bytes(0.0F) == 0.0F);
    erwarte("spielGammaWert 255", bytes(255.0F) == 255.0F);
    erwarte("spielGammaWert 3 wird 1", std::fabs(bytes(3.0F) - 1.0F) < 0.5F);
    erwarte("spielGammaWert 5 wird 3", std::fabs(bytes(5.0F) - 3.0F) < 0.5F);
    erwarte("spielGammaWert 13 wird 11", std::fabs(bytes(13.0F) - 11.0F) < 0.5F);
    erwarte("spielGammaWert 128 bleibt", std::fabs(bytes(128.0F) - 128.0F) < 1.0F);
    // NEBEL3 Punkt 1: die Tabelle gegen die Quelle von Movie Duels 9 - R_SetGammaCorrectionLUT (tr_image.cpp:1534-1578, r_gamma 1,
    // tr.overbright 0): gamma_corrected[i] = (int)(i / 63 * 255 + 0.5); gelesen mit GL_LINEAR, GL_CLAMP_TO_EDGE aus 64 Texeln
    // (Texel i bei (i + 0,5) / 64). Jedes Byte des Bildpuffers.
    {
        float groesste = 0.0F;
        for (int v = 0; v < 256; ++v) {
            const double u = std::min(63.0, std::max(0.0, static_cast<double>(v) / 255.0 * 64.0 - 0.5));
            const int i = static_cast<int>(std::floor(u));
            const int j = std::min(i + 1, 63);
            const int ti = static_cast<int>(static_cast<float>(i) / 63.0F * 255.0F + 0.5F);
            const int tj = static_cast<int>(static_cast<float>(j) / 63.0F * 255.0F + 0.5F);
            const double soll = ti + (tj - ti) * (u - i);
            groesste = std::max(groesste, std::fabs(bytes(static_cast<float>(v)) - static_cast<float>(soll)));
        }
        erwarte("spielGammaWert: alle 256 Bytes wie R_SetGammaCorrectionLUT mit GL_LINEAR", groesste < 0.01F);
    }
    // ... und EINE Rechnung in beiden Durchgaengen: Vorschau/Spielbild (Abtaster) und Echtzeit-Licht (Load)
    {
        const std::string a = bhed::gpu::spielGammaPixelShaderHlsl();
        const std::string b = bhed::gpu::spielGammaLadenPixelShaderHlsl();
        const std::string rechnung = "float3 u = clamp(c.rgb * 64.0 - 0.5, 0.0, 63.0);";
        const std::size_t pa = a.find(rechnung);
        const std::size_t pb = b.find(rechnung);
        erwarte("Spielgamma: beide Shader enthalten die Tabelle", pa != std::string::npos && pb != std::string::npos);
        erwarte("Spielgamma: dieselbe Rechnung in beiden Shadern", pa != std::string::npos && pb != std::string::npos && a.substr(pa) == b.substr(pb));
        erwarte("Spielgamma Echtzeit-Licht: laedt je Bildpunkt, ohne Abtaster",
                b.find("gBild.Load(int3(pos.xy, 0))") != std::string::npos && b.find("SamplerState") == std::string::npos);
        erwarte("Spielgamma Vorschau: tastet ab wie bisher", a.find("gBild.Sample(gAbtaster, ein.uv)") != std::string::npos);
    }

    // REST8: rgbGen const / alphaGen const als byte wie ParseStage (stage->constantColor, tr_local.h:388 OpenJK, :376 MD9, JK2 :367):
    // 255 * Wert, zur Null hin abgeschnitten, das untere Byte der Ganzzahl; rgbGen const nur mit "(" (ParseVector, sonst schwarz),
    // alphaGen const auch ohne Wert (atof("") = 0)
    {
        using bhed::AlphaGen;
        using bhed::ShaderInfo;
        const auto stufe = [](const char* zeilen) {
            bhed::ShaderMap m;
            bhed::parseShaderScript(std::string("textures/rest8/x\n{\n{\nmap x\n") + zeilen + "}\n}\n", m);
            const auto it = m.find("textures/rest8/x");
            return it == m.end() || it->second.stages.empty() ? ShaderInfo::Stage{} : it->second.stages[0];
        };
        const auto byteGleich = [](float ist, int byte) { return ist == static_cast<float>(byte) / 255.0F; };
        const ShaderInfo::Stage a = stufe("rgbGen const ( 0.125 0.5 0.752941 )\nalphaGen const 0.125\n");
        erwarte("rgbGen const ( 0.125 0.5 0.752941 ): 31, 127, 191 von 255",
                byteGleich(a.rgbConst[0], 31) && byteGleich(a.rgbConst[1], 127) && byteGleich(a.rgbConst[2], 191));
        erwarte("alphaGen const 0.125: 31 von 255", byteGleich(a.alphaConst, 31) && a.alphaGen == AlphaGen::Const);
        const ShaderInfo::Stage b = stufe("rgbGen const ( 2 -0.5 1 )\n");
        erwarte("rgbGen const ( 2 -0.5 1 ): 510 -> 254, -127 -> 129, 255",
                byteGleich(b.rgbConst[0], 254) && byteGleich(b.rgbConst[1], 129) && byteGleich(b.rgbConst[2], 255));
        const ShaderInfo::Stage c = stufe("rgbGen const 0.5 0.5 0.5\nalphaGen const\n");
        erwarte("rgbGen const ohne \"(\": schwarz (ParseVector); alphaGen const ohne Wert: 0",
                byteGleich(c.rgbConst[0], 0) && byteGleich(c.rgbConst[1], 0) && byteGleich(c.rgbConst[2], 0) && byteGleich(c.alphaConst, 0) &&
                    c.alphaGen == AlphaGen::Const);
        const ShaderInfo::Stage d = stufe("rgbGen const ( 0.25 )\n");
        erwarte("rgbGen const ( 0.25 ): 63, atof(\")\") = 0, dann fehlt ein Wort",
                byteGleich(d.rgbConst[0], 63) && byteGleich(d.rgbConst[1], 0) && byteGleich(d.rgbConst[2], 0));
    }

    if (fehler != 0) {
        std::printf("FEHLGESCHLAGEN (%d)\n", fehler);
        return 1;
    }
    std::printf("alle Gegenproben bestanden (0 Fehlschlaege)\n");
    return 0;
}
