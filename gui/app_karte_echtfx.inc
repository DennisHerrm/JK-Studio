// app_karte_echtfx.inc - Karten-Editor Stufe 9d: fx_runner in der Echtzeit-Ansicht (eigene
// Funktion, nicht in NetRadiant-Custom). Eingebunden in app_karte_cam.cpp (braucht dessen
// Bildlager).
//
// Was gezeichnet wird, kommt aus dem Effektsystem der Zwischensequenz-Vorschau (bhed/efxdraw.h:
// Zeitplanung, Bahnen und Kurven aus efxed, gegen FxScheduler/FxPrimitives gebaut) - hier nur die
// fx_runner der Karte als EffectInstance nach den Regeln von g_fx.cpp (wie loadMapEffects der
// Vorschau): fxFile -> "effects/<Name ohne Endung>.efx"; Richtung zum target, sonst "angle", sonst
// nach oben (SP_fx_runner: -90 0 0); delay = Wiederholabstand (Vorgabe 200 ms), random streut ihn
// (Mitte); der erste Durchgang 600 ms nach dem Start; STARTOFF (1) und ONESHOT (2) warten auf ein
// use und laufen hier nicht. Die Shader der Effekte wie die Engine sie registriert
// (RE_RegisterShader): mit Skript die erste Stufe (blendFunc, sonst deckend), ohne Skript der
// implizite 2D-Shader (Alpha, ohne Tiefentest). cullrange wie PlayEffect (FxScheduler.cpp:1174): ein
// Primitiv entsteht nicht, wenn der Effekt weiter als cullrange vom Auge entfernt startet (hier mit dem
// Auge des Bilds). Ausserhalb des Bilds wird ein Laeufer nicht gerechnet, wenn eine sichere Huelle
// seines Effekts (Ursprung, Geschwindigkeit, Beschleunigung und Schwerkraft ueber die laengste
// Lebensdauer, Groesse) ganz neben dem Sichtkegel liegt - das Bild bleibt gleich. Grenze: der Editor
// hat keine .bsp - Teilchen mit usePhysics prallen nicht ab (efx::sim spurt ohne Geometrie).
// Decals: CG_ImpactMark schneidet das Quadrat mit R_MarkFragments auf die Flaechen der Welt - hier
// die Brushes, Patches und misc_model der Karte, mit dem Baum und den Verweisen seiner Blaetter, wie
// q3map2 sie in die .bsp schreibt (markenWeltBauen). Der Bau rechnet wie q3map2 bei grossen Karten
// Sekunden - er laeuft im Hintergrund, sobald Decals gebraucht werden und die Geometrie eine
// Viertelsekunde ruht; bis er fertig ist, gilt die letzte Welt. Wie im Spiel liegen die Decals im
// Markenspeicher (CG_ImpactMark -> CG_AllocMark, CG_AddMarks blendet und wirft ab, bhed/efxdraw.h
// markenBild); jedes Bild des Editors ist ein Clientbild.
//
//   Copyright (C) 2026 BehavEd-Remake contributors. GPL v2 (LICENSE).

namespace {

struct EchtFx {
    std::size_t stand = static_cast<std::size_t>(-1);
    std::map<std::string, std::unique_ptr<efx::Effect>> effekte;   // Pfad -> Effekt (feste Adressen)
    std::set<std::string> fehlt;                                    // nicht lesbar (nicht jedes Bild neu suchen)
    EffectShaderSlots plaetze;                                      // Shadername (klein) -> Platz 1..
    std::vector<std::string> namen{""};                             // Platz -> Shadername
    std::vector<EffectInstance> laeufer;
    // cullrange: je Effekt und Maske der weggelassenen Primitive eine Kopie ohne sie (feste Adressen)
    std::map<std::pair<const efx::Effect*, std::uint64_t>, std::unique_ptr<efx::Effect>> ohne;
    std::map<const efx::Effect*, float> huellen;   // fxHuelle je Effekt
    std::unique_ptr<SpurWelt> marken;              // die Flaechen fuer die Decals (nullptr: noch keine)
    std::size_t markenStand = static_cast<std::size_t>(-1);   // der Stand der Geometrie, fuer den marken gilt
    SpurSpeicher speicher;                         // cg_markPolys: die angelegten Decals
    int markenBis = 0;                             // bis zu dieser Zeit liegen die Decals im Speicher
    // reste2 Punkt 4: der Bau im Hintergrund
    struct MarkenErgebnis {
        SpurWelt welt;
        karte::MarkenWeltBericht bericht;
    };
    std::future<MarkenErgebnis> markenAuftrag;
    std::shared_ptr<std::atomic<bool>> markenAbbrechen;
    std::size_t markenAuftragStand = static_cast<std::size_t>(-1);
    std::string markenBsp = "-meta";   // der -bsp-Befehl, fuer den die Welt gilt oder gerade entsteht
    std::chrono::steady_clock::time_point standSeit = std::chrono::steady_clock::now();   // seit wann die Geometrie ruht
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    EchtFx() = default;
    EchtFx(const EchtFx&) = delete;
    EchtFx& operator=(const EchtFx&) = delete;
    ~EchtFx() {
        if (markenAbbrechen) { *markenAbbrechen = true; }
        if (markenAuftrag.valid()) { markenAuftrag.wait(); }
    }
};
EchtFx g_fx;
double g_effektZeitFest = -1.0;   // ECHTFX (Selbsttest): die Zeit der Effekte festhalten, < 0: die Uhr

// ECHTFX (Selbsttest): Pruefsumme dessen, was das Netz zeichnet - FNV-1a ueber jede gezeichnete Ecke in Zeichenreihenfolge (Ort, st,
// Farbe) mit dem Zustand ihres Stapels (Shader, depthHack, setShaderTime). Wie die Ecken auf Stapel verteilt sind, zaehlt nicht:
// zwei Stapel gleichen Zustands hintereinander zeichnen dasselbe wie einer.
std::uint64_t netzPruefsumme(const BspMesh& netz) {
    std::uint64_t h = 1469598103934665603ULL;
    const auto dazu = [&h](const void* p, std::size_t n) {
        const auto* b = static_cast<const unsigned char*>(p);
        for (std::size_t i = 0; i < n; ++i) {
            h ^= b[i];
            h *= 1099511628211ULL;
        }
    };
    for (const BspMesh::Batch& b : netz.batches) {
        for (std::uint32_t i = b.firstIndex; i < b.firstIndex + b.numIndexes && i < netz.indexes.size(); ++i) {
            const std::uint32_t ix = netz.indexes[i];
            if (ix >= netz.verts.size()) { continue; }
            const BspVertex& v = netz.verts[ix];
            dazu(v.xyz, sizeof(v.xyz));
            dazu(v.st, sizeof(v.st));
            dazu(v.colour, sizeof(v.colour));
            dazu(&b.shader, sizeof(b.shader));
            dazu(&b.depthScale, sizeof(b.depthScale));
            dazu(&b.shaderTime, sizeof(b.shaderTime));
        }
    }
    return h;
}

// reste2 Punkt 4: die Welt fuer die Decals pflegen. Ein fertiger Bau gilt, wenn er nicht abgebrochen
// wurde; ein Bau fuer einen alten Stand wird abgebrochen; ein neuer beginnt, wenn die Geometrie eine
// Viertelsekunde ruht (die Abschrift der Karte im Hauptfaden, die Rechnung im Hintergrund).
void markenPflegen(Editor& ed, std::size_t geoStand) {
    // Wie die Karte gebaut wird: der zuletzt gebaute Eintrag des Build-Menues, sonst der erste
    // (Build_runRecentExecutedBuild), dort der BSP-Schritt mit seinen Schaltern (-meta, -np, -maxarea,
    // -patchmeta, -nofog); ohne einen die Vorgabe von NRC (-meta).
    std::string bsp = "-meta";
    const std::vector<karte::BauEintrag>& eintraege = ed.bauProjekt.eintraege;
    if (!eintraege.empty()) {
        const long long i = ed.bauZuletzt;
        const karte::BauEintrag& e = eintraege[i >= 0 && i < static_cast<long long>(eintraege.size()) ? static_cast<std::size_t>(i) : 0U];
        for (const std::string& b : e.befehle) {
            if (karte::bauStufeAusBefehl(b) == karte::BauStufe::Bsp) {
                bsp = b;
                break;
            }
        }
    }
    if (g_fx.markenAuftrag.valid()) {
        if (g_fx.markenAuftragStand != geoStand || g_fx.markenBsp != bsp) { *g_fx.markenAbbrechen = true; }
        if (g_fx.markenAuftrag.wait_for(std::chrono::seconds(0)) != std::future_status::ready) { return; }
        EchtFx::MarkenErgebnis r = g_fx.markenAuftrag.get();
        if (!g_fx.markenAbbrechen->load()) {
            g_fx.marken = std::make_unique<SpurWelt>(std::move(r.welt));
            g_fx.speicher = SpurSpeicher{};   // die alten Marken lagen auf der alten Geometrie
            g_fx.markenStand = g_fx.markenAuftragStand;
            ed.echtLicht.markenPinsel = static_cast<std::size_t>(r.bericht.pinsel);
            ed.echtLicht.markenFlaechen = g_fx.marken->flaechen.size();
        }
    }
    if ((g_fx.markenStand == geoStand && g_fx.markenBsp == bsp) || std::chrono::steady_clock::now() - g_fx.standSeit < std::chrono::milliseconds(250)) { return; }
    const auto& sp = ed.karteSpiel ? ed.karteSpiel : ed.spiel;
    const auto info = [&sp](const std::string& shader) { return karte::q3ShaderInfoAus(sp ? sp->inventar.shaderFinden(shader) : nullptr); };
    auto ein = std::make_shared<karte::MarkenEingabe>(karte::markenEingabe(ed.karte, info, !(sp && sp->spiel == kRegelwerkJediOutcast)));
    karte::markenSchalterAusBefehl(bsp, *ein);
    g_fx.markenBsp = bsp;
    auto abbrechen = std::make_shared<std::atomic<bool>>(false);
    g_fx.markenAbbrechen = abbrechen;
    g_fx.markenAuftragStand = geoStand;
    g_fx.markenAuftrag = std::async(std::launch::async, [ein, abbrechen] {
        EchtFx::MarkenErgebnis r;
        r.welt = karte::markenWeltBauen(*ein, &r.bericht, abbrechen.get());
        return r;
    });
}

// Eine sichere Huelle eines Effekts um seinen Ursprung (Einheiten); < 0: nicht abschaetzbar (Folgeeffekte,
// Modelle, Blitze, Licht - dann wird er immer gerechnet)
float fxHuelle(const efx::Effect& eff) {
    const auto laenge = [](const efx::Vec3Range& r) {
        float l = 0;
        for (const efx::Vec3& v : {r.min, r.max}) { l = std::max(l, std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])); }
        return l;
    };
    const auto betrag = [](const efx::Range& r) { return std::max(std::fabs(r.min), std::fabs(r.max)); };
    float huelle = 0;
    for (const efx::Primitive& pr : eff.primitives) {
        // Klang, Licht und Wackeln zeichnet die Echtzeit-Ansicht nicht
        if (pr.type == efx::PrimitiveType::Sound || pr.type == efx::PrimitiveType::Light || pr.type == efx::PrimitiveType::CameraShake) { continue; }
        const bool zeichnet = pr.type == efx::PrimitiveType::Particle || pr.type == efx::PrimitiveType::OrientedParticle ||
                              pr.type == efx::PrimitiveType::Tail || pr.type == efx::PrimitiveType::Line || pr.type == efx::PrimitiveType::Decal ||
                              pr.type == efx::PrimitiveType::Electricity || pr.type == efx::PrimitiveType::Cylinder;
        if (!zeichnet || !pr.impactFx.empty() || !pr.deathFx.empty() || !pr.emitFx.empty() || !pr.playFx.empty()) { return -1.0F; }
        const float t = betrag(pr.life) / 1000.0F;
        const float a = laenge(pr.acceleration) + std::fabs(betrag(pr.gravity));
        const float groesse = std::max({betrag(pr.size.start), betrag(pr.size.end), betrag(pr.size2.start), betrag(pr.size2.end)});
        const float r = laenge(pr.origin) + laenge(pr.origin2) + betrag(pr.radius) + betrag(pr.height) + laenge(pr.velocity) * t + 0.5F * a * t * t + groesse;
        huelle = std::max(huelle, r);
    }
    return huelle + 8.0F;
}

// Liegt die Kugel ganz neben dem Sichtkegel? vp spaltenweise (clip = M p), Ebenen nach Gribb/Hartmann
bool kugelNeben(const float* vp, const float o[3], float r) {
    const float z[4][4] = {{vp[0], vp[4], vp[8], vp[12]}, {vp[1], vp[5], vp[9], vp[13]}, {vp[2], vp[6], vp[10], vp[14]}, {vp[3], vp[7], vp[11], vp[15]}};
    for (int i = 0; i < 2; ++i) {
        for (const float s : {1.0F, -1.0F}) {
            const float e[4] = {z[3][0] + s * z[i][0], z[3][1] + s * z[i][1], z[3][2] + s * z[i][2], z[3][3] + s * z[i][3]};
            const float l = std::sqrt(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
            if (l > 0 && (e[0] * o[0] + e[1] * o[1] + e[2] * o[2] + e[3]) / l < -r) { return true; }
        }
    }
    const float n[4] = {z[3][0] + z[2][0], z[3][1] + z[2][1], z[3][2] + z[2][2], z[3][3] + z[2][3]};   // nahe Ebene
    const float l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    return l > 0 && (n[0] * o[0] + n[1] * o[1] + n[2] * o[2] + n[3]) / l < -r;
}

// PlayEffect (FxScheduler.cpp:1174): "is too far away, so don't add this primitive group" - die Primitive
// mit cullrange, deren Effekt weiter vom Auge entfernt startet; nullptr, wenn keines bleibt
const efx::Effect* fxNachAbstand(const efx::Effect* eff, const float ort[3], const karte::Vektor3f& auge) {
    const double dx = static_cast<double>(ort[0]) - auge[0];
    const double dy = static_cast<double>(ort[1]) - auge[1];
    const double dz = static_cast<double>(ort[2]) - auge[2];
    const double ab2 = dx * dx + dy * dy + dz * dz;
    std::uint64_t maske = 0;
    std::size_t bleiben = 0;
    for (std::size_t i = 0; i < eff->primitives.size(); ++i) {
        const int r = eff->primitives[i].cullRange;   // wie gelesen; die Engine quadriert ihn beim Lesen
        if (r != 0 && ab2 > static_cast<double>(r) * static_cast<double>(r)) {
            if (i < 64) { maske |= std::uint64_t{1} << i; }
        } else {
            ++bleiben;
        }
    }
    if (bleiben == 0) { return nullptr; }
    if (maske == 0 || eff->primitives.size() > 64) { return eff; }
    auto& kopie = g_fx.ohne[{eff, maske}];
    if (!kopie) {
        kopie = std::make_unique<efx::Effect>(*eff);
        kopie->primitives.clear();
        for (std::size_t i = 0; i < eff->primitives.size(); ++i) {
            if ((maske & (std::uint64_t{1} << i)) == 0) { kopie->primitives.push_back(eff->primitives[i]); }
        }
    }
    return kopie.get();
}

const efx::Effect* fxLaden(const std::string& pfad) {
    const auto it = g_fx.effekte.find(pfad);
    if (it != g_fx.effekte.end()) { return it->second.get(); }
    if (g_fx.fehlt.count(pfad) != 0U || !e().karteSpiel) { return nullptr; }
    std::string text;
    if (!e().karteSpiel->fs.textLesen(pfad, text)) {
        g_fx.fehlt.insert(pfad);
        return nullptr;
    }
    efx::ReadResult r = efx::read(text);
    auto eff = std::make_unique<efx::Effect>(std::move(r.effect));
    for (const efx::Primitive& pr : eff->primitives) {
        for (const std::string& sh : pr.shaders) {
            std::string k = sh;
            for (char& c : k) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
            if (g_fx.plaetze.count(k) != 0U) { continue; }
            g_fx.plaetze[k] = static_cast<int>(g_fx.namen.size());
            g_fx.namen.push_back(sh);
        }
    }
    const efx::Effect* z = eff.get();
    g_fx.effekte.emplace(pfad, std::move(eff));
    return z;
}

// loadMapEffects (app_view3d_spiel.inc) fuer die Entitaeten des Editors
void fxLaeuferBauen() {
    g_fx.laeufer.clear();
    const karte::Karte& k = e().karte;
    for (const auto& ep : k.entitaeten()) {
        const karte::Entitaet& en = *ep;
        if (en.klassenname() != "fx_runner" || en.wert("notsingle") == "1") { continue; }
        std::string name = en.wert("fxFile");
        if (name.empty()) { name = en.wert("fxfile"); }
        const std::string ursprung = en.wert("origin");
        if (name.empty() || ursprung.empty()) { continue; }
        const std::size_t punkt = name.find_last_of('.');
        const std::size_t strich = name.find_last_of('/');
        if (punkt != std::string::npos && (strich == std::string::npos || punkt > strich)) { name = name.substr(0, punkt); }
        const efx::Effect* eff = fxLaden("effects/" + name + ".efx");
        if (eff == nullptr) { continue; }
        const int flags = std::atoi(en.wert("spawnflags").c_str());
        if ((flags & 3) != 0) { continue; }   // STARTOFF / ONESHOT: wartet auf ein use
        EffectInstance inst;
        inst.effect = eff;
        float o[3] = {0, 0, 0};
        (void)std::sscanf(ursprung.c_str(), "%f %f %f", &o[0], &o[1], &o[2]);
        for (int i = 0; i < 3; ++i) { inst.origin[i] = o[i]; }
        inst.normal[0] = 0;
        inst.normal[1] = 0;
        inst.normal[2] = 1;
        const std::string ziel = en.wert("target");
        if (!ziel.empty()) {
            for (const auto& zp : k.entitaeten()) {
                if (zp->wert("targetname") != ziel) { continue; }
                float p2[3] = {0, 0, 0};
                (void)std::sscanf(zp->wert("origin").c_str(), "%f %f %f", &p2[0], &p2[1], &p2[2]);
                const float d[3] = {p2[0] - o[0], p2[1] - o[1], p2[2] - o[2]};
                const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                if (l > 0.0001F) {
                    for (int i = 0; i < 3; ++i) { inst.normal[i] = d[i] / l; }
                }
                break;
            }
        } else if (!en.wert("angle").empty()) {
            const float gier = static_cast<float>(std::atof(en.wert("angle").c_str())) * 3.14159265F / 180.0F;
            inst.normal[0] = std::cos(gier);
            inst.normal[1] = std::sin(gier);
            inst.normal[2] = 0;
        }
        inst.loops = true;
        inst.intervalMs = 200.0F;
        if (const float v = static_cast<float>(std::atof(en.wert("delay").c_str())); v > 0.0F) { inst.intervalMs = v; }
        inst.intervalMs += static_cast<float>(std::atof(en.wert("random").c_str())) * 0.5F;
        inst.startMs = 600.0;
        inst.seed = static_cast<unsigned>(std::abs(static_cast<int>(o[0]) * 73856093 ^ static_cast<int>(o[1]) * 19349663 ^ static_cast<int>(o[2]) * 83492791));
        g_fx.laeufer.push_back(inst);
    }
    e().echtLicht.effektLaeufer = g_fx.laeufer.size();
}

}  // namespace

// p_render: die Teilchen, deren Shader eine Stufe mit glow hat (tr_shade.cpp: im Gluehdurchgang zeichnet RB_IterateStagesGeneric nur
// diese Stufen) - Ecken und Zustand fuer gluehenZeichnen in app_karte_cam.cpp
struct EffektGlueh {
    kartegpu::Zustand3 z;
    std::vector<kartegpu::Punkt3> ecken;
};
std::vector<EffektGlueh>& effektGluehListe() {
    static std::vector<EffektGlueh> l;
    return l;
}
const std::vector<EffektGlueh>& echtEffekteGlueh() { return effektGluehListe(); }
// p_render, nur fuer den Selbsttest (BHED_RD_VORHER=1, Vergleich im selben Lauf): das Gluehen wie vor p_render - nur im Hauptbild,
// ohne die Effekte
bool gluehenNurHauptbild() {
    static const bool an = [] {
        const char* v = std::getenv("BHED_RD_VORHER");
        return v != nullptr && v[0] == '1';
    }();
    return an;
}
void echtEffekteGluehLeeren() { effektGluehListe().clear(); }
void echtEffekteZeitFest(double ms) { g_effektZeitFest = ms; }

std::vector<EffektVorrat> echtEffekteVorrat(double ms) {
    std::vector<EffektVorrat> aus;
    std::map<const efx::Effect*, std::vector<EffectInstance>> je;
    for (const EffectInstance& l : g_fx.laeufer) { je[l.effect].push_back(l); }
    const float rechts[3] = {0.0F, -1.0F, 0.0F};
    const float oben[3] = {0.0F, 0.0F, 1.0F};
    for (const auto& [eff, laeufer] : je) {
        EffektVorrat v;
        for (const auto& [pfad, e] : g_fx.effekte) {
            if (e.get() == eff) { v.datei = pfad; }
        }
        v.laeufer = laeufer.size();
        std::vector<EffectInstance> alle = laeufer;
        const std::vector<EffectInstance> folge = effectFollowUpsAt(alle, ms, nullptr, [](const std::string& n) { return fxLaden(n); });
        alle.insert(alle.end(), folge.begin(), folge.end());
        (void)buildEffectMesh(alle, ms, rechts, oben, &g_fx.plaetze, nullptr, nullptr, nullptr);
        v.teilchen = letzteEffektNetzZahlen().gezeichnet;
        aus.push_back(std::move(v));
    }
    return aus;
}

// EFXGRENZE Teil 4: Effects as in game im Karten-Editor - die Buchhaltung des Vorrats fuer alle Laeufer, ohne PVS (der Editor hat
// keine Sichttabelle; im Spielbild gilt sie), cullrange vom Auge der Kamera. Das Bild bleibt, wie es ist; streicht das Spiel, steht
// oben rechts, wie viele Teilchen gleichzeitig gewollt sind, wie viele es behielte und wer am meisten will.
WanduhrVorrat g_vorratHinweis;
void effektVorratHinweis(Editor& ed, double jetzt, const karte::Vektor3f& auge) {
    ed.echtLicht.effektVorratHinweis.clear();
    ed.echtLicht.effektVorratGewollt = -1;
    ed.echtLicht.effektVorratAktiv = -1;
    static const std::vector<EffectInstance> keine;
    const float a[3] = {auge[0], auge[1], auge[2]};
    const ::bhed::EffektVorrat* v = wanduhrVorratBis(g_vorratHinweis, g_fx.laeufer, keine, nullptr, nullptr, a, jetzt);
    if (v == nullptr) { return; }
    const ::bhed::VorratZahlen& z = v->zahlen();
    ed.echtLicht.effektVorratGewollt = static_cast<long long>(z.gewollt);
    ed.echtLicht.effektVorratAktiv = z.aktiv;
    if (z.gewollt <= static_cast<std::size_t>(::bhed::kEffektVorratSp)) { return; }
    std::map<const efx::Effect*, std::pair<long long, int>> je;   // gewollt, Laeufer
    for (int q = 0; q < static_cast<int>(v->quellen()); ++q) {
        auto& x = je[v->quelleBei(q).inst.effect];
        x.first += v->gewolltVon(q);
        ++x.second;
    }
    const efx::Effect* meist = nullptr;
    for (const auto& [eff, x] : je) {
        if (meist == nullptr || x.first > je[meist].first) { meist = eff; }
    }
    std::string name = "?";
    for (const auto& [pfad, eff] : g_fx.effekte) {
        if (eff.get() != meist) { continue; }
        name = pfad;
        if (name.rfind("effects/", 0) == 0) { name = name.substr(8); }
        if (name.size() > 4 && name.compare(name.size() - 4, 4, ".efx") == 0) { name.resize(name.size() - 4); }
    }
    const int bleiben = static_cast<int>(std::lround(100.0 * static_cast<double>(z.aktiv) / static_cast<double>(z.gewollt)));
    char t[400];
    std::snprintf(t, sizeof(t), trK(Str::KeEffekteVorrat), static_cast<int>(z.gewollt), bleiben, name.c_str(), meist != nullptr ? je[meist].second : 0);
    ed.echtLicht.effektVorratHinweis = t;
}

// Die Effekte dieses Bilds zeichnen (nach dem Deckenden, im durchscheinenden Teil)
void echtEffekteZeichnen(const karte::Kamera& k, const float* vp, std::size_t geoStand, const kartegpu::Zustand3& basis) {
    Editor& ed = e();
    const auto t0 = std::chrono::steady_clock::now();
    if (g_fx.stand != geoStand) {
        g_fx.stand = geoStand;
        g_fx.standSeit = std::chrono::steady_clock::now();
        fxLaeuferBauen();
    }
    ed.echtLicht.effektEcken = 0;
    ed.echtLicht.effektMs = 0;
    // ECHTFX: die Teile im letzten Bild
    const auto msBis = [](std::chrono::steady_clock::time_point& von) {
        const auto jetztUhr = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(jetztUhr - von).count();
        von = jetztUhr;
        return ms;
    };
    auto uhr = t0;
    ed.echtLicht.effektVorMs = ed.echtLicht.effektFolgeMs = ed.echtLicht.effektNetzMs = 0;
    ed.echtLicht.effektMarkenMs = ed.echtLicht.effektZeichnenMs = ed.echtLicht.effektDreieckeMs = 0;
    ed.echtLicht.effektInstanzen = ed.echtLicht.effektFolgen = ed.echtLicht.effektDurchgaenge = 0;
    ed.echtLicht.effektGezogen = ed.echtLicht.effektTeilchen = ed.echtLicht.effektStapel = ed.echtLicht.effektAufrufe = 0;
    if (g_fx.laeufer.empty()) {
        effektVorratHinweis(ed, 0.0, k.ursprung);
        return;
    }
    const double jetzt = g_effektZeitFest >= 0.0 ? g_effektZeitFest
                                                 : std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - g_fx.start).count();
    // die Achsen der Kamera (RB_SurfaceSprite: viewParms.ori.axis[1], [2])
    const float rechts[3] = {k.vright[0], k.vright[1], k.vright[2]};
    const float oben[3] = {k.vup[0], k.vup[1], k.vup[2]};
    EffectCull auge;
    for (int i = 0; i < 3; ++i) { auge.viewer[i] = k.ursprung[i]; }
    auge.haveViewer = true;
    auge.sichtTabelle = false;
    std::vector<EffectInstance> alle;
    alle.reserve(g_fx.laeufer.size());
    for (const EffectInstance& l : g_fx.laeufer) {
        auto hu = g_fx.huellen.find(l.effect);
        if (hu == g_fx.huellen.end()) { hu = g_fx.huellen.emplace(l.effect, fxHuelle(*l.effect)).first; }
        if (hu->second >= 0 && kugelNeben(vp, l.origin, hu->second)) { continue; }
        const efx::Effect* eff = fxNachAbstand(l.effect, l.origin, k.ursprung);
        if (eff == nullptr) { continue; }
        alle.push_back(l);
        alle.back().effect = eff;
    }
    ed.echtLicht.effektInstanzen = alle.size();
    effektVorratHinweis(ed, jetzt, k.ursprung);   // EFXGRENZE Teil 4
    ed.echtLicht.effektVorMs = msBis(uhr);
    const std::vector<EffectInstance> folge = effectFollowUpsAt(alle, jetzt, nullptr, [](const std::string& n) { return fxLaden(n); });
    alle.insert(alle.end(), folge.begin(), folge.end());
    ed.echtLicht.effektFolgen = folge.size();
    ed.echtLicht.effektFolgeMs = msBis(uhr);
    const bool decals = std::any_of(alle.begin(), alle.end(), [](const EffectInstance& l) {
        return std::any_of(l.effect->primitives.begin(), l.effect->primitives.end(), [](const efx::Primitive& pr) { return pr.type == efx::PrimitiveType::Decal; });
    });
    if (decals) { markenPflegen(ed, geoStand); }
    // NEBEL3 Punkt 3: der Nebel je Teilchen wie im Spiel (R_SpriteFogNum: der Kasten des Nebels, in dem es liegt) - das Netz traegt
    // ihn als Abschnitte; gezeichnet wird je Abschnitt mit adjustColorsForFog (unten)
    std::vector<BspGeometry::Nebel> nebelKaesten;
    EffektNebel effektNebel;
    echtNebelKaesten(geoStand, nebelKaesten, effektNebel.farbeRG);
    if (!nebelKaesten.empty()) {
        effektNebel.nebel = &nebelKaesten;
        const float augOrt[3] = {k.ursprung[0], k.ursprung[1], k.ursprung[2]};
        effektNebel.ansicht = ansichtNebelFuer(nebelKaesten, augOrt);
    }
    ed.echtLicht.effektVorMs += msBis(uhr);   // dazu: Decals pflegen, Nebel
    BspMesh netz = buildEffectMesh(alle, jetzt, rechts, oben, &g_fx.plaetze, nullptr, &auge, effektNebel.nebel != nullptr ? &effektNebel : nullptr);
    {
        const EffektNetzZahlen z = letzteEffektNetzZahlen();
        ed.echtLicht.effektDurchgaenge = z.durchgaenge;
        ed.echtLicht.effektGezogen = z.gezogen;
        ed.echtLicht.effektTeilchen = z.gezeichnet;
        ed.echtLicht.effektStapel = z.stapel;
    }
    ed.echtLicht.effektNetzMs = msBis(uhr);
    // Ein Clientbild des Markenspeichers (cg.time ganze ms): die Decals seit dem letzten Bild, CG_AddMarks
    const int cgZeit = static_cast<int>(jetzt);
    const std::vector<EffektMarke> neue =
        decals ? effektMarkenIn(alle, static_cast<double>(g_fx.markenBis), static_cast<double>(cgZeit), nullptr, g_fx.marken.get())
               : std::vector<EffektMarke>{};
    std::size_t naechstes = 0;
    markenBild(g_fx.speicher, cgZeit, neue, naechstes, nullptr);
    g_fx.markenBis = cgZeit;
    (void)markenNetz(netz, g_fx.speicher, cgZeit, g_fx.plaetze);
    ed.echtLicht.effektMarkenMs = msBis(uhr);
    ed.echtLicht.effektEcken = netz.verts.size();
    ed.echtLicht.effektPruefsumme = g_effektZeitFest >= 0.0 ? netzPruefsumme(netz) : 0U;   // nur mit festgehaltener Effektuhr (Selbsttest)
    ed.echtLicht.effektNebelTeile = 0;
    // ECHTFX: der Zustand je Shader (Platz in g_fx.plaetze), einmal je Bild - bisher je Stapel gesucht (Name kopieren, shaderFinden,
    // spielDarstellung, spielLaden, lager().holen, echtShaderInfo); innerhalb des Bilds aendert sich davon nichts
    struct StapelArt {
        int stand = 0;   // 0 noch nicht gesucht, 1 nicht zeichnen (unsichtbar, Bild noch nicht da), 2 zeichnen
        kartegpu::Zustand3 z;
        bool glueh = false;   // die erste Stufe leuchtet (RE_RegisterShader): das Teilchen geht ins Gluehen
    };
    std::vector<StapelArt> arten(g_fx.namen.size() + 1U);
    const auto artFuer = [&](int shader) -> const StapelArt& {
        StapelArt& a = arten[shader > 0 && static_cast<std::size_t>(shader) < g_fx.namen.size() ? static_cast<std::size_t>(shader) : 0U];
        if (a.stand != 0) { return a; }
        a.stand = 1;
        const std::string& name = shader > 0 && static_cast<std::size_t>(shader) < g_fx.namen.size() ? g_fx.namen[static_cast<std::size_t>(shader)] : g_fx.namen[0];
        kartegpu::Zustand3& z = a.z;
        z = basis;
        z.licht = false;
        z.echtLicht = false;
        z.wegschneiden = false;
        z.tiefe = kartegpu::TiefenTest::KleinerGleich;
        z.tiefeSchreiben = false;
        z.mischen = kartegpu::Mischen::Alpha;
        const karte::ShaderEintrag* se = ed.karteSpiel && !name.empty() ? ed.karteSpiel->inventar.shaderFinden(name) : nullptr;
        if (se != nullptr && !se->istStandard()) {
            const SpielDarstellung& sd = spielDarstellung(name);
            if (sd.unsichtbar) { return a; }
            if (sd.mischQuelle != 0) {
                z.mischen = kartegpu::Mischen::Spiel;
                z.mischQuelle = sd.mischQuelle;
                z.mischZiel = sd.mischZiel;
            } else {   // GLS_DEFAULT: deckend
                z.mischen = kartegpu::Mischen::Aus;
                z.tiefeSchreiben = true;
            }
            z.alphaFunktion = sd.alphaFunktion;
            z.alphaRef = sd.alphaRef;
            const SpielLaden l = spielLaden(name, !sd.bild.empty() ? sd.bild : name, sd.keinTc);   // MR8 Punkt 1
            const Bild* bild = lager().holen(!sd.bild.empty() ? sd.bild : name, l);   // MR7 P40
            if (bild == nullptr || !bild->fertig) { return a; }
            z.bild = bild->srv;
            z.klammern = l.klammern;   // MR9 Punkt 4: GL_CLAMP des Ersten
            const ShaderInfo* si = echtShaderInfo(name);
            a.glueh = si != nullptr && !si->stages.empty() && si->stages[0].glow && !gluehenNurHauptbild();
        } else if (!name.empty()) {
            // LIGHTMAP_2D ohne Skript: GLS_DEPTHTEST_DISABLE | SRC_ALPHA ONE_MINUS_SRC_ALPHA
            z.tiefe = kartegpu::TiefenTest::Aus;
            const SpielLaden l = spielLaden(name, "?" + name, false);   // MR8 Punkt 1
            const Bild* bild = lager().holen("?" + name, l);   // MR7 P40: ohne Skript mit allowTC
            if (bild == nullptr || !bild->fertig) { return a; }
            z.bild = bild->srv;
            z.klammern = l.klammern;   // MR9 Punkt 4: GL_CLAMP des Ersten
        }
        z.farbe[0] = z.farbe[1] = z.farbe[2] = z.farbe[3] = 1.0F;
        a.stand = 2;
        return a;
    };
    // ECHTFX: die Ecken eines Stapels; lebt ueber die Stapel und Bilder (bisher je Stapel neu angelegt)
    static std::vector<kartegpu::Punkt3> d;
    for (const BspMesh::Batch& b : netz.batches) {
        if (b.numIndexes == 0) { continue; }
        const StapelArt& art = artFuer(b.shader);
        if (art.stand != 2) { continue; }
        const kartegpu::Zustand3& z = art.z;
        d.clear();
        d.reserve(b.numIndexes);
        for (std::uint32_t i = 0; i < b.numIndexes; ++i) {
            const std::uint32_t ix = netz.indexes[b.firstIndex + i];
            if (ix >= netz.verts.size()) { continue; }
            const BspVertex& v = netz.verts[ix];
            kartegpu::Punkt3 p{};
            for (int c = 0; c < 3; ++c) {
                p.pos[c] = v.xyz[c];
                p.normale[c] = v.normal[c];
            }
            p.st[0] = v.st[0];
            p.st[1] = v.st[1];
            p.farbe = static_cast<std::uint32_t>(v.colour[0]) | (static_cast<std::uint32_t>(v.colour[1]) << 8) |
                      (static_cast<std::uint32_t>(v.colour[2]) << 16) | (static_cast<std::uint32_t>(v.colour[3]) << 24);
            d.push_back(p);
        }
        d.resize(d.size() - d.size() % 3);
        // NEBEL3 Punkt 3: liegt ein Teil des Stapels im Nebel (Abschnitte des Effektnetzes), je Abschnitt mit seinem Nebel:
        // die Stufe mischt (fast alle Effektshader) - kein RB_FogPass, die Farbe bzw. das Alpha mal 1 - R_FogFactor der Ecken
        // (adjustColorsForFog, ComputeColors tr_shade.cpp:1628-1650 - auch mit r_drawfog 0 und 2). Ohne Nebel wie bisher.
        const bool abschnitte = b.numRuns > 0U && d.size() == b.numIndexes && z.mischen != kartegpu::Mischen::Aus;
        if (abschnitte) {
            const int anpassung = z.mischen == kartegpu::Mischen::Spiel ? nebelAnpassungCode(z.mischQuelle, z.mischZiel, true)
                                                                        : static_cast<int>(NebelAnpassung::Alpha);   // LIGHTMAP_2D ohne Skript
            const std::uint32_t ende = std::min<std::uint32_t>(b.firstRun + b.numRuns, static_cast<std::uint32_t>(netz.runs.size()));
            for (std::uint32_t r = b.firstRun; r < ende; ++r) {
                const BspMesh::Run& run = netz.runs[r];
                if (run.firstIndex < b.firstIndex || run.firstIndex + run.numIndexes > b.firstIndex + b.numIndexes || run.numIndexes < 3U) { continue; }
                // ECHTFX: der Abschnitt aus d, ohne Kopie
                const kartegpu::Punkt3* von = d.data() + (run.firstIndex - b.firstIndex);
                kartegpu::Zustand3 zr = z;
                if (run.nebel >= 0) {
                    zr.nebelZwang = run.nebel;
                    zr.nebelAnpassung = anpassung;
                    ++ed.echtLicht.effektNebelTeile;
                }
                const auto d0 = std::chrono::steady_clock::now();
                kartegpu::dreiecke(von, run.numIndexes - run.numIndexes % 3U, zr);
                ed.echtLicht.effektDreieckeMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - d0).count();
                ++ed.echtLicht.effektAufrufe;
            }
        } else if (!d.empty()) {
            const auto d0 = std::chrono::steady_clock::now();
            kartegpu::dreiecke(d, z);
            ed.echtLicht.effektDreieckeMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - d0).count();
            ++ed.echtLicht.effektAufrufe;
        }
        // die erste Stufe ist die, die die Effekte zeichnen (RE_RegisterShader): leuchtet sie, geht das Teilchen ins Gluehen
        if (art.glueh && !d.empty()) {
            EffektGlueh eg;
            eg.z = z;
            eg.ecken = d;   // ECHTFX: eine Kopie - d lebt weiter
            effektGluehListe().push_back(std::move(eg));
        }
    }
    ed.echtLicht.effektZeichnenMs = msBis(uhr);
    ed.echtLicht.effektMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}
