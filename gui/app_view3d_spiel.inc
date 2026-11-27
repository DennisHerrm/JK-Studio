// app_view3d_spiel.inc - aus gui/app_view3d.cpp geschnitten (Stufe 8d Punkt 5, unveraendert): das Spiel in der Vorschau - gi.trace, Laserfallen, Geschuetze, Gegenstaende, Klingen
//
// Eingebunden an genau dieser Stelle von gui/app_view3d.cpp (im selben Namensraum, mit allen Helfern davor);
// keine eigene Uebersetzungseinheit - der vorverarbeitete Text ist derselbe wie vor dem Schnitt.
// Abschnitte: rc604: gi.trace fuer laserTrapThink zur Zeit ms; rc604 fix604b (B5): der Strahl der misc_trip_mine; rc604: Wachgeschuetz und Ionenkanone bewegen sich wie im Spiel; rc602 kartenpruefung: Gegenstaende der Karte; rc604 fix604b (B5): misc_trip_mine; rc604 fix604b (B3): Geschuetze und Waffenstellungen; Griffe und Klingenbilder VORLADEN; Die Kino-Skelette der Karte

// rc604 fix604b (B5): Lage und Strahl einer misc_trip_mine (tripMineLage, unten).
namespace {
struct TripMineLage {
    float ort[3]{};
    float winkel[3]{};
    float normale[3]{};
    float strahlEnde[3]{};
    float origin2[3]{};             // rc604: s.origin2 (Start der Spur von laserTrapThink)
    bool strahl = false;            // an ab dem Spawn (misc_trip_mine_activate)
    bool sichtbarAbSpawn = true;    // rc604: targetname + START_OFF -> EF_NODRAW
    bool hatName = false;           // rc604: targetname -> e_UseFunc
};
bool tripMineLage(const MapEntity& e, TripMineLage& l);
void winkelZuAchsen(const float w[3], float achse[3][3]);
const App::ActorAssets* gegenstandGlmFuer(const std::string& pfad);
}  // namespace

// --- rc604: gi.trace fuer laserTrapThink zur Zeit ms ------------------------
//
// gi.trace(&tr, s.origin2, -4, 4, end, s.number, MASK_SHOT, G2_RETURNONHIT, 0)
// (wp_trip_mine.cpp:150 OpenJK) -> SV_Trace (code/server/sv_world.cpp:840-
// 983): erst die Welt (CM_BoxTrace; fraction 0 -> fertig), dann
// SV_ClipMoveToEntities (:600-834): jede Entity mit passenden contents -
// Brush-Modelle mit CM_TransformedBoxTrace an currentOrigin/currentAngles (hier:
// wo Skript und Mover-Simulation sie zur Zeit ms haben), Figuren als Kasten
// (CM_TempBoxModel, Winkel 0). Trifft der Kasten einer Figur, prueft
// G2API_CollisionDetect das Netz (G2_TraceModels -> G2_TraceSurfaces ->
// G2_RadiusTracePolys mit radius = (maxs[0] - mins[0]) / 2); ohne Treffer
// gilt wieder die Spur von vorher (clip->trace = oldTrace).
// rc605 (Rest): dazu andere Fallen (touchLaserTrap: Kasten -4..4, contents
// CONTENTS_SHOTCLIP, wp_trip_mine.cpp:46-50 OpenJK, bis G_FreeEntity nach
// WP_Explode), misc_model_breakable (Kasten aus mins/maxs, misc_model_breakable_init
// g_breakable.cpp:808-831 MD: spawnflags 1 -> CONTENTS_SOLID|..., sonst mit health
// CONTENTS_SHOTCLIP; nach dem Bruch contents 0 ausser spawnflags 4, 590-600) und
// die weiteren Ghoul2-Modelle der Figur am Bolzen (Waffe, Schwertgriff -
// G2_TraceModels geht ueber das ganze ghoul2-Feld). func_breakable ist ein
// Brush-Modell und steht schon in den Brushes.
namespace {
std::string kleinFalle(std::string s) {   // rc605 (Rest)
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}
bool g_fallenOhneAnbau = false;   // rc605 (Rest) Selbsttest: nur der Koerper
struct FallenMine {
    std::size_t entity = 0;
    float ort[3]{};
    double wegMs = 1.0e300;   // G_FreeEntity (aus laserfalleLauf, siehe fallenEffekteSetzen)
    double zwangMs = 1.0e300; // rc605 (Ende): von einer anderen Falle gesprengt (fallenKette)
    double schadenAb = 1.0e300;   // rc605 (Ende): takedamage ab (touchLaserTrap / misc_trip_mine_activate)
};
struct FallenModell {
    std::size_t entity = 0;
    std::string pfad;          // model (klein), fuer MoverSim::modellAt
    float mins[3]{};           // Weltkasten
    float maxs[3]{};
    bool festNachBruch = false;   // spawnflags 4
};
struct FallenBrush {
    std::size_t entity = 0;
    int modell = 0;
    float ort0[3]{};
    float radius = 0.0F;
    const Actor* skript = nullptr;
};
struct FallenWelt {
    std::shared_ptr<const KollisionsKarte> k;
    std::vector<FallenBrush> brushes;
    std::vector<std::size_t> figuren;   // Index in scene.actors
    // KAMPF b2b1: je Figur Ablauf::schussInhalt (contents & MASK_SHOT je Zeit); inhaltDa 0: der Ablauf kennt sie nicht
    std::vector<std::vector<std::pair<double, bool>>> figurInhalt;
    std::vector<char> figurInhaltDa;
    std::vector<FallenMine> minen;      // rc605 (Rest)
    std::vector<FallenModell> modelle;  // rc605 (Rest)
};
FallenWelt g_fallenWelt;
std::uint64_t g_fallenWeltStand = 0;   // KAMPF b2a: zaehlt jedes fallenWeltBauen (die Fluege in gui/app_schuss.cpp merken sich den Stand)
// rc605 (Ende): CanDamage (code/game/g_combat.cpp:6780-6847 OpenJK): Punktspuren
// MASK_SOLID von der Explosion zur Mitte des Kastens und zu +-15 in x/y - gegen die
// Welt und die Brush-Entities zur Zeit ms (Koerper sind nicht MASK_SOLID).
bool fallenKannTreffenBei(double ms, const float von[3], const float mitte[3]) {
    const FallenWelt& fw = g_fallenWelt;
    if (!fw.k) { return true; }
    const float null3[3] = {0.0F, 0.0F, 0.0F};
    const std::uint32_t maske = kNavSolid | kNavTerrain;   // MASK_SOLID
    const auto frei = [&](const float ziel[3]) {
        if (kollisionsSpur(*fw.k, von, null3, null3, ziel, maske).fraction < 1.0F) { return false; }
        for (const FallenBrush& b : fw.brushes) {
            float ort[3] = {b.ort0[0], b.ort0[1], b.ort0[2]};
            float winkel[3] = {0.0F, 0.0F, 0.0F};
            if (b.skript != nullptr) {
                const ActorState st = b.skript->at(ms);
                if (!st.visible) { continue; }
                for (int q = 0; q < 3; ++q) {
                    ort[q] = st.pos[q];
                    winkel[q] = st.angles[q];
                }
            } else {
                const MoverSim::Stand m = g_app->moverSim.at(b.modell, ms);
                if (m.bekannt) {
                    if (!m.sichtbar) { continue; }
                    for (int q = 0; q < 3; ++q) {
                        ort[q] = m.origin[q];
                        winkel[q] = m.angles[q];
                    }
                }
            }
            if (kollisionsSpur(*fw.k, von, null3, null3, ziel, maske, b.modell, ort, winkel).fraction < 1.0F) { return false; }
        }
        return true;
    };
    if (frei(mitte)) { return true; }
    for (const float dx : {15.0F, -15.0F}) {
        for (const float dy : {15.0F, -15.0F}) {
            const float z[3] = {mitte[0] + dx, mitte[1] + dy, mitte[2]};
            if (frei(z)) { return true; }
        }
    }
    return false;
}

// Die Wurzel jedes Ghoul2-Skeletts: rootMatrix ist "identityMatrix" (tr_ghoul2.cpp:92 OpenJK) - in
// Wahrheit (0 -1 0 / 1 0 0 / 0 0 1), dieselben 90 Grad wie in gpu::baueFigurWelt. Nach den Achsen der
// Entity, vor den Knochen: fuer alles, was keine Figur ist (Geschuetze, Gegenstaende, Abwuerfe).
void g2WurzelWelt(const float ein[16], float aus[16]) {
    for (int r = 0; r < 4; ++r) {
        const float x = ein[r * 4 + 0];
        const float y = ein[r * 4 + 1];
        aus[r * 4 + 0] = y;
        aus[r * 4 + 1] = -x;
        aus[r * 4 + 2] = ein[r * 4 + 2];
        aus[r * 4 + 3] = ein[r * 4 + 3];
    }
}
// Dasselbe fuer eine Bolzenmatrix (G2_GetBoltMatrixLow liest die Knochen samt Wurzel).
void g2WurzelBolzen(BoneMatrix& b) {
    for (int c = 0; c < 4; ++c) {
        const float x = b.m[0][c];
        b.m[0][c] = -b.m[1][c];
        b.m[1][c] = x;
    }
}

void fallenWeltBauen() {
    FallenWelt& w = g_fallenWelt;
    w = FallenWelt{};
    ++g_fallenWeltStand;
    g_app->fallenNetzTreffer = 0;
    g_app->fallenKastenTreffer = 0;
    g_app->fallenFallenTreffer = 0;   // rc605 (Rest)
    g_app->fallenModellTreffer = 0;
    g_app->fallenAnbauTreffer = 0;
    w.k = geladeneKollision(g_app->map.path);
    std::map<int, const Actor*> skript;
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        const Actor& a = g_app->scene.actors[ai];
        if (!a.haveStart) { continue; }
        if (a.brushModel > 0) {
            skript[a.brushModel] = &a;
        } else {
            w.figuren.push_back(ai);
            const auto it = g_app->ablauf.schussInhalt.find(a.name);
            w.figurInhaltDa.push_back(it != g_app->ablauf.schussInhalt.end() ? 1 : 0);
            w.figurInhalt.push_back(it != g_app->ablauf.schussInhalt.end() ? it->second : std::vector<std::pair<double, bool>>{});
        }
    }
    const BspGeometry& geo = g_app->geo;
    for (std::size_t ei = 0; ei < g_app->map.entities.size(); ++ei) {
        const MapEntity& e = g_app->map.entities[ei];
        const std::string* mdl = e.find("model");
        if (mdl == nullptr || mdl->size() < 2 || (*mdl)[0] != '*' || e.classname.rfind("trigger_", 0) == 0 ||
            !gespawntImSpiel(e)) {
            continue;
        }
        const int nr = std::atoi(mdl->c_str() + 1);
        if (nr <= 0 || static_cast<std::size_t>(nr) >= geo.models.size()) { continue; }
        FallenBrush b;
        b.entity = ei;
        b.modell = nr;
        if (!e.origin.empty()) { (void)std::sscanf(e.origin.c_str(), "%f %f %f", &b.ort0[0], &b.ort0[1], &b.ort0[2]); }
        const auto sk = skript.find(nr);
        b.skript = sk == skript.end() ? nullptr : sk->second;
        const BspGeometry::SubModel& sm = geo.models[static_cast<std::size_t>(nr)];
        float r2 = 0.0F;
        for (int q = 0; q < 3; ++q) {
            const float m = std::max(std::fabs(sm.mins[q]), std::fabs(sm.maxs[q]));
            r2 += m * m;
        }
        b.radius = std::sqrt(r2) + 1.0F;
        w.brushes.push_back(b);
    }
    // rc605 (Rest): andere Fallen und misc_model_breakable.
    for (std::size_t ei = 0; ei < g_app->map.entities.size(); ++ei) {
        const MapEntity& e = g_app->map.entities[ei];
        if (!gespawntImSpiel(e)) { continue; }
        const std::string kl = kleinFalle(e.classname);
        if (kl == "misc_trip_mine") {
            TripMineLage tl;
            if (!kartenpruefung::imSpiel(e.classname, regelwerkMovieDuels()) || !tripMineLage(e, tl)) { continue; }
            FallenMine m;
            m.entity = ei;
            for (int q = 0; q < 3; ++q) { m.ort[q] = tl.ort[q]; }
            // rc605 (Ende): touchLaserTrap setzt takedamage (wp_trip_mine.cpp:51
            // OpenJK); SP_misc_trip_mine nimmt es bei targetname + START_OFF
            // wieder weg, bis misc_trip_mine_activate es setzt (g_misc.cpp
            // :1808-1816, 1870-1875).
            if (tl.sichtbarAbSpawn) {
                m.schadenAb = kNavKartenSpawnMs;
            } else {
                for (const auto& [ent, ms] : g_app->moverSim.entityUses()) {
                    if (ent == ei) { m.schadenAb = std::min(m.schadenAb, ms); }
                }
            }
            w.minen.push_back(m);
        } else if (kl == "misc_model_breakable") {
            // SP_misc_model_breakable (g_breakable.cpp:1215-1300 MD)
            const std::string* mdl = e.find("model");
            if (mdl == nullptr || mdl->empty()) { continue; }
            int sf = 0;
            int health = 0;
            if (const std::string* v = e.find("spawnflags")) { sf = std::atoi(v->c_str()); }
            if (const std::string* v = e.find("health")) { health = std::atoi(v->c_str()); }
            if ((sf & 1) == 0 && health == 0) { continue; }   // contents 0
            float o[3] = {0.0F, 0.0F, 0.0F};
            if (!e.origin.empty()) { (void)std::sscanf(e.origin.c_str(), "%f %f %f", &o[0], &o[1], &o[2]); }
            float mi[3] = {0.0F, 0.0F, 0.0F};
            float ma[3] = {0.0F, 0.0F, 0.0F};
            if (const std::string* v = e.find("mins")) { (void)std::sscanf(v->c_str(), "%f %f %f", &mi[0], &mi[1], &mi[2]); }
            if (const std::string* v = e.find("maxs")) { (void)std::sscanf(v->c_str(), "%f %f %f", &ma[0], &ma[1], &ma[2]); }
            if (mi[0] == 0.0F && mi[1] == 0.0F && mi[2] == 0.0F) { mi[0] = mi[1] = mi[2] = -16.0F; }
            if (ma[0] == 0.0F && ma[1] == 0.0F && ma[2] == 0.0F) { ma[0] = ma[1] = ma[2] = 16.0F; }
            if (kleinFalle(*mdl) == "models/map_objects/ships/tie_bomber.md3") {
                mi[0] = mi[1] = mi[2] = -80.0F;
                ma[0] = ma[1] = ma[2] = 80.0F;
            }
            float skala[3] = {0.0F, 0.0F, 0.0F};
            bool mitSkala = false;
            if (const std::string* v = e.find("modelscale_vec"); v != nullptr &&
                std::sscanf(v->c_str(), "%f %f %f", &skala[0], &skala[1], &skala[2]) == 3 &&
                (skala[0] != 0.0F || skala[1] != 0.0F || skala[2] != 0.0F)) {
                mitSkala = true;
            } else if (const std::string* s1 = e.find("modelscale"); s1 != nullptr && std::atof(s1->c_str()) != 0.0) {
                skala[0] = skala[1] = skala[2] = static_cast<float>(std::atof(s1->c_str()));
                mitSkala = true;
            }
            if (mitSkala) {
                for (int q = 0; q < 2; ++q) {
                    mi[q] *= skala[q];
                    ma[q] *= skala[q];
                }
                ma[2] *= skala[2];
                const float alt = mi[2];
                mi[2] *= skala[2];
                o[2] += alt - mi[2];   // "adjust origin accordingly"
            }
            FallenModell m;
            m.entity = ei;
            m.pfad = kleinFalle(*mdl);
            for (int q = 0; q < 3; ++q) {
                m.mins[q] = o[q] + mi[q];
                m.maxs[q] = o[q] + ma[q];
            }
            m.festNachBruch = (sf & 4) != 0;
            w.modelle.push_back(m);
        }
    }
}

// Pruefung 4b: die Weltmatrix eines Modells im ghoul2-Feld der Figur (Waffe,
// Schwertgriff, Kinomodell). Am Bolzen: Figurstellung mal Bolzenmatrix
// (baueGriffWelt). An der Wurzel (AnbauDraw::anWurzel - G2API_AttachG2Model
// scheiterte): die Achsen des refEntity, AnglesToAxis(0, Gier, 0) mal
// modelScale (CG_Player), am Ursprung der Figur - wie jedes ungebundene
// Ghoul2-Modell (RootMatrix ist die Einheit, tr_ghoul2.cpp:2720-2765 OpenJK).
// false: der Bolzen fehlt (dann haengt die Engine nichts an).
bool anbauWelt(const ActorDraw& d, const AnbauDraw& an, const std::vector<BoneMatrix>& welt, const float fw[16],
               float gw[16]) {
    if (an.anWurzel) {
        const float w[3] = {0.0F, d.yaw + d.yawOffset, 0.0F};
        float achse[3][3];
        winkelZuAchsen(w, achse);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) { gw[r * 4 + c] = achse[c][r] * d.skala[c]; }
            gw[r * 4 + 3] = fw[r * 4 + 3];
            gw[12 + r] = 0.0F;
        }
        gw[15] = 1.0F;
        return true;
    }
    BoneMatrix hand{};
    if (d.anim == nullptr) { return false; }
    const int hs = surfaceIndex(*d.model, an.bolzen);
    if (hs >= 0) {
        if (!boltMatrix(*d.model, hs, welt, *d.anim, hand)) { return false; }
    } else {
        // Ein Knochen als Bolzen (G2_GetBoltMatrixLow: boneMatrix * BasePoseMat): `welt` hat die Grundstellung schon.
        const int kn = an.waffenHolster ? boneIndex(*d.anim, an.bolzen) : -1;
        if (kn < 0 || static_cast<std::size_t>(kn) >= welt.size()) { return false; }
        hand = welt[static_cast<std::size_t>(kn)];
        // G2API_GetBoltMatrix: VectorNormalize auf die drei Zeilen. Die Knochen tragen die Skalierung der .gla (0,64),
        // ohne das war die Waffe zu klein und der Versatz aus holster.cfg zu kurz: Sie steckte in der Figur.
        for (auto& zeile : hand.m) {
            const float laenge = std::sqrt(zeile[0] * zeile[0] + zeile[1] * zeile[1] + zeile[2] * zeile[2]);
            if (laenge > 0.0F) {
                for (int k = 0; k < 3; ++k) { zeile[k] /= laenge; }
            }
        }
    }
    gpu::baueGriffWelt(fw, hand, gw);
    if (an.holster) {
        // BONE_ANGLES_PREMULT auf der Wurzel des Griffs: Griffwelt * Drehung.
        float neu[16];
        const BoneMatrix& d2 = an.holsterDrehung;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 4; ++c) {
                float v = c == 3 ? gw[r * 4 + 3] : 0.0F;
                for (int k = 0; k < 3; ++k) { v += gw[r * 4 + k] * d2.m[k][c]; }
                neu[r * 4 + c] = v;
            }
        }
        for (int i = 0; i < 12; ++i) { gw[i] = neu[i]; }
        if (an.waffenHolster) {
            float ein[16];
            for (int i = 0; i < 16; ++i) { ein[i] = gw[i]; }
            g2WurzelWelt(ein, gw);
        }
    }
    return true;
}

// Ecken einer Flaeche im Raum der Welt.
void g2Ecken(const std::vector<GlmVertex>& verts, const std::vector<BoneMatrix>& skin, const float fw[16], std::vector<float>& ecken) {
    ecken.clear();
    ecken.reserve(verts.size() * 3U);
    for (const GlmVertex& v : verts) {
        float p[3] = {0.0F, 0.0F, 0.0F};
        for (int b = 0; b < 4; ++b) {
            const float wgt = v.weights[b];
            if (wgt == 0.0F || v.bones[b] >= skin.size()) { continue; }
            const BoneMatrix& bm = skin[v.bones[b]];
            for (int r = 0; r < 3; ++r) {
                p[r] += wgt * (bm.m[r][0] * v.xyz[0] + bm.m[r][1] * v.xyz[1] + bm.m[r][2] * v.xyz[2] + bm.m[r][3]);
            }
        }
        for (int r = 0; r < 3; ++r) {
            ecken.push_back(fw[r * 4] * p[0] + fw[r * 4 + 1] * p[1] + fw[r * 4 + 2] * p[2] + fw[r * 4 + 3]);
        }
    }
}

// G2_TraceModels fuer das Koerpermodell der Figur ai zur Zeit ms (dieselbe
// Knochenrechnung wie die Zeichnung). -1: kein Netz zu pruefen, 0/1: Treffer.
// Rc608: kollisionen gesetzt ist G2_COLLIDE (alle Dreiecke, Eintraege mit nummer,
// zurueck: wie viele); lodGrob: traceLod 10, die groebste Stufe; radius 0: G2_TracePolys.
int figurNetzTreffer(std::size_t ai, const ActorState& st, double ms, const float start[3], const float ende[3],
                     float radius, bool lodGrob = false, std::vector<G2Kollision>* kollisionen = nullptr, int nummer = -1) {
    if (ai >= g_app->actorAssets.size() || g_app->actorAssets.size() != g_app->scene.actors.size() ||
        !g_app->actorAssets[ai]) {
        return -1;
    }
    const Actor& a = g_app->scene.actors[ai];
    const App::ActorAssets& assets = *g_app->actorAssets[ai];
    ActorDraw d;
    d.figur = static_cast<int>(ai);
    std::vector<BoneMatrix> welt;
    float fw[16];
    // KAMPF b2b1: der Blick (Kopf, Hals und Rumpf ziehen mit) zur Zeit der Spur aus einem eigenen Stand wie bei den Schwertern
    // (figurKopfGierBei) - vorher der des zuletzt gezeichneten Bilds: die Spur hing davon ab, wohin die Zeitleiste zuletzt sprang
    // (BHED_KAMPF_B2B=0: wie vorher).
    if (kampfB2bAn()) {
        if (g_app->blickFolgenSpur.size() != g_app->scene.actors.size()) { g_app->blickFolgenSpur.assign(g_app->scene.actors.size(), App::BlickFolge{}); }
        App::BlickFolge& bf = g_app->blickFolgenSpur[ai];
        blickFolgeSchritt(bf, a, assets, ms);
        g_blickFest = bf.winkel;
    }
    const bool pose = figurPose(a, assets, st, ms, d, welt, fw);
    g_blickFest = nullptr;
    if (!pose) { return -1; }
    anbautenFuer(a, st, ms, d);
    std::vector<BoneMatrix> skin;
    gpu::baueKnochenmatrizen(welt, d.anim->bones, skin);
    const GlmModel& m = assets.model;
    // G2_TraceSurfaces: rekursiv ab der Wurzel; offFlags = Ueberschreibung
    // (die .skin mit "*off": G2SURFACEFLAG_OFF) oder die Flaggen der Hierarchie;
    // G2SURFACEFLAG_NODESCENDANTS (0x100) schneidet die Kinder ab.
    constexpr std::uint32_t kOhneKinder = 0x100U;
    const auto aus = [&m](std::size_t si) {
        const GlmSurface& sf = m.surfaces[si];
        return sf.skinnedOff ? GlmSurface::kFlagOff : sf.flags;
    };
    std::vector<float> ecken;
    std::vector<std::uint32_t> idx;
    int treffer = 0;
    // Pruefung 4b: ohne Ghoul2-Modell 0 kein Koerpernetz (G2_TraceModels
    // ueberspringt Modelle mit mModelindex -1).
    for (std::size_t si = 0; si < m.surfaces.size() && !d.ohneKoerper; ++si) {
        const GlmSurface& sf = m.surfaces[si];
        if (aus(si) != 0U || sf.verts.empty()) { continue; }
        bool abgeschnitten = false;
        for (int p = sf.parent, tiefe = 0; p >= 0 && static_cast<std::size_t>(p) < m.surfaces.size() && tiefe < 256;
             p = m.surfaces[static_cast<std::size_t>(p)].parent, ++tiefe) {
            if ((aus(static_cast<std::size_t>(p)) & kOhneKinder) != 0U) { abgeschnitten = true; }
        }
        if (abgeschnitten) { continue; }
        const std::vector<GlmVertex>& vs = lodGrob && !sf.grobVerts.empty() ? sf.grobVerts : sf.verts;
        const std::vector<std::uint32_t>& ix = lodGrob && !sf.grobVerts.empty() ? sf.grobIndexes : sf.indexes;
        g2Ecken(vs, skin, fw, ecken);
        idx.assign(ix.begin(), ix.end());
        if (kollisionen != nullptr) {
            G2Kollision vorlage;
            vorlage.flaeche = static_cast<int>(si);
            vorlage.entity = nummer;
            treffer += radius == 0.0F ? g2StrahlKollisionen(ecken, idx, start, ende, vorlage, *kollisionen)
                                      : g2RadiusKollisionen(ecken, idx, start, ende, radius, vorlage, *kollisionen);
        } else if (g2RadiusTreffer(ecken, idx, start, ende, radius)) {
            return 1;
        }
    }
    // rc605 (Rest): die weiteren Modelle des ghoul2-Felds (Waffe, Schwertgriff,
    // Kinomodell) an ihrem Bolzen - wie die Zeichnung (Griff am Handbolzen,
    // baueGriffWelt), Ecken starr im Raum des Modells.
    for (int ai2 = 0; ai2 < d.anbauten && !g_fallenOhneAnbau; ++ai2) {
        const AnbauDraw& an = d.anbau[static_cast<std::size_t>(ai2)];
        float gw[16];
        if (an.model == nullptr || !anbauWelt(d, an, welt, fw, gw)) { continue; }
        for (std::size_t si = 0; si < an.model->surfaces.size(); ++si) {
            const GlmSurface& sf = an.model->surfaces[si];
            if (sf.flags != 0U || sf.skinnedOff || sf.verts.empty()) { continue; }
            const std::vector<GlmVertex>& vs = lodGrob && !sf.grobVerts.empty() ? sf.grobVerts : sf.verts;
            const std::vector<std::uint32_t>& ix = lodGrob && !sf.grobVerts.empty() ? sf.grobIndexes : sf.indexes;
            ecken.clear();
            for (const GlmVertex& v : vs) {
                for (int r = 0; r < 3; ++r) {
                    ecken.push_back(gw[r * 4] * v.xyz[0] + gw[r * 4 + 1] * v.xyz[1] + gw[r * 4 + 2] * v.xyz[2] + gw[r * 4 + 3]);
                }
            }
            idx.assign(ix.begin(), ix.end());
            if (kollisionen != nullptr) {
                G2Kollision vorlage;
                vorlage.flaeche = static_cast<int>(si);
                vorlage.modell = ai2 + 1;
                vorlage.entity = nummer;
                treffer += radius == 0.0F ? g2StrahlKollisionen(ecken, idx, start, ende, vorlage, *kollisionen)
                                          : g2RadiusKollisionen(ecken, idx, start, ende, radius, vorlage, *kollisionen);
            } else if (g2RadiusTreffer(ecken, idx, start, ende, radius)) {
                ++g_app->fallenAnbauTreffer;
                return 1;
            }
        }
    }
    return treffer;
}

// Pruefung 4b: gi.trace der Vorschau mit Entity-Nummern - SV_Trace und
// SV_ClipMoveToEntities (code/server/sv_world.cpp OpenJK): die Welt zuerst
// (entityNum WORLD bei fraction < 1, NONE sonst; fraction 0 -> fertig), dann je
// Entity im Weg CM_TransformedBoxTrace und genau diese Regeln: allsolid bzw.
// startsolid setzen das Feld der Spur und die Nummer der Entity in IHRER Spur,
// die nur uebernommen wird, wenn ihre fraction kleiner ist (ein startsolid von
// vorher bleibt). Mit G2-Kollision (nicht fuer EG2_Collision 0) muss eine
// Entity mit Ghoul2-Modell, die die Spur gerade bekam, auch am Netz getroffen
// sein - sonst gilt die Spur von vorher. Hindernisse: die Brush-Entities am
// Stand der Mover-Simulation bzw. ihres Skripts, Fallen (CONTENTS_SHOTCLIP
// +-4), misc_model_breakable (Kasten), Geschuetze (Kasten, Ghoul2) und Figuren
// (Kasten, Ghoul2). Die Reihenfolge der Entities ist hier die der Arten, nicht
// die des Areal-Baums (zaehlt nur bei Gleichstand).
struct SchussSpurArt {
    std::size_t selbst = static_cast<std::size_t>(-1);   // passEntityNum (Kartenentity)
    int selbstFigur = -1;            // passEntityNum (Figur)
    bool g2 = true;                  // nicht EG2_Collision 0
    bool lodGrob = false;            // traceLod 10: die groebste Stufe
    std::vector<G2Kollision>* kollisionen = nullptr;   // G2_COLLIDE statt G2_RETURNONHIT
    bool figuren = true;             // KAMPF b2a: false - die Figuren nicht (die Geschosse der Kampfplaene: ihre Treffer sind Teil b2b)
    // KAMPF b2b1: die contents der Figuren (Ablauf::schussInhalt); false (BHED_KAMPF_B2B=0): wie vorher nur, ob sie zu sehen ist
    bool inhalt = kampfB2bAn();
    // KAMPF c2: nur Clients (NPCs und der Spieler) - eine Kartenentity, die das Skript bewegt (misc_model_breakable "obi_hilt" in md_dd), hat
    // keinen Koerper (CONTENTS_BODY, Ghoul2). Fuer die Schwerter; die Geschosse fuehren solche Entities weiter wie bisher (Befund).
    bool nurKlienten = false;
};
// KAMPF c2: ein Client (gclient_t) - der Spieler, eine Figur mit NPC_type oder aus einem NPC_-Spawner der Karte.
bool figurIstKlient(const Actor& a) {
    if (a.echterSpieler || !a.npcType.empty()) { return true; }
    if (a.kartenEntity < 0 || static_cast<std::size_t>(a.kartenEntity) >= g_app->map.entities.size()) { return true; }
    return g_app->map.entities[static_cast<std::size_t>(a.kartenEntity)].classname.rfind("NPC_", 0) == 0;
}
bool geschuetzHindernis(std::size_t ent, double ms, float lo[3], float hi[3]);
int geschuetzNetzTreffer(std::size_t ent, double ms, const float start[3], const float ende[3], float radius, bool lodGrob,
                         std::vector<G2Kollision>* kollisionen);
std::string geschuetzFlaechenName(const G2Kollision& k);
// KAMPF c2: die Regeln fuer eine Entity (SV_ClipMoveToEntities, sv_world.cpp:611-823 OJ, :649-860 MD) und die gemeinsame Figurenschleife
// als eigener Lauf - schussSpurBei und die Koerper in der Spur eines Schwerts (schwertKoerperSpur) gehen denselben Weg.
struct SpurLauf {
    SchussSpur& r;
    const SchussSpurArt& art;
    const float* start;
    const float* ende;
    const float* mins;
    const float* maxs;
    float lo[3]{};
    float hi[3]{};
    bool zaehlen = true;   // g_app->fallenKastenTreffer / fallenNetzTreffer (Selbsttest der Fallen)
    SpurLauf(SchussSpur& spur, const SchussSpurArt& a, const float s[3], const float e[3], const float mn[3], const float mx[3])
        : r(spur), art(a), start(s), ende(e), mins(mn), maxs(mx) {
        for (int q = 0; q < 3; ++q) {
            lo[q] = std::min(start[q], ende[q]) + mins[q] - 1.0F;
            hi[q] = std::max(start[q], ende[q]) + maxs[q] + 1.0F;
        }
    }
    // Die Regeln fuer eine Entity. Zurueck: trace.entityNum == touch->s.number, die
    // Ghoul2-Pruefung ist dran. "clip->trace = trace" nimmt auch G2CollisionMap der
    // kuerzeren Spur (leer).
    bool nimm(SchussSpur t, int nummer) {
        bool diese = false;
        // KAMPF c2: allsolid bzw. startsolid geben clip->trace die Nummer dieser Entity, wenn die Spur nicht schon allsolid bzw.
        // startsolid war ("We didn't come in here all solid, so set the clip->trace's entityNum", sv_world.cpp:694-711 OJ, :731-748 MD) -
        // bis c2 nur ueber die kuerzere fraction (BHED_KAMPF_C2=0: wie vorher). Eine Klinge beginnt oft im Kasten des anderen.
        if (t.allsolid) {
            if (kampfC2An() && !r.allsolid) { r.entity = nummer; }
            r.allsolid = true;
            diese = true;
        } else if (t.startsolid) {
            if (kampfC2An() && !r.startsolid) { r.entity = nummer; }
            r.startsolid = true;
            diese = true;
        }
        if (t.fraction < r.fraction) {
            const bool alt = r.startsolid;
            t.entity = nummer;
            r = t;
            if (alt) { r.startsolid = true; }
            if (art.kollisionen != nullptr) { art.kollisionen->clear(); }
            diese = true;
        }
        return diese;
    }
    [[nodiscard]] SchussSpur ausKasten(const KastenSpur& ks) const {
        SchussSpur t;
        t.allsolid = ks.allsolid;
        t.startsolid = ks.startsolid;
        t.fraction = ks.fraction;
        for (int q = 0; q < 3; ++q) {
            t.endpos[q] = start[q] + ks.fraction * (ende[q] - start[q]);
            t.normale[q] = ks.normale[q];
        }
        return t;
    }
    [[nodiscard]] bool weit(const float kmin[3], const float kmax[3]) const {
        for (int q = 0; q < 3; ++q) {
            if (kmax[q] + 1.0F < lo[q] || kmin[q] - 1.0F > hi[q]) { return true; }
        }
        return false;
    }
    // Ghoul2: hat die Entity die Spur gerade bekommen, muss das Netz getroffen sein -
    // sonst die Spur von vorher (samt ihren Kollisionen), sonst kommt die Normale des
    // naechsten Eintrags dieser Entity in plane.normal (sv_world.cpp:732-815 OpenJK).
    // netz: -1 kein Netz zu pruefen (der Kasten gilt), sonst die Treffer.
    void mitNetz(const SchussSpur& t, int nummer, const std::function<int(std::vector<G2Kollision>*)>& netz) {
        const SchussSpur vorher = r;
        std::vector<G2Kollision> kollVorher;
        if (art.kollisionen != nullptr) { kollVorher = *art.kollisionen; }
        if (!nimm(t, nummer) || !art.g2) { return; }
        const std::size_t alt = art.kollisionen != nullptr ? art.kollisionen->size() : 0U;
        const int n = netz(art.kollisionen);
        if (n < 0) {
            if (zaehlen) { ++g_app->fallenKastenTreffer; }
            return;
        }
        if (art.kollisionen != nullptr ? art.kollisionen->size() <= alt : n == 0) {
            r = vorher;
            if (art.kollisionen != nullptr) { *art.kollisionen = kollVorher; }
            return;
        }
        if (zaehlen) { ++g_app->fallenNetzTreffer; }
        if (art.kollisionen != nullptr) {
            const G2Kollision* erste = nullptr;
            for (const G2Kollision& k : *art.kollisionen) {
                if (k.entity == nummer && (erste == nullptr || k.abstand < erste->abstand)) { erste = &k; }
            }
            if (erste != nullptr) {
                for (int q = 0; q < 3; ++q) { r.normale[q] = erste->normale[q]; }
            }
        }
    }
    void figuren(double ms);
};
void SpurLauf::figuren(double ms) {
    const FallenWelt& w = g_fallenWelt;
    for (std::size_t fi = 0; fi < w.figuren.size(); ++fi) {
        const std::size_t ai = w.figuren[fi];
        if (r.allsolid || !art.figuren) { break; }
        if (static_cast<int>(ai) == art.selbstFigur) { continue; }
        const Actor& a = g_app->scene.actors[ai];
        if (art.nurKlienten && !figurIstKlient(a)) { continue; }
        const ActorState st = a.at(ms);
        // KAMPF b2b1: SV_ClipMoveToEntities nimmt eine Entity nur mit clip->contentmask & touch->contents (sv_world.cpp:635 OpenJK) - alle
        // Spuren hier haben MASK_SHOT (G_RunMissile: clipmask aus CreateMissile; turret_find_enemies g_turret.cpp:509 OJ; laserTrapThink
        // wp_trip_mine.cpp:153 OJ), das CONTENTS_BODY und CONTENTS_CORPSE enthaelt (bg_public.h:724 OJ, :1016 MD). Die contents der Figur
        // stehen im Ablauf (Ablauf::schussInhalt): SET_INVISIBLE true -> 0 (auch wieder sichtbar), SET_SOLID false -> CONTENTS_CORPSE
        // (unsichtbar 0), SET_SOLID true -> CONTENTS_BODY (auch unsichtbar), SFB_NOTSOLID 0. Vorher (BHED_KAMPF_B2B=0) zaehlte nur, ob
        // sie zu sehen ist; das gilt noch fuer Figuren, die der Ablauf nicht kennt.
        if (st.removed) { continue; }
        if (art.inhalt && fi < w.figurInhaltDa.size() && w.figurInhaltDa[fi] != 0) {
            if (a.nieGespawnt || (a.erscheintMs >= 0.0 && ms < a.erscheintMs)) { continue; }
            bool inhalt = false;
            for (const auto& [ab, an] : w.figurInhalt[fi]) {
                if (ab > ms + 1e-6) { break; }
                inhalt = an;
            }
            if (!inhalt) { continue; }
        } else if (!st.visible && !st.nurUnsichtbar) {
            // Eine Droiden-Leiche mit EF_NODRAW bleibt fuer die Spur da (Inhalt CONTENTS_CORPSE bis G_FreeEntity).
            continue;
        }
        const float hb = a.halbBreite;
        const float kmin[3] = {st.pos[0] - hb, st.pos[1] - hb, st.pos[2] - 24.0F};
        const float kmax[3] = {st.pos[0] + hb, st.pos[1] + hb, st.pos[2] + (st.crouched ? 16.0F : a.hoeheOben)};
        if (weit(kmin, kmax)) { continue; }
        const int nummer = kSchussFigur + static_cast<int>(ai);
        mitNetz(ausKasten(figurKastenSpur(start, ende, mins, maxs, kmin, kmax)), nummer, [&](std::vector<G2Kollision>* k) {
            return figurNetzTreffer(ai, st, ms, start, ende, (maxs[0] - mins[0]) / 2.0F, art.lodGrob, k, nummer);
        });
    }
}
SchussSpur schussSpurBei(double ms, const float start[3], const float mins[3], const float maxs[3], const float ende[3],
                         const SchussSpurArt& art) {
    SchussSpur r;
    for (int q = 0; q < 3; ++q) { r.endpos[q] = ende[q]; }
    const FallenWelt& w = g_fallenWelt;
    if (!w.k) { return r; }
    const KollisionsSpur welt = kollisionsSpur(*w.k, start, mins, maxs, ende, kMaskeSchussWelt);
    r.allsolid = welt.allsolid;
    r.startsolid = welt.startsolid;
    r.fraction = welt.fraction;
    r.flaechenFlags = welt.flaeche;
    for (int q = 0; q < 3; ++q) {
        r.endpos[q] = welt.endpos[static_cast<std::size_t>(q)];
        r.normale[q] = welt.normale[static_cast<std::size_t>(q)];
    }
    r.entity = r.fraction != 1.0F ? kSchussWelt : kSchussKeine;
    if (r.fraction == 0.0F) { return r; }   // "blocked immediately by the world"
    SpurLauf lauf(r, art, start, ende, mins, maxs);
    const auto nimm = [&lauf](const SchussSpur& t, int nummer) { return lauf.nimm(t, nummer); };
    const auto ausKasten = [&lauf](const KastenSpur& ks) { return lauf.ausKasten(ks); };
    const auto weit = [&lauf](const float kmin[3], const float kmax[3]) { return lauf.weit(kmin, kmax); };
    const auto mitNetz = [&lauf](const SchussSpur& t, int nummer, const std::function<int(std::vector<G2Kollision>*)>& netz) {
        lauf.mitNetz(t, nummer, netz);
    };
    const float* lo = lauf.lo;
    const float* hi = lauf.hi;
    for (const FallenBrush& b : w.brushes) {
        if (r.allsolid) { break; }
        if (b.entity == art.selbst) { continue; }
        float ort[3] = {b.ort0[0], b.ort0[1], b.ort0[2]};
        float winkel[3] = {0.0F, 0.0F, 0.0F};
        if (b.skript != nullptr) {
            const ActorState st = b.skript->at(ms);
            if (!st.visible) { continue; }
            for (int q = 0; q < 3; ++q) {
                ort[q] = st.pos[q];
                winkel[q] = st.angles[q];
            }
        } else {
            const MoverSim::Stand m = g_app->moverSim.at(b.modell, ms);
            if (m.bekannt) {
                if (!m.sichtbar) { continue; }
                for (int q = 0; q < 3; ++q) {
                    ort[q] = m.origin[q];
                    winkel[q] = m.angles[q];
                }
            }
        }
        bool fern = false;
        for (int q = 0; q < 3; ++q) {
            if (ort[q] + b.radius < lo[q] || ort[q] - b.radius > hi[q]) { fern = true; }
        }
        if (fern) { continue; }
        const KollisionsSpur k = kollisionsSpur(*w.k, start, mins, maxs, ende, kMaskeSchussWelt, b.modell, ort, winkel);
        SchussSpur t;
        t.allsolid = k.allsolid;
        t.startsolid = k.startsolid;
        t.fraction = k.fraction;
        t.flaechenFlags = k.flaeche;
        for (int q = 0; q < 3; ++q) {
            t.endpos[q] = k.endpos[static_cast<std::size_t>(q)];
            t.normale[q] = k.normale[static_cast<std::size_t>(q)];
        }
        (void)nimm(t, static_cast<int>(b.entity));
    }
    // rc605 (Rest): andere Fallen (CONTENTS_SHOTCLIP, -4..4) und
    // misc_model_breakable (CM_TempBoxModel, Winkel 0) - Punkt-Entities ohne
    // Ghoul2: der Kasten gilt.
    for (const FallenMine& fm : w.minen) {
        if (r.allsolid) { break; }
        if (fm.entity == art.selbst || ms >= fm.wegMs) { continue; }
        const float kmin[3] = {fm.ort[0] - 4.0F, fm.ort[1] - 4.0F, fm.ort[2] - 4.0F};
        const float kmax[3] = {fm.ort[0] + 4.0F, fm.ort[1] + 4.0F, fm.ort[2] + 4.0F};
        if (weit(kmin, kmax)) { continue; }
        const float alt = r.fraction;
        (void)nimm(ausKasten(figurKastenSpur(start, ende, mins, maxs, kmin, kmax)), static_cast<int>(fm.entity));
        if (r.fraction < alt) { ++g_app->fallenFallenTreffer; }
    }
    for (const FallenModell& fm : w.modelle) {
        if (r.allsolid) { break; }
        if (fm.entity == art.selbst) { continue; }
        // Vor dem Bruch dieses Bilds: der Schuss, der es zerbricht, trifft es noch.
        const MoverSim::ModellStand bs = g_app->moverSim.modellAt(fm.entity, ms - 0.5);
        const bool gebrochen = bs.bekannt && (!bs.sichtbar || bs.modell != fm.pfad);
        if (gebrochen && !fm.festNachBruch) { continue; }
        if (weit(fm.mins, fm.maxs)) { continue; }
        const float alt = r.fraction;
        (void)nimm(ausKasten(figurKastenSpur(start, ende, mins, maxs, fm.mins, fm.maxs)), static_cast<int>(fm.entity));
        if (r.fraction < alt) { ++g_app->fallenModellTreffer; }
    }
    // Pruefung 4b: Geschuetze (misc_turret: CONTENTS_BODY, misc_sentry_turret:
    // CONTENTS_SHOTCLIP|CONTENTS_CORPSE) - Kasten und Ghoul2-Modell.
    for (const GeschuetzLauf& gl : g_app->geschuetzSim.laeufe()) {
        if (r.allsolid) { break; }
        const auto ei = static_cast<std::size_t>(gl.daten.nummer);
        float kmin[3];
        float kmax[3];
        if (ei == art.selbst || !geschuetzHindernis(ei, ms, kmin, kmax) || weit(kmin, kmax)) { continue; }
        mitNetz(ausKasten(figurKastenSpur(start, ende, mins, maxs, kmin, kmax)), static_cast<int>(ei), [&](std::vector<G2Kollision>* k) {
            return geschuetzNetzTreffer(ei, ms, start, ende, (maxs[0] - mins[0]) / 2.0F, art.lodGrob, k);
        });
    }
    lauf.figuren(ms);
    // G2API_CollisionDetect: qsort nach Abstand; die Flaeche liest G_RunMissile aus dem
    // ersten Eintrag (mFlags: G2_RadiusTracePolys setzt immer G2_FRONTFACE).
    if (art.kollisionen != nullptr && !art.kollisionen->empty()) {
        std::stable_sort(art.kollisionen->begin(), art.kollisionen->end(),
                         [](const G2Kollision& x, const G2Kollision& y) { return x.abstand < y.abstand; });
        const G2Kollision& k = art.kollisionen->front();
        r.flaeche = geschuetzFlaechenName(k);
        for (int q = 0; q < 3; ++q) { r.g2Punkt[q] = k.punkt[q]; }
    }
    return r;
}

// g2 false: EG2_Collision 0 (G2_NOCOLLIDE) - nur der Kasten der Figur
// (fx_target_beam_fire, g_fx.cpp:1039 OpenJK).
LaserfalleSpur laserfalleSpurBei(double ms, const float start[3], const float mins[3], const float maxs[3],
                                 const float ende[3], std::size_t selbst, bool g2 = true) {
    SchussSpurArt art;
    art.selbst = selbst;
    art.g2 = g2;
    const SchussSpur s = schussSpurBei(ms, start, mins, maxs, ende, art);
    LaserfalleSpur r;
    for (int q = 0; q < 3; ++q) {
        r.endpos[q] = s.endpos[q];
        r.normale[q] = s.normale[q];
    }
    r.startsolid = s.startsolid;
    r.figur = s.entity >= kSchussFigur;
    r.figurNr = r.figur ? s.entity - kSchussFigur : -1;
    r.entity = s.entity;
    return r;
}
}  // namespace

// KAMPF b2a (gui/app_schuss.cpp): gi.trace( &tr, currentOrigin, mins, maxs, origin, owner, clipmask, G2_COLLIDE, 10 ) von G_RunMissile
// (g_missile.cpp:1359-1360 OJ, :3632-3633 MD) zur Zeit ms - die Welt, die Brush-Entities dort, wo sie dann stehen, Fallen, Modelle und
// Geschuetze; ohne die Figuren (Teil b2b). Ohne Kollisionskarte trifft sie nichts.
SchussSpur geschossSpurOhneFiguren(double ms, const float start[3], const float mins[3], const float maxs[3], const float ende[3]) {
    SchussSpurArt art;
    art.figuren = false;
    art.lodGrob = true;   // traceLod 10
    return schussSpurBei(ms, start, mins, maxs, ende, art);
}
// KAMPF b2b1: dieselbe Spur MIT den Figuren (Kasten, dann das Netz: G2_COLLIDE wie GeschuetzSim::fliege) - passEntityNum ist der
// Schuetze (selbstFigur, Index in scene.actors), nach G_BounceMissile keiner (-1: owner = NULL). SchussSpur::flaeche und g2Punkt nennen
// die erste Kollision am Netz (G2CollisionMap[0]).
SchussSpur geschossSpurMitFiguren(double ms, const float start[3], const float mins[3], const float maxs[3], const float ende[3], int selbstFigur,
                                  bool inhalt) {
    SchussSpurArt art;
    art.selbstFigur = selbstFigur;
    art.inhalt = inhalt;
    art.lodGrob = true;   // traceLod 10
    std::vector<G2Kollision> koll;
    art.kollisionen = &koll;
    return schussSpurBei(ms, start, mins, maxs, ende, art);
}
std::uint64_t geschossSpurStand() { return g_fallenWeltStand; }

// KAMPF c2: die Koerper in der Spur eines Schwerts (WP_SaberDamageForTrace: gi.trace( &tr, start, mins, maxs, end2, ignore,
// MASK_SHOT|CONTENTS_LIGHTSABER, G2_COLLIDE, 10 ), wp_saber.cpp:2506/2517 OJ, :5490/5494 MD) - die gemeinsame Figurenschleife,
// fortgesetzt von der Spur t, die saberkontakt.cpp mit Welt und Schwertkaesten begann. passEntityNum ist der Angreifer (selbst); seine
// Schwert-Entity ist ein Schwertkasten (dort schon ausgelassen). traceLod 10, die contents der Figuren wie bei den Geschossen.
void schwertKoerperSpur(double ms, const float a[3], const float b[3], const float mins[3], const float maxs[3], int selbst, bool g2,
                        SaberSpur& t, int& koerper, std::vector<SaberKoerperKollision>& aus) {
    koerper = -1;
    if (!g_fallenWelt.k) { return; }
    constexpr int kNiemand = -0x7000;   // die Spur gehoert (noch) Welt oder Schwert - die Figurenschleife kennt nur Figuren
    SchussSpur r;
    r.allsolid = t.allsolid;
    r.startsolid = t.startsolid;
    r.fraction = t.fraction;
    for (int q = 0; q < 3; ++q) {
        r.endpos[q] = t.endpos[q];
        r.normale[q] = t.normale[q];
    }
    r.flaechenFlags = t.flaeche;
    r.entity = kNiemand;
    SchussSpurArt art;
    art.selbstFigur = selbst;
    art.g2 = g2;
    art.lodGrob = true;   // traceLod 10
    art.inhalt = true;    // die contents der Figuren (KAMPF b2b1)
    art.nurKlienten = true;
    std::vector<G2Kollision> koll;
    if (g2) { art.kollisionen = &koll; }
    SpurLauf lauf(r, art, a, b, mins, maxs);
    lauf.zaehlen = false;
    lauf.figuren(ms);
    if (r.entity == kNiemand) {
        // keine Figur nahm die Spur - ein startsolid/allsolid eines Kastens bleibt (wie clip->trace.startsolid)
        t.allsolid = r.allsolid;
        t.startsolid = r.startsolid;
        return;
    }
    if (r.entity < kSchussFigur) { return; }
    koerper = r.entity - kSchussFigur;
    t.allsolid = r.allsolid;
    t.startsolid = r.startsolid;
    t.fraction = r.fraction;
    for (int q = 0; q < 3; ++q) {
        t.endpos[q] = r.endpos[q];
        t.normale[q] = r.normale[q];
    }
    t.welt = false;
    t.brushModell = false;
    // G2API_CollisionDetect: qsort nach Abstand (G2_API.cpp OJ); WP_SaberDamageEffects geht die Map der Reihe nach durch
    std::stable_sort(koll.begin(), koll.end(), [](const G2Kollision& x, const G2Kollision& y) { return x.abstand < y.abstand; });
    for (const G2Kollision& k : koll) {
        SaberKoerperKollision s;
        s.figur = k.entity >= kSchussFigur ? k.entity - kSchussFigur : -1;
        s.abstand = k.abstand;
        for (int q = 0; q < 3; ++q) {
            s.punkt[q] = k.punkt[q];
            s.normale[q] = k.normale[q];
        }
        s.flaeche = k.flaeche;
        s.modell = k.modell;
        s.vorn = k.vorn;
        s.flaechenName = geschuetzFlaechenName(k);
        aus.push_back(std::move(s));
    }
}

// --- rc604 fix604b (B5): der Strahl der misc_trip_mine ----------------
//
// CG_General (code/cgame/cg_ents.cpp:754-795 OpenJK) spielt bei EF_FIRING in
// JEDEM Bild "tripMine/laser" an origin + 6.6 * axis[0] - eine Kopie, deren
// line1/line2 origin2 auf pos4 gesetzt ist (cheapOrg2Calc: Weltlage) - und
// "tripMine/laserImpactGlow" an pos4. Ohne life leben die Teilchen 50 ms
// (Vorgabe der Vorlage): als Wiederholung alle 50 ms, solange der Strahl
// mit diesem pos4 steht.
//
// rc604: wann und bis wohin, rechnet laserfalleLauf (bhed/mover.h) Denkbild
// fuer Denkbild (laserTrapThink alle FRAMETIME): die Spur laeuft gegen die
// Welt, die Brush-Modelle dort, wo sie dann stehen, und die Figuren (Kasten,
// dann G2_RadiusTracePolys am Netz) - siehe laserfalleSpurBei. Eine Figur im
// Strahl laesst die Falle explodieren (WP_Explode: "tripMine/explosion",
// die Schleife aus, nach 50 ms ist sie fort). Die uses (misc_trip_mine_
// activate) kommen aus der Mover-Simulation: START_OFF wird scharf, eine
// scharfe Falle geht aus.
// --- rc604: Wachgeschuetz und Ionenkanone bewegen sich wie im Spiel ---------
//
// misc_sentry_turret (SP_PAS, code/game/g_turret.cpp:1784-1890 OpenJK): das
// erste pas_think (spawn + 1000, nach pas_use + 50) klappt das psgun.glm auf -
// G2API_SetBoneAnimIndex(rootBone, 0, 11, BONE_ANIM_OVERRIDE_FREEZE, 0.8)
// (:1626-1633). misc_ion_cannon (ion_cannon_think, :1930-1976): je Schuss
// G_PlayEffect("env/ion_cannon") am Bolzen *flash02 (Ort und POSITIVE_Y der
// Bolzenmatrix mit s.angles, s.origin und modelScale 2 zur Zeit des Schusses),
// dann die Animation 0..8 mit 0.6. Die Zeiten rechnen pasAufklappenMs und
// ionenkanoneLauf (bhed/mover.h); die uses kommen aus der Mover-Simulation.
// rc605 FU4: das Schwenken des Wachgeschuetzes ohne Feind (pas_think: bone_hinge
// per G2API_SetBoneAngles, BONE_ANGLES_POSTMULT) - pasSchwenkLauf (bhed/mover.h)
// und geschuetzKnochen. Rc608: alles mit einem Feind rechnet GeschuetzSim
// (app_view3d_geschuetz.inc). Nicht nachgebildet: G_UseTargets2 (target2) der Ionenkanone.
bool geschuetzKnochen(const App::ActorAssets& as, const std::vector<KnochenAnim>& anims, double ms,
                      std::vector<BoneMatrix>& welt, std::vector<BoneMatrix>& skin,
                      const std::vector<PasSchwenk>* schwenk = nullptr) {
    const App::Skeleton* sk = skeletonFor(as.model);
    if (sk == nullptr || sk->anim.empty()) { return false; }
    // rc605 FU4: pas_think ohne Feind - G2API_SetBoneAngles("bone_hinge",
    // (0, 0, speed - s.angles[YAW]), BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z,
    // POSITIVE_X) vom letzten think vor ms (g_turret.cpp:2118-2123 MD). G2_Generate_
    // Matrix: up POSITIVE_Y -> newAngles[1] = angles[0], left POSITIVE_Z ->
    // newAngles[0] = angles[1], forward POSITIVE_X -> newAngles[2] = angles[2];
    // Create_Matrix = AnglesToAxis als Spalten (G2_misc.cpp:1691-1712 OpenJK).
    // bone_barrel/bone_gback bekommen (-random, 0, 0) = 0: keine Aenderung.
    std::vector<std::pair<int, BoneMatrix>> nachMal;
    if (schwenk != nullptr) {
        const PasSchwenk* letzter = nullptr;
        for (const PasSchwenk& p : *schwenk) {
            if (p.ms > ms) { break; }
            letzter = &p;
        }
        if (letzter != nullptr) {
            int scharnier = -1;
            for (std::size_t b = 0; b < sk->anim.bones.size(); ++b) {
                const std::string& kn = sk->anim.bones[b].name;
                if (kn.size() == 10 && std::equal(kn.begin(), kn.end(), "bone_hinge", [](char x, char y) {
                        return std::tolower(static_cast<unsigned char>(x)) == y;
                    })) {
                    scharnier = static_cast<int>(b);
                }
            }
            if (scharnier >= 0) {
                const float w[3] = {0.0F, 0.0F, letzter->gier};
                float achse[3][3];
                winkelZuAchsen(w, achse);
                BoneMatrix m = BoneMatrix::identity();
                for (int r = 0; r < 3; ++r) {
                    for (int c = 0; c < 3; ++c) { m.m[r][c] = achse[c][r]; }
                    m.m[r][3] = 0.0F;
                }
                nachMal.emplace_back(scharnier, m);
            }
        }
    }
    // Die zuletzt begonnene Animation gilt (G2API_SetBoneAnimIndex ersetzt
    // die vorige); vorher steht der Knochen auf Bild 0 (G2_TransformGhoulBones).
    int bild = 0;
    int naechstes = 0;
    float lerp = 0.0F;
    for (const KnochenAnim& a : anims) {
        if (a.startMs > ms) { break; }
        g2Bild(a, ms, bild, naechstes, lerp);
    }
    sk->anim.worldMatricesLerp(bild, naechstes, lerp, {}, nachMal, welt);
    if (welt.empty()) { return false; }
    gpu::baueKnochenmatrizen(welt, sk->anim.bones, skin);
    return true;
}

// rc605 FU4 (Selbsttest geschuetzanim): um wie viel Grad der Schwenk den
// Knochen `knochen` des Wachgeschuetzes `ent` bei ms gegen die Stellung ohne
// G2API_SetBoneAngles dreht (Winkel der Drehung zwischen beiden Matrizen;
// -1: kein Modell, keine Animation, kein Knochen).
float pasKnochenDrehung(std::size_t ent, double ms, const std::string& knochen) {
    const App::ActorAssets* as = gegenstandGlmFuer("models/items/psgun.glm");
    const auto ga = g_app->geschuetzAnims.find(ent);
    const auto ps = g_app->pasSchwenks.find(ent);
    const App::Skeleton* sk = as != nullptr ? skeletonFor(as->model) : nullptr;
    if (as == nullptr || sk == nullptr || ga == g_app->geschuetzAnims.end() || ps == g_app->pasSchwenks.end()) { return -1.0F; }
    std::vector<BoneMatrix> w1;
    std::vector<BoneMatrix> s1;
    std::vector<BoneMatrix> w2;
    std::vector<BoneMatrix> s2;
    if (!geschuetzKnochen(*as, ga->second, ms, w1, s1, nullptr) || !geschuetzKnochen(*as, ga->second, ms, w2, s2, &ps->second)) {
        return -1.0F;
    }
    // Namen ohne Gross/Klein (G2_Find_Bone: Q_stricmp); "*kind": das erste Kind
    // von bone_hinge.
    const auto gleich = [](const std::string& x, const std::string& y) {
        return x.size() == y.size() && std::equal(x.begin(), x.end(), y.begin(), [](char p, char q) {
                   return std::tolower(static_cast<unsigned char>(p)) == std::tolower(static_cast<unsigned char>(q));
               });
    };
    int scharnier = -1;
    for (std::size_t b = 0; b < sk->anim.bones.size(); ++b) {
        if (gleich(sk->anim.bones[b].name, "bone_hinge")) { scharnier = static_cast<int>(b); }
    }
    for (std::size_t b = 0; b < sk->anim.bones.size() && b < w1.size() && b < w2.size(); ++b) {
        const bool treffer = knochen == "*kind" ? (scharnier >= 0 && sk->anim.bones[b].parent == scharnier)
                                                : gleich(sk->anim.bones[b].name, knochen);
        if (!treffer) { continue; }
        // Spur von R1^T * R2 nach Normieren der Spalten: cos = (Spur - 1) / 2.
        double spur = 0.0;
        for (int c = 0; c < 3; ++c) {
            double l1 = 0.0;
            double l2 = 0.0;
            double d = 0.0;
            for (int r = 0; r < 3; ++r) {
                l1 += static_cast<double>(w1[b].m[r][c]) * w1[b].m[r][c];
                l2 += static_cast<double>(w2[b].m[r][c]) * w2[b].m[r][c];
                d += static_cast<double>(w1[b].m[r][c]) * w2[b].m[r][c];
            }
            spur += (l1 > 0.0 && l2 > 0.0) ? d / std::sqrt(l1 * l2) : 0.0;
        }
        return static_cast<float>(std::acos(std::clamp((spur - 1.0) / 2.0, -1.0, 1.0)) * 180.0 / 3.14159265358979323846);
    }
    return -1.0F;
}

void geschuetzeOhneZieleRechnen();

void geschuetzeTakten() {
    g_app->geschuetzAnims.clear();
    g_app->pasSchwenks.clear();   // rc605 FU4
    g_app->ionenSchuesse = 0;
    const double endeMs = std::max(g_app->camTrack.durationMs, g_app->timeline.practicalEndMs) + 5000.0;
    const bool md = regelwerkMovieDuels();
    const std::string fxPfad = "effects/env/ion_cannon.efx";
    for (std::size_t i = 0; i < g_app->map.entities.size(); ++i) {
        const MapEntity& e = g_app->map.entities[i];
        const bool ion = e.classname == "misc_ion_cannon";
        if (!ion || !kartenpruefung::imSpiel(e.classname, md) || !gespawntImSpiel(e) || e.origin.empty()) {
            continue;
        }
        int sf = 0;
        if (const std::string* s = e.find("spawnflags")) { sf = std::atoi(s->c_str()); }
        std::vector<double> uses;
        for (const auto& [ent, ms] : g_app->moverSim.entityUses()) {
            if (ent == i) { uses.push_back(ms); }
        }
        std::stable_sort(uses.begin(), uses.end());
        IonenkanoneEingabe ein;
        ein.startOff = (sf & 1) != 0;
        ein.bursts = (sf & 2) != 0;
        const auto zahl = [&e](const char* k) {
            const std::string* v = e.find(k);
            return v == nullptr ? 0.0F : static_cast<float>(std::atof(v->c_str()));
        };
        ein.wait = zahl("wait");
        ein.random = zahl("random");
        ein.delay = static_cast<float>(static_cast<int>(zahl("delay")));   // FOFS(delay) ist int
        ein.spawnMs = kNavKartenSpawnMs;
        ein.uses = uses;
        ein.endeMs = endeMs;
        ein.saat = static_cast<std::uint64_t>(i) * 0x9e3779b97f4a7c15ULL + 0x632be59bd9b4e019ULL;
        const IonenkanoneErgebnis lr = ionenkanoneLauf(ein);
        std::vector<KnochenAnim>& anims = g_app->geschuetzAnims[i];
        if (lr.schuesse.empty()) { continue; }
        const App::ActorAssets* as = gegenstandGlmFuer("models/map_objects/imp_mine/ion_cannon.glm");
        const bool fx = ladeEffektDatei(fxPfad, "env/ion_cannon");
        float ort[3] = {0.0F, 0.0F, 0.0F};
        float w[3] = {0.0F, 0.0F, 0.0F};
        (void)std::sscanf(e.origin.c_str(), "%f %f %f", &ort[0], &ort[1], &ort[2]);
        if (const std::string* a = e.find("angles")) {
            (void)std::sscanf(a->c_str(), "%f %f %f", &w[0], &w[1], &w[2]);
        } else if (const std::string* a1 = e.find("angle")) {
            w[1] = static_cast<float>(std::atof(a1->c_str()));
        }
        float achse[3][3];
        winkelZuAchsen(w, achse);
        const int bolzen = as != nullptr ? surfaceIndex(as->model, "*flash02") : -1;
        std::vector<BoneMatrix> welt;
        std::vector<BoneMatrix> skin;
        for (std::size_t k = 0; k < lr.schuesse.size(); ++k) {
            const double t = lr.schuesse[k];
            const App::Skeleton* sk = as != nullptr ? skeletonFor(as->model) : nullptr;
            if (fx && as != nullptr && sk != nullptr && bolzen >= 0 && geschuetzKnochen(*as, anims, t, welt, skin)) {
                BoneMatrix b{};
                if (boltMatrix(as->model, bolzen, welt, sk->anim, b)) {
                    g2WurzelBolzen(b);
                    EffectInstance x;
                    x.effect = &g_app->effects[fxPfad];
                    float laenge = 0.0F;
                    for (int r = 0; r < 3; ++r) {
                        // modelScale 2 (SP_misc_ion_cannon), AnglesToAxis(s.angles).
                        x.origin[r] = ort[r];
                        x.normal[r] = 0.0F;
                        for (int q = 0; q < 3; ++q) {
                            x.origin[r] += achse[q][r] * 2.0F * b.m[q][3];
                            x.normal[r] += achse[q][r] * b.m[q][1];
                        }
                        laenge += x.normal[r] * x.normal[r];
                    }
                    laenge = std::sqrt(laenge);
                    for (float& n : x.normal) { n = laenge > 0.0F ? n / laenge : 0.0F; }
                    x.startMs = t;
                    x.loops = false;
                    x.seed = static_cast<unsigned>(i * 2654435761U + k * 40503U) | 1U;
                    g_app->effectRunners.push_back(x);
                    ++g_app->ionenSchuesse;
                }
            }
            anims.push_back(KnochenAnim{t, 0, 8, 0.6F});
        }
        diag::detail("misc_ion_cannon #" + std::to_string(i) + ": " + std::to_string(lr.schuesse.size()) +
                     " Schuesse, der erste bei " + std::to_string(static_cast<int>(lr.schuesse.front())) + " ms");
    }
    // Rc608: misc_sentry_turret, misc_turret und misc_turretG2 (GeschuetzSim).
    geschuetzeOhneZieleRechnen();
}

// rc605 (Rest) Selbsttest: G2_TraceModels einer Figur (Netz der Figur, mit oder
// ohne die Modelle am Bolzen) fuer eine Spur mit Radius 4 (Kasten -4..4).
int fallenFigurProbe(std::size_t ai, double ms, const float start[3], const float ende[3], bool mitAnbau) {
    if (ai >= g_app->scene.actors.size()) { return -1; }
    const ActorState st = g_app->scene.actors[ai].at(ms);
    g_fallenOhneAnbau = !mitAnbau;
    const int r = figurNetzTreffer(ai, st, ms, start, ende, 4.0F);
    g_fallenOhneAnbau = false;
    return r;
}

// rc605 (Rest) Selbsttest: die Spur von laserTrapThink der Falle `entity` zur
// Zeit ms (neuBauen: die Hindernisse vorher aus den Entities neu lesen).
bool fallenStrahlProbe(std::size_t entity, double ms, float ende[3], float normale[3], bool neuBauen) {
    if (neuBauen) { fallenWeltBauen(); }
    TripMineLage tl;
    if (entity >= g_app->map.entities.size() || !tripMineLage(g_app->map.entities[entity], tl)) { return false; }
    float en[3];
    for (int q = 0; q < 3; ++q) { en[q] = tl.ort[q] + 2048.0F * tl.normale[q]; }
    const float mn[3] = {-4.0F, -4.0F, -4.0F};
    const float mx[3] = {4.0F, 4.0F, 4.0F};
    const LaserfalleSpur s = laserfalleSpurBei(ms, tl.origin2, mn, mx, en, entity);
    for (int q = 0; q < 3; ++q) {
        ende[q] = s.endpos[q];
        normale[q] = s.normale[q];
    }
    return true;
}

void fallenEffekteSetzen() {
    {
        // rc604: ein zweiter Aufruf (prepareScene, nach loadActorModels - dann
        // mit dem Netz der Figuren) ersetzt die Instanzen des ersten.
        std::set<const efx::Effect*> alt;
        for (const auto& [pfad, fx] : g_app->effects) {
            if (pfad.rfind("effects/tripMine/", 0) == 0) { alt.insert(&fx); }
        }
        g_app->effectRunners.erase(std::remove_if(g_app->effectRunners.begin(), g_app->effectRunners.end(),
                                                  [&alt](const EffectInstance& x) { return alt.count(x.effect) != 0U; }),
                                   g_app->effectRunners.end());
        int strahlen = 0;
        const std::string laserPfad = "effects/tripMine/laser.efx";
        const std::string glutPfad = "effects/tripMine/laserImpactGlow.efx";
        const std::string knallPfad = "effects/tripMine/explosion.efx";
        const bool laser = ladeEffektDatei(laserPfad, "tripMine/laser");
        const bool glut = ladeEffektDatei(glutPfad, "tripMine/laserImpactGlow");
        const bool knall = ladeEffektDatei(knallPfad, "tripMine/explosion");
        g_app->fallenKlaenge.clear();   // rc604
        g_app->fallenSicht.clear();
        g_app->fallenExplosionen = 0;
        g_app->fallenKettenExplosionen = 0;   // rc605 (Ende)
        g_app->fallenUsesNeu.clear();   // rc605 (fix605)
        g_app->fallenKnalleNeu.clear();   // rc605 (Ende)
        fallenWeltBauen();
        const auto fallenBeginn = std::chrono::steady_clock::now();
        std::size_t fallenSpuren = 0;
        const double endeMs = std::max(g_app->camTrack.durationMs, g_app->timeline.practicalEndMs) + 5000.0;
        // rc605 (Rest): eine Falle haelt die Strahlen der anderen auf, bis
        // G_FreeEntity sie nach WP_Explode entfernt - die Lebenszeiten haengen
        // voneinander ab: rechnen, bis sie stehen (hoechstens 4 Runden).
        const auto eingabeFuer = [&](std::size_t i, const TripMineLage& tl) {
            LaserfalleEingabe ein;
            for (int q = 0; q < 3; ++q) {
                ein.ort[q] = tl.ort[q];
                ein.richtung[q] = tl.normale[q];
                ein.origin2[q] = tl.origin2[q];
            }
            ein.anAbSpawn = tl.strahl;
            ein.sichtbarAbSpawn = tl.sichtbarAbSpawn;
            ein.hatUse = tl.hatName;
            ein.spawnMs = kNavKartenSpawnMs;
            ein.endeMs = endeMs;
            for (const auto& [ent, ms] : g_app->moverSim.entityUses()) {
                if (ent == i) { ein.uses.push_back(ms); }
            }
            std::stable_sort(ein.uses.begin(), ein.uses.end());
            for (const FallenMine& fm : g_fallenWelt.minen) {
                if (fm.entity == i) { ein.zwangMs = fm.zwangMs; }
            }
            return ein;
        };
        // rc605 (Ende): Kettenexplosionen. WP_Explode (g_weapon.cpp:185-230
        // OpenJK) nimmt sich takedamage und ruft G_RadiusDamage(currentOrigin,
        // attacker, splashDamage 90, splashRadius 256) - LT_SPLASH_DAM /
        // LT_SPLASH_RAD (weapons.h OpenJK, Movie Duels und codeJK2 gleich; die
        // weapons.dat von base und MD setzen sie nicht). G_RadiusDamage
        // (code/game/g_combat.cpp:6850-6955 OpenJK; g_combat.cpp:9704 ff. MD):
        // je Entity mit takedamage und contents der Abstand zum absmin/absmax
        // (Falle: +-4, SV_LinkEntity +1), unter dem Radius points = damage *
        // (1 - dist / radius), CanDamage (Punktspuren MASK_SOLID zur Mitte und
        // +-15 in x/y), G_Damage mit (int)points: health 15 (touchLaserTrap)
        // abwaerts, bei <= 0 WP_ExplosiveDie -> WP_Explode sofort (noch im
        // G_RadiusDamage der ersten, in der Reihenfolge der Entities).
        const auto kannTreffen = [](double ms, const float von[3], const float mitte[3]) {
            return fallenKannTreffenBei(ms, von, mitte);   // rc605 (Ende): gemeinsam mit den Figuren
        };
        // natuerlich: je Falle die Zeit, zu der eine Figur sie ausloest (1e300:
        // nie). Ergebnis: zwangMs je Falle; true, wenn sich etwas aenderte.
        const auto fallenKette = [&](const std::map<std::size_t, double>& natuerlich) {
            std::vector<FallenMine>& mi = g_fallenWelt.minen;
            std::vector<double> knall(mi.size(), 1.0e300);
            std::vector<int> leben(mi.size(), 15);
            std::vector<double> zwang(mi.size(), 1.0e300);
            std::function<void(std::size_t, double)> sprengt = [&](std::size_t a, double t) {
                for (std::size_t b = 0; b < mi.size(); ++b) {
                    if (b == a || knall[b] <= t || t < mi[b].schadenAb) { continue; }
                    float v[3];
                    for (int q = 0; q < 3; ++q) {
                        const float lo = mi[b].ort[q] - 5.0F;
                        const float hi = mi[b].ort[q] + 5.0F;
                        const float o = mi[a].ort[q];
                        v[q] = o < lo ? lo - o : (o > hi ? o - hi : 0.0F);
                    }
                    const float dist = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
                    if (dist >= 256.0F) { continue; }
                    const float points = 90.0F * (1.0F - dist / 256.0F);
                    if (!kannTreffen(t, mi[a].ort, mi[b].ort)) { continue; }
                    leben[b] -= static_cast<int>(points);
                    if (leben[b] <= 0) {
                        knall[b] = t;
                        zwang[b] = t;
                        sprengt(b, t);
                    }
                }
            };
            std::vector<std::pair<double, std::size_t>> reihe;
            for (std::size_t i = 0; i < mi.size(); ++i) {
                const auto it = natuerlich.find(mi[i].entity);
                if (it != natuerlich.end() && it->second < 1.0e299) { reihe.emplace_back(it->second, i); }
            }
            // Rc608: von einem Geschoss oder dessen Explosion zerstoert (G_Damage aus
            // hurtTodeBerechnen): explodiert wie von einer anderen Falle gesprengt.
            std::vector<double> fremd(mi.size(), 1.0e300);
            if (g_app->fallenFremdKarte == g_app->map.path) {
                for (std::size_t i = 0; i < mi.size(); ++i) {
                    const auto it = g_app->fallenFremd.find(static_cast<int>(mi[i].entity));
                    if (it != g_app->fallenFremd.end()) {
                        fremd[i] = it->second;
                        reihe.emplace_back(it->second, i);
                    }
                }
            }
            std::stable_sort(reihe.begin(), reihe.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
            for (const auto& [t, a] : reihe) {
                if (knall[a] <= t) { continue; }
                knall[a] = t;
                if (fremd[a] == t) { zwang[a] = t; }
                sprengt(a, t);
            }
            bool anders = false;
            for (std::size_t i = 0; i < mi.size(); ++i) {
                if (mi[i].zwangMs != zwang[i]) {
                    mi[i].zwangMs = zwang[i];
                    anders = true;
                }
            }
            return anders;
        };
        if (g_fallenWelt.minen.size() > 1U || (g_app->fallenFremdKarte == g_app->map.path && !g_app->fallenFremd.empty())) {
            for (int runde = 0; runde < 4; ++runde) {
                std::map<std::size_t, double> weg;
                std::map<std::size_t, double> natuerlich;   // rc605 (Ende)
                for (const FallenMine& fm : g_fallenWelt.minen) {
                    TripMineLage tl;
                    if (!tripMineLage(g_app->map.entities[fm.entity], tl)) { continue; }
                    const std::size_t i = fm.entity;
                    const LaserfalleErgebnis lr = laserfalleLauf(
                        eingabeFuer(i, tl), [i, &fallenSpuren](double ms, const float s[3], const float mn[3], const float mx[3], const float en[3]) {
                            ++fallenSpuren;
                            return laserfalleSpurBei(ms, s, mn, mx, en, i);
                        });
                    weg[i] = lr.wegMs >= 0.0 ? lr.wegMs : 1.0e300;
                    natuerlich[i] = (lr.explosionen.empty() || lr.gezwungen) ? 1.0e300 : lr.explosionen.front();
                }
                bool gleich = !fallenKette(natuerlich);   // rc605 (Ende)
                for (FallenMine& fm : g_fallenWelt.minen) {
                    const auto it = weg.find(fm.entity);
                    const double neu = it == weg.end() ? 1.0e300 : it->second;
                    if (neu != fm.wegMs) {
                        gleich = false;
                        fm.wegMs = neu;
                    }
                }
                if (gleich) { break; }
            }
            g_app->fallenFallenTreffer = 0;
            g_app->fallenModellTreffer = 0;
            g_app->fallenAnbauTreffer = 0;
            g_app->fallenNetzTreffer = 0;
            g_app->fallenKastenTreffer = 0;
        }
        for (std::size_t i = 0; i < g_app->map.entities.size(); ++i) {
            const MapEntity& e = g_app->map.entities[i];
            TripMineLage tl;
            if (!kartenpruefung::imSpiel(e.classname, regelwerkMovieDuels()) || !gespawntImSpiel(e) || !tripMineLage(e, tl)) {
                continue;
            }
            LaserfalleEingabe ein;
            for (int q = 0; q < 3; ++q) {
                ein.ort[q] = tl.ort[q];
                ein.richtung[q] = tl.normale[q];
                ein.origin2[q] = tl.origin2[q];
            }
            ein.anAbSpawn = tl.strahl;
            ein.sichtbarAbSpawn = tl.sichtbarAbSpawn;
            ein.hatUse = tl.hatName;
            ein.spawnMs = kNavKartenSpawnMs;
            ein.endeMs = endeMs;
            for (const auto& [ent, ms] : g_app->moverSim.entityUses()) {
                if (ent == i) { ein.uses.push_back(ms); }
            }
            std::stable_sort(ein.uses.begin(), ein.uses.end());
            for (const FallenMine& fm : g_fallenWelt.minen) {
                if (fm.entity == i) { ein.zwangMs = fm.zwangMs; }   // rc605 (Ende)
            }
            const LaserfalleErgebnis lr = laserfalleLauf(
                ein, [i, &fallenSpuren](double ms, const float s[3], const float mn[3], const float mx[3], const float en[3]) {
                    ++fallenSpuren;
                    return laserfalleSpurBei(ms, s, mn, mx, en, i);
                });
            g_app->fallenSicht[i] = {lr.sichtbarAbMs, lr.wegMs};
            // laserTrapThink, erster Durchgang ("arm me", wp_trip_mine.cpp:
            // 140-146 OpenJK): G_Sound(warning.wav) - eine Temp-Entity
            // EV_GENERAL_SOUND am Ort - und s.loopSound = hum_loop.wav, bis die
            // Falle ausgeht oder explodiert.
            for (const double ms : lr.scharfMs) {
                KartenKlang kk;
                kk.entity = i;
                kk.datei = "sound/weapons/laser_trap/warning.wav";
                kk.ms = ms;
                kk.tempEntity = true;
                for (int q = 0; q < 3; ++q) { kk.ort[q] = tl.ort[q]; }
                g_app->fallenKlaenge.push_back(std::move(kk));
            }
            for (const auto& [ab, bis] : lr.summen) {
                KartenKlang kk;
                kk.entity = i;
                kk.datei = "sound/weapons/laser_trap/hum_loop.wav";
                kk.ms = ab;
                kk.bisMs = bis;
                kk.schleife = true;
                for (int q = 0; q < 3; ++q) { kk.ort[q] = tl.ort[q]; }
                g_app->fallenKlaenge.push_back(std::move(kk));
            }
            // WP_Explode (g_weapon.cpp:185-230 OpenJK): G_PlayEffect(fxID,
            // currentOrigin, AngleVectors(s.angles)) - forward ist die Normale.
            if (knall) {
                float achse[3][3];
                winkelZuAchsen(tl.winkel, achse);
                for (const double ms : lr.explosionen) {
                    EffectInstance x;
                    x.effect = &g_app->effects[knallPfad];
                    for (int q = 0; q < 3; ++q) {
                        x.origin[q] = tl.ort[q];
                        x.normal[q] = achse[0][q];
                    }
                    x.startMs = ms;
                    x.loops = false;
                    x.seed = static_cast<unsigned>(i * 2654435761U + 12345U) | 1U;
                    g_app->effectRunners.push_back(x);
                }
            }
            g_app->fallenExplosionen += lr.explosionen.size();
            // rc605 (Ende): G_RadiusDamage trifft auch Figuren (hurtTodeBerechnen).
            for (const double ms : lr.explosionen) {
                App::FallenKnall kn;
                kn.ms = ms;
                for (int q = 0; q < 3; ++q) { kn.ort[q] = tl.ort[q]; }
                kn.entity = static_cast<int>(i);
                g_app->fallenKnalleNeu.push_back(kn);
            }
            // rc605 (fix605): WP_Explode -> G_UseTargets( self, attacker ).
            if (const std::string* ziel = e.find("target"); ziel != nullptr && !ziel->empty()) {
                for (const double ms : lr.explosionen) {
                    g_app->fallenUsesNeu.push_back(AblaufWelt::FallenUse{ms, *ziel, static_cast<int>(i)});
                }
            }
            if (!lr.explosionen.empty() && lr.gezwungen) {
                diag::detail("misc_trip_mine #" + std::to_string(i) + ": von einer anderen Falle gesprengt (G_RadiusDamage) - WP_Explode bei " +
                             std::to_string(static_cast<int>(lr.explosionen.front())) + " ms");
                ++g_app->fallenKettenExplosionen;
            } else if (!lr.explosionen.empty()) {
                diag::detail("misc_trip_mine #" + std::to_string(i) + ": eine Figur im Strahl - WP_Explode bei " +
                             std::to_string(static_cast<int>(lr.explosionen.front())) + " ms (Treffer am Netz " +
                             std::to_string(g_app->fallenNetzTreffer) + ", nur Kasten " + std::to_string(g_app->fallenKastenTreffer) +
                             ", davon an einem Modell am Bolzen " + std::to_string(g_app->fallenAnbauTreffer) + ")");
            }
            for (std::size_t si = 0; si < lr.strahlen.size(); ++si) {
                const LaserfalleStrahl& ls = lr.strahlen[si];
                EffectInstance inst;
                inst.startMs = ls.abMs;
                inst.endMs = ls.bisMs;
                inst.loops = true;
                inst.intervalMs = 50.0F;
                if (laser) {
                    const std::string kopie = laserPfad + "#" + std::to_string(i) + (si == 0 ? "" : "_" + std::to_string(si));
                    efx::Effect fx = g_app->effects[laserPfad];
                    for (efx::Primitive& pr : fx.primitives) {
                        if (pr.name == "line1" || pr.name == "line2") {
                            pr.origin2.min = efx::Vec3{ls.ende[0], ls.ende[1], ls.ende[2]};
                            pr.origin2.max = pr.origin2.min;
                            pr.origin2.set = true;
                            pr.origin2.ranged = false;
                        }
                    }
                    g_app->effects[kopie] = std::move(fx);
                    EffectInstance s1 = inst;
                    s1.effect = &g_app->effects[kopie];
                    for (int q = 0; q < 3; ++q) {
                        s1.origin[q] = tl.ort[q] + 6.6F * tl.normale[q];
                        s1.normal[q] = tl.normale[q];
                    }
                    s1.seed = static_cast<unsigned>(i * 2654435761U) | 1U;
                    g_app->effectRunners.push_back(s1);
                }
                if (glut) {
                    EffectInstance s2 = inst;
                    s2.effect = &g_app->effects[glutPfad];
                    for (int q = 0; q < 3; ++q) {
                        s2.origin[q] = ls.ende[q];
                        s2.normal[q] = tl.normale[q];
                    }
                    s2.seed = static_cast<unsigned>(i * 40503U + 977U) | 1U;
                    g_app->effectRunners.push_back(s2);
                }
            }
            if (!lr.strahlen.empty()) { ++strahlen; }
        }
        if (strahlen != 0) {
            const double dauer =
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - fallenBeginn).count();
            char z[160];
            std::snprintf(z, sizeof(z), "%d Strahlen von misc_trip_mine (%zu Spuren von laserTrapThink, %.1f ms)", strahlen,
                          fallenSpuren, dauer);
            diag::info(z);
        }
    }
}

// rc604 Endrunde: die Folgeeffekte (impactfx, deathfx, emitfx, playfx) Stufe
// fuer Stufe vorab lesen, samt Shadern. Aus loadMapEffects herausgezogen,
// damit auch ein mitten im Bild nachgeladener Effekt (effectByName, etwa ein
// Schusseffekt) seine Shader und Folgeeffekte gleich bekommt - sonst holte
// erst das naechste prepareScene sie nach (md_ga_jedi: 5-8 Bilder).
void ladeFolgeeffekte(std::vector<const efx::Effect*> offen, int* nachgeladenAus, int* ohneDateiAus, const EffektZiel& ziel) {
    std::map<std::string, efx::Effect>& effekte = ziel.effekte != nullptr ? *ziel.effekte : g_app->effects;
    std::set<std::string> gesehen;
    int nachgeladen = 0;
    int ohneDatei = 0;
    while (!offen.empty()) {
        const efx::Effect* ef = offen.back();
        offen.pop_back();
        for (const efx::Primitive& pr : ef->primitives) {
            for (const auto* liste :
                 {&pr.impactFx, &pr.deathFx, &pr.emitFx, &pr.playFx}) {
                for (const std::string& name : *liste) {
                    if (!gesehen.insert(name).second) {
                        continue;
                    }
                    const std::string pfad = "effects/" + name + ".efx";
                    if (effekte.count(pfad) != 0U) {
                        continue;   // schon da (Runner oder Waffe)
                    }
                    std::string text;
                    efx::Effect gelesen;
                    if (readFromArchives(pfad, text)) {
                        const efx::ReadResult rr = efx::read(text);
                        if (!rr.hasErrors()) {
                            gelesen = rr.effect;
                        }
                    }
                    // Auch den Fehlschlag merken - effectByName fragt
                    // sonst je Bild erneut im Archiv nach.
                    const auto put =
                        effekte.emplace(pfad, std::move(gelesen));
                    if (put.first->second.primitives.empty()) {
                        ++ohneDatei;
                        diag::detail("Folgeeffekt " + pfad +
                                     " nicht gefunden oder leer");
                        continue;
                    }
                    ladeEffektShader(put.first->second, ziel);
                    offen.push_back(&put.first->second);
                    ++nachgeladen;
                }
            }
        }
    }
    if (nachgeladenAus != nullptr) { *nachgeladenAus = nachgeladen; }
    if (ohneDateiAus != nullptr) { *ohneDateiAus = ohneDatei; }
}

// rc608 Teil 13c: aus loadMapEffects herausgezogen - Vorschau und Spielbild des Karten-Editors.
bool fxRunnerAus(const MapEntity& e, const std::vector<MapEntity>& alle, const EffektZiel& ziel, EffectInstance& inst) {
    const std::string* file = e.find("fxFile");
    if (file == nullptr || file->empty() || e.origin.empty()) {
        return false;
    }
    std::string name = *file;
    const std::size_t dot = name.find_last_of('.');
    const std::size_t slash = name.find_last_of('/');
    if (dot != std::string::npos &&
        (slash == std::string::npos || dot > slash)) {
        name = name.substr(0, dot);
    }
    const std::string path = "effects/" + name + ".efx";

    if (!ladeEffektDatei(path, *file, ziel)) {
        return false;
    }

    inst = EffectInstance{};
    inst.effect = &(ziel.effekte != nullptr ? *ziel.effekte : g_app->effects)[path];
    float o[3] = {0, 0, 0};
    (void)std::sscanf(e.origin.c_str(), "%f %f %f", &o[0], &o[1], &o[2]);
    for (int k = 0; k < 3; ++k) {
        inst.origin[k] = o[k];
    }
    // --- Die Richtung des Runners --------------------------------
    //
    // Sie war nie gesetzt und stand damit auf der Vorgabe (0,0,1) -
    // zufaellig richtig, aber aus dem falschen Grund.
    //
    // SP_fx_runner (g_fx.cpp:242) sagt es ausdruecklich:
    //
    //     if ( !G_SpawnAngleHack( "angle", "0", ent->s.angles ))
    //     {
    //         // didn't have angles, so give us the default of up
    //         VectorSet( ent->s.angles, -90, 0, 0 );
    //     }
    //
    // Ohne `angle` zeigt ein fx_runner also NACH OBEN, nicht nach +x.
    // Das ist keine Kleinigkeit: in md_am_sith hat KEIN EINZIGER der
    // 41 Runner ein `angles`. Neun davon haben ein `target`, die
    // uebrigen gar nichts.
    //
    // Und es zaehlt erst, seit die oertliche Geschwindigkeit in diese
    // Achse gedreht wird (siehe inAchse in efxdraw.cpp). Vorher war
    // die Richtung ohne Wirkung - deshalb ist sie nie aufgefallen.
    inst.normal[0] = 0.0F;
    inst.normal[1] = 0.0F;
    inst.normal[2] = 1.0F;
    if (const std::string* t = e.find("target")) {
        // `target` zeigt auf einen Punkt; die Richtung ist der Weg
        // dorthin. Das ist die uebliche Art, einen Dampfstrahl zu
        // richten - neun der Runner in md_am_sith machen es so.
        for (const MapEntity& z : alle) {
            const std::string* tn = z.find("targetname");
            if (tn == nullptr || *tn != *t) {
                continue;
            }
            float p2[3] = {0, 0, 0};
            (void)std::sscanf(z.origin.c_str(), "%f %f %f", &p2[0],
                              &p2[1], &p2[2]);
            float d[3] = {p2[0] - o[0], p2[1] - o[1], p2[2] - o[2]};
            const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] +
                                      d[2] * d[2]);
            if (l > 0.0001F) {
                for (int k = 0; k < 3; ++k) {
                    inst.normal[k] = d[k] / l;
                }
            }
            break;
        }
    } else if (const std::string* a = e.find("angle")) {
        const float gier = static_cast<float>(std::atof(a->c_str())) *
                           3.14159265F / 180.0F;
        inst.normal[0] = std::cos(gier);
        inst.normal[1] = std::sin(gier);
        inst.normal[2] = 0.0F;
    }
    // Die Regeln stehen in code/game/g_fx.cpp, und ich hatte sie mir
    // vorher AUSGEDACHT. Was wirklich gilt:
    //
    //   SP_fx_runner():
    //     G_SpawnInt( "delay", "200", &ent->delay );
    //     G_SpawnFloat( "random", "0", &ent->random );
    //
    //   fx_runner_think(), Zeile 70:
    //     ent->nextthink = level.time + ent->delay
    //                      + Q_flrand(0,1) * ent->random;
    //
    //   fx_runner_link():
    //     if ( spawnflags & 1 || spawnflags & 2 )  // STARTOFF || ONESHOT
    //         ent->nextthink = -1;                 // wartet auf use
    //     else
    //         ent->nextthink = level.time + 200;   // laeuft sofort los
    //
    // Also: delay ist der WIEDERHOLABSTAND in Millisekunden, Vorgabe
    // 200 - keine einmalige Verzoegerung. random streut ihn. Ein "wait"
    // gibt es gar nicht; das hatte ich erfunden. Und ein Runner mit
    // STARTOFF oder ONESHOT laeuft erst, wenn ihn etwas benutzt.
    constexpr int kStartOff = 1;
    constexpr int kOneShot = 2;
    int flags = 0;
    if (const std::string* sf = e.find("spawnflags")) {
        flags = std::atoi(sf->c_str());
    }
    const bool wartet = (flags & (kStartOff | kOneShot)) != 0;
    inst.loops = !wartet;
    inst.intervalMs = 200.0F;
    if (const std::string* d = e.find("delay")) {
        const float v = static_cast<float>(std::atof(d->c_str()));
        if (v > 0.0F) {
            inst.intervalMs = v;
        }
    }
    // random streut den Abstand. Fuer eine wiederholbare Vorschau die
    // MITTE nehmen - dieselbe Wahl wie bei $random$ in der Zeitleiste.
    if (const std::string* rnd = e.find("random")) {
        inst.intervalMs += static_cast<float>(std::atof(rnd->c_str())) * 0.5F;
    }
    // Der erste Durchgang kommt 600 ms nach dem Start: SP_fx_runner
    // setzt `nextthink = level.time + 400` (fx_runner_link, "Give us a
    // bit of time to spawn in the other entities"), fx_runner_link dann
    // `nextthink = level.time + 200` (g_fx.cpp, MD wie OpenJK). Bis rc601
    // stand hier nur die 200 aus fx_runner_link.
    // Wer auf ein use wartet, faengt hier nicht an - die Starts rechnet
    // die Mover-Simulation (fxStarts, unten).
    inst.startMs = wartet ? -1.0 : 600.0;
    // Der Ausgangswert haengt am Ort: zwei Runner nebeneinander sollen
    // nicht Partikel fuer Partikel gleich aussehen.
    inst.seed = static_cast<unsigned>(
        std::abs(static_cast<int>(o[0]) * 73856093 ^
                 static_cast<int>(o[1]) * 19349663 ^
                 static_cast<int>(o[2]) * 83492791));
    return true;
}

void loadMapEffects() {
    diag::Step step("Effekte suchen");
    g_app->effectRunners.clear();
    int gefunden = 0;
    int fehlt = 0;
    int wartend = 0;
    for (const MapEntity& e : g_app->map.entities) {
        if (e.classname != "fx_runner" || !gespawntImSpiel(e)) {   // rc604
            continue;
        }
        const std::string* file = e.find("fxFile");
        if (file == nullptr || file->empty() || e.origin.empty()) {
            continue;   // kein Effekt, also auch keiner ohne Datei
        }
        EffectInstance inst;
        if (!fxRunnerAus(e, g_app->map.entities, {}, inst)) {
            ++fehlt;
            continue;
        }
        if (inst.startMs < 0.0) {
            // STARTOFF oder ONESHOT: laeuft erst auf ein use. Wann das
            // kommt, rechnet die Mover-Simulation aus der Zeitleiste
            // (fx_runner_use, g_fx.cpp): ONESHOT einmal, START_OFF ab dem
            // use und bis zum naechsten.
            const auto ei = static_cast<std::size_t>(&e - g_app->map.entities.data());
            bool gestartet = false;
            for (const FxRunnerStart& f : g_app->moverSim.fxStarts()) {
                if (f.entity != ei) {
                    continue;
                }
                EffectInstance an = inst;
                an.startMs = f.ms;
                an.loops = !f.oneShot;
                an.endMs = f.bisMs;
                g_app->effectRunners.push_back(an);
                gestartet = true;
            }
            if (gestartet) {
                ++gefunden;
            } else {
                ++wartend;
            }
            continue;
        }
        g_app->effectRunners.push_back(inst);
        ++gefunden;
    }
    fallenEffekteSetzen();   // rc604 fix604b (B5) / rc604: misc_trip_mine
    geschuetzeTakten();      // rc604: misc_sentry_turret, misc_ion_cannon
    // --- rc604 fix604b (B6): fx_target_beam ----------------------------------
    //
    // SP_fx_target_beam (code/game/g_fx.cpp:1195-1225 OpenJK): fx_target_beam_link
    // nach START_TIME_LINK_ENTS (FRAMETIME), ohne STARTOFF (1) und ONE_SHOT (8) ein
    // FRAMETIME spaeter fx_target_beam_fire_start; danach feuert think, sobald
    // attackDebounceTime vorbei ist: wait (Sekunden * 1000) ab FRAMETIME, sonst
    // FRAMETIME (+- random, hier die Mitte). fx_target_beam_fire: Punktspur
    // MASK_SHOT vom Ursprung zum target (G_Find), Ende = trace.endpos (OPEN, 2:
    // das target), pos1 = Flaechennormale (OPEN: -dir); EV_TARGET_BEAM_DRAW ->
    // CG_DrawTargetBeam (code/cgame/cg_effects.cpp:1002-1046): eine Kopie von
    // fxFile ("env/targ_beam") mit "beam"/"glow" origin2 = Ende an start,
    // Richtung start - Ende, dazu fxFile2 ("env/targ_beam_impact", NO_IMPACT 16:
    // keins) am Ende mit pos1. Spur nur gegen die Welt. rc604: auch per use
    // (STARTOFF/ONE_SHOT) und per use aus - MoverSim::strahlStarts.
    {
        // rc604: jeder Schuss einzeln wie das Spiel (zielStrahlFeuer: link, use,
        // think im FRAMETIME-Takt mit der Abklingzeit), das Ende je Schuss neu:
        // fx_target_beam_fire nimmt enemy->currentOrigin (das target, wo es
        // gerade ist - ein func_train faehrt, die Mover-Simulation weiss wo),
        // bei info_null s.origin2 (das Ende des letzten Schusses), und spurt
        // MASK_SHOT ohne Ghoul2 (EG2_Collision 0) gegen Welt, Brush-Modelle und
        // Figurenkaesten (laserfalleSpurBei). Schaden: "damage" (vjun2 schreibt
        // "dmg", das SP_fx_target_beam mit G_SpawnInt("damage", "0") ohnehin auf 0
        // setzt) rechnet hurtTodeBerechnen. Schuesse mit demselben Ende im gleichen
        // Abstand werden eine Wiederholung.
        int strahlen = 0;
        g_app->strahlTrefferNeu.clear();   // Pruefung 4b
        for (std::size_t i = 0; g_fallenWelt.k && i < g_app->map.entities.size(); ++i) {
            const MapEntity& e = g_app->map.entities[i];
            if (e.classname != "fx_target_beam" || !kartenpruefung::imSpiel(e.classname, regelwerkMovieDuels()) ||
                !gespawntImSpiel(e)) {
                continue;
            }
            int sf = 0;
            if (const std::string* s = e.find("spawnflags")) { sf = std::atoi(s->c_str()); }
            const std::string* ziel = e.find("target");
            const MapEntity* zielEnt = nullptr;
            for (const MapEntity& z : g_app->map.entities) {
                if (ziel != nullptr && !ziel->empty() && engineNamenGleich(z.targetname, *ziel) && gespawntImSpiel(z)) {
                    zielEnt = &z;
                    break;
                }
            }
            if (zielEnt == nullptr || e.origin.empty()) { continue; }
            ZielStrahlEingabe ein;
            ein.startOff = (sf & 1) != 0;
            ein.oneShot = (sf & 8) != 0;
            if (const std::string* w = e.find("wait")) { ein.waitMs = static_cast<float>(std::atof(w->c_str())) * 1000.0F; }
            if (const std::string* r = e.find("random")) { ein.randomMs = static_cast<float>(std::atof(r->c_str())) * 1000.0F; }
            ein.spawnMs = kNavKartenSpawnMs;
            ein.endeMs = std::max(g_app->camTrack.durationMs, g_app->timeline.practicalEndMs) + 5000.0;
            ein.saat = static_cast<std::uint64_t>(i) * 0xd6e8feb86659fd93ULL + 0x2545f4914f6cdd1dULL;
            for (const auto& [ent, ms] : g_app->moverSim.entityUses()) {
                if (ent == i) { ein.uses.push_back(ms); }
            }
            std::stable_sort(ein.uses.begin(), ein.uses.end());
            const std::vector<double> feuer = zielStrahlFeuer(ein);
            if (feuer.empty()) { continue; }
            // SP_fx_target_beam: G_SpawnInt( "damage", "0", &ent->damage )
            int schaden = 0;
            if (const std::string* d = e.find("damage")) { schaden = std::atoi(d->c_str()); }
            float start[3] = {0.0F, 0.0F, 0.0F};
            float origin2[3] = {0.0F, 0.0F, 0.0F};
            (void)std::sscanf(e.origin.c_str(), "%f %f %f", &start[0], &start[1], &start[2]);
            if (!zielEnt->origin.empty()) {
                (void)std::sscanf(zielEnt->origin.c_str(), "%f %f %f", &origin2[0], &origin2[1], &origin2[2]);
            }
            // G_SetEnemy ausser bei info_null; enemy->currentOrigin zur Zeit t.
            const bool feind = zielEnt->classname != "info_null";
            int zielModell = 0;
            if (const std::string* m = zielEnt->find("model"); m != nullptr && m->size() > 1 && (*m)[0] == '*') {
                zielModell = std::atoi(m->c_str() + 1);
            }
            const Actor* zielSkript = nullptr;
            for (const Actor& a : g_app->scene.actors) {
                if (zielModell > 0 && a.brushModel == zielModell && a.haveStart) { zielSkript = &a; }
            }
            const auto zielOrt = [&](double t, float o[3]) {
                if (!feind) {
                    for (int q = 0; q < 3; ++q) { o[q] = origin2[q]; }
                    return;
                }
                (void)std::sscanf(zielEnt->origin.c_str(), "%f %f %f", &o[0], &o[1], &o[2]);
                if (zielSkript != nullptr) {
                    const ActorState st = zielSkript->at(t);
                    for (int q = 0; q < 3; ++q) { o[q] = st.pos[q]; }
                } else if (zielModell > 0) {
                    const MoverSim::Stand m = g_app->moverSim.at(zielModell, t);
                    if (m.bekannt) {
                        for (int q = 0; q < 3; ++q) { o[q] = m.origin[q]; }
                    }
                }
            };
            struct Schuss {
                double t;
                float ende[3];
                float norm[3];
            };
            std::vector<Schuss> schuesse;
            schuesse.reserve(feuer.size());
            const bool offen = (sf & 2) != 0;
            const float null3[3] = {0.0F, 0.0F, 0.0F};
            for (const double t : feuer) {
                float org[3];
                zielOrt(t, org);
                float dir[3];
                float laenge = 0.0F;
                for (int q = 0; q < 3; ++q) {
                    dir[q] = org[q] - start[q];
                    laenge += dir[q] * dir[q];
                }
                laenge = std::sqrt(laenge);
                for (float& d : dir) { d = laenge > 0.0F ? d / laenge : 0.0F; }
                const LaserfalleSpur sp = laserfalleSpurBei(t, start, null3, null3, org, static_cast<std::size_t>(-1), false);
                // Pruefung 4b: "if ( victim && victim->takedamage ) G_Damage( victim,
                // ent, ent->activator, dir, trace.endpos, ent->damage, ...)"
                // (fx_target_beam_fire, g_fx.cpp:1043-1057 OpenJK) - eine Figur
                // nimmt den Schaden in hurtTodeBerechnen.
                if (schaden > 0 && sp.figur && sp.figurNr >= 0 &&
                    static_cast<std::size_t>(sp.figurNr) < g_app->scene.actors.size()) {
                    g_app->strahlTrefferNeu.push_back(
                        App::StrahlTreffer{t, g_app->scene.actors[static_cast<std::size_t>(sp.figurNr)].name, schaden,
                                           static_cast<int>(i), -1});
                } else if (schaden > 0 && !sp.figur && sp.entity >= 0) {
                    // Rc608: auch Geschuetze und Zerbrechliches (victim->takedamage)
                    g_app->strahlTrefferNeu.push_back(App::StrahlTreffer{t, std::string{}, schaden, static_cast<int>(i), sp.entity});
                }
                Schuss x;
                x.t = t;
                for (int q = 0; q < 3; ++q) {
                    x.ende[q] = offen ? org[q] : sp.endpos[q];
                    x.norm[q] = offen ? -dir[q] : sp.normale[q];
                    origin2[q] = x.ende[q];   // VectorCopy(end, ent->s.origin2)
                }
                schuesse.push_back(x);
            }
            std::string fx = "env/targ_beam";
            if (const std::string* f = e.find("fxFile"); f != nullptr && !f->empty()) { fx = *f; }
            std::string fx2 = "env/targ_beam_impact";
            if (const std::string* f2 = e.find("fxFile2"); f2 != nullptr && !f2->empty()) { fx2 = *f2; }
            const std::string pfad = "effects/" + fx + (fx.find(".efx") == std::string::npos ? ".efx" : "");
            const std::string pfad2 = "effects/" + fx2 + (fx2.find(".efx") == std::string::npos ? ".efx" : "");
            const bool strahlFx = ladeEffektDatei(pfad, fx);
            const bool einschlagFx = (sf & 16) == 0 && ladeEffektDatei(pfad2, fx2);
            // Stuecke: gleiches Ende und gleicher Abstand -> eine Wiederholung.
            std::size_t a0 = 0;
            int kopien = 0;
            while (a0 < schuesse.size()) {
                std::size_t a1 = a0 + 1;
                const auto gleich = [&](const Schuss& p, const Schuss& q) {
                    for (int k = 0; k < 3; ++k) {
                        if (p.ende[k] != q.ende[k] || p.norm[k] != q.norm[k]) { return false; }
                    }
                    return true;
                };
                const double abstand = a1 < schuesse.size() ? schuesse[a1].t - schuesse[a0].t : 0.0;
                while (a1 < schuesse.size() && gleich(schuesse[a1], schuesse[a0]) &&
                       std::fabs((schuesse[a1].t - schuesse[a1 - 1].t) - abstand) < 0.01) {
                    ++a1;
                }
                const Schuss& s0 = schuesse[a0];
                EffectInstance inst;
                inst.startMs = s0.t;
                inst.loops = a1 - a0 > 1U;
                inst.intervalMs = static_cast<float>(abstand);
                inst.endMs = inst.loops ? schuesse[a1 - 1].t + 0.5 : -1.0;
                if (strahlFx) {
                    const std::string kopie = pfad + "#tb" + std::to_string(i) + (kopien == 0 ? "" : "_" + std::to_string(kopien));
                    efx::Effect kopf = g_app->effects[pfad];
                    for (efx::Primitive& pr : kopf.primitives) {
                        if (pr.name == "beam" || pr.name == "glow") {
                            pr.origin2.min = efx::Vec3{s0.ende[0], s0.ende[1], s0.ende[2]};
                            pr.origin2.max = pr.origin2.min;
                            pr.origin2.set = true;
                            pr.origin2.ranged = false;
                        }
                    }
                    g_app->effects[kopie] = std::move(kopf);
                    EffectInstance b = inst;
                    b.effect = &g_app->effects[kopie];
                    float rueck[3];
                    float rl = 0.0F;
                    for (int q = 0; q < 3; ++q) {
                        rueck[q] = start[q] - s0.ende[q];
                        rl += rueck[q] * rueck[q];
                    }
                    rl = std::sqrt(rl);
                    for (int q = 0; q < 3; ++q) {
                        b.origin[q] = start[q];
                        b.normal[q] = rl > 0.0F ? rueck[q] / rl : 0.0F;
                    }
                    b.seed = static_cast<unsigned>(i * 2246822519U + 31U) | 1U;
                    g_app->effectRunners.push_back(b);
                }
                if (einschlagFx) {
                    EffectInstance x = inst;
                    x.effect = &g_app->effects[pfad2];
                    for (int q = 0; q < 3; ++q) {
                        x.origin[q] = s0.ende[q];
                        x.normal[q] = s0.norm[q];
                    }
                    x.seed = static_cast<unsigned>(i * 3266489917U + 7U) | 1U;
                    g_app->effectRunners.push_back(x);
                }
                ++kopien;
                a0 = a1;
            }
            ++strahlen;
            if (kopien > 1) {
                diag::detail("fx_target_beam #" + std::to_string(i) + ": " + std::to_string(feuer.size()) + " Schuesse, " +
                             std::to_string(kopien) + " Stuecke mit eigenem Ende");
            }
        }
        if (strahlen != 0) { diag::info(std::to_string(strahlen) + " Strahlen von fx_target_beam"); }
    }
    // --- Was beim Zerbrechen spielt (CG_MiscModelExplosion) --------------
    //
    // func_breakable und misc_model_breakable, die ein use zerbricht: je
    // Material "chunks/metalexplode", "chunks/glassbreak" ..., mehrfach im
    // Kasten verteilt und von der Mitte weg gerichtet - die Engine spielt
    // sie mit theFxScheduler.PlayEffect(name, org, dir). Wann und wo,
    // rechnet MoverSim (bruchEffekte); hier nur Datei und Instanz.
    //
    // Sie stehen in effectRunners wie jeder Effekt - dann zeichnen,
    // beleuchten und klingen sie auf demselben Weg. Gezaehlt werden sie
    // eigens (bruchFxZahl), damit der Knopftest die per use gestarteten
    // Effekte weiterhin abziehen kann.
    g_app->bruchFxZahl = 0;
    for (const BruchEffekt& bf : g_app->moverSim.bruchEffekte()) {
        const std::string path = "effects/" + bf.effekt + ".efx";
        if (!ladeEffektDatei(path, bf.effekt)) {
            continue;
        }
        EffectInstance inst;
        inst.effect = &g_app->effects[path];
        for (int k = 0; k < 3; ++k) {
            inst.origin[k] = bf.ort[k];
            inst.normal[k] = bf.richtung[k];
        }
        inst.startMs = bf.ms;
        inst.loops = false;
        inst.seed = static_cast<unsigned>(g_app->bruchFxZahl * 2654435761U + bf.entity * 40503U) | 1U;
        g_app->effectRunners.push_back(inst);
        ++g_app->bruchFxZahl;
    }
    if (g_app->bruchFxZahl != 0U) {
        diag::info(std::to_string(g_app->bruchFxZahl) + " Brucheffekte (func_breakable, misc_model_breakable)");
    }
    // --- Was die Notizen einer ROFF-Bahn starten (rc592) ------------------
    //
    // "effect <name> [versatz [winkel]]" in einer .rof: G_PlayEffect am Ort
    // der Entity in dem Bild, das die Notiz traegt (G_RoffNotetrackCallback).
    // Wann und wo rechnet die Szene; hier nur Datei und Instanz.
    g_app->roffFxZahl = 0;
    for (const RoffEffektStart& rf : roffEffektStarts(g_app->scene)) {
        if (!ladeEffektDatei(rf.pfad, rf.name)) {
            continue;
        }
        EffectInstance inst;
        inst.effect = &g_app->effects[rf.pfad];
        for (int k = 0; k < 3; ++k) {
            inst.origin[k] = rf.ort[k];
            inst.normal[k] = rf.richtung[k];
        }
        inst.startMs = rf.ms;
        inst.loops = false;
        inst.seed = static_cast<unsigned>(g_app->roffFxZahl * 2246822519U + 977U) | 1U;
        g_app->effectRunners.push_back(inst);
        ++g_app->roffFxZahl;
    }
    if (g_app->roffFxZahl != 0U) {
        diag::info(std::to_string(g_app->roffFxZahl) + " Effekte aus ROFF-Notizen");
    }
    // --- Pruefung 3: DeathFX der Tode (G_PlayEffect, player_die) -------------
    // G_PlayEffect(name, org): ohne Richtung - CG_EntityEvent EV_PLAY_EFFECT
    // spielt sie mit der Achse (0, 0, 1) (G_PlayEffect, g_utils.cpp OJ).
    {
        unsigned nr = 0;
        for (const TodesFolge& tf : g_app->scene.todesFolgen) {
            for (const TodEffekt& te : tf.effekte) {
                std::string pfad = te.datei;
                if (pfad.size() < 4 || pfad.compare(pfad.size() - 4, 4, ".efx") != 0) { pfad += ".efx"; }
                if (pfad.rfind("effects/", 0) != 0) { pfad = "effects/" + pfad; }
                if (!ladeEffektDatei(pfad, te.datei)) { continue; }
                EffectInstance inst;
                inst.effect = &g_app->effects[pfad];
                for (int k = 0; k < 3; ++k) { inst.origin[k] = te.ort[static_cast<std::size_t>(k)]; }
                inst.startMs = tf.ms;
                inst.loops = false;
                inst.seed = static_cast<unsigned>(nr * 2654435761U + 4099U) | 1U;
                g_app->effectRunners.push_back(inst);
                ++nr;
            }
        }
        if (nr != 0U) { diag::info(std::to_string(nr) + " Effekte aus Toden (DeathFX)"); }
    }
    diag::info(std::to_string(gefunden) + " fx_runner laufen, " +
               std::to_string(wartend) + " warten auf ein use (STARTOFF/ONESHOT), " +
               std::to_string(fehlt) + " ohne Datei, " +
               std::to_string(g_app->effects.size()) + " Effektdateien gelesen");

    // --- Die Folgeeffekte gleich mitladen, samt Shadern -----------------
    //
    // impactfx, deathfx, emitfx und playfx nennen weitere Effekte. Bis rc568
    // wurden sie erst beim ersten Gebrauch geholt (effectByName) - mitten im
    // Bild, und ohne ihre Shader einzutragen. Hier werden sie Stufe fuer
    // Stufe vorab gelesen, bis nichts Neues mehr dazukommt. Damit stehen
    // auch ihre Emittermodelle im naechsten Schritt bereit (die Schleife
    // dort geht ueber g_app->effects).
    {
        std::vector<const efx::Effect*> offen;
        for (const auto& [pfad, ef] : g_app->effects) {
            (void)pfad;
            offen.push_back(&ef);
        }
        int nachgeladen = 0;
        int ohneDatei = 0;
        ladeFolgeeffekte(std::move(offen), &nachgeladen, &ohneDatei);
        if (nachgeladen != 0 || ohneDatei != 0) {
            diag::info(std::to_string(nachgeladen) +
                       " Folgeeffekte vorab geladen, " +
                       std::to_string(ohneDatei) + " fehlen");
        }
    }

    // --- Die Modelle, die an Emittern haengen, gleich mitladen -----------
    //
    // "Emitters don't draw themselves, but they may need to add an
    // attached model" (FxPrimitives.cpp:1375). Den Rauch gibt es seit
    // rc323, hier kommt der Koerper dazu.
    //
    // HIER und nicht beim ersten Gebrauch: eine .md3 mitten in einem Bild
    // zu lesen kostet zwanzig bis fuenfzig Millisekunden, und das haben wir
    // in rc307 bis rc311 dreimal durchgemacht.
    {
        g_app->emitterModels.clear();
        int neu = 0;
        int fehlt2 = 0;
        for (const auto& [pfad, ef] : g_app->effects) {
            (void)pfad;
            for (const efx::Primitive& pr : ef.primitives) {
                if ((pr.flags & efx::kFlagAttachedModel) == 0U ||
                    pr.models.empty()) {
                    continue;
                }
                for (const std::string& roh : pr.models) {
                    std::string low = roh;
                    for (char& c : low) {
                        c = static_cast<char>(
                            std::tolower(static_cast<unsigned char>(c)));
                    }
                    if (g_app->emitterModels.count(low) != 0U) {
                        continue;   // schon da
                    }
                    std::string data;
                    if (!readFromArchives(low, data)) {
                        diag::detail("Emittermodell \"" + low +
                                     "\" nicht gefunden");
                        ++fehlt2;
                        continue;
                    }
                    Md3Model mm;
                    std::string err;
                    if (!readMd3(data, mm, &err)) {
                        diag::detail("Emittermodell \"" + low +
                                     "\" nicht lesbar: " + err);
                        ++fehlt2;
                        continue;
                    }
                    App::EmitterModel em;
                    em.path = low;
                    // Die Texturen der Flaechen hinten anhaengen - derselbe
                    // Weg wie bei den Kartenmodellen. rc605: als Modellblock
                    // (modellBlock) - emitterModels wird bei jedem
                    // loadMapEffects geleert, und jedes prepareScene haengte
                    // die Bilder neu an (seit die Effekte der Laserfallen und
                    // Geschuetze immer geladen werden: 4-6 Bilder je Reiter,
                    // Modus tuerlauf "ein zweites prepareScene legt keine
                    // Bilder an").
                    em.shaderBase = modellBlock("e|" + low, [&mm] {
                        for (const Md3Surface& sf : mm.surfaces) {
                            TextureSet::Tex t;
                            loadTextureFor(sf.shader, t);
                            g_app->textures.byShader.push_back(std::move(t));
                        }
                    });
                    g_app->md3Files[low] = std::move(mm);
                    g_app->emitterModels[low] = std::move(em);
                    ++neu;
                }
            }
        }
        if (neu != 0 || fehlt2 != 0) {
            diag::info(std::to_string(neu) + " Emittermodelle geladen, " +
                       std::to_string(fehlt2) + " fehlen");
        }
    }

    // --- Was in diesen Effekten steckt, und was davon behaved kann -------
    //
    // Gebeten: "baue bei allem Debug ein, dass du sehen kannst, wenn was
    // nicht stimmt."
    //
    // Genau hier war es noetig. Bis rc271 stand im Protokoll nur, WIE VIELE
    // Effekte laufen - nicht, was in ihnen steht. Dass 156 Klangprimitive
    // ueber alle Dateien nie gespielt wurden, ist mir deshalb erst beim
    // Auszaehlen von aussen aufgefallen, nicht beim Lesen des Protokolls.
    //
    // Die Zeile nennt jetzt je Primitivtyp die Anzahl und ob behaved damit
    // etwas anfaengt. Wer ein Protokoll liest, sieht damit sofort, ob ein
    // fehlender Effekt an einer nicht gefundenen Datei liegt oder an einem
    // Typ, den es noch nicht gibt.
    {
        std::map<efx::PrimitiveType, int> zahl;
        for (const auto& [pfad, ef] : g_app->effects) {
            (void)pfad;
            for (const efx::Primitive& pr : ef.primitives) {
                ++zahl[pr.type];
            }
        }
        auto kann = [](efx::PrimitiveType t) {
            switch (t) {
                case efx::PrimitiveType::Particle:
                case efx::PrimitiveType::OrientedParticle:
                case efx::PrimitiveType::Tail:
                case efx::PrimitiveType::Line:
                case efx::PrimitiveType::Electricity:
                case efx::PrimitiveType::Cylinder:
                    return "gezeichnet";
                case efx::PrimitiveType::FxRunner:
                    // Seit rc333 - er zeichnet nichts, er startet einen
                    // anderen Effekt. "gezeichnet" waere hier irrefuehrend.
                    return "startet seinen playfx-Effekt";
                case efx::PrimitiveType::Decal:
                    // Seit rc332 - als flaches Viereck auf der Flaeche,
                    // ohne das Umschlagen um Kanten (CM_MarkFragments).
                    return "gezeichnet (flach, ohne Kantenumschlag)";
                case efx::PrimitiveType::Sound:
                    return "gespielt";
                case efx::PrimitiveType::Light:
                    return "beleuchtet";
                case efx::PrimitiveType::CameraShake:
                    // effectShakeAt, laengst gebaut - stand trotzdem hier
                    // als "NOCH NICHT".
                    return "wackelt die Kamera";
                case efx::PrimitiveType::Emitter:
                    // Seit rc569 je Teilchen: Modell (useModel) mit
                    // Groessenkurve und Drehung, Fahne (emitFx), Aufprall
                    // und Tod.
                    return "Modell, Fahne und Folgeeffekte";
                case efx::PrimitiveType::ScreenFlash:
                    // Seit rc569: Sprite vor dem Auge wie CFlash::Draw.
                    return "Vollbildblitz";
                default:
                    return "NOCH NICHT";
            }
        };
        // NUR bei Aenderung. Im Protokoll standen dieselben drei Zeilen
        // dreimal hintereinander - einmal je Aufbau der Ansicht. Wer ein
        // Protokoll liest, haelt Wiederholungen fuer einen Hinweis und
        // sucht nach einem Unterschied, den es nicht gibt.
        std::string uebersicht;
        for (const auto& [t, c] : zahl) {
            uebersicht += std::string("   ") + efx::typeName(t) + ": " +
                          std::to_string(c) + " - " + kann(t) + "\n";
        }
        if (uebersicht != g_app->lastEffectSummary) {
            g_app->lastEffectSummary = uebersicht;
            std::size_t at = 0;
            while (at < uebersicht.size()) {
                const std::size_t nl = uebersicht.find('\n', at);
                diag::detail(uebersicht.substr(at, nl - at));
                at = nl + 1;
            }
        }
    }

    // --- Und was von den FLAGS beachtet wird -----------------------------
    //
    // --- Diese Meldung hat GELOGEN, und das ist schlimmer als keine ------
    //
    // Hier stand bis rc357: "der Zeichner beachtet derzeit kein einziges".
    // Das war zum Zeitpunkt des Schreibens richtig und ist seit mehreren
    // Runden falsch. Im Protokoll des Nutzers stand deshalb
    //
    //     Flags, die behaved NICHT auswertet (der Zeichner beachtet
    //     derzeit kein einziges):
    //        6x impactFx - kein Aufpralleffekt
    //        1x useAlpha - Alpha nicht als Helligkeit
    //        2x usePhysics - keine Schwerkraft
    //
    // waehrend alle drei laengst gebaut sind (efxdraw.cpp:378, :455, :765).
    // Eine Meldung, die das Gegenteil der Wahrheit sagt, schickt jeden -
    // mich eingeschlossen - hinter dem falschen Fehler her.
    //
    // Nachgezaehlt: von den zwoelf Flags dieser Liste sind ACHT gebaut.
    //
    // Und der Text war auch sachlich falsch. `usePhysics` ist NICHT die
    // Schwerkraft: FX_APPLY_PHYSICS schaltet in UpdateOrigin
    // (FxPrimitives.cpp:266) den Spurtest und das Abprallen ein. Die
    // Schwerkraft kommt aus einem EIGENEN Feld ueber mAccel und wirkt
    // unabhaengig davon. Genau diese Verwechslung steht schon in der
    // Uebergabe als Falle - "Zahlen gegen die Datei halten, nicht 'es
    // bewegt sich' pruefen".
    //
    // Deshalb wird jetzt beides gemeldet, getrennt: was GEBAUT ist und
    // was FEHLT. Wer nur eine Haelfte meldet, meldet frueher oder spaeter
    // wieder das Falsche.
    //
    // Der Abgleich, Stand jetzt:
    //
    //   TYPEN: die Engine kennt dreizehn (FxScheduler.h:150 ff.). behaved
    //   liest alle dreizehn und setzt seit rc569 alle dreizehn um - siehe
    //   die Uebersicht darueber. (ScreenFlash fehlt in den 391 Dateien aus
    //   assets1, steht aber 19 mal in den 649 Dateien von base und MD.)
    //
    //   FLAGS: gezaehlt ueber die 649 Dateien von base und MD -
    //
    //     gebaut    usePhysics 464x, useModel 144x, useBBox 121x, useAlpha,
    //               impactFx, emitFx, deathFx, depthHack, setShaderTime,
    //               killOnImpact
    //     ohne      expensivePhysics 115x (wir spuren immer),
    //     Wirkung   relative 0x (nur MP-Parser)
    //
    {
        // Drei Staende, nicht zwei.
        //
        // `expensivePhysics` hat mich das gelehrt: es ist weder gebaut noch
        // fehlend. Die Engine erzwingt damit den Spurtest, den sie sonst
        // erst nach einer billigen Vorpruefung macht - und behaved spurt
        // ohnehin immer. Das Flag hat hier schlicht nichts mehr zu tun.
        //
        // Es als "gebaut" einzutragen waere gelogen (der Zeichner fasst es
        // nie an), als "fehlend" auch (es fehlt nichts). Der dritte Stand
        // ist die einzige wahre Auskunft - und der Pruefer
        // tools/lint_efxflags.py kennt ihn.
        enum class Stand { Gebaut, Fehlt, OhneWirkung };
        struct Merkmal {
            std::uint32_t bit;
            const char* name;
            const char* folge;
            Stand stand;
        };
        static constexpr Merkmal merkmale[] = {
            // --- gebaut ---------------------------------------------------
            {efx::kFlagDepthHack, "depthHack",
             "zeichnet vor allem anderen", Stand::Gebaut},
            {efx::kFlagApplyPhysics, "usePhysics",
             "Spurtest und Abprallen", Stand::Gebaut},
            {efx::kFlagEmitFx, "emitFx", "erzeugt Folgeeffekte", Stand::Gebaut},
            {efx::kFlagKillOnImpact, "killOnImpact",
             "endet an der Wand", Stand::Gebaut},
            {efx::kFlagUseAlpha, "useAlpha",
             "Blende in den Alphakanal statt in die Farbe", Stand::Gebaut},
            {efx::kFlagImpactRunsFx, "impactFx",
             "Aufpralleffekt", Stand::Gebaut},
            {efx::kFlagDeathRunsFx, "deathFx", "Endeffekt", Stand::Gebaut},
            {efx::kFlagAttachedModel, "attachedModel", "Modell", Stand::Gebaut},
            // --- ohne Wirkung -------------------------------------------
            // `relative` liest nur der MP-Parser. Im Einzelspieler entsteht
            // FX_RELATIVE allein zur Laufzeit, wenn ein Effekt an einem Bolt
            // gespielt wird (FxScheduler.cpp:1542) - dafuer gibt es seit
            // rc569 EffectInstance::anker/relativ. Das Wort in der Datei hat
            // fuer Movie Duels keine Wirkung, weder im Spiel noch hier.
            {efx::kFlagRelative, "relative",
             "ohne Wirkung - der SP-Parser ueberliest es", Stand::OhneWirkung},
            // `expensivePhysics` ERZWINGT in der Engine den Spurtest;
            // ohne das Flag prueft sie erst mit CG_PointContents und spurt
            // nur, wenn dort etwas Festes steht (FxPrimitives.cpp:283-293).
            // Pruefung 4b: so auch hier (efxdraw.cpp, spurFuer).
            {efx::kFlagExpensivePhysics, "expensivePhysics",
             "Spurtest auch ohne Festes am neuen Ort", Stand::Gebaut},
            {efx::kFlagSetShaderTime, "setShaderTime",
             "Zeitursprung auf den Beginn des Effekts", Stand::Gebaut},
            // Pruefung 4b: die Kastenspur der Kollisionskarte wie
            // CParticle::UpdateOrigin (efxdraw.cpp, spurFuer).
            {efx::kFlagUseBBox, "useBBox",
             "Kastenspur gegen Kollisionskarte und Figuren", Stand::Gebaut},
        };
        // Getrennt zaehlen. Beides zu melden ist der Punkt: eine Liste
        // allein sagt nie, ob sie die gebauten oder die fehlenden meint.
        std::map<std::string, int> gebaut;
        std::map<std::string, int> fehltZahl;
        std::map<std::string, int> ohne;
        for (const auto& [pfad, ef] : g_app->effects) {
            (void)pfad;
            for (const efx::Primitive& pr : ef.primitives) {
                for (const Merkmal& m : merkmale) {
                    if ((pr.flags & m.bit) != 0U) {
                        auto& wohin = (m.stand == Stand::Gebaut) ? gebaut
                                      : (m.stand == Stand::Fehlt) ? fehltZahl
                                                                  : ohne;
                        ++wohin[std::string(m.name) + " - " + m.folge];
                    }
                }
            }
        }
        // --- Und was von den TYPEN noch fehlt --------------------------
        //
        // Gebeten: "vergiss nicht, bei der Sache Debug einzubauen, damit du
        // siehst. Es soll alles ins Log schreiben."
        //
        // Die Typenuebersicht darueber sagt, WAS vorkommt. Diese Zeile sagt
        // zusaetzlich, was davon in DIESER Mission noch fehlt - und bei den
        // Decals, welche Einschraenkung gilt.
        {
            int decals = 0;
            int fxrunner = 0;
            for (const auto& [pf, ef] : g_app->effects) {
                (void)pf;
                for (const efx::Primitive& pr : ef.primitives) {
                    if (pr.type == efx::PrimitiveType::Decal) {
                        ++decals;
                    } else if (pr.type == efx::PrimitiveType::FxRunner) {
                        ++fxrunner;
                    }
                }
            }
            if (decals != 0) {
                diag::info(std::to_string(decals) +
                           " Decals: flach auf die Flaeche gelegt. Die "
                           "Engine schneidet sie zusaetzlich gegen die "
                           "Geometrie (CM_MarkFragments) - ueber einer Kante "
                           "steht unseres durch die Wand.");
            }
            if (fxrunner != 0) {
                diag::info(std::to_string(fxrunner) +
                           " FxRunner: spielen ihren playfx-Effekt am "
                           "eigenen Ort (seit rc333).");
            }
        }

        if (!gebaut.empty()) {
            diag::info("Flags, die behaved AUSWERTET:");
            for (const auto& [was, n] : gebaut) {
                diag::info("   " + std::to_string(n) + "x " + was);
            }
        }
        if (!ohne.empty()) {
            diag::info("Flags ohne Wirkung fuer eine Vorschau:");
            for (const auto& [was, n] : ohne) {
                diag::info("   " + std::to_string(n) + "x " + was);
            }
        }
        if (fehltZahl.empty()) {
            diag::info("Flags: kein unbeachtetes kommt in dieser Mission vor");
        } else {
            diag::info("Flags, die behaved NICHT auswertet:");
            for (const auto& [was, n] : fehltZahl) {
                diag::info("   " + std::to_string(n) + "x " + was);
            }
        }
    }

}

// Die .md3-Modelle der Karte einlesen.
//
// misc_model_static und misc_model_breakable verweisen ueber "model" auf
// eine Datei. In den Karten der Mod sind das 1549 Entities - Konsolen,
// Kisten, Rohre, Raumschiffe. Ohne sie fehlt der halbe Raum.
//
// Die Texturen kommen ueber den Shadernamen der Flaeche, genau wie bei der
// Karte selbst. Sie werden HINTEN an textures.byShader angehaengt; die
// Nummern der Karte bleiben damit unberuehrt.

// --- rc602 kartenpruefung: Gegenstaende der Karte ---------------------------
//
// Gefunden mit der Kartenpruefung: auf 87 von 278 Karten lagen Medipacks,
// Schilde, Waffen und Munition, die das Spiel zeigt - behaved zeichnete sie
// nicht. Nachgebildet: G_CallSpawn (itemlist aus ext_data/items.dat),
// G_SpawnGEntityFromSpawnVars (notsingle, Schwierigkeit), G_SpawnItem
// (targetname: erst per use) und FinishSpawningItem (Fallen mit den mins/maxs
// des Gegenstands, im Festen entfernt) - bhed/gegenstaende.h. Gezeichnet wie
// CG_Item (cg_ents.cpp:1108 MD): .md3 mit ent.axis = AnglesToAxis(spinAngles)
// (ITMSF_VERTICAL kippt), .glm ueber Ghoul2 mit G2_GenerateWorldMatrix(
// lerpAngles) (tr_ghoul2.cpp:2829, G2_misc.cpp:1724) - dort wirkt das Kippen
// nicht. Nicht nachgebildet: das Leuchten eines liegenden Lichtschwerts
// (CG_Item "Dropped saber glow effect") und weapon_saber mit NPC_type.
namespace {

// AnglesToAxis (q_math.c): axis[0] = forward, axis[1] = -right, axis[2] = up.
void winkelZuAchsen(const float w[3], float achse[3][3]) {
    constexpr float kGrad = 3.14159265358979323846F / 180.0F;
    const float sy = std::sin(w[1] * kGrad);
    const float cy = std::cos(w[1] * kGrad);
    const float sp = std::sin(w[0] * kGrad);
    const float cp = std::cos(w[0] * kGrad);
    const float sr = std::sin(w[2] * kGrad);
    const float cr = std::cos(w[2] * kGrad);
    achse[0][0] = cp * cy;
    achse[0][1] = cp * sy;
    achse[0][2] = -sp;
    const float rechts[3] = {-1.0F * sr * sp * cy + -1.0F * cr * -sy, -1.0F * sr * sp * sy + -1.0F * cr * cy,
                             -1.0F * sr * cp};
    for (int k = 0; k < 3; ++k) { achse[1][k] = -rechts[k]; }
    achse[2][0] = cr * sp * cy + -sr * -sy;
    achse[2][1] = cr * sp * sy + -sr * cy;
    achse[2][2] = cr * cp;
}

// Ghoul2-Modell eines Gegenstands, einmal je Pfad (auch der Fehlschlag).
const App::ActorAssets* gegenstandGlmFuer(const std::string& pfad) {
    g_app->gegenstaendeGenutzt.insert(pfad);   // rc610 R1: in diesem Level benutzt
    const auto have = g_app->gegenstandGlmCache.find(pfad);
    if (have != g_app->gegenstandGlmCache.end()) {
        modellBilderGenutzt(have->second);   // rc610 R2a (B3-3)
        return have->second.model.empty() ? nullptr : &have->second;
    }
    App::ActorAssets a;
    const BildSammler sammler(a.bilder);   // rc610 R2a (B3-3)
    std::string data;
    if (readFromArchives(pfad, data)) {
        std::string err;
        if (readGlm(data, a.model, &err)) {
            a.textures = texturesFor(a.model);
            // REST3c: alle Detailstufen (R_LoadMDXM), Haut und Flaechen aus Stufe 0 - G2_ComputeLOD waehlt je Bild
            // (gegenstandNetzImBild), wie bei den Griffen (hiltFor)
            const GlmModel huelle = a.model.numLods > 1 ? glmOhneNetz(a.model) : GlmModel{};
            for (int n = 1; n < a.model.numLods && n < 16; ++n) {
                GlmModel g;
                std::string fehlerStufe;
                if (!readGlm(data, g, &fehlerStufe, n) || g.surfaces.size() != a.model.surfaces.size()) {
                    diag::info("Gegenstand " + pfad + ": Detailstufe " + std::to_string(n) + " nicht lesbar - " + fehlerStufe);
                    break;
                }
                GlmModel stufe = huelle;
                for (std::size_t s = 0; s < stufe.surfaces.size(); ++s) {
                    stufe.surfaces[s].verts = std::move(g.surfaces[s].verts);
                    stufe.surfaces[s].indexes = std::move(g.surfaces[s].indexes);
                }
                a.lodModelle.push_back(std::move(stufe));
            }
        } else {
            diag::detail("Gegenstand " + pfad + " nicht lesbar: " + err);
            a.model = GlmModel{};
        }
    } else {
        g_app->fehlendeModelle.push_back(pfad);
    }
    const auto put = g_app->gegenstandGlmCache.emplace(pfad, std::move(a));
    return put.first->second.model.empty() ? nullptr : &put.first->second;
}

// Selbsttest: versteckte md3-Gegenstaende (Entity -> echter Ort).
std::map<std::size_t, std::array<float, 3>> g_versteckteMd3;
// Warum ein Gegenstand nicht steht (wartet auf use, Schwierigkeit, im Festen).
// rc604 fix604b (B3): dasselbe Modell mit festem animMap-Bild (EF_SHADER_ANIM:
// CG setzt RF_SETANIMINDEX und skinNum = s.frame, R_BindAnimatedImage nimmt
// dann dieses Bild statt der Zeit - code/rd-vanilla/tr_shade.cpp). Ein eigener
// Eintrag je Bild, damit der Zeichner nichts Neues wissen muss.
const App::ActorAssets* gegenstandGlmFuer(const std::string& pfad, int bild) {
    if (bild < 0) { return gegenstandGlmFuer(pfad); }
    const std::string schluessel = pfad + "|bild" + std::to_string(bild);
    g_app->gegenstaendeGenutzt.insert(schluessel);   // rc610 R1
    const auto have = g_app->gegenstandGlmCache.find(schluessel);
    if (have != g_app->gegenstandGlmCache.end()) {
        modellBilderGenutzt(have->second);   // rc610 R2a (B3-3)
        return have->second.model.empty() ? nullptr : &have->second;
    }
    const App::ActorAssets* basis = gegenstandGlmFuer(pfad);
    App::ActorAssets a;
    if (basis != nullptr) {
        a.model = basis->model;
        a.lodModelle = basis->lodModelle;   // REST3c
        a.textures = basis->textures;
        a.bilder = basis->bilder;   // rc610 R2a (B3-3): dieselben Bilder
        a.textures.zeichenSpeicher.reset();
        for (auto& flaeche : a.textures.stufen) {
            for (ModelTextures::FigurStufe& fs : flaeche) {
                if (fs.bilder.size() <= 1U) { continue; }
                const std::size_t i = std::min(static_cast<std::size_t>(bild), fs.bilder.size() - 1U);
                fs.bilder = {fs.bilder[i]};
                if (i < fs.pixel.size()) {
                    fs.pixel = {fs.pixel[i]};
                }
                fs.animFreq = 0.0F;
            }
        }
    }
    const auto put = g_app->gegenstandGlmCache.emplace(schluessel, std::move(a));
    return put.first->second.model.empty() ? nullptr : &put.first->second;
}

std::map<std::size_t, std::string> g_gegenstandGrund;

// Pruefung 4b: CG_Item "saber pickup item needs to be more visible"
// (cg_ents.cpp:1075-1100 OpenJK, 1269-1296 MD): wv = sin(cg.time * 0.002) *
// 0.08 + 0.2; dasselbe Modell noch einmal mit gfx/effects/solidWhite_cull und
// RF_RGB_TINT (wv, wv, 0); vierzehn Sprites yellowDroppedSaberShader
// (gfx/effects/yellow_glow) entlang -ent.axis[2] (i = -4 .. 9), Groesse 10,
// Alpha wv * 0.5 (FX_USE_ALPHA), ein Bild lang; ein Licht (1, 1, 0) mit
// wv * 350 + 180 (OpenJK) bzw. wv * 100 (Movie Duels). `welt`: die des Gegenstands samt Ghoul2-Wurzel (g2WurzelWelt) - die
// Huelle ist derselbe refEntity mit customShader und liegt genau auf ihm (vorher gg.welt ohne Wurzel: um 90 Grad verdreht).
void schwertLeuchtenZeichnen(const App::GegenstandGlm& gg, const App::ActorAssets& as,
                             const std::vector<BoneMatrix>& knochen, const float* welt, const gpu::FigurLicht& licht, const float* vp,
                             const float rechts[3], const float hoch[3], std::vector<gpu::KlingenQuad>& sprites,
                             std::vector<gpu::WeltLicht>& lichter) {
    const float cgZeit = std::floor(licht.zeit * 1000.0F);   // cg.time, ganze ms
    const float wv = std::sin(cgZeit * 0.002F) * 0.08F + 0.2F;
    auto huelle = g_app->schwertHuellen.find(gg.pfad);
    if (huelle == g_app->schwertHuellen.end()) {
        huelle = g_app->schwertHuellen
                     .emplace(gg.pfad, texturenMitShader(as.model, "gfx/effects/solidWhite_cull", FigurFarbe::Entity))
                     .first;
        if (huelle->second.stufen.empty()) {
            const auto sh = g_app->shaderMap.find("gfx/effects/solidwhite_cull");
            diag::info("Schwertleuchten: Huelle gfx/effects/solidWhite_cull fuer " + gg.pfad + " nicht zeichenbar - Shader " +
                       (sh == g_app->shaderMap.end() ? std::string("nicht in der Tabelle (") + std::to_string(g_app->shaderMap.size()) + " Eintraege)"
                                                     : "da, " + std::to_string(sh->second.stages.size()) + " Stufen") +
                       ", Modellflaechen " + std::to_string(as.model.surfaces.size()));
        }
    }
    if (!huelle->second.stufen.empty()) {
        gpu::FigurLicht l = licht;
        l.entityFarbe[0] = wv;
        l.entityFarbe[1] = wv;
        l.entityFarbe[2] = 0.0F;
        std::string f;
        const int n = gpu::zeichneFigur(as.model, &huelle->second, knochen, welt, vp, &f, &l, g_app->showCaps);
        g_app->gpuAufrufe += n;
        g_app->gpuFiguren2 += n;
    }
    static const TextureSet::Tex gelb = [] {
        TextureSet::Tex t;
        (void)loadTextureFor("gfx/effects/yellow_glow", t);
        return t;
    }();
    // RB_SurfaceSprite: left = viewaxis[1] * radius, up = viewaxis[2] * radius.
    constexpr float kGroesse = 10.0F;
    for (int i = -4; i < 10; ++i) {
        gpu::KlingenQuad q;
        float o[3];
        for (int k = 0; k < 3; ++k) { o[k] = gg.ort[k] - static_cast<float>(i) * gg.oben[k]; }
        for (int k = 0; k < 3; ++k) {
            const float links = -rechts[k] * kGroesse;
            const float oben = hoch[k] * kGroesse;
            q.ecke[0][k] = o[k] + links + oben;
            q.ecke[1][k] = o[k] - links + oben;
            q.ecke[2][k] = o[k] - links - oben;
            q.ecke[3][k] = o[k] + links - oben;
            q.farbe[k] = 255.0F;
        }
        q.tex = &gelb;
        q.mischung = 1;   // GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA, Alpha aus der Ecke
        q.staerke = wv * 0.5F;
        sprites.push_back(q);
    }
    if (g_app->showDynLights) {
        gpu::WeltLicht wl;
        for (int k = 0; k < 3; ++k) { wl.ort[k] = gg.ort[k]; }
        wl.farbe[0] = 1.0F;
        wl.farbe[1] = 1.0F;
        wl.farbe[2] = 0.0F;
        wl.radius = regelwerkMovieDuels() ? wv * 100.0F : wv * 350.0F + 180.0F;
        lichter.push_back(wl);
    }
}

// --- rc604 fix604b (B5): misc_trip_mine -----------------------------------
//
// SP_misc_trip_mine (code/game/g_misc.cpp:1819-1868 OpenJK): Spur MASK_SHOT vom
// Ursprung 128 entlang AngleVectors(s.angles); im Festen oder ins Leere bricht
// das Spiel mit ERR_DROP ab (hier: nicht aufgestellt). CreateLaserTrap /
// touchLaserTrap / WP_Stick (wp_trip_mine.cpp:37-70, 177-215; g_weapon.cpp
// WP_Stick, fudge 0): das Modell weaponData[WP_TRIP_MINE].missileMdl
// (ext_data/weapons.dat: models/weapons2/laser_trap/laser_trap_w.glm) an
// trace.endpos, Winkel vectoangles(plane.normal); origin2 = Kastenspur (+-4)
// von endpos + 32 * Normale zurueck nach endpos. An ist die Falle ohne
// targetname oder mit START_ON (1): misc_trip_mine_activate -> laserTrapThink
// ein FRAMETIME spaeter, EF_FIRING; pos4 = Kastenspur von origin2 bis
// trBase + 2048 * Normale. targetname mit START_OFF (4): EF_NODRAW bis zum use.
// Hier nur die Lage beim Spawn (Spur gegen die Welt); was danach in jedem
// FRAMETIME geschieht, rechnet laserfalleLauf (rc604).
bool tripMineLage(const MapEntity& e, TripMineLage& l) {
    if (e.classname != "misc_trip_mine" || e.origin.empty()) { return false; }
    const std::shared_ptr<const KollisionsKarte> k = geladeneKollision(g_app->map.path);
    if (!k) { return false; }
    int sf = 0;
    if (const std::string* s = e.find("spawnflags")) { sf = std::atoi(s->c_str()); }
    const bool name = e.find("targetname") != nullptr && !e.find("targetname")->empty();
    // rc604: auch targetname + START_OFF - EF_NODRAW bis zum use (laserfalleLauf).
    l.hatName = name;
    l.sichtbarAbSpawn = !(name && (sf & 4) != 0);
    float o[3] = {0.0F, 0.0F, 0.0F};
    float w[3] = {0.0F, 0.0F, 0.0F};
    (void)std::sscanf(e.origin.c_str(), "%f %f %f", &o[0], &o[1], &o[2]);
    if (const std::string* a = e.find("angles")) {
        (void)std::sscanf(a->c_str(), "%f %f %f", &w[0], &w[1], &w[2]);
    } else if (const std::string* a1 = e.find("angle")) {
        w[1] = static_cast<float>(std::atof(a1->c_str()));
    }
    float achse[3][3];
    winkelZuAchsen(w, achse);
    const float null3[3] = {0.0F, 0.0F, 0.0F};
    float ende[3];
    for (int q = 0; q < 3; ++q) { ende[q] = o[q] + 128.0F * achse[0][q]; }
    const KollisionsSpur t = kollisionsSpur(*k, o, null3, null3, ende, kMaskeSchussWelt);
    if (t.allsolid || t.startsolid || t.fraction >= 1.0F) { return false; }
    for (int q = 0; q < 3; ++q) {
        l.ort[q] = t.endpos[static_cast<std::size_t>(q)];
        l.normale[q] = t.normale[static_cast<std::size_t>(q)];
    }
    // vectoangles (q_math.c)
    const float x = l.normale[0];
    const float y = l.normale[1];
    const float z = l.normale[2];
    float gier = 0.0F;
    float nick = 0.0F;
    constexpr float kGrad = 180.0F / 3.14159265358979323846F;
    if (y == 0.0F && x == 0.0F) {
        nick = z > 0.0F ? 90.0F : 270.0F;
    } else {
        gier = std::atan2(y, x) * kGrad;
        if (gier < 0.0F) { gier += 360.0F; }
        nick = std::atan2(z, std::sqrt(x * x + y * y)) * kGrad;
        if (nick < 0.0F) { nick += 360.0F; }
    }
    l.winkel[0] = -nick;
    l.winkel[1] = gier;
    l.winkel[2] = 0.0F;
    l.strahl = !name || (sf & 1) != 0;
    {
        const float mn[3] = {-4.0F, -4.0F, -4.0F};
        const float mx[3] = {4.0F, 4.0F, 4.0F};
        float o2[3];
        for (int q = 0; q < 3; ++q) { o2[q] = l.ort[q] + 32.0F * l.normale[q]; }
        const KollisionsSpur t2 = kollisionsSpur(*k, o2, mn, mx, l.ort, kMaskeSchussWelt);
        for (int q = 0; q < 3; ++q) { o2[q] = t2.endpos[static_cast<std::size_t>(q)]; }
        for (int q = 0; q < 3; ++q) { l.origin2[q] = o2[q]; }
        float e2[3];
        for (int q = 0; q < 3; ++q) { e2[q] = l.ort[q] + 2048.0F * l.normale[q]; }
        const KollisionsSpur t3 = kollisionsSpur(*k, o2, mn, mx, e2, kMaskeSchussWelt);
        for (int q = 0; q < 3; ++q) { l.strahlEnde[q] = t3.endpos[static_cast<std::size_t>(q)]; }
    }
    return true;
}

// --- rc604 fix604b (B3): Geschuetze und Waffenstellungen ------------------
//
// Die Kartenpruefung fand sie auf 30 Karten ungezeichnet: misc_turretG2 (13),
// misc_turret (7), emplaced_gun und emplaced_eweb (je 6), misc_sentry_turret,
// misc_ion_cannon. Ihre Spawnfunktionen setzen ein Ghoul2-Modell fest im Code
// und stellen es an origin mit G_SetAngles(s.angles) auf; die Knochenwinkel,
// die sie setzen (Bone_body, swivel_bone, cannon_Yrot ... mit vec3_origin),
// lassen die Grundhaltung stehen. Ohne Spieler und Feind bewegt sich nichts.
// misc_panel_turret (ein md3) steht in der Liste der festen md3 oben.
}  // namespace

// MR9 Punkt 1: das Ghoul2-Modell, das die Spawnfunktion dieser Klasse auf dem Server laedt - G2API_InitGhoul2Model ruft
// RE_RegisterModel sofort (G2_TestModelPointers, rd-vanilla G2_API.cpp:771-825), also waehrend G_SpawnEntitiesFromString und
// VOR CG_Init und der Welt. Leer fuer alle anderen Klassen. geschuetzeAufstellen zeichnet dieselben Modelle.
std::string serverG2Modell(const MapEntity& e) {
    const std::string& c = e.classname;
    int sf = 0;
    if (const std::string* s = e.find("spawnflags")) { sf = std::atoi(s->c_str()); }
    if (c == "misc_turret") {
        // SP_misc_turret -> turret_set_models (g_turret.cpp:755-812, 865-877 OpenJK; md_g_turret.cpp:1014 MD):
        // SPF_TURRETG2_TURBO (4, nicht in Jedi Outcast) laser_cannon_model.glm, sonst turret_canon.glm.
        return (sf & 4) != 0 && !regelwerkJediOutcast() ? "models/map_objects/wedge/laser_cannon_model.glm"
                                                        : "models/map_objects/imp_mine/turret_canon.glm";
    }
    if (c == "misc_turretG2") {
        // SP_misc_turretG2 -> turretG2_set_models (g_turret.cpp:1044-1090, 1151-1182 MD, nur Movie Duels): 8 turbo.
        if (!kartenpruefung::imSpiel(c, regelwerkMovieDuels())) { return {}; }
        return (sf & 8) != 0 ? "models/map_objects/wedge/laser_cannon_model.glm" : "models/map_objects/imp_mine/turret_canon.glm";
    }
    // SP_misc_ns_turret (g_turret.cpp:1115-1126 OpenJK, :1517 MD)
    if (c == "misc_ns_turret") { return "models/map_objects/nar_shaddar/turret/turret.glm"; }
    // SP_emplaced_gun (g_emplaced.cpp:786-860 OpenJK): turret_chair.glm.
    if (c == "emplaced_gun") { return "models/map_objects/imp_mine/turret_chair.glm"; }
    // SP_emplaced_eweb (g_emplaced.cpp:416-490 OpenJK): eweb_model.glm.
    if (c == "emplaced_eweb") { return "models/map_objects/hoth/eweb_model.glm"; }
    // SP_PAS (g_turret.cpp:1784-1800 OpenJK): models/items/psgun.glm.
    if (c == "misc_sentry_turret") { return "models/items/psgun.glm"; }
    // SP_misc_model_ghoul (g_misc_model.cpp:182-186): das Modell der Entity.
    if (c == "misc_model_ghoul") {
        const std::string* m = e.find("model");
        return m != nullptr ? *m : std::string();
    }
    // SP_misc_trip_mine -> CreateLaserTrap (g_misc.cpp:1819-1850, wp_trip_mine.cpp:177-214): missileMdl von WP_TRIP_MINE.
    if (c == "misc_trip_mine") {
        TripMineLage tl;
        if (!kartenpruefung::imSpiel(c, regelwerkMovieDuels()) || !tripMineLage(e, tl)) { return {}; }
        return "models/weapons2/laser_trap/laser_trap_w.glm";
    }
    return {};
}

namespace {

void geschuetzeAufstellen(int& gefunden, int& fehlt) {
    const bool md = regelwerkMovieDuels();
    for (std::size_t i = 0; i < g_app->map.entities.size(); ++i) {
        const MapEntity& e = g_app->map.entities[i];
        const std::string& c = e.classname;
        if (!gespawntImSpiel(e)) { continue; }   // rc604
        int sf = 0;
        if (const std::string* s = e.find("spawnflags")) { sf = std::atoi(s->c_str()); }
        std::string pfad;
        float skala = 1.0F;
        bool kopfueber = false;
        int bild = -1;
        // REST3c: s.radius und s.modelScale fuer G2_ComputeLOD; ohne Zeile in der Spawnfunktion 0 (G2_ComputeLOD: flod 0, Stufe 0)
        float lodRadius = 0.0F;
        float lodSkala = 1.0F;
        if (c == "misc_turret") {
            // SP_misc_turret (code/game/g_turret.cpp:865-891 OpenJK, md_g_turret.cpp:1014 MD):
            // turret_set_models -> turret_canon.glm; finish_spawning_turret; Start_Off
            // (spawnflags 1) s.frame 1 "black", sonst 0 "glow", EF_SHADER_ANIM.
            // Rc608: SPF_TURRETG2_TURBO (4, nicht in Jedi Outcast): laser_cannon_model.glm (turret_set_models).
            pfad = serverG2Modell(e);
            kopfueber = (sf & 2) != 0;
            bild = (sf & 1) != 0 ? 1 : 0;
            // finish_spawning_turret: SPF_TURRETG2_TURBO s.radius 256, s.modelScale 2 (g_turret.cpp:976-981 OpenJK, :1377 MD9),
            // sonst keiner (OpenJK :871 auskommentiert); Jedi Outcast SP_misc_turret 80 (codeJK2/game/g_turret.cpp:575)
            if (regelwerkJediOutcast()) {
                lodRadius = 80.0F;
            } else if ((sf & 4) != 0) {
                lodRadius = 256.0F;
                lodSkala = 2.0F;
            }
        } else if (c == "misc_turretG2") {
            // SP_misc_turretG2 (md_g_turret.cpp:1151-1280 MD, nur Movie Duels): spawnflags
            // der Karte - 8 turbo (laser_cannon_model.glm), 2 kopfueber, 1 Start_Off;
            // "customscale" (bis 1023) / 100 als s.modelScale.
            if (!kartenpruefung::imSpiel(c, md)) { continue; }
            pfad = serverG2Modell(e);
            kopfueber = (sf & 2) != 0;
            bild = (sf & 1) != 0 ? 1 : 0;
            int cs = 0;
            if (const std::string* s = e.find("customscale")) { cs = std::atoi(s->c_str()); }
            cs = std::min(cs, 1023);
            if (cs > 0) { skala = static_cast<float>(cs) / 100.0F; }
            // SP_misc_turretG2 (g_turret.cpp:1228-1266 MD9): turbo (8) s.radius 128 * scale, s.modelScale scale bei customscale
            // oder turbo
            if ((sf & 8) != 0) { lodRadius = 128.0F * skala; }
            if (cs > 0 || (sf & 8) != 0) { lodSkala = skala; }
        } else if (c == "emplaced_gun") {
            pfad = serverG2Modell(e);
            // SP_emplaced_gun s.radius 110 (g_emplaced.cpp:808 OpenJK, :831 MD9); Jedi Outcast setzt keinen
            lodRadius = regelwerkJediOutcast() ? 0.0F : 110.0F;
        } else if (c == "emplaced_eweb") {
            pfad = serverG2Modell(e);
            lodRadius = 80.0F;   // SP_emplaced_eweb (g_emplaced.cpp:438 OpenJK, :465 MD9)
        } else if (c == "misc_sentry_turret") {
            pfad = serverG2Modell(e);
            lodRadius = 30.0F;   // SP_PAS (g_turret.cpp:1795 OpenJK, :2223 MD9, codeJK2 :1408)
        } else if (c == "misc_trip_mine") {
            // rc604 fix604b (B5): siehe tripMineLage.
            TripMineLage tl;
            if (!kartenpruefung::imSpiel(c, md) || !tripMineLage(e, tl)) { continue; }
            const std::string kFalle = serverG2Modell(e);
            if (gegenstandGlmFuer(kFalle) == nullptr) {
                ++fehlt;
                continue;
            }
            App::GegenstandGlm gg;
            gg.entity = i;
            gg.pfad = kFalle;
            gg.lodRadius = 60.0F;   // laserTrap->s.radius 60 (wp_trip_mine.cpp:212 OpenJK, :213 MD9, codeJK2 :214)
            float achse[3][3];
            winkelZuAchsen(tl.winkel, achse);
            for (int r = 0; r < 3; ++r) {
                for (int k = 0; k < 3; ++k) { gg.welt[r * 4 + k] = achse[k][r]; }
                gg.welt[r * 4 + 3] = tl.ort[r];
                gg.ort[r] = tl.ort[r];
            }
            gg.welt[15] = 1.0F;
            g_app->gegenstandGlm.push_back(std::move(gg));
            ++gefunden;
            continue;
        } else if (c == "misc_ion_cannon") {
            // SP_misc_ion_cannon (g_turret.cpp:2064-2080 OpenJK): ion_cannon.glm.
            // rc604: mit s.modelScale 2 2 2 (g_turret.cpp:2074) - CG_General
            // skaliert die Achsen damit (ScaleModelAxis).
            pfad = "models/map_objects/imp_mine/ion_cannon.glm";
            skala = 2.0F;
            lodRadius = 320.0F;   // SP_misc_ion_cannon (g_turret.cpp:2073 OpenJK, :2507 MD9, codeJK2 :1686)
            lodSkala = 2.0F;
        } else {
            continue;
        }
        if (!kartenpruefung::imSpiel(c, md) || e.origin.empty()) { continue; }
        if (gegenstandGlmFuer(pfad) == nullptr) {
            ++fehlt;
            continue;
        }
        float ort[3] = {0.0F, 0.0F, 0.0F};
        float w[3] = {0.0F, 0.0F, 0.0F};
        (void)std::sscanf(e.origin.c_str(), "%f %f %f", &ort[0], &ort[1], &ort[2]);
        if (const std::string* a = e.find("angles")) {
            (void)std::sscanf(a->c_str(), "%f %f %f", &w[0], &w[1], &w[2]);
        } else if (const std::string* a1 = e.find("angle")) {
            w[1] = static_cast<float>(std::atof(a1->c_str()));
        }
        if (kopfueber) {
            // finish_spawning_turret: "if ( base->spawnflags & 2 ) { s.angles[ROLL] += 180;
            // s.origin[2] -= 22.0f; }" (g_turret.cpp:895-899 OpenJK)
            w[2] += 180.0F;
            ort[2] -= 22.0F;
        }
        App::GegenstandGlm gg;
        gg.entity = i;
        gg.pfad = pfad;
        gg.bildIndex = bild;
        gg.lodRadius = lodRadius;
        gg.lodSkala = lodSkala;
        float achse[3][3];
        winkelZuAchsen(w, achse);
        for (int r = 0; r < 3; ++r) {
            for (int k = 0; k < 3; ++k) { gg.welt[r * 4 + k] = achse[k][r] * skala; }
            gg.welt[r * 4 + 3] = ort[r];
            gg.ort[r] = ort[r];
        }
        gg.welt[15] = 1.0F;
        g_app->gegenstandGlm.push_back(std::move(gg));
        ++gefunden;
    }
}

}  // namespace

// Pruefung 3 - ausserhalb des unbenannten Namensraums (app_internal.h).
const Gegenstandsliste& gegenstandslisteJetzt() {
    static Gegenstandsliste liste;
    static int regel = -1;
    static int stand = -1;
    const int r = regelwerkJediOutcast() ? 2 : regelwerkMovieDuels() ? 1 : 0;
    if (r != regel || stand != g_app->texCacheStand) {
        regel = r;
        stand = g_app->texCacheStand;
        std::string dat;
        liste = readFromArchives("ext_data/items.dat", dat) ? leseGegenstaende(dat, r == 1, r == 2) : Gegenstandsliste{};
    }
    return liste;
}

namespace {
// FindItemForWeapon / FindItemForAmmo (bg_misc.cpp OJ): der erste Platz ab 1
// mit diesem Typ und Tag.
const Gegenstand* gegenstandMit(const char* typ, const std::string& tag) {
    const Gegenstandsliste& l = gegenstandslisteJetzt();
    for (std::size_t i = 1; i < l.plaetze.size(); ++i) {
        const Gegenstand& g = l.plaetze[i];
        if (g.typ == typ && engineNamenGleich(g.tag, tag)) { return &g; }
    }
    return nullptr;
}
}  // namespace

const Gegenstand* gegenstandFuerWaffe(const std::string& waffe) { return gegenstandMit("IT_WEAPON", waffe); }
const Gegenstand* gegenstandKraftKristall() { return gegenstandMit("IT_AMMO", "AMMO_FORCE"); }

std::string abwurfModell(const TodesAbwurf& ab) {
    if (ab.art == TodesAbwurf::Art::Schwert) { return ab.waffe; }
    const Gegenstand* g = ab.art == TodesAbwurf::Art::Waffe ? gegenstandFuerWaffe(ab.waffe) : gegenstandKraftKristall();
    return g != nullptr ? g->worldmodel : std::string();
}

namespace {

void gegenstaendeAufstellen(int& gefunden, int& fehlt) {
    g_app->gegenstandGlm.clear();
    g_versteckteMd3.clear();
    g_gegenstandGrund.clear();
    std::string dat;
    if (!readFromArchives("ext_data/items.dat", dat)) {
        diag::detail("Gegenstaende: ext_data/items.dat nicht gefunden");
        return;
    }
    const bool md = regelwerkMovieDuels();
    const Gegenstandsliste liste = leseGegenstaende(dat, md, regelwerkJediOutcast());   // rc604 jk2
    const std::shared_ptr<const KollisionsKarte> k = geladeneKollision(g_app->map.path);
    // Was beim Fallen im Weg ist: die Welt und die Brush-Entities an ihrem
    // Platz beim Spawnen (G_Trace -> SV_ClipMoveToEntities,
    // CM_TransformedBoxTrace). Ob eine Brush-Entity fest ist, entscheiden hier
    // die Inhalte ihrer Brushes gegen die Maske (im Spiel zusaetzlich
    // ent->contents - func_wall START_OFF etwa hat keine).
    struct Pinsel {
        int modell = 0;
        float ursprung[3]{};
        float winkel[3]{};
    };
    std::vector<Pinsel> pinsel;
    for (const MapEntity& e : g_app->map.entities) {
        const std::string* m = e.find("model");
        int nr = 0;
        if (m == nullptr || m->size() < 2 || (*m)[0] != '*' || !parseInt(m->substr(1), nr) || nr <= 0) { continue; }
        if (e.classname.rfind("trigger_", 0) == 0) { continue; }
        Pinsel p;
        p.modell = nr;
        (void)std::sscanf(e.origin.c_str(), "%f %f %f", &p.ursprung[0], &p.ursprung[1], &p.ursprung[2]);
        if (const std::string* w = e.find("angles")) {
            (void)std::sscanf(w->c_str(), "%f %f %f", &p.winkel[0], &p.winkel[1], &p.winkel[2]);
        } else if (const std::string* w1 = e.find("angle")) {
            p.winkel[1] = static_cast<float>(std::atof(w1->c_str()));
        }
        pinsel.push_back(p);
    }
    // MASK_SOLID | CONTENTS_PLAYERCLIP (bg_public.h:998, surfaceflags.h:37 MD).
    constexpr std::uint32_t kMaske = kMaskeFest | 0x00000010U;
    const GegenstandSpur spur = [&](const std::array<float, 3>& start, const std::array<float, 3>& mins,
                                    const std::array<float, 3>& maxs, const std::array<float, 3>& ende,
                                    std::array<float, 3>& endpos, bool& startsolid) {
        KollisionsSpur best = kollisionsSpur(*k, start.data(), mins.data(), maxs.data(), ende.data(), kMaske);
        startsolid = best.startsolid;
        for (const Pinsel& p : pinsel) {
            const KollisionsSpur t = kollisionsSpur(*k, start.data(), mins.data(), maxs.data(), ende.data(), kMaske,
                                                    p.modell, p.ursprung, p.winkel);
            if (t.startsolid) { startsolid = true; }
            if (t.fraction < best.fraction) { best = t; }
        }
        endpos = best.endpos;
    };
    int zahl = 0;
    int ohne = 0;
    for (std::size_t i = 0; i < g_app->map.entities.size(); ++i) {
        const MapEntity& e = g_app->map.entities[i];
        const Gegenstand* g = liste.spawnbar(e.classname);
        if (g == nullptr) { continue; }
        const GegenstandAufstellung a =
            gegenstandAufstellen(e, *g, regelwerkSpielstufe(), md, k ? spur : GegenstandSpur{}, &g_app->saberMap,
                                 regelwerkJediOutcast());
        if (!a.sichtbar) {
            diag::detail("Gegenstand " + e.classname + " #" + std::to_string(i) + ": " + a.grund);
            g_gegenstandGrund[i] = a.grund;
            ++ohne;
            continue;
        }
        if (a.glm) {
            if (gegenstandGlmFuer(a.modell) == nullptr) {
                // Auch im Spiel nichts: G2API_InitGhoul2Model scheitert, und
                // cgi_R_RegisterModel findet die Datei ebenso wenig.
                g_gegenstandGrund[i] = "Modell fehlt: " + a.modell;
                ++fehlt;
                continue;
            }
            App::GegenstandGlm gg;
            gg.entity = i;
            gg.pfad = a.modell;
            // FinishSpawningItem: s.radius 20 (g_items.cpp:1135 OpenJK, :1375/:1586 MD9, codeJK2 :846)
            gg.lodRadius = 20.0F;
            float achse[3][3];
            winkelZuAchsen(a.winkel.data(), achse);
            // G2_GenerateWorldMatrix: matrix[r][c] = axis[c][r], Spalte 3 = Ort.
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) { gg.welt[r * 4 + c] = achse[c][r]; }
                gg.welt[r * 4 + 3] = a.ort[static_cast<std::size_t>(r)];
                gg.ort[r] = a.ort[static_cast<std::size_t>(r)];
            }
            gg.welt[15] = 1.0F;
            // Pruefung 4b: das Leuchten (CG_Item, cg_ents.cpp:1075-1100 OpenJK,
            // 1272-1296 MD; Jedi Outcast hat es nicht).
            const std::string* sfText = e.find("spawnflags");
            const int sf = sfText != nullptr ? std::atoi(sfText->c_str()) : 0;
            if (!regelwerkJediOutcast() && g->typ == "IT_WEAPON" && g->tag == "WP_SABER" && (sf & kItmsfNoGlow) == 0) {
                gg.schwertLeuchten = true;
                float spin[3][3];
                winkelZuAchsen(a.md3Winkel.data(), spin);
                for (int r = 0; r < 3; ++r) { gg.oben[r] = spin[2][r]; }
            }
            g_app->gegenstandGlm.push_back(std::move(gg));
            ++zahl;
            continue;
        }
        std::string low = a.modell;
        for (char& c : low) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        if (g_app->md3Files.find(low) == g_app->md3Files.end()) {
            std::string data;
            Md3Model mm;
            std::string err;
            if (!readFromArchives(a.modell, data)) {
                g_app->fehlendeModelle.push_back(a.modell);
                g_gegenstandGrund[i] = "Modell fehlt: " + a.modell;
                ++fehlt;
                continue;
            }
            if (!readMd3(data, mm, &err)) {
                diag::info("Gegenstand nicht lesbar: " + a.modell + " - " + err);
                g_gegenstandGrund[i] = "Modell nicht lesbar: " + a.modell;
                ++fehlt;
                continue;
            }
            g_app->md3Files[low] = std::move(mm);
        }
        const Md3Model& mm = g_app->md3Files[low];
        if (mm.empty()) {
            g_gegenstandGrund[i] = "Modell ohne Flaechen: " + a.modell;   // zeichnet auch im Spiel nichts
            continue;
        }
        App::MapModel item;
        item.path = low;
        item.frames = mm.numFrames;
        item.standbild = true;   // CG_Item: ent.frame bleibt 0
        item.entity = i;
        for (int q = 0; q < 3; ++q) {
            item.origin[q] = a.ort[static_cast<std::size_t>(q)];
            item.angles[q] = a.md3Winkel[static_cast<std::size_t>(q)];
        }
        item.shaderBase = modellBlock("g|" + low, [&mm] {
            for (const Md3Surface& sf : mm.surfaces) {
                TextureSet::Tex t;
                loadTextureFor(sf.shader, t);
                g_app->textures.byShader.push_back(std::move(t));
            }
        });
        g_app->mapModels.push_back(std::move(item));
        ++gefunden;
        ++zahl;
    }
    diag::info("Gegenstaende: " + std::to_string(zahl) + " aufgestellt, " + std::to_string(ohne) +
               " nicht (wartet/unsichtbar/entfernt)");
}

}  // namespace

bool gegenstandInstanz(std::size_t entity, float ort[3], std::string* modell, bool* glm) {
    for (const App::GegenstandGlm& gg : g_app->gegenstandGlm) {
        if (gg.entity != entity) { continue; }
        for (int k = 0; k < 3; ++k) { ort[k] = gg.ort[k]; }
        if (modell != nullptr) { *modell = gg.pfad; }
        if (glm != nullptr) { *glm = true; }
        return true;
    }
    for (const App::MapModel& mm : g_app->mapModels) {
        if (mm.entity != entity || mm.anBrush != 0) { continue; }
        const MapEntity& e = g_app->map.entities[entity];
        if (e.classname.rfind("misc_", 0) == 0) { continue; }
        const auto v = g_versteckteMd3.find(entity);
        for (int k = 0; k < 3; ++k) { ort[k] = v != g_versteckteMd3.end() ? v->second[static_cast<std::size_t>(k)] : mm.origin[k]; }
        if (modell != nullptr) { *modell = mm.path; }
        if (glm != nullptr) { *glm = false; }
        return true;
    }
    return false;
}

bool gegenstandNichtImSpiel(std::size_t entity, std::string* grund) {
    const auto it = g_gegenstandGrund.find(entity);
    if (it == g_gegenstandGrund.end()) { return false; }
    if (grund != nullptr) { *grund = it->second; }
    return true;
}

void gegenstandVerstecken(std::size_t entity, bool aus) {
    for (App::GegenstandGlm& gg : g_app->gegenstandGlm) {
        if (gg.entity == entity) { gg.versteckt = aus; }
    }
    for (App::MapModel& mm : g_app->mapModels) {
        if (mm.entity != entity || mm.anBrush != 0) { continue; }
        if (aus && g_versteckteMd3.count(entity) == 0U) {
            g_versteckteMd3[entity] = {mm.origin[0], mm.origin[1], mm.origin[2]};
            mm.origin[2] -= 100000.0F;
        } else if (!aus) {
            const auto v = g_versteckteMd3.find(entity);
            if (v != g_versteckteMd3.end()) {
                for (int k = 0; k < 3; ++k) { mm.origin[k] = v->second[static_cast<std::size_t>(k)]; }
                g_versteckteMd3.erase(v);
            }
        }
    }
}

// Pruefung 4b: siehe app_internal.h. Der Kasten wie SP_misc_model_breakable
// ("mins"/"maxs", sonst +-16; tie_bomber +-80; mal modelscale), die Spur der
// Wege (Welt und Brush-Entities; Figuren trifft sie nicht - siehe Notizen).
void objektWuerfeSetzen() {
    const std::shared_ptr<const NavWelt> welt = navWeltVorschau();
    const NavSpurFn spur = welt ? welt->spur : NavSpurFn{};
    for (App::MapModel& mm : g_app->mapModels) {
        if (mm.entity >= g_app->map.entities.size()) { continue; }
        const MapEntity& e = g_app->map.entities[mm.entity];
        mm.wurf.reset();
        if (e.classname != "misc_model_breakable") { continue; }
        const std::string* gr = e.find("gravity");
        if (gr == nullptr || std::atof(gr->c_str()) == 0.0) { continue; }
        ObjektStart s;
        (void)std::sscanf(e.origin.c_str(), "%f %f %f", &s.ort[0], &s.ort[1], &s.ort[2]);
        for (int k = 0; k < 3; ++k) { s.winkel[static_cast<std::size_t>(k)] = mm.angles[k]; }
        if (const std::string* v = e.find("mins")) { (void)std::sscanf(v->c_str(), "%f %f %f", &s.mins[0], &s.mins[1], &s.mins[2]); }
        if (const std::string* v = e.find("maxs")) { (void)std::sscanf(v->c_str(), "%f %f %f", &s.maxs[0], &s.maxs[1], &s.maxs[2]); }
        if (s.mins == NavVec{0.0F, 0.0F, 0.0F}) { s.mins = {-16.0F, -16.0F, -16.0F}; }
        if (s.maxs == NavVec{0.0F, 0.0F, 0.0F}) { s.maxs = {16.0F, 16.0F, 16.0F}; }
        for (std::size_t k = 0; k < 3; ++k) {
            s.mins[k] *= mm.scale[k];
            s.maxs[k] *= mm.scale[k];
        }
        if (const std::string* v = e.find("mass")) { s.masse = static_cast<float>(std::atof(v->c_str())); }
        s.entity = static_cast<int>(mm.entity);
        const ObjektStart ab = objektAbsetzen(s, spur);
        for (std::size_t k = 0; k < 3; ++k) {
            mm.origin[k] = ab.ort[k];
            mm.angles[k] = ab.winkel[k];
        }
        const std::string* zielName = e.find("throwtarget");
        if (zielName == nullptr || zielName->empty()) { continue; }
        // G_Find(NULL, FOFS(targetname), target4): das erste mit diesem Namen.
        const MapEntity* ziel = nullptr;
        for (const MapEntity& z : g_app->map.entities) {
            if (engineNamenGleich(z.targetname, *zielName)) {
                ziel = &z;
                break;
            }
        }
        if (ziel == nullptr) { continue; }   // "nothing to throw ourselves at"
        NavVec zielOrt{};
        (void)std::sscanf(ziel->origin.c_str(), "%f %f %f", &zielOrt[0], &zielOrt[1], &zielOrt[2]);
        std::vector<double> zeiten;
        for (const MoverSim::ObjektWurf& w : g_app->moverSim.wuerfe()) {
            if (w.entity == mm.entity) { zeiten.push_back(w.ms); }
        }
        if (zeiten.empty()) { continue; }
        std::sort(zeiten.begin(), zeiten.end());
        mm.wurf = std::make_shared<const AbwurfBahn>(wirfObjekt(ab, zeiten, zielOrt, spur));
    }
}

// MRESTE 4: ein Ghoul2-Kartenmodell je LOD-Stufe als starres Netz (modell::glmStandbild: Bild 0 der GLA, Shader der
// Datei) nach `dateien` - Stufe 0 unter `low`, Stufe n unter "low|lod<n>". Die GLA nennt die Datei (mdxm->animName,
// R_LoadMDXM laedt "<animName>.gla"). Zurueck die Zahl der Stufen; 0: nicht lesbar oder ohne passende GLA (dann steht ein
// leeres Modell unter `low`, das Spiel zeichnet nichts).
int glmStufenLaden(const std::string& data, const std::string& low, std::map<std::string, Md3Model>& dateien, std::string& fehler) {
    GlmModel erste;
    if (!readGlm(data, erste, &fehler, 0)) {
        dateien[low] = Md3Model{};
        return 0;
    }
    std::string glaDaten;
    GlaAnimation gla;
    if (erste.animFile == modell::kStandardGlaName) {
        gla = modell::standardGla();   // FakeGLAFile (RE_RegisterModels_GetDiskFile)
    } else if (!readFromArchives(erste.animFile + ".gla", glaDaten) || !readGla(glaDaten, gla, &fehler)) {
        if (fehler.empty()) { fehler = "missing animation file " + erste.animFile; }
        dateien[low] = Md3Model{};
        return 0;
    }
    const int stufen = std::max(erste.numLods, 1);
    for (int n = 0; n < stufen; ++n) {
        GlmModel g;
        if (n == 0) {
            g = std::move(erste);
        } else if (!readGlm(data, g, &fehler, n)) {
            return n;
        }
        Md3Model m;
        if (!modell::glmStandbild(g, gla, m)) {
            fehler = "different bones than anim (" + std::to_string(g.numBones) + " != " + std::to_string(gla.bones.size()) + ")";
            dateien[low] = Md3Model{};
            return 0;
        }
        dateien[n == 0 ? low : low + "|lod" + std::to_string(n)] = std::move(m);
    }
    return stufen;
}

std::array<int, 4>& md3StufenProbe() {
    static std::array<int, 4> zahl{};
    return zahl;
}

int kartenModellBasis(const App::MapModel& mm, int stufe) {
    return mm.md3Stufen >= 2 && stufe > 0 && stufe < 3 ? mm.md3StufenBasis[stufe] : mm.shaderBase;
}

int kartenModellStufe(const App::MapModel& mm, const float ort[3], const Camera& cam, int bild) {
    if (mm.glmStufen < 2 && mm.md3Stufen < 2) { return 0; }
    const modell::Zielspiel ziel = regelwerkJediOutcast() ? modell::Zielspiel::Jk2Sp
                                   : regelwerkMovieDuels() ? modell::Zielspiel::MdSp
                                                           : modell::Zielspiel::JkaSp;
    float vorn[3];
    cam.forward(vorn);
    modell::LodLage l;
    if (mm.md3Stufen >= 2) {
        // REST3d: R_ComputeLOD - md3[0] (die volle Stufe), frame += ent->e.frame, RadiusFromBounds; ProjectRadius mit
        // ent->e.origin; r_lodscale und r_lodbias wie bei Ghoul2 (tr_init.cpp)
        if (mm.md3BildRadius.empty()) { return 0; }
        l.stufenZahl = mm.md3Stufen;
        l.radius = mm.md3BildRadius[static_cast<std::size_t>(std::clamp(bild, 0, static_cast<int>(mm.md3BildRadius.size()) - 1))];
        l.lodscale = modell::grenzen(ziel).lodscale;
        l.abstand = vorn[0] * (ort[0] - cam.pos[0]) + vorn[1] * (ort[1] - cam.pos[1]) + vorn[2] * (ort[2] - cam.pos[2]);
        l.projektion5 = 1.0F / std::tan(cam.fovY * 3.14159265F / 360.0F);
        const int stufe = modell::md3LodWieImSpiel(l);
        ++md3StufenProbe()[static_cast<std::size_t>(std::clamp(stufe, 0, 3))];
        return stufe;
    }
    l.stufenZahl = mm.glmStufen;
    l.radius = mm.glmRadius;
    l.skala = std::max({mm.scale[0], mm.scale[1], mm.scale[2]});   // largestScale (CG_Mover: 0 -> 1)
    l.lodscale = modell::grenzen(ziel).lodscale;                   // r_lodscale, r_lodbias "0" (tr_init.cpp:1557-1559)
    l.abstand = vorn[0] * (ort[0] - cam.pos[0]) + vorn[1] * (ort[1] - cam.pos[1]) + vorn[2] * (ort[2] - cam.pos[2]);
    l.projektion5 = 1.0F / std::tan(cam.fovY * 3.14159265F / 360.0F);
    return modell::lodWieImSpiel(l);
}

// MERGE2 Punkt 4: ent->e.radius einer Figur. CG_SetGhoul2Info nimmt currentState.radius (cg_ents.cpp:287-293 MD9, OpenJK
// :244-250; CG_Player ruft es gleich nach dem memset, cg_players.cpp:6882-6885 OpenJK). Den setzt NPC_ParseParms mit
// "height" n (NPC_stats.cpp:3659-3686 MD9: s.radius = n), sonst G_SetG2PlayerModelInfo am Ende des Lesens
// (g_client.cpp:2218-2270 MD9): CLASS_SAND_CREATURE 256, CLASS_RANCOR 300 (spawnflags 1) / 150, sonst der groesste
// Betrag von mins/maxs (DEFAULT_MINS_0/1 -16 bzw. "width", DEFAULT_MINS_2 -24, maxs[2] 40 bzw. height - 24), 0 -> 60.
const NpcDef* figurNpcDef(const Actor& a) {
    auto it = g_app->npcMap.find(a.npcType);
    if (it == g_app->npcMap.end()) {
        std::string k = a.npcType;
        for (char& c : k) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        it = g_app->npcMap.find(k);
    }
    return it != g_app->npcMap.end() ? &it->second : nullptr;
}

float figurLodRadius(const Actor& a, const NpcDef* npc) {
    // REST3d: Fahrzeuge (CLASS_VEHICLE) sind eigene NPC-Entities mit eigener Ghoul2-Instanz und nehmen dieselbe Regel: "height"
    // der .npc (NPC_stats.cpp:3659-3686 MD9, bei VH_FIGHTER mittig) bzw. mins/maxs in G_SetG2PlayerModelInfo. "g2radius" der .veh
    // liest im Einzelspieler nur die Radaranzeige (cg_draw.cpp:10065 MD9); als Zeichenradius (s.g2radius) gilt er nur im Mehrspieler.
    // REST3b: SP_misc_atst_drivable setzt s.radius 320 (code/game/g_misc.cpp:3084 OpenJK, codeJK2/game/g_misc.cpp:2737), ebenso
    // G_DriveATST fuer den Spieler im AT-ST (codeJK2/game/g_client.cpp:1466, code/game/g_misc.cpp:3116)
    if (a.kartenEntity >= 0 && static_cast<std::size_t>(a.kartenEntity) < g_app->map.entities.size() &&
        g_app->map.entities[static_cast<std::size_t>(a.kartenEntity)].classname == "misc_atst_drivable") {
        return 320.0F;
    }
    if (npc != nullptr && npc->klasse == "class_sand_creature") { return 256.0F; }
    if (npc != nullptr && npc->klasse == "class_rancor") { return (a.spawnflags & 1) != 0 ? 300.0F : 150.0F; }
    if (npc != nullptr && npc->hoehe >= 0.0F && static_cast<int>(npc->hoehe) > 0) { return static_cast<float>(static_cast<int>(npc->hoehe)); }
    const float breite = npc != nullptr && npc->breite >= 0.0F ? npc->breite : 16.0F;
    const float oben = npc != nullptr && npc->hoehe >= 0.0F ? npc->hoehe - 24.0F : 40.0F;
    const int r = static_cast<int>(std::max({breite, 24.0F, oben}));
    return r != 0 ? static_cast<float>(r) : 60.0F;
}

// REST3b: die Lage fuer G2_ComputeLOD aus der refEntity der Figur (ohne die Stufenzahl, die je Modell gilt)
bool figurLodLage(const ActorDraw& a, const float fw[16], const Camera& cam, modell::LodLage& l) {
    if (a.figur < 0 || static_cast<std::size_t>(a.figur) >= g_app->scene.actors.size()) { return false; }
    const modell::Zielspiel ziel = regelwerkJediOutcast() ? modell::Zielspiel::Jk2Sp
                                   : regelwerkMovieDuels() ? modell::Zielspiel::MdSp
                                                           : modell::Zielspiel::JkaSp;
    float vorn[3];
    cam.forward(vorn);
    const Actor& akteur = g_app->scene.actors[static_cast<std::size_t>(a.figur)];
    const NpcDef* npc = figurNpcDef(akteur);
    l.radius = figurLodRadius(akteur, npc);
    // FIX6 P51: largestScale aus s.modelScale (0 -> 1 in lodWieImSpiel), nicht aus dem gezeichneten Massstab a.skala
    l.skala = npc != nullptr ? npcGroessteSkala(*npc) : 1.0F;
    l.lodscale = modell::grenzen(ziel).lodscale;                  // r_lodscale, r_lodbias "0"
    // ProjectRadius mit ent->e.origin (samt 24 * (scale - 1), CG_Player) entlang der Blickachse
    l.abstand = vorn[0] * (fw[3] - cam.pos[0]) + vorn[1] * (fw[7] - cam.pos[1]) + vorn[2] * (fw[11] - cam.pos[2]);
    l.projektion5 = 1.0F / std::tan(cam.fovY * 3.14159265F / 360.0F);
    return true;
}

std::array<int, 4>& anbauStufenProbe() {
    static std::array<int, 4> zahl{};
    return zahl;
}

const GlmModel& anbauNetzImBild(const ActorDraw& a, const AnbauDraw& an, const float fw[16], const Camera& cam) {
    modell::LodLage l;
    if (an.lodModelle == nullptr || an.lodModelle->empty() || !figurLodLage(a, fw, cam, l)) {
        ++anbauStufenProbe()[0];
        return *an.model;
    }
    l.stufenZahl = static_cast<int>(an.lodModelle->size()) + 1;
    const int stufe = modell::lodWieImSpiel(l);
    ++anbauStufenProbe()[static_cast<std::size_t>(std::clamp(stufe, 0, 3))];
    return stufe <= 0 ? *an.model : (*an.lodModelle)[static_cast<std::size_t>(stufe - 1)];
}

std::array<int, 4>& gegenstandStufenProbe() {
    static std::array<int, 4> zahl{};
    return zahl;
}

const GlmModel& gegenstandNetzImBild(const App::GegenstandGlm& gg, const App::ActorAssets& as, const float ort[3], const Camera& cam) {
    if (as.lodModelle.empty()) {
        ++gegenstandStufenProbe()[0];
        return as.model;
    }
    const modell::Zielspiel ziel = regelwerkJediOutcast() ? modell::Zielspiel::Jk2Sp
                                   : regelwerkMovieDuels() ? modell::Zielspiel::MdSp
                                                           : modell::Zielspiel::JkaSp;
    float vorn[3];
    cam.forward(vorn);
    modell::LodLage l;
    l.stufenZahl = static_cast<int>(as.lodModelle.size()) + 1;
    l.radius = gg.lodRadius;
    l.skala = gg.lodSkala;
    l.lodscale = modell::grenzen(ziel).lodscale;   // r_lodscale, r_lodbias "0"
    l.abstand = vorn[0] * (ort[0] - cam.pos[0]) + vorn[1] * (ort[1] - cam.pos[1]) + vorn[2] * (ort[2] - cam.pos[2]);
    l.projektion5 = 1.0F / std::tan(cam.fovY * 3.14159265F / 360.0F);
    const int stufe = modell::lodWieImSpiel(l);
    ++gegenstandStufenProbe()[static_cast<std::size_t>(std::clamp(stufe, 0, 3))];
    return stufe <= 0 ? as.model : as.lodModelle[static_cast<std::size_t>(stufe - 1)];
}

const GlmModel& figurNetzImBild(const ActorDraw& a, const float fw[16], const Camera& cam) {
    if (a.figur < 0 || static_cast<std::size_t>(a.figur) >= g_app->actorAssets.size() ||
        static_cast<std::size_t>(a.figur) >= g_app->scene.actors.size()) {
        return *a.model;
    }
    const std::shared_ptr<const App::ActorAssets>& as = g_app->actorAssets[static_cast<std::size_t>(a.figur)];
    if (!as || as->lodModelle.empty() || a.model != &as->model) { return *a.model; }
    modell::LodLage l;
    if (!figurLodLage(a, fw, cam, l)) { return *a.model; }
    l.stufenZahl = static_cast<int>(as->lodModelle.size()) + 1;
    const int stufe = modell::lodWieImSpiel(l);
    return stufe <= 0 ? as->model : as->lodModelle[static_cast<std::size_t>(stufe - 1)];
}

// rc608 Teil 13b: die Kartenmodelle einer Entity-Liste aufstellen (misc_model_static, _breakable, die festen Modelle,
// model2 an Brush-Movern) - fuer die Vorschau und fuer das Spielbild des Karten-Editors mit demselben Code. Die
// Bilder kommen hinten an z.textures (modellBlockIn), die Dateien nach z.dateien.
void kartenModelleAufstellen(const KartenModellZiel& z, int& gefunden, int& fehlt) {
    for (const MapEntity& e : *z.entities) {
        if (!gespawntImSpiel(e)) { continue; }   // rc604
        if (miscModelStaticImFesten(e, *z.geo)) {   // Stufe 6 (OpenJK#1358)
            diag::info("misc_model_static bei " + e.origin + ": Pruefpunkt im Festen, das Spiel zeichnet es nie (OpenJK#1358)");
            continue;
        }
        const std::string* mp = e.find("model");
        // Die Waffenstaender nehmen ihr Modell NICHT aus dem Schluessel -
        // g_misc_model.cpp setzt es fest: SP_misc_model_gun_rack
        // G_ModelIndex("models/map_objects/kejim/weaponsrack.md3"),
        // spawn_rack_goods (ammo_rack) ".../kejim/weaponsrung.md3".
        // In den MD-Karten steht oft imperial/... (gibt es nicht) oder gar
        // nichts - 270 Staender, die vorher fehlten.
        static const std::string kGunRack = "models/map_objects/kejim/weaponsrack.md3";
        static const std::string kAmmoRack = "models/map_objects/kejim/weaponsrung.md3";
        // Ebenso fest im Code (g_misc.cpp): SP_misc_exploding_crate,
        // SP_misc_gas_tank, SP_misc_crystal_crate, SP_misc_model_bomb_planted
        // und SP_misc_model_beacon. Die Kiste "rocket_crate_dan" in md_afh
        // fehlte so.
        static const std::pair<const char*, std::string> kFest[] = {
            {"misc_exploding_crate", "models/map_objects/nar_shaddar/crate_xplode.md3"},
            {"misc_gas_tank", "models/map_objects/imp_mine/tank.md3"},
            {"misc_crystal_crate", "models/map_objects/imp_mine/crate_open.md3"},
            {"misc_model_bomb_planted", "models/map_objects/factory/bomb_new_deact.md3"},
            {"misc_model_beacon", "models/map_objects/wedge/beacon.md3"},
            // rc602 kartenpruefung: SP_misc_shield_floor_unit (g_misc.cpp:2400
            // MD), SP_misc_ammo_floor_unit (:2638), SP_misc_security_panel
            // (g_mover.cpp:2869), SP_misc_camera (g_misc.cpp:953, der Kopf;
            // der Fuss kommt unten dazu).
            {"misc_shield_floor_unit", "models/items/a_shield_converter.md3"},
            {"misc_ammo_floor_unit", "models/items/a_pwr_converter.md3"},
            {"misc_security_panel", "models/map_objects/kejim/sec_panel.md3"},
            {"misc_camera", "models/map_objects/kejim/impcam.md3"},
            // rc604 fix604b (B3): SP_misc_panel_turret (code/game/g_turret.cpp:2484-2516
            // OpenJK): ladyluck_gun.md3 an origin, G_SetAngles(s.angles).
            {"misc_panel_turret", "models/map_objects/imp_mine/ladyluck_gun.md3"},
        };
        bool fest = false;
        if (e.classname == "misc_model_gun_rack") {
            mp = &kGunRack;
        } else if (e.classname == "misc_model_ammo_rack") {
            mp = &kAmmoRack;
        } else {
            for (const auto& [klasse, pfad] : kFest) {
                if (e.classname == klasse) {
                    mp = &pfad;
                    fest = true;
                }
            }
        }
        // "model2" an einem Brush-Mover (func_static, func_door, ...): das md3
        // haengt am Mover und faehrt mit ihm - etwa ein Schiffsmodell an
        // einem unsichtbaren Brush (rc592; vorher fehlte es ganz).
        int anBrush = 0;
        // MRESTE 4: ein .glm als model2 macht nur InitMover zum Ghoul2-Modell (strstr( ent->model2, ".glm" ),
        // g_mover.cpp:1069-1080 OpenJK, codeJK2 :1061-1073); InitBBrush (func_breakable, g_breakable.cpp:281-284) setzt nur
        // s.modelindex2 - CG_Mover reicht dann ein leeres ghoul2 weiter, R_AddGhoulSurfaces zeichnet nichts
        // (G2_SetupModelPointers, tr_ghoul2.cpp:2580-2583).
        bool glmAmMover = false;
        if (const std::string* m2 = e.find("model2");
            m2 != nullptr && m2->size() > 4 && mp != nullptr && !mp->empty() && (*mp)[0] == '*' &&
            e.classname.rfind("func_", 0) == 0) {
            int nr = 0;
            if (parseInt(mp->substr(1), nr) && nr > 0) {
                anBrush = nr;
                mp = m2;
                static const char* const kInitMover[] = {"func_door",     "func_plat",    "func_button",   "func_train",
                                                         "func_static",   "func_rotating", "func_bobbing", "func_pendulum",
                                                         "func_wall",     "func_usable"};
                glmAmMover = m2->find(".glm") != std::string::npos &&
                             std::find(std::begin(kInitMover), std::end(kInitMover), e.classname) != std::end(kInitMover);
            }
        }
        // rc604 fix604b (B6): ohne "origin" steht eine gespawnte Entity am
        // Nullpunkt - G_SetOrigin(self, self->s.origin) mit dem leeren s.origin
        // (G_SpawnGEntityFromSpawnVars liest nur, was dasteht). vjun3 hat so
        // einen misc_model_ammo_rack mit nichts als der Klasse.
        const bool gespawntesModell = e.classname.rfind("misc_model", 0) == 0 || fest;
        if (mp == nullptr || mp->size() < 5 || (e.origin.empty() && anBrush == 0 && !gespawntesModell)) {
            continue;
        }
        // Nur, was die Engine als Modell aufstellt: misc_model_static,
        // _breakable, _gun_rack, _ammo_rack, _beacon ... Ein target_speaker
        // mit "model"-Schluessel (yavin1b) oder misc_siege_item (nur im
        // Mehrspieler) zeichnet das Einzelspieler-Spiel nicht.
        if (e.classname.rfind("misc_model", 0) != 0 && !fest && anBrush == 0) {
            continue;
        }
        std::string low = *mp;
        for (char& c : low) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        // MRESTE 4: ein Ghoul2-Modell zeichnet das Spiel als model2 eines InitMover-Movers und als misc_model_ghoul
        // (G2API_InitGhoul2Model, CG_Mover / CG_General mit ent.ghoul2).
        const bool glm = low.size() >= 4 && low.compare(low.size() - 4, 4, ".glm") == 0 &&
                         (anBrush > 0 ? glmAmMover : e.classname == "misc_model_ghoul");
        if (!glm && (low.size() < 4 || low.compare(low.size() - 4, 4, ".md3") != 0)) {
            continue;   // "*12" ist ein Brush-Modell, das laeuft anderswo
        }

        if (z.dateien->find(low) == z.dateien->end()) {
            std::string data;
            if (!readFromArchives(*mp, data)) {
                diag::info("kein Modell: " + *mp);
                z.fehlend->push_back(*mp);
                ++fehlt;
                continue;
            }
            std::string err;
            if (glm) {
                if (glmStufenLaden(data, low, *z.dateien, err) == 0) {
                    diag::info("Ghoul2-Kartenmodell nicht gezeichnet: " + *mp + " - " + err);
                    ++fehlt;
                    continue;
                }
            } else {
                Md3Model mm;
                if (!readMd3(data, mm, &err)) {
                    diag::info("Modell nicht lesbar: " + *mp + " - " + err);
                    ++fehlt;
                    continue;
                }
                (*z.dateien)[low] = std::move(mm);
                // REST3d: die Detailstufen wie RE_RegisterModel (tr_model.cpp:656-736 MD9): von Name_2.md3 abwaerts; fehlt eine
                // Stufe unter einer schon geladenen, bricht das Spiel ab ("has LOD %d but is missing LOD %d") - dann hier ohne
                // Stufen und eine Meldung.
                Md3Model stufe[3];
                bool da[3] = {true, false, false};
                bool abbruch = false;
                const std::string stamm = low.substr(0, low.size() - 4);
                for (int n = 2; n >= 1; --n) {
                    std::string sd;
                    std::string se;
                    da[n] = readFromArchives(stamm + "_" + std::to_string(n) + ".md3", sd) && readMd3(sd, stufe[n], &se);
                    abbruch = abbruch || (!da[n] && n == 1 && da[2]);
                }
                if (abbruch) {
                    diag::info("Spielabbruch im Spiel: " + *mp + " hat LOD 2, aber nicht LOD 1 (R_LoadMD3) - ohne Detailstufen gezeichnet");
                } else {
                    for (int n = 1; n <= 2 && da[n]; ++n) { (*z.dateien)[low + "|lod" + std::to_string(n)] = std::move(stufe[n]); }
                }
            }
        }
        const Md3Model& mm = (*z.dateien)[low];
        if (mm.empty()) {
            continue;   // gueltig, aber ohne Flaechen (reines Tag-Modell)
        }

        App::MapModel item;
        item.path = low;
        item.frames = mm.numFrames;
        if (glm) {
            item.glmStufen = 1;
            while (z.dateien->count(low + "|lod" + std::to_string(item.glmStufen)) != 0U) { ++item.glmStufen; }
            item.glmRadius = anBrush > 0 ? 120.0F : 50.0F;   // s.radius: InitMover / SP_misc_model_ghoul
        } else if (z.dateien->count(low + "|lod1") != 0U) {
            // REST3d: mod->numLods = die geladenen Dateien; die Radien je Bild von md3[0] fuer R_ComputeLOD
            item.md3Stufen = z.dateien->count(low + "|lod2") != 0U ? 3 : 2;
            for (std::size_t f = 0; f + 6U <= mm.bildGrenzen.size(); f += 6U) {
                item.md3BildRadius.push_back(modell::radiusAusGrenzen(&mm.bildGrenzen[f], &mm.bildGrenzen[f + 3U]));
            }
        }
        item.entity = static_cast<std::size_t>(&e - z.entities->data());
        item.anBrush = anBrush;
        (void)std::sscanf(e.origin.c_str(), "%f %f %f", &item.origin[0],
                          &item.origin[1], &item.origin[2]);
        // Dieselbe Regel wie bei den Figuren: "angles" nimmt drei Werte,
        // "angle" nur den Gierwinkel (g_spawn.cpp, F_ANGLEHACK).
        // Winkel und Groesse wie SP_misc_model_static / G_ParseField:
        // "angle" setzt die Gier, "angles" alle drei; "modelscale_vec" je
        // Achse, "modelscale" (ungleich null) ueberschreibt alle drei.
        float einheitlich = 0.0F;
        const bool statisch = e.classname == "misc_model_static";
        if (statisch) { item.lichtHoehe = 1.0F; }
        bool skalaVec = false;
        for (const auto& [k, v] : e.keys) {
            std::string lk = k;
            for (char& c : lk) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            if (lk == "modelangles" && anBrush > 0 && !regelwerkJediOutcast()) {   // MRESTE 4 (F_VECTOR, nicht in JK2)
                (void)std::sscanf(v.c_str(), "%f %f %f", &item.modellWinkel[0], &item.modellWinkel[1], &item.modellWinkel[2]);
            }
            if (lk == "angles") {
                float a[3] = {0, 0, 0};
                (void)std::sscanf(v.c_str(), "%f %f %f", &a[0], &a[1], &a[2]);
                for (int q = 0; q < 3; ++q) { item.angles[q] = a[q]; }
            } else if (lk == "angle") {
                item.angles[0] = 0.0F;
                item.angles[1] = static_cast<float>(std::atof(v.c_str()));
                item.angles[2] = 0.0F;
            } else if (lk == "modelscale_vec") {
                float s[3] = {1, 1, 1};
                (void)std::sscanf(v.c_str(), "%f %f %f", &s[0], &s[1], &s[2]);
                for (int q = 0; q < 3; ++q) { item.scale[q] = s[q]; }
                skalaVec = true;
            } else if (lk == "modelscale") {
                einheitlich = static_cast<float>(std::atof(v.c_str()));
            } else if (lk == "zoffset" && statisch) {
                item.lichtHoehe += static_cast<float>(std::atof(v.c_str()));
            }
        }
        if (e.classname == "misc_model_ghoul") {
            // MRESTE 4: SP_misc_model_ghoul (g_misc_model.cpp:195-215 OpenJK): "modelscale" nur ohne "modelscale_vec".
            // MRESTE Teil 4: die Hebung um mins[2] * (1 - Groesse) aendert dort nur s.origin, nach G_SetOrigin (s.pos.trBase,
            // g_utils.cpp:1212-1224); gezeichnet wird an lerpOrigin aus s.pos (CG_General, cg_ents.cpp:381) - also ohne Hebung.
            if (skalaVec) { einheitlich = 0.0F; }
        }
        if (einheitlich != 0.0F) {
            for (int q = 0; q < 3; ++q) { item.scale[q] = einheitlich; }
        }
        if (anBrush > 0) {
            // "angle" ist bei Tueren die Bewegungsrichtung, keine Drehung -
            // das model2 dreht nur mit den Winkeln des Movers.
            // MRESTE Teil 3: Movie Duels "model2scale" fuer ein .md3-model2 (G_SpawnModel2Scale, InitMover/InitBBrush)
            const std::string* m2s = e.find("model2scale");
            const float g = glm || m2s == nullptr ? 1.0F : bhed::karte::model2Groesse(*m2s, regelwerkMovieDuels());
            for (int q = 0; q < 3; ++q) {
                item.angles[q] = 0.0F;
                item.scale[q] = g;
            }
        }

        // SP_misc_shield_floor_unit / SP_misc_ammo_floor_unit: nur das erste
        // animMap-Bild (siehe unten) - ein eigener Block.
        const bool ladestation = e.classname == "misc_shield_floor_unit" || e.classname == "misc_ammo_floor_unit";
        // rc609 M0: eine neu geladene Datei bekommt einen eigenen Block (ihre Flaechen koennen andere sein)
        const int fassung = modellFassungVon(low);
        item.shaderBase = modellBlockIn(*z.textures, "m|" + low + (ladestation ? "|bild0" : "") + (fassung > 0 ? "|v" + std::to_string(fassung) : std::string()), [&] {
            for (const Md3Surface& sf : mm.surfaces) {
                TextureSet::Tex t;
                loadTextureFor(sf.shader, t);
                // Ins Protokoll, WELCHE Flaeche welchen Test bekommt.
                //
                // Gemeldet: "leider sind die Geonosianer immer noch so."
                //
                // Zweimal am falschen Ende gesucht - erst im Figurenzeichner,
                // dann im Flaechenzeichner. Die 34 gri_head.md3 sind
                // KARTENMODELLE und gehen einen dritten Weg. Ohne eine Zeile,
                // die sagt, was bei einem Modell ankommt, faellt so etwas erst
                // beim Hinsehen auf - und dann ist eine Runde vorbei.
                if (t.alphaTest != AlphaTest::None) {
                    diag::detail("Kartenmodell " + item.path + ", Flaeche \"" +
                                 sf.shader + "\": Alphatest an");
                }
                // rc602 kartenpruefung: EF_SHADER_ANIM (die Ladestationen,
                // g_misc.cpp:2404/2639 MD) - der Shader zeigt das animMap-Bild
                // s.frame (CG: RF_SETANIMINDEX, skinNum = s.frame; RB_ComputeTexMods/
                // R_BindAnimatedImage "if (backEnd.currentEntity->e.renderfx &
                // RF_SETANIMINDEX) index = skinNum"), nicht nach der Zeit. Beim
                // Kartenstart ist s.frame 0: das erste Bild, voll geladen.
                if (ladestation && !t.animFrames.empty()) {
                    t.animFrames.resize(1);
                    t.animFreq = 0.0F;
                }
                z.textures->byShader.push_back(std::move(t));
            }
        });
        // REST3d: jede Detailstufe eines .md3 mit ihren eigenen Flaechen und Shadern (R_LoadMD3 je Datei)
        for (int n = 1; n < item.md3Stufen; ++n) {
            const std::string stufenPfad = low + "|lod" + std::to_string(n);
            const Md3Model& sm = (*z.dateien)[stufenPfad];
            item.md3StufenBasis[n] = modellBlockIn(*z.textures, "m|" + stufenPfad + (fassung > 0 ? "|v" + std::to_string(fassung) : std::string()), [&] {
                for (const Md3Surface& sf : sm.surfaces) {
                    TextureSet::Tex t;
                    loadTextureFor(sf.shader, t);
                    z.textures->byShader.push_back(std::move(t));
                }
            });
        }
        // SP_misc_camera: der Fuss impcam_base.md3 ist eine eigene Entity,
        // 16 hoeher, mit denselben Winkeln (G_SetAngles(base, self->s.angles)).
        if (e.classname == "misc_camera") {
            static const std::string kFuss = "models/map_objects/kejim/impcam_base.md3";
            if (z.dateien->find(kFuss) == z.dateien->end()) {
                std::string data;
                Md3Model fm;
                std::string err;
                if (readFromArchives(kFuss, data) && readMd3(data, fm, &err)) {
                    (*z.dateien)[kFuss] = std::move(fm);
                } else {
                    z.fehlend->push_back(kFuss);
                }
            }
            const auto fuss = z.dateien->find(kFuss);
            if (fuss != z.dateien->end() && !fuss->second.empty()) {
                App::MapModel b = item;
                b.path = kFuss;
                b.frames = fuss->second.numFrames;
                b.origin[2] += 16.0F;
                b.shaderBase = modellBlockIn(*z.textures, "m|" + kFuss, [&fuss, &z] {
                    for (const Md3Surface& sf : fuss->second.surfaces) {
                        TextureSet::Tex t;
                        loadTextureFor(sf.shader, t);
                        z.textures->byShader.push_back(std::move(t));
                    }
                });
                z.modelle->push_back(std::move(b));
            }
        }
        z.modelle->push_back(std::move(item));
        ++gefunden;
    }
}

void loadMapModels() {
    diag::Step step("Modelle der Karte suchen");
    g_app->mapModels.clear();
    g_app->fehlendeModelle.clear();
    // rc605: die Modelle der Emitter (useModel) laedt loadMapEffects DAVOR in
    // dieselbe Liste - sie bleiben. Vorher fiel hier jedes Effektmodell weg
    // (emitterModels kannte es noch, md3Files nicht mehr), und kein Emitter-
    // modell wurde gezeichnet (etwa die Nebelvierecke von duel_exegol).
    std::map<std::string, Md3Model> emitterDateien;
    for (const auto& [pfad, em] : g_app->emitterModels) {
        const auto it = g_app->md3Files.find(pfad);
        if (it != g_app->md3Files.end()) { emitterDateien.emplace(pfad, std::move(it->second)); }
    }
    g_app->md3Files = std::move(emitterDateien);
    // Die Grafikpuffer hingen an diesen Netzen (Schluessel: Adresse).
    for (const auto& [name, netz] : g_app->md3Meshes) {
        gpu::vergissNetz(&netz);
    }
    g_app->md3Meshes.clear();

    int gefunden = 0;
    int fehlt = 0;
    kartenModelleAufstellen({&g_app->map.entities, &g_app->geo, &g_app->textures, &g_app->md3Files, &g_app->mapModels, &g_app->fehlendeModelle},
                            gefunden, fehlt);
    gegenstaendeAufstellen(gefunden, fehlt);   // rc602 kartenpruefung
    geschuetzeAufstellen(gefunden, fehlt);     // rc604 fix604b (B3)
    diag::info(std::to_string(gefunden) + " Modelle aufgestellt, " +
               std::to_string(fehlt) + " fehlen, " +
               std::to_string(g_app->md3Files.size()) + " Dateien gelesen");

    // --- Was erst ein use braucht ----------------------------------------
    //
    // Das Schadensmodell "<name>_d1.md3" eines misc_model_breakable, das
    // Benutzmodell "_u1" und die Bruchstuecke (models/chunks/..., oder das
    // eigene "_c1"). Welche es sind, weiss MoverSim (nebenModelle) - hier
    // werden sie VORHER gelesen, nicht mitten im Bild.
    //
    // Fehlt ein _d1, zeigt die Engine nichts: G_ModelIndex vergibt die
    // Nummer trotzdem, R_RegisterModel findet keine Datei, und Modell 0
    // wird nicht gezeichnet. Genau so bleibt es hier weg.
    g_app->nebenModelle.clear();
    int neben = 0;
    for (const std::string& pfad : g_app->moverSim.nebenModelle()) {
        const std::string low = pfad;   // MoverSim liefert schon klein
        if (g_app->md3Files.find(low) == g_app->md3Files.end()) {
            std::string data;
            if (!readFromArchives(low, data)) {
                diag::detail("Nebenmodell fehlt (die Engine zeigt dann nichts): " + low);
                continue;
            }
            Md3Model mm;
            std::string err;
            if (!readMd3(data, mm, &err)) {
                diag::detail("Nebenmodell nicht lesbar: " + low + " - " + err);
                continue;
            }
            g_app->md3Files[low] = std::move(mm);
        }
        const Md3Model& mm = g_app->md3Files[low];
        if (mm.empty()) {
            continue;
        }
        const int basis = modellBlock("m|" + low, [&mm] {
            for (const Md3Surface& sf : mm.surfaces) {
                TextureSet::Tex t;
                loadTextureFor(sf.shader, t);
                g_app->textures.byShader.push_back(std::move(t));
            }
        });
        g_app->nebenModelle[low] = basis;
        ++neben;
    }
    if (neben != 0) {
        diag::info(std::to_string(neben) + " Neben- und Bruchstueckmodelle gelesen");
    }
}

// Alles, was die Ansicht braucht, JETZT bereitstellen.
//
// Vorher geschah das im Zeichnen: drawTimeline() baute die Szene, wenn
// camTrackValid falsch war, und leerte actorAssets; das naechste Bild sah
// die Groessen auseinanderlaufen und lud Figurenmodelle, Effekte und
// .md3-Modelle nach - mitten im Bild. Gemeldet als "erst laedt sie und ich
// sehe die map und wenn ich es dann bewege haengt es kurz und laedt
// nochmal irgendwas".
//
// Der Grund ist einfach: gezeichnet wird nur bei mapDirty. Nach dem Laden
// stand ein Bild, danach passierte nichts mehr - bis eine Bewegung ein
// neues Bild anforderte, und DANN lief das Nachladen los.
//
// Jetzt laeuft es in der Ladephase, wo es hingehoert: der Fortschritt steht
// im Protokoll, und die Ansicht ist fertig, sobald sie erscheint.
void prepareScene();

// --- Griffe und Klingenbilder VORLADEN -----------------------------------
//
// Aus deinem Protokoll:
//
//     Nachgeladen mitten im Bild: Schwertgriff "...saber_mace.glm" - 51.9 ms
//     ... zehn Stueck, zusammen rund 510 ms
//     Zeit je Bild 535.0 ms: ... Szene 511.8 ...
//
// Damit ist das erste Bild erklaert: zehn Schwertgriffe, jeder rund fuenfzig
// Millisekunden. Und waehrend des Abspielens:
//
//     Nachgeladen mitten im Bild: Klingenbild "...purple_glow2" - 11.2 ms
//     Zeit je Bild 53.3 ms: ... Szene 14.5 ...
//
// Die 14,5 aus rc305 waren also die Klingenbilder, nicht die Griffe.
//
// Warum fuenfzig Millisekunden fuer eine kleine Datei? Nicht das Suchen -
// das ist eine Hashtabelle. Es ist das Auspacken, Dekodieren und die
// Bildpyramide der GRIFFTEXTUREN, mehrere je Griff.
//
// Schneller machen laesst sich das kaum. Aber es muss nicht mitten in ein
// Bild fallen: WELCHE Griffe und Farben vorkommen, steht in den .npc der
// Figuren, und die sind hier schon geladen.
//
// WICHTIG, und in rc307 hatte ich es falsch behauptet: das hier laeuft
// INNERHALB der Bildzeitmessung, denn der ganze Ablauf ist bildgetrieben.
// Die halbe Sekunde bleibt also im ERSTEN Bild stehen und wandert nicht in
// den Ladevorgang.
//
// Was es tut, ist trotzdem das Richtige: es holt alles EINMAL beim ersten
// Bild, statt es spaeter mitten ins Abspielen fallen zu lassen. Ein
// langsames erstes Bild beim Missionsstart faellt nicht auf; ein Ruckler
// mitten in einer Szene schon.
void preloadSaberAssets() {
    std::size_t griffe = 0;
    std::size_t bilder = 0;
    // Jedes Modell, das eine Figur im Lauf der Szene in die Hand nehmen
    // kann: Waffen aus SET_WEAPON und der .npc, Griffe aus SET_SABER1/2 und
    // der .npc, Kinomodelle. Actor::modelle fuehrt sie alle.
    for (const Actor& a : g_app->scene.actors) {
        for (const std::string& m : a.modelle) {
            if (m.empty()) { continue; }
            griffe += g_app->hiltCache.count(m) == 0U ? 1U : 0U;
            (void)hiltFor(m);   // rc610 R1: auch ein vorhandener Griff ist in diesem Level benutzt
        }
    }

    // --- ALLE Klingenfarben, nicht nur die gefundenen -------------------
    //
    // Mein erster Versuch (rc307) hat nur die Farben aus den .sab der
    // vorhandenen Figuren geholt. Dein Protokoll zeigte danach trotzdem:
    //
    //     Nachgeladen: Klingenbild "...purple_glow2" - 10.8 ms (spielt)
    //     Nachgeladen: Klingenbild "...blue_glow2"   - 10.7 ms (spielt)
    //     Nachgeladen: Klingenbild "...green_glow2"  - 11.2 ms (spielt)
    //
    // Drei Farben, die ich nicht erwischt hatte. WARUM, weiss ich nicht
    // sicher - und ich habe in dieser Sitzung schon zweimal an dieser
    // Stelle falsch geraten.
    //
    // Also nicht noch einmal raten: es gibt genau NEUN Klingenfarben
    // (siehe bladeColorFor). Alle zu holen kostet einmalig gut hundert
    // Millisekunden beim Laden und ist dafuer VOLLSTAENDIG - keine
    // Herleitung, die daneben liegen kann.
    for (const char* farbe : {"red", "orange", "yellow", "green", "blue",
                              "purple", "white", "black", "unstable_red"}) {
        const std::size_t vorher = g_app->texCache.size();
        (void)bladeTexture(farbe, true);
        (void)bladeTexture(farbe, false);
        bilder += g_app->texCache.size() - vorher;
    }
    if (griffe != 0 || bilder != 0) {
        diag::info("Vorgeladen: " + std::to_string(griffe) +
                   " Schwertgriffe, " + std::to_string(bilder) +
                   " Klingenbilder");
    }
}

// --- Die Kino-Skelette der Karte ---------------------------------------------
//
// NPC_stats.cpp:1245: fuer jeden Standard-Humanoiden (G_StandardHumanoid,
// g_client.cpp:1284) laedt die Engine zusaetzlich
//     models/players/_humanoid_<karte>/_humanoid_<karte>.gla
// und dessen animation.cfg als zweite Animationsdatei. Die BOTH_CIN_*-
// Animationen der Zwischensequenzen stehen NUR dort - ohne sie blieb eine
// Figur in academy1 bei "BOTH_CIN_1" einfach stehen (Szenenlauf 27.09.:
// "steht nicht in der .cfg von _humanoid").
//
// Das Grundskelett ist geteilt (ein Eintrag fuer alle Karten), deshalb
// wird der Anhang bei jedem Aufbau auf die AKTUELLE Karte abgeglichen:
// alte Kino-Abschnitte weg, neue dran.
void kinoSkeletteAbgleichen() {
    const auto klein = [](std::string x) {
        for (char& c : x) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (c == '\\') { c = '/'; }
        }
        return x;
    };
    const int spiel = regelwerkJediOutcast() ? kRegelwerkJediOutcast
                      : regelwerkMovieDuels() ? kRegelwerkMovieDuels
                                              : kRegelwerkOpenJK;
    // Die Karte: "maps/academy1.bsp" -> "academy1" (level.mapname ohne Pfad).
    std::string karte = klein(g_app->map.path);
    if (const auto s = karte.find_last_of('/'); s != std::string::npos) { karte = karte.substr(s + 1); }
    if (karte.size() > 4 && karte.compare(karte.size() - 4, 4, ".bsp") == 0) { karte.resize(karte.size() - 4); }
    const std::string schluessel = karte + "|" + std::to_string(spiel);
    const std::string kinoName = "models/players/_humanoid_" + karte + "/_humanoid_" + karte;
    // Das Kino-Skelett einmal lesen (auch "nicht da" merken: leeres anim).
    const App::Skeleton* kino = nullptr;
    if (!karte.empty()) {
        auto it = g_app->skeletons.find(kinoName);
        if (it == g_app->skeletons.end()) {
            App::Skeleton neu;
            std::string data;
            if (readFromArchives(kinoName + ".gla", data)) {
                std::string err;
                if (!readGla(data, neu.anim, &err)) {
                    diag::detail("Kino-Skelett " + kinoName + " nicht lesbar: " + err);
                }
                neu.sections = animSectionsFor(kinoName);
                diag::info("Kino-Skelett " + kinoName + ": " + std::to_string(neu.anim.numFrames) + " Bilder, " +
                           std::to_string(neu.sections.size()) + " Abschnitte");
            }
            it = g_app->skeletons.emplace(kinoName, std::move(neu)).first;
        }
        if (!it->second.anim.empty()) {
            kino = &it->second;
        }
    }
    // Modell-Block Stufe 7: die Figurenbloecke des Skripts, gebacken und mit der Karten-GLA der Archive zusammengefuehrt
    // (gui/app_figuranim.cpp) - die Vorschau spielt, was "Fuer das Spiel bauen" schreibt.
    std::string figurStand;
    if (!karte.empty()) {
        kino = figurenKinoFuer(kinoName, kino, figurStand);
    }
    const std::string schluesselMitFiguren = schluessel + figurStand;
    for (auto& [name, sk] : g_app->skeletons) {
        if (&sk == kino) {
            continue;
        }
        // Der Skelettname der Engine ist der Ordner: ".../_humanoid_md/_humanoid" -> "_humanoid_md".
        std::string ordner = name;
        if (const auto s = ordner.find_last_of("/\\"); s != std::string::npos) { ordner = ordner.substr(0, s); }
        if (const auto s = ordner.find_last_of("/\\"); s != std::string::npos) { ordner = ordner.substr(s + 1); }
        // pruefung1: wer den Anhang bekommt, entscheidet das Regelwerk (OpenJK
        // nur _humanoid, Movie Duels die Liste aus G_StandardHumanoid, Jedi
        // Outcast niemand - bhed/npcklasse.h). Wechselt es, faellt ein alter
        // Anhang wieder weg.
        const bool anhang = kinoSkelettAnhang(ordner, spiel);
        if (!anhang && !sk.grundGemerkt) {
            continue;   // nie angehaengt
        }
        if (sk.kinoKarte == schluesselMitFiguren && sk.grundGemerkt) {
            continue;   // schon fuer diese Karte und dieses Regelwerk
        }
        if (!sk.grundGemerkt) {
            sk.grundListe = sk.sections;
            sk.grundGemerkt = true;
        }
        sk.sections = sk.grundListe;
        sk.anim.anhang = nullptr;
        sk.kinoKarte = schluesselMitFiguren;
        if (kino == nullptr || !anhang) {
            continue;
        }
        if (kino->anim.bones.size() != sk.anim.bones.size()) {
            diag::detail("Kino-Skelett " + kinoName + ": " + std::to_string(kino->anim.bones.size()) +
                         " Knochen, " + name + " hat " + std::to_string(sk.anim.bones.size()) + " - nicht angehaengt");
            continue;
        }
        sk.anim.anhang = &kino->anim;
        // mission1: G_ParseAnimationFile(1, skeletonMapName, fileIndex)
        // (NPC_stats.cpp) liest die zweite Datei in DIESELBE Tabelle
        // animations[] - ein Name, der in beiden steht (academy1: FACE_ALERT
        // bis FACE_TALK4), bekommt die Bilder des Kino-Skeletts und glaIndex 1.
        // Vorher kam er hinten dazu, und die Suche fand die alte Zeile zuerst.
        for (AnimEntry e : kino->sections) {
            e.firstFrame += sk.anim.numFrames;
            const auto da = std::find_if(sk.sections.begin(), sk.sections.end(),
                                         [&e](const AnimEntry& x) { return x.name == e.name; });
            if (da != sk.sections.end()) {
                *da = std::move(e);
            } else {
                sk.sections.push_back(std::move(e));
            }
        }
        diag::detail("Kino-Skelett " + kinoName + " an " + name + " angehaengt (" +
                     std::to_string(kino->sections.size()) + " Abschnitte)");
    }
}

// rc604 jk2: die NPC-Beschreibungen des Spiels lesen. Jedi Academy / Movie
// Duels: alle ext_data/npcs/*.npc (NPC_LoadParms, code/game/NPC_stats.cpp).
// Jedi Outcast: ext_data/NPCs.cfg, danach ext_data/*.npc (nur dieser Ordner,
// gi.FS_GetFileList("ext_data", ".npc"), codeJK2/game/NPC_stats.cpp:2226-2249),
// der erste Eintrag gewinnt (parseNpcFile mit jk2). Rueckgabe: gelesene Dateien.
namespace {
// Die Archive, in denen readFromArchives "name" suchen wuerde, in seiner
// Reihenfolge (rueckwaerts durch Spielordner und Archive).
std::vector<std::pair<std::string, Pk3Entry>> npcArchive(const std::string& name) {
    std::vector<std::pair<std::string, Pk3Entry>> liste;
    for (auto gp = g_app->gamePaths.rbegin(); gp != g_app->gamePaths.rend(); ++gp) {
        for (auto a = gp->archives.rbegin(); a != gp->archives.rend(); ++a) {
            if (const Pk3Entry* e = a->find(name)) { liste.emplace_back(a->path, *e); }
        }
    }
    return liste;
}
}  // namespace

NpcLeseAuftrag npcLeseAuftrag() {
    NpcLeseAuftrag auftrag;
    if (regelwerkJediOutcast()) {
        auftrag.jk2 = true;
        auftrag.dateien.push_back({"ext_data/NPCs.cfg", true, npcArchive("ext_data/NPCs.cfg")});
        for (const GamePath& gp : g_app->gamePaths) {
            for (const FoundFile& f : findByExtension(gp, {".npc"})) {
                std::string n = f.name;
                for (char& c : n) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
                if (n.rfind("ext_data/", 0) != 0 || n.find('/', 9) != std::string::npos) { continue; }
                auftrag.dateien.push_back({f.name, true, npcArchive(f.name)});
            }
        }
        return auftrag;
    }
    // Jedi Academy: gi.FS_GetFileList("ext_data/npcs", ".npc") (NPC_LoadParms, NPC_stats.cpp:4733 MD, OpenJK ebenso). Im
    // Archiv zaehlt nur, was mit ext_data/npcs beginnt und hoechstens zwei Ebenen tiefer liegt (FS_ListFilteredFiles,
    // files.cpp:2094-2096); ext_data/MD_MP_NPC liest das Einzelspieler-Spiel nicht. Die Reihenfolge ist die der
    // Suchpfade - der zuletzt eingerichtete Spielordner zuerst, darin das spaetere Archiv zuerst, im Archiv die Reihenfolge
    // der Eintraege -, jeder Name einmal (FS_AddFileToList). Die Dateien haengen hintereinander, der erste Eintrag gewinnt.
    std::set<std::string> gesehen;
    for (auto gp = g_app->gamePaths.rbegin(); gp != g_app->gamePaths.rend(); ++gp) {
        for (auto a = gp->archives.rbegin(); a != gp->archives.rend(); ++a) {
            for (const Pk3Entry& e : a->entries) {
                std::string n = e.name;
                for (char& c : n) { c = static_cast<char>(c == '\\' ? '/' : std::tolower(static_cast<unsigned char>(c))); }
                if (n.size() <= 18U || n.rfind("ext_data/npcs/", 0) != 0 || n.compare(n.size() - 4U, 4U, ".npc") != 0 ||
                    std::count(n.begin() + 14, n.end(), '/') > 1 || !gesehen.insert(n).second) {
                    continue;
                }
                auftrag.dateien.push_back({e.name, false, npcArchive(e.name)});
            }
        }
    }
    return auftrag;
}

int npcAuftragLesen(const NpcLeseAuftrag& auftrag, NpcMap& m, std::vector<std::string>& meldungen) {
    int dateien = 0;
    for (std::size_t i = 0; i < auftrag.dateien.size(); ++i) {
        const NpcLeseAuftrag::Datei& d = auftrag.dateien[i];
        // readFromArchives: das erste lesbare Archiv gilt
        std::string text;
        bool gelesen = false;
        for (const auto& [pfad, eintrag] : d.archive) {
            Pk3 archiv;
            archiv.path = pfad;
            std::string err;
            if (readPk3File(archiv, eintrag, text, &err)) {
                gelesen = true;
                break;
            }
            meldungen.push_back("Auspacken fehlgeschlagen: " + d.name + " - " + err);
        }
        if (gelesen) {
            parseNpcFile(text, m, d.jk2);
            ++dateien;
        } else if (auftrag.jk2 && i == 0) {
            meldungen.push_back("Jedi Outcast: ext_data/NPCs.cfg nicht gefunden");
        }
    }
    return dateien;
}

int npcDateienLesen(NpcMap& m) {
    std::vector<std::string> meldungen;
    const int dateien = npcAuftragLesen(npcLeseAuftrag(), m, meldungen);
    for (const std::string& z : meldungen) {
        if (z.rfind("Auspacken", 0) == 0) { diag::warn(z); } else { diag::info(z); }
    }
    return dateien;
}

// RE_SplitSkins + RE_RegisterSkin (tr_skin.cpp): "|kopf|rumpf|beine" sind drei .skin-Dateien im Ordner
// des Modells. MERGE2: RE_RegisterSkin haengt sie an EINE Haut an - Kopf, dann Rumpf, wenn er anders heisst, dann Beine,
// wenn sie anders heissen (tr_skin.cpp:413-424 OpenJK) - darum ein applySkin ueber den Text in dieser Folge: bei doppelten
// Flaechen gilt der erste Eintrag, ein "*off" in irgendeinem Teil schaltet ab. false: kein solcher Name, eine Datei fehlt oder
// die Haut hat nach einem Teil noch keinen Eintrag (hSkin 0 wie im Spiel). Bei false ist gm unveraendert: alle Dateien werden
// vor dem ersten applySkin gelesen, und ein Teil ohne Eintrag hat nichts eingetragen.
bool hautAusDreiTeilen(const std::string& dir, const std::string& name, GlmModel& gm) {
    if (name.empty() || name[0] != '|') { return false; }
    const std::size_t a = name.find('|', 1);
    const std::size_t b = a == std::string::npos ? a : name.find('|', a + 1);
    if (b == std::string::npos) { return false; }
    const std::string teile[3] = {name.substr(1, a - 1), name.substr(a + 1, b - a - 1), name.substr(b + 1)};
    std::string texte[3];
    bool dabei[3] = {false, false, false};
    for (int i = 0; i < 3; ++i) {
        if ((i >= 1 && teile[i] == teile[0]) || (i == 2 && teile[2] == teile[1])) { continue; }
        if (!readFromArchives(dir + "/" + teile[i] + ".skin", texte[i])) { return false; }
        dabei[i] = true;
    }
    // MERGE3 P53: jeder Teil an dieselbe Haut, die Eintraege zaehlen zusammen (128 je Haut); hat die Haut nach einem Teil noch
    // keinen Eintrag, gibt RE_RegisterIndividualSkin 0 zurueck (tr_skin.cpp:331-334) - G2API_SetSkin(..., 0), siehe
    // figurHautAnwenden
    int eintraege = 0;
    for (int i = 0; i < 3; ++i) {
        if (!dabei[i]) { continue; }
        eintraege = applySkin(texte[i], gm, eintraege);
        if (eintraege == 0) { return false; }
    }
    return true;
}

// mb1a2: die Flaechen einer Figur nach den Ghoul2-Regeln des Spiels (bhed/modell/g2.h) statt nach "_off" im Namen:
// G2API_SetSkin -> G2API_SetSurfaceOnOffFromSkin, G_SetG2PlayerModelInfo (surfOff/surfOn der .npc, Schluesselaermel
// fuer CLASS_IMPERIAL mit message), in Movie Duels SP danach force_shield aus (g_client.cpp:2381 MD9), gezeichnet
// wie RenderSurfaces. `npc` nullptr: ein angebautes Modell (nur die Haut).
void figurG2Regeln(GlmModel& gm, const NpcDef* npc, bool mitSchluessel) {
    const modell::Inhalt in = modell::hierarchieAus(gm);
    modell::SpawnRegeln r;
    if (npc != nullptr) {
        r.surfOff = modell::npcFlaechenListe(npc->surfOff);
        r.surfOn = modell::npcFlaechenListe(npc->surfOn);
        r.imperialMitSchluessel = mitSchluessel && npc->klasse == "class_imperial";
        r.movieDuelsSp = regelwerkMovieDuels() && !regelwerkJediOutcast();
    }
    modell::g2Uebertragen(in, modell::spawnZustand(in, modell::hautAusModell(in, gm), r), gm);
}

// Traegt der Spawner einer Figur einen Schluessel ("message", NPC_Spawn_Do gibt ihn weiter)?
bool figurMitSchluessel(const Actor& a) {
    if (a.kartenEntity < 0 || static_cast<std::size_t>(a.kartenEntity) >= g_app->map.entities.size()) { return false; }
    const std::string* m = g_app->map.entities[static_cast<std::size_t>(a.kartenEntity)].find("message");
    return m != nullptr && !m->empty();
}

// Die Haut einer Figur wie G_SetG2PlayerModel (g_client.cpp:2287-2370 MD9, :1730-1789 OpenJK, codeJK2 :788-802): ein
// customSkin mit '|' ist dreiteilig ("models/players/<m>/|kopf|rumpf|beine", RE_SplitSkins), sonst model_<customSkin>.skin;
// ohne customSkin model_default.skin (NPC_stats.cpp:1788 "default"). P62: findet RE_RegisterSkin nichts (Datei fehlt, ein Teil
// fehlt oder die Haut bleibt ohne Eintrag), ist der Griff 0 und G2API_SetSkin(..., 0) setzt keine Haut und keine Flaechen
// (G2_API.cpp:907-929) - die Figur zeichnet die Shader der .glm ("it still loads the default skin's tga's because they're
// referenced in the .glm"), mit den Ein/Aus-Flaggen der .glm. Kein Rueckfall auf model_default.skin oder model.skin (den
// gibt es nur, wenn das MODELL fehlt, mit stormtrooper). false: ohne Haut, gm unveraendert. `figur` leer: ohne Meldung.
// mb1a2: aus loadActorModels herausgezogen, damit der Selbsttest die Figur genauso baut; das Vorwaermen nimmt sie ebenso.
bool figurHautAnwenden(const std::string& dir, const std::string& customSkin, GlmModel& gm, const std::string& figur) {
    const std::string name = customSkin.empty() ? std::string("default") : customSkin;
    bool gefunden = false;
    // REST4 Punkt 3: Jedi Outcast kennt keine dreiteilige Haut - G_SetSkin baut immer model_<customSkin>.skin (codeJK2
    // g_client.cpp:742-763 a09d4827), RE_RegisterSkin hat kein RE_SplitSkins (codeJK2/renderer/tr_image.cpp:2130-2199)
    if (!ghoul2Jk2() && name.find('|') != std::string::npos) {
        gefunden = hautAusDreiTeilen(dir, name[0] == '|' ? name : "|" + name, gm);
    } else {
        std::string skin;
        if (readFromArchives(dir + "/model_" + name + ".skin", skin)) {
            gefunden = applySkin(skin, gm) > 0;
        }
    }
    if (!gefunden && !figur.empty()) {
        diag::detail("Figur " + figur + ": Haut \"" + name + "\" unter " + dir +
                     " nicht gefunden oder ohne Eintrag - ohne Haut (Shader der .glm) wie im Spiel");
    }
    return gefunden;
}

bool figurModellWieMission(const std::string& npcTyp, GlmModel& gm, bool regeln, std::string* ordner) {
    std::string key = npcTyp;
    for (char& c : key) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    const auto it = g_app->npcMap.find(key);
    if (it == g_app->npcMap.end() || it->second.playerModel.empty()) { return false; }
    const std::string dir = "models/players/" + it->second.playerModel;
    if (ordner != nullptr) { *ordner = dir; }
    std::string data;
    std::string err;
    if (!readFromArchives(dir + "/model.glm", data) || !readGlm(data, gm, &err)) { return false; }
    (void)figurHautAnwenden(dir, it->second.customSkin, gm, npcTyp);
    if (regeln) { figurG2Regeln(gm, &it->second, false); }
    return true;
}

// MR9 Punkt 1: die NPC-Beschreibungen, Klingen und Waffen einmal einlesen - aus loadActorModels herausgezogen, weil
// vorWeltRegistrieren (app_ablage.inc) sie schon beim Laden der Kartenbilder braucht (NPC_Spawn_Go vor CG_Init).
void npcDatenSicherstellen() {
    if (g_app->npcMapRead) { return; }
    g_app->npcMapRead = true;
    // Ueber ALLE Spielordner, nicht nur den zuletzt gewaehlten. Was
    // wo gefunden wurde, kommt ins Protokoll - sonst laesst sich
    // hinterher nicht sagen, ob ein Ordner ueberhaupt durchsucht wurde.
    // rc604 jk2: ueber npcDateienLesen (Jedi Outcast: NPCs.cfg).
    const int files = npcDateienLesen(g_app->npcMap);
    diag::info(std::to_string(files) + (regelwerkJediOutcast() ? " NPC-Dateien (NPCs.cfg, Jedi Outcast) in "
                                                               : " .npc-Dateien in ") +
               std::to_string(g_app->gamePaths.size()) + " Spielordnern -> " +
               std::to_string(g_app->npcMap.size()) + " NPC-Typen");
    // Der Typ "player" (NPC_Player-Spawner und die Spielerfigur selbst)
    // steht in keiner .npc: NPC_ParseParms nimmt dafuer die Cvars des
    // Spielers - g_char_model "jedi_hm", g_saber "single_1"
    // (g_main.cpp:801, 808). Deren Vorgaben, solange keine .npc
    // "player" etwas anderes sagt.
    // "playerModel player" in einer .npc heisst dasselbe: das Modell des
    // Spielers (NPC_stats.cpp:1364: Q_stricmp("player", ...) ->
    // g_char_model). Movie Duels hat so einen Eintrag - behaved suchte
    // vorher models/players/player/ und fand nichts (270 Szenen ohne
    // Spielerfigur im Szenenlauf vom 27.09.).
    // rc604 jk2: in Jedi Outcast ist der Spieler immer "kyle"
    // (G_SetG2PlayerModel(ent, "kyle", ...), codeJK2/game/g_client.cpp:1414,
    // 1727) - es gibt kein g_char_model.
    //
    // G_InitPlayerFromCvars: Modell und drei Haeute aus den Cvars, Vorgaben g_main.cpp: OpenJK
    // "jedi_tf" (:686), Movie Duels "jedi_hm" (:822), beide head_a1, torso_a1, lower_a1.
    const char* const spielerModell = regelwerkJediOutcast() ? "kyle" : (regelwerkMovieDuels() ? "jedi_hm" : "jedi_tf");
    const char* const spielerHaut = regelwerkJediOutcast() ? "default" : "|head_a1|torso_a1|lower_a1";
    for (auto& [typ, def] : g_app->npcMap) {
        (void)typ;
        std::string pm = def.playerModel;
        for (char& c : pm) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        if (pm == "player") {
            def.playerModel = spielerModell;
            def.customSkin = spielerHaut;
            if (!regelwerkJediOutcast()) { spielerSchwertAusCvars(def); }
        }
    }
    // --- Fahrzeuge: das Modell aus ext_data/vehicles/*.veh -------------
    //
    // NPC_ParseParms nimmt bei CLASS_VEHICLE g_vehicleInfo[...].model
    // (NPC_stats.cpp:4562 ff.), gefunden ueber den NPC_type als `name`
    // der .veh (BG_VehicleGetIndex). Der Skin: bei einer Liste der, den
    // soundSet nennt, sonst ein zufaelliger - hier der erste.
    {
        std::map<std::string, std::pair<std::string, std::string>> fahrzeuge;   // name -> model, skin
        std::map<std::string, FahrzeugDaten> fahrzeugDaten;                      // Pruefung 4b
        for (const GamePath& gp : g_app->gamePaths) {
            for (const FoundFile& f : findByExtension(gp, {".veh"})) {
                std::string text;
                if (!readFromArchives(f.name, text)) {
                    continue;
                }
                std::string vname;
                std::string vmodel;
                std::string vskin;
                FahrzeugDaten fd;   // Pruefung 4b: BG_VehicleSetDefaults, dann die Schluessel
                fd.da = true;
                std::istringstream is(text);
                std::string zeile;
                while (std::getline(is, zeile)) {
                    std::istringstream zs(zeile);
                    std::string k;
                    std::string v;
                    zs >> k >> v;
                    for (char& c : k) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
                    if (v.size() >= 2 && v.front() == '"' && v.back() == '"') { v = v.substr(1, v.size() - 2); }
                    if (k == "name" && vname.empty()) { vname = v; }
                    if (k == "model" && vmodel.empty()) { vmodel = v; }
                    if (k == "skin" && vskin.empty()) { vskin = v; }
                    // Pruefung 4b: VF_INT gravity, VF_FLOAT die anderen, type als Name
                    if (k == "type") { fd.typ = v; }
                    if (k == "gravity") { fd.schwerkraft = static_cast<float>(std::atoi(v.c_str())); }
                    if (k == "hoverheight") { fd.schwebeHoehe = static_cast<float>(std::atof(v.c_str())); }
                    if (k == "hoverstrength") { fd.schwebeKraft = static_cast<float>(std::atof(v.c_str())); }
                    if (k == "maxslope") { fd.hang = static_cast<float>(std::atof(v.c_str())); }
                    if (k == "friction") { fd.reibung = static_cast<float>(std::atof(v.c_str())); }
                    if (k == "acceleration") { fd.beschleunigung = static_cast<float>(std::atof(v.c_str())); }
                    if (k == "hiderider") { fd.reiterVerbergen = std::atoi(v.c_str()) != 0; }
                    if (k == "numhands") { fd.haende = std::atoi(v.c_str()); }
                }
                for (char& c : vname) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
                if (!vname.empty() && !vmodel.empty()) {
                    fahrzeuge[vname] = {vmodel, vskin.substr(0, vskin.find('|'))};
                }
                if (!vname.empty()) { fahrzeugDaten[vname] = fd; }
            }
        }
        for (auto& [typ, def] : g_app->npcMap) {
            if (!def.playerModel.empty()) {
                continue;
            }
            std::string kl = def.klasse;
            for (char& c : kl) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
            if (kl != "CLASS_VEHICLE") {
                continue;
            }
            if (const auto fd = fahrzeugDaten.find(typ); fd != fahrzeugDaten.end()) { def.fahrzeug = fd->second; }
            const auto v = fahrzeuge.find(typ);
            if (v == fahrzeuge.end()) {
                continue;
            }
            def.playerModel = v->second.first;
            def.customSkin = v->second.second.empty() ? "default" : v->second.second;
        }
        diag::info(std::to_string(fahrzeuge.size()) + " Fahrzeuge (.veh)");
    }
    if (g_app->npcMap.find("player") == g_app->npcMap.end() && regelwerkJediOutcast()) {
        // rc604 jk2: der Spieler von Jedi Outcast - NPC_type "kyle",
        // NPC_class CLASS_KYLE (g_client.cpp:1620-1624), Modell kyle
        // (:1727), TEAM_PLAYER (:1626), saberColor SABER_BLUE (:1666).
        // Das Schwert kommt in JK2 aus der Klasse (WP_SaberInitBladeData).
        NpcDef spieler;
        const auto kyle = g_app->npcMap.find("kyle");
        if (kyle != g_app->npcMap.end()) { spieler = kyle->second; }
        spieler.playerModel = "kyle";
        spieler.customSkin = "default";
        spieler.klasse = "CLASS_KYLE";
        spieler.team = "TEAM_PLAYER";
        spieler.weapon = "WP_SABER";
        spieler.saberFarbe = {};
        spieler.saberFarbe[0][0] = "blue";
        g_app->npcMap["player"] = spieler;
    }
    if (g_app->npcMap.find("player") == g_app->npcMap.end()) {
        NpcDef spieler;
        spieler.playerModel = spielerModell;
        spieler.customSkin = spielerHaut;
        spielerSchwertAusCvars(spieler);
        spieler.weapon = "WP_SABER";
        g_app->npcMap["player"] = spieler;
    }

    // --- Und die Klingen -------------------------------------------
    //
    // Gemeldet: "weder die Lichtschwerter werden geladen und
    // ordentlich angezeigt als auch die Sounds."
    //
    // Derselbe Weg wie bei den .npc-Dateien, eine Stufe weiter: der
    // `saber`-Schluessel eines NPC nennt einen Eintrag in einer
    // .sab-Datei, und der traegt Modell, Klaenge, Farbe und Laenge.
    int sabs = 0;
    for (const GamePath& gp : g_app->gamePaths) {
        for (const FoundFile& f : findByExtension(gp, {".sab"})) {
            std::string text;
            if (readFromArchives(f.name, text)) {
                parseSaberFile(text, g_app->saberMap);
                ++sabs;
            }
        }
    }
    diag::info(std::to_string(sabs) + " .sab-Dateien -> " +
               std::to_string(g_app->saberMap.size()) + " Klingen");

    // --- Und die Waffen ---------------------------------------------
    //
    // Gefragt: "wo bekommen wir das Projektil her?" Von hier.
    // ext_data/weapons.dat nennt je Waffe das Modell und den
    // Muendungsblitz; der Blitz ist eine gewoehnliche .efx, und das
    // Modell traegt den Tag "tag_flash", an dem die Muendung sitzt.
    std::string wdat;
    if (readFromArchives("ext_data/weapons.dat", wdat)) {
        parseWeaponsDat(wdat, g_app->weaponMap);
    }
    int mitBlitz = 0;
    int ohneBlitz = 0;
    for (const auto& [typ, def] : g_app->weaponMap) {
        (void)typ;
        if (def.muzzleEffect.empty()) { ++ohneBlitz; } else { ++mitBlitz; }
    }
    diag::info(std::to_string(g_app->weaponMap.size()) +
               " Waffen aus weapons.dat, " + std::to_string(mitBlitz) +
               " mit Muendungsblitz, " + std::to_string(ohneBlitz) +
               " ohne");
    if (g_app->weaponMap.empty()) {
        diag::info("   ext_data/weapons.dat NICHT GEFUNDEN - ohne sie "
                   "gibt es keine Muendungsblitze und keine Geschosse");
    }
}

void loadActorModels() {
    diag::Step step("Figurenmodelle suchen");
    static const std::shared_ptr<const App::ActorAssets> kOhneModell = std::make_shared<const App::ActorAssets>();
    g_app->actorAssets.assign(g_app->scene.actors.size(), kOhneModell);
    if (g_app->scene.actors.empty()) {
        return;
    }
    if (g_app->gamePaths.empty()) {
        rescanGamePaths();
    }

    // --- Woher kommt die Zeit? -------------------------------------------
    //
    // "Figurenmodelle suchen" dauerte beim Anwender 14,6 s, und das ist der
    // groesste Einzelposten beim Laden einer Mission. Bevor daran etwas
    // geaendert wird, muss klar sein, WELCHER Teil davon es ist - sonst
    // baut man einen Zwischenspeicher fuer die falsche Haelfte.
    //
    // Drei Kandidaten, hier einzeln aufsummiert:
    //   die .npc-Dateien lesen (242 Stueck ueber zwei Spielordner),
    //   die .glm-Modelle lesen (aus den Archiven, also mit Entpacken),
    //   die Skelette lesen (.gla, im Protokoll mit 48000 Bildern).
    //
    // Einzelne Schritte je Figur waeren unlesbar; deshalb Summen.
    using Uhr = std::chrono::steady_clock;
    double msNpc = 0.0;
    double msGlm = 0.0;
    double msTex = 0.0;
    double msGla = 0.0;
    const auto zeitAb = [](Uhr::time_point t0) {
        return std::chrono::duration<double, std::milli>(Uhr::now() - t0)
            .count();
    };

    // Die NPC-Beschreibungen einmal einlesen.
    const auto tNpc = Uhr::now();
    npcDatenSicherstellen();
    msNpc = zeitAb(tNpc);

    // --- Vorwaermen in drei Stufen ---------------------------------------
    //
    // Gemessen: Texturen 1265 ms, Skelette 948 ms - beides der Reihe nach.
    // Beides ist Lesen und Entziffern ohne gemeinsamen Zustand, also
    // verteilbar; derselbe Griff wie bei den Kartentexturen in rc189.
    //
    // Drei Stufen, und die Reihenfolge ist der Kern:
    //
    //   1. Modelle lesen (verteilt). Erst daraus weiss man, WELCHE Texturen
    //      und WELCHES Skelett gebraucht werden.
    //   2. Die dabei gesammelten Namen VEREINIGEN.
    //   3. Erst dann verteilt entziffern - je Name genau einmal.
    //
    // Warum nicht gleich alles je Modell parallel? Weil sich zwoelf Modelle
    // vier Skelette teilen. Zwoelf Faeden wuerden dieselbe .gla mehrfach
    // laden - und das waere LANGSAMER als der Reihe nach. Erst vereinigen,
    // dann verteilen.
    //
    // Die Ergebnisse landen in denselben Tabellen, die der Hauptdurchgang
    // danach abfragt; er findet also alles fertig vor. Die Modelle werden
    // dabei ein zweites Mal gelesen (49 ms fuer alle), und das ist der
    // Preis dafuer, dass es nur EINE Fassung des Zusammenbaus gibt.
    {
        // Stufe 0: welche Verzeichnisse ueberhaupt? Billig, der Reihe nach.
        std::vector<std::string> dirs;
        for (const Actor& a : g_app->scene.actors) {
            if (a.npcType.empty()) {
                continue;
            }
            std::string k = a.npcType;
            for (char& c : k) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            const auto itn = g_app->npcMap.find(k);
            if (itn == g_app->npcMap.end() || itn->second.playerModel.empty()) {
                continue;   // auch MD3-Figuren (legsmodel) - siehe prepareScene
            }
            const std::string dir = "models/players/" + itn->second.playerModel;
            // Der Schluessel traegt den SKIN mit.
            //
            // Gemeldet: "was noch fehlt, sind richtige Skinvarianten von den
            // Modellen."
            //
            // In assets1 nennen 73 NPC-Typen einen eigenen Skin, und
            // darunter ist DASSELBE Modell mit verschiedenen: cultist in
            // braun und rot, reborn_new in blau und rot. Ein Puffer, der
            // nur nach dem Modellnamen schluesselt, gibt dem zweiten den
            // Skin des ersten - und zwar dem, der zufaellig spaeter dran
            // ist.
            const std::string schluessel = dir + "|" + itn->second.customSkin;
            if (g_app->modelCache.count(schluessel) != 0U) {
                continue;
            }
            if (std::find(dirs.begin(), dirs.end(), schluessel) ==
                dirs.end()) {
                dirs.push_back(schluessel);
            }
        }

        // Ein Arbeitstrupp, der eine Aufgabe ueber einen gemeinsamen Zaehler
        // abarbeitet - wie beim Vorwaermen der Kartentexturen.
        const auto trupp = [](std::size_t auftraege,
                              const std::function<void(std::size_t, std::size_t)>& tun) {
            if (auftraege == 0) {
                return std::size_t{0};
            }
            const unsigned kerne =
                std::max(1U, std::thread::hardware_concurrency());
            const std::size_t faeden =
                std::min<std::size_t>(kerne, auftraege);
            std::atomic<std::size_t> naechste{0};
            const auto lauf = [&](std::size_t fach) {
                for (;;) {
                    const std::size_t k = naechste.fetch_add(1);
                    if (k >= auftraege) {
                        return;
                    }
                    tun(k, fach);
                }
            };
            std::vector<std::thread> mannschaft;
            mannschaft.reserve(faeden);
            for (std::size_t f = 1; f < faeden; ++f) {
                mannschaft.emplace_back(lauf, f);
            }
            lauf(0);
            for (std::thread& th : mannschaft) {
                th.join();
            }
            return faeden;
        };

        // Stufe 1: die Modelle lesen - nur, um an die Namen zu kommen.
        std::vector<GlmModel> modelle(dirs.size());
        std::vector<char> heil(dirs.size(), 0);
        trupp(dirs.size(), [&](std::size_t k, std::size_t) {
            std::string data;
            // dirs[] traegt jetzt "Pfad|Skin". Fuer die Datei zaehlt nur
            // der Pfad; der Skin entscheidet gleich, WELCHE .skin gelesen
            // wird.
            const std::size_t strich = dirs[k].find('|');
            const std::string pfad = dirs[k].substr(0, strich);
            const std::string skinName =
                (strich == std::string::npos) ? std::string("default")
                                              : dirs[k].substr(strich + 1);
            if (!readFromArchives(pfad + "/model.glm", data)) {
                return;
            }
            std::string err;
            if (!readGlm(data, modelle[k], &err)) {
                return;
            }
            // Die HAUT dazu - und genau hier lag der Fehler im ersten
            // Anlauf.
            //
            // Die Texturnamen stehen nicht im Modell, sondern in der
            // .skin: erst applySkin() traegt sie in die Flaechen ein. Ohne
            // diesen Schritt waren alle Namen leer, es gab nichts zu
            // vereinigen, und das Protokoll sagte es klar - "0 Bilder, 0
            // Faeden". Die Skelette wurden trotzdem vorgewaermt, weil ihr
            // Pfad im Kopf des Modells steht.
            //
            // Dieselbe Funktion wie im Hauptdurchgang (figurHautAnwenden, P62).
            (void)figurHautAnwenden(pfad, skinName, modelle[k], std::string());
            heil[k] = 1;
        });

        // Stufe 2: vereinigen.
        std::vector<std::string> texNamen;
        std::vector<std::string> glaNamen;
        for (std::size_t k = 0; k < dirs.size(); ++k) {
            if (heil[k] == 0) {
                continue;
            }
            for (const auto& sf : modelle[k].surfaces) {
                if (sf.texture.empty()) {
                    continue;
                }
                if (std::find(texNamen.begin(), texNamen.end(), sf.texture) ==
                    texNamen.end()) {
                    texNamen.push_back(sf.texture);
                }
            }
            std::string an = modelle[k].animFile;
            if (an.empty()) {
                an = "models/players/_humanoid/_humanoid";
            }
            if (g_app->skeletons.count(an) == 0U &&
                std::find(glaNamen.begin(), glaNamen.end(), an) ==
                    glaNamen.end()) {
                glaNamen.push_back(an);
            }
        }

        // Stufe 3a: die Texturen - je Name genau einmal.
        std::vector<std::pair<std::string, TextureSet::Tex>> texErgebnis(
            texNamen.size());
        std::vector<char> texOk(texNamen.size(), 0);
        // ABSICHTLICH nur die direkten Kandidaten, nicht der Umweg ueber
        // die Shadertabelle. Die wird moeglicherweise erst beim ersten
        // Zugriff aufgebaut, und ein Wettlauf darauf waere teurer als die
        // wenigen Bilder, die dann im Hauptdurchgang der Reihe nach
        // aufgeloest werden - im Protokoll die als "ueber Shaderskripte"
        // gezaehlten, bei md_am_sith fuenf Stueck.
        const std::size_t texFaeden =
            trupp(texNamen.size(), [&](std::size_t k, std::size_t) {
                const std::string key =
                    image::mappingName(texNamen[k]) + "@" + bildStufeText(texNamen[k]);
                // Schon da? Dann nicht noch einmal entziffern - derselbe
                // Fehler wie bei den Kartentexturen, nur hier.
                if (g_app->texCache.count(key) != 0U) {
                    return;
                }
                for (const std::string& name : textureCandidates(texNamen[k])) {
                    std::string data;
                    if (!readFromArchives(name, data)) {
                        continue;
                    }
                    const image::Image im = image::decode(
                        reinterpret_cast<const unsigned char*>(data.data()),
                        data.size());
                    if (!im.ok || im.width <= 0 || im.height <= 0) {
                        continue;
                    }
                    TextureSet::Tex t;
                    image::shrinkTo(im, bildGrenzeFuer(im, texNamen[k]), t.width, t.height, t.rgba.schreiben());
                    texErgebnis[k] = {key, std::move(t)};
                    texOk[k] = 1;
                    return;
                }
            });
        std::size_t texNeu = 0;
        for (std::size_t k = 0; k < texNamen.size(); ++k) {
            if (texOk[k] != 0 &&
                g_app->texCache.emplace(texErgebnis[k].first,
                                        texErgebnis[k].second).second) {
                ++texNeu;
            }
        }

        // Stufe 3b: die Skelette - vier grosse .gla, vier Faeden.
        std::vector<GlaAnimation> glaErgebnis(glaNamen.size());
        std::vector<std::string> glaArchiv(glaNamen.size());
        std::vector<char> glaOk(glaNamen.size(), 0);
        trupp(glaNamen.size(), [&](std::size_t k, std::size_t) {
            std::string data;
            if (!readFromArchives(glaNamen[k] + ".gla", data, &glaArchiv[k])) {
                return;
            }
            std::string err;
            if (readGla(data, glaErgebnis[k], &err)) {
                glaOk[k] = 1;
            }
        });
        for (std::size_t k = 0; k < glaNamen.size(); ++k) {
            if (glaOk[k] == 0) {
                continue;
            }
            App::Skeleton sk;
            sk.anim = std::move(glaErgebnis[k]);
            sk.sections = animSectionsFor(glaNamen[k]);
            diag::info("Skelett " + glaNamen[k] + ": " +
                       std::to_string(sk.anim.bones.size()) + " Knochen, " +
                       std::to_string(sk.anim.numFrames) + " Bilder, " +
                       std::to_string(sk.sections.size()) + " Abschnitte, aus " +
                       glaArchiv[k]);
            g_app->skeletons[glaNamen[k]] = std::move(sk);
        }

        if (!dirs.empty()) {
            diag::info("Vorgewaermt: " + std::to_string(dirs.size()) +
                       " Modelle, " + std::to_string(texNeu) + " Bilder, " +
                       std::to_string(glaNamen.size()) + " Skelette, " +
                       std::to_string(texFaeden) + " Faeden");
        }
    }

    int found = 0;
    // Mitzaehlen, WO die Kette reisst:
    //   NPC_type fehlt -> kein Eintrag in den .npc -> kein Modell im Archiv
    //   -> Modell nicht lesbar
    int noType = 0;
    int noNpc = 0;
    int noModel = 0;
    int badModel = 0;
    for (std::size_t i = 0; i < g_app->scene.actors.size(); ++i) {
        const Actor& a = g_app->scene.actors[i];
        if (a.npcType.empty()) {
            // MIT NAMEN. "10 von 11 Figuren mit Modell" sagt nicht, WELCHE
            // fehlt - und genau die will man nachsehen. Der Grund steht
            // dabei, damit klar ist, an welcher Stelle die Kette reisst.
            diag::info("ohne Modell: " + a.name +
                       " - kein NPC_type (kein NPC_*-Spawner mit diesem "
                       "Namen in der Karte)");
            ++noType;
            continue;
        }
        std::string key = a.npcType;
        for (char& c : key) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        const auto it = g_app->npcMap.find(key);
        if (it == g_app->npcMap.end()) {
            diag::info("ohne Modell: " + a.name + " - NPC_type \"" + a.npcType +
                       "\" steht in keiner .npc");
            ++noNpc;
            continue;
        }
        if (it->second.playerModel.empty() && !it->second.legsModel.empty()) {
            // Eine MD3-Figur: sie zeichnet der Kartenmodell-Weg (prepareScene).
            diag::detail("Figur " + a.name + ": MD3-Teile models/players/" + it->second.legsModel +
                         "/lower.md3");
            continue;
        }
        const std::string dir = "models/players/" + it->second.playerModel;

        // Schon geladen? Dann nur noch abschreiben.
        //
        // In einer Massenszene sind die meisten Figuren dasselbe Modell.
        // Im Protokoll von shank stand rund zwanzigmal hintereinander "42
        // gefunden, 0 nicht gefunden" - jedes Mal derselbe Sturmtruppler,
        // neu gelesen, neu entpackt, neu verkleinert.
        // mb1a2: die Ghoul2-Regeln der Figur haengen auch an surfOff/surfOn der .npc und am Schluessel
        const bool mitSchluessel = figurMitSchluessel(a);
        const std::string schluessel = dir + "|" + it->second.customSkin + "|" + it->second.surfOff + "|" + it->second.surfOn + "|" +
                                       it->second.klasse + (mitSchluessel ? "|s" : "");
        const auto cached = g_app->modelCache.find(schluessel);
        if (cached != g_app->modelCache.end()) {
            modellBilderGenutzt(*cached->second);   // rc610 R2a (B3-3)
            g_app->actorAssets[i] = cached->second;
            ++found;
            continue;
        }
        const auto neu = std::make_shared<App::ActorAssets>();
        App::ActorAssets& assets = *neu;
        assets.tried = true;
        const BildSammler sammler(assets.bilder);   // rc610 R2a (B3-3)

        std::string data;
        const auto tGlm = Uhr::now();
        if (!readFromArchives(dir + "/model.glm", data)) {
            // Den gesuchten Pfad SAMT Quelle nennen: der NPC-Typ steht im
            // Skript, der Modellname in der .npc, und das Modell in einer
            // dritten Datei. Ohne alle drei Namen ist nicht zu sagen, wo es
            // hakt.
            diag::info("ohne Modell: " + a.name + " - " + a.npcType + " -> " +
                       it->second.playerModel + " -> " + dir + "/model.glm fehlt");
            ++noModel;
            continue;
        }
        GlmModel gm;
        std::string err;
        if (!readGlm(data, gm, &err)) {
            diag::info("ohne Modell: " + a.name + " - " + dir + " nicht lesbar: " + err);
            ++badModel;
            continue;
        }
        // Die uebliche Haut daneben - dieselbe Funktion wie im Vorwaermen weiter oben. Zwei Stellen, die dasselbe tun, muessen
        // es GLEICH tun; laufen sie auseinander, haengt das Aussehen davon ab, welcher Weg zuerst drankam. Ohne Haut meldet
        // figurHautAnwenden es selbst (P62).
        (void)figurHautAnwenden(dir, it->second.customSkin, gm, a.name);
        figurG2Regeln(gm, &it->second, mitSchluessel);
        assets.model = std::move(gm);
        // MERGE2 Punkt 4: R_LoadMDXM laedt alle Detailstufen (tr_ghoul2.cpp MD9), RenderSurfaces zeichnet die von
        // G2_ComputeLOD gewaehlte. Gemessen in Movie Duels (Testkarte p27g, Sturmtruppler scale 70 in 500 Einheiten):
        // die kleine Figur zeichnet das Spiel in Stufe 1 (mit r_lodscale 20 in Stufe 0 gleich der Vorschau). Jede Stufe
        // hat dieselben Flaechen (mdxmLOD_t je Flaeche), Haut und Ghoul2-Zustand kommen aus Stufe 0.
        // FIX6 P52: aus einer Huelle von Stufe 0 ohne Netz - vorher kopierte jede Stufe erst alle Ecken und Indizes von
        // Stufe 0 (sofort verworfen) und behielt die groebste Stufe (grobVerts, nur fuer Spuren am Stufe-0-Modell).
        const GlmModel huelle = assets.model.numLods > 1 ? glmOhneNetz(assets.model) : GlmModel{};
        for (int n = 1; n < assets.model.numLods && n < 16; ++n) {
            GlmModel g;
            std::string fehlerStufe;
            if (!readGlm(data, g, &fehlerStufe, n) || g.surfaces.size() != assets.model.surfaces.size()) {
                diag::info("Modell " + assets.model.name + ": Detailstufe " + std::to_string(n) + " nicht lesbar - " + fehlerStufe);
                break;
            }
            GlmModel stufe = huelle;
            for (std::size_t s = 0; s < stufe.surfaces.size(); ++s) {
                stufe.surfaces[s].verts = std::move(g.surfaces[s].verts);
                stufe.surfaces[s].indexes = std::move(g.surfaces[s].indexes);
            }
            assets.lodModelle.push_back(std::move(stufe));
        }
        msGlm += zeitAb(tGlm);
        // Texturen dazu, ueber denselben Weg wie beim einzelnen Modell.
        const auto tTex = Uhr::now();
        assets.textures = texturesFor(assets.model);
        msTex += zeitAb(tTex);
        // Und das Skelett, dessen Pfad im Kopf des Modells steht.
        const auto tGla = Uhr::now();
        assets.skeleton = skeletonFor(assets.model);
        msGla += zeitAb(tGla);
        // --- Knochenzahl von Modell und Skelett -------------------------
        //
        // R_LoadMDXM (tr_ghoul2.cpp:3683) laedt ein Modell NICHT, dessen
        // Knochenzahl nicht zur .gla passt ("has different bones than
        // anim") - ausser es ist ein JK2-Modell, das umgelegt wird (das tut
        // readGlm). Gefunden mit tests/meshmasse.cpp: models/players/sbd
        // aus zzzz_zz_MD_Models_PT.pk3 nennt _humanoid (53) und hat 43.
        // behaved zeichnet es trotzdem, sagt es aber - so wie die Engine.
        if (assets.skeleton != nullptr && !assets.model.empty() &&
            static_cast<int>(assets.skeleton->anim.bones.size()) != assets.model.numBones) {
            diag::info("Modell " + assets.model.name + " hat " + std::to_string(assets.model.numBones) +
                       " Knochen, sein Skelett " + assets.model.animFile + " " +
                       std::to_string(assets.skeleton->anim.bones.size()) +
                       " - die Engine laedt es so nicht (R_LoadMDXM: different bones than anim)");
        }
        // --- Welche Figur welches Skelett bekommen hat ------------------
        //
        // Gemeldet: "die Jango-Figur hat keine Animation, sie steht in der
        // Root-Pose fest."
        //
        // Das Protokoll zeigte bisher NUR, welche Skelette geladen wurden -
        // nicht, welche Figur welches abbekommt. Damit liess sich der Fall
        // nicht auseinanderhalten:
        //
        //   kein Skelett          -> gezeichnet wird die Grundstellung des
        //                            .glm, und das IST die Root-Pose
        //   Skelett, aber der
        //   Animationsname fehlt
        //   in seiner .cfg        -> frameForAnimationIn gibt -1 zurueck,
        //                            und wir fallen auf die vorige zurueck
        //
        // Beides sieht auf dem Bildschirm gleich aus und hat verschiedene
        // Ursachen. Die Zeile hier nennt Ross und Reiter.
        //
        // Ins Detailprotokoll, nicht ins normale: bei 64 Figuren waeren das
        // 64 Zeilen, und im Normalfall interessiert keine davon.
        if (assets.skeleton == nullptr) {
            diag::detail("Figur " + a.name + " (" + dir +
                         "): KEIN Skelett - wird in der Grundstellung "
                         "gezeichnet. Kopf des .glm nennt \"" +
                         assets.model.animFile + "\"");
        } else {
            diag::detail("Figur " + a.name + " (" + dir + "): Skelett \"" +
                         assets.model.animFile + "\", " +
                         std::to_string(assets.skeleton->sections.size()) +
                         " Abschnitte");
        }
        g_app->modelCache[schluessel] = neu;
        g_app->actorAssets[i] = neu;
        ++found;
    }
    diag::info(std::to_string(found) + " von " +
               std::to_string(g_app->scene.actors.size()) + " Figuren mit Modell");
    {
        char zeiten[192];
        std::snprintf(zeiten, sizeof(zeiten),
                      "Zeit: .npc %.0f ms, .glm %.0f ms, Texturen %.0f ms, "
                      "Skelette %.0f ms",
                      msNpc, msGlm, msTex, msGla);
        diag::info(zeiten);
    }

    // Den Grund im Klartext merken, statt eines pauschalen Hinweises.
    //
    // "Keine Modelle gefunden - Spielordner hinzufuegen" ist nutzlos, wenn
    // Spielordner da sind. Die Kette hat vier Glieder, und welches gerissen
    // ist, sagt genau, was zu tun waere.
    char why[224];
    if (found > 0) {
        std::snprintf(why, sizeof(why), trN(Str::ActorsFound, found, g_app->scene.actors.size()), found,
                      static_cast<int>(g_app->scene.actors.size()));
    } else if (g_app->npcMap.empty()) {
        std::snprintf(why, sizeof(why), "%s", tr(Str::ActorsNoNpcFiles));
    } else if (noType > 0 && noNpc == 0 && noModel == 0) {
        std::snprintf(why, sizeof(why), trN(Str::ActorsNoType, noType), noType);
    } else if (noNpc > 0) {
        std::snprintf(why, sizeof(why), trN(Str::ActorsNoNpcEntry, noNpc, g_app->npcMap.size()), noNpc,
                      static_cast<int>(g_app->npcMap.size()));
    } else if (noModel > 0) {
        std::snprintf(why, sizeof(why), trN(Str::ActorsNoGlm, noModel), noModel);
    } else if (badModel > 0) {
        std::snprintf(why, sizeof(why), trN(Str::ActorsBadGlm, badModel), badModel);
    } else if (g_app->scene.actors.empty()) {
        // GAR KEINE Figuren - bisher der einzige Fall, der nichts sagte.
        //
        // Eine Figur entsteht aus einem affect-Block. Hat das Skript keinen,
        // gibt es nichts zu zeigen, und das ist kein Fehler.
        std::snprintf(why, sizeof(why), "%s", tr(Str::ActorsNoAffect));
    } else {
        // Alle Faelle sind oben abgedeckt; bleibt trotzdem einer uebrig,
        // soll er sichtbar werden statt still zu verschwinden.
        std::snprintf(why, sizeof(why), trN(Str::ActorsFound, found, g_app->scene.actors.size()), found,
                      static_cast<int>(g_app->scene.actors.size()));
    }
    g_app->actorWhy = why;
    // `actorWhy` ist ANZEIGETEXT und folgt der Sprache der Oberflaeche.
    // In shanks rc549-Protokoll stand deshalb mitten im deutschen Ablauf
    // eine englische Zeile:
    //
    //     Figurenmodelle: 27 of 31 figures have a model
    //
    // Das Protokoll ist sonst durchgehend fest deutsch. Der Zusatz sagt,
    // warum diese eine Zeile die Sprache wechselt - sonst sucht man den
    // Fehler dort, wo keiner ist.
    diag::info("Figurenmodelle (Anzeigetext, Sprache der Oberflaeche): " +
               g_app->actorWhy);

    // Wenn KEINE Figur einen NPC_type hat, liegt es fast nie am Skript,
    // sondern an den Entities. Die drei Zahlen hier sagen, an welcher.
    //
    // Der Fall, der dazu gefuehrt hat: ein Protokoll meldete "0 von 64
    // Figuren mit Modell", und das legte den Verdacht auf fehlende .glm -
    // dabei kam die Kette schon eine Stufe frueher nicht in Gang. Ohne
    // diese Zeilen liess sich das aus der Ferne nicht unterscheiden.
    if (noType > 0 && found == 0) {
        int npcEnts = 0;
        int withType = 0;
        int plainSpawner = 0;
        for (const MapEntity& e : g_app->map.entities) {
            if (e.classname.rfind("NPC_", 0) != 0) {
                continue;
            }
            ++npcEnts;
            if (e.classname == "NPC_spawner") {
                ++plainSpawner;
            }
            if (!effektiverNpcTyp(e).empty()) {   // rc602: auch aus der Klasse
                ++withType;
            }
        }
        diag::info("   Entities der Karte: " +
                   std::to_string(g_app->map.entities.size()) + ", davon NPC_*: " +
                   std::to_string(npcEnts) + " (NPC_spawner: " +
                   std::to_string(plainSpawner) + "), mit NPC_type: " +
                   std::to_string(withType));
        if (npcEnts == 0) {
            diag::info("   kein einziges NPC_* - stehen die Figuren in einer "
                       ".ent neben der .bsp? Dann wurde sie nicht geladen.");
        }
    }
    g_app->mapDirty = true;
}

// rc610 R2a (B3-3): solange ein Modell geladen wird, sammelt figurBildGenutzt seine Bilder (BildSammler)
std::vector<std::string>* g_bildSammler = nullptr;
BildSammler::BildSammler(std::vector<std::string>& ziel) : m_vorher(g_bildSammler) { g_bildSammler = &ziel; }
BildSammler::~BildSammler() { g_bildSammler = m_vorher; }

// rc610 R1: ein neues Level der Medien (RE_RegisterMedia_LevelLoadBegin, tr_model.cpp OpenJK): was ab jetzt
// genommen wird, gilt als "in diesem Level benutzt" (iLastLevelUsedOn).
void medienLevelBeginnen() {
    ++g_app->medienLevel;
    g_app->figurBilderGenutzt.clear();
    g_app->griffeGenutzt.clear();
    g_app->gegenstaendeGenutzt.clear();
}

// Ein Figurenbild aus texCache wurde genommen (texturesFor, ladeStufenBild, Gluehstufen).
void figurBildGenutzt(const std::string& schluessel) {
    g_app->figurBilderGenutzt.insert(schluessel);
    g_app->figurBilderVorrat.insert(schluessel);
    if (g_bildSammler != nullptr) { g_bildSammler->push_back(schluessel); }
}

// rc610 R2a (B3-3): ein Modell aus dem Zwischenspeicher (Figur, Griff, Gegenstand) - RE_RegisterModel (OpenJK tr_model.cpp:212-230)
// ruft fuer ein schon geladenes Modell R_FindShader fuer jeden seiner Shader; damit sind seine Bilder in diesem Level benutzt
// (iLastLevelUsedOn) und bleiben bei RE_RegisterImages_LevelLoadEnd.
void modellBilderGenutzt(const App::ActorAssets& a) {
    for (const std::string& k : a.bilder) { figurBildGenutzt(k); }
}

// rc610 R1: Ende des Ladens eines Levels - RE_RegisterMedia_LevelLoadEnd (tr_model.cpp OpenJK) ruft
// RE_RegisterModels_LevelLoadEnd und RE_RegisterImages_LevelLoadEnd (tr_image.cpp): jedes Bild, dessen
// iLastLevelUsedOn nicht das jetzige Level ist, wird geloescht, ebenso die Modelle dieses Levels nicht (ueber der
// Grenze r_modelpoolmegs, die jede Figurenszene uebersteigt). Hier: einmal je Level am Ende des ersten
// Szenenaufbaus (prepareScene). Die Grafikpuffer und -bilder gehen mit ihren Modellen und Bildern (Wachen,
// bhed/wache.h). Die Bilder der Karte selbst raeumt loadMapTextures (kartenBilder).
void medienLevelEnde() {
    if (g_app->medienLevelAufgeraeumt == g_app->medienLevel) { return; }
    g_app->medienLevelAufgeraeumt = g_app->medienLevel;
    // Figurenmodelle: was keine Figur der Szene mehr nennt (nur noch modelCache haelt es; rc604 fix604, bis rc609 nur in
    // Szenen mit Figuren - eine Karte ohne Figuren behielt die der vorigen).
    std::size_t modelle = 0;
    for (auto it = g_app->modelCache.begin(); it != g_app->modelCache.end();) {
        if (it->second.use_count() == 1) {
            it = g_app->modelCache.erase(it);
            ++modelle;
        } else {
            ++it;
        }
    }
    std::size_t griffe = 0;
    for (auto it = g_app->hiltCache.begin(); it != g_app->hiltCache.end();) {
        if (g_app->griffeGenutzt.count(it->first) == 0U) {
            it = g_app->hiltCache.erase(it);
            ++griffe;
        } else {
            ++it;
        }
    }
    std::size_t gegenstaende = 0;
    for (auto it = g_app->gegenstandGlmCache.begin(); it != g_app->gegenstandGlmCache.end();) {
        if (g_app->gegenstaendeGenutzt.count(it->first) == 0U) {
            it = g_app->gegenstandGlmCache.erase(it);
            ++gegenstaende;
        } else {
            ++it;
        }
    }
    // Figurenbilder in texCache: nicht in diesem Level genommen und kein Bild der Karte.
    std::size_t bilder = 0;
    for (auto it = g_app->figurBilderVorrat.begin(); it != g_app->figurBilderVorrat.end();) {
        if (g_app->figurBilderGenutzt.count(*it) == 0U && g_app->kartenBilder.count(*it) == 0U) {
            bilder += g_app->texCache.erase(*it);
            it = g_app->figurBilderVorrat.erase(it);
        } else {
            ++it;
        }
    }
    render::grafikTrimmenAnfordern();
    if (modelle + griffe + gegenstaende + bilder != 0U) {
        diag::detail("Medien der vorigen Level freigegeben: " + std::to_string(modelle) + " Figurenmodelle, " + std::to_string(griffe) +
                     " Griffe, " + std::to_string(gegenstaende) + " Gegenstaende, " + std::to_string(bilder) + " Figurenbilder; " +
                     std::to_string(g_app->modelCache.size()) + " Figurenmodelle bleiben");
    }
}

// Das Skelett zum geladenen Modell holen.
//
// Der Pfad steht im Modell selbst - "models/players/_humanoid/_humanoid".
// Wir suchen erst dort in den Archiven und fragen nur nach, wenn nichts zu
// finden ist. Die animation.cfg liegt daneben und nennt die Abschnitte.
void loadSkeletonForModel() {
    diag::Step step("Skelett laden");
    if (g_app->model.animFile.empty()) {
        return;
    }
    std::string data;
    const std::string gla = g_app->model.animFile + ".gla";
    if (!readFromArchives(gla, data)) {
        const std::string p = platform::openFileDialog(
            tr(Str::ModelLoadGla), "Ghoul2 skeleton (*.gla)|*.gla|All files (*.*)|*.*",
            g_app->settings.lastDir);
        if (p.empty()) {
            return;
        }
        data = slurp(p);
        // Die animation.cfg liegt daneben.
        const std::string cfg = slurp(directoryOf(p) + "/animation.cfg");
        if (!cfg.empty()) {
            g_app->animList = parseAnimationCfg(cfg);
        }
    } else {
        // Dieselbe Reihenfolge wie bei den Figuren - erst <name>/<name>.cfg,
        // dann <name>/animation.cfg. Vorher stand hier nur der zweite Weg,
        // und damit gab es zwei verschiedene Regeln im selben Programm.
        g_app->animList = animSectionsFor(g_app->model.animFile);
    }

    GlaAnimation a;
    std::string err;
    if (!readGla(data, a, &err)) {
        step.fail(err);
        platform::showError(gla + "\n" + err, tr(Str::AppTitle));
        return;
    }
    diag::info(std::to_string(a.bones.size()) + " Knochen, " +
               std::to_string(a.numFrames) + " Bilder, " +
               std::to_string(g_app->animList.size()) + " Abschnitte");
    g_app->anim = std::move(a);
    g_app->animIndex = -1;
    g_app->animFrame = 0;
    g_app->modelDirty = true;
}

// Die Modellansicht.
//
// Ein .glm zeigt eine Figur in ihrer RUHELAGE. Die Bewegung steht in der
// .gla, deren Pfad im Kopf des Modells steht - bei model.glm ist das
// "models/players/_humanoid/_humanoid". Ohne sie ist das Modell ein
// Standbild; das steht auch so unter der Ansicht, damit niemand ein fehlendes
// Merkmal fuer einen Fehler haelt.
// Die Werkzeugleiste der Modellansicht. Steht ueber dem Rahmen, damit die
// Ansicht auf gleicher Hoehe mit dem Skriptfenster beginnt.

void drawModelView() {
    g_app->modellAnsichtBild = ImGui::GetFrameCount();   // modell1 (darfRuhen, modellBrauchtBilder)
    // Modell-Block 1a-1: eine oder vier Ansichten und das Befehlsfeld
    // (gui/app_modelltab_ansicht.cpp). Bis rc610 stand hier eine Ansicht mit
    // linker Maustaste zum Kreisen; die Bedienung folgt jetzt 3ds Max.
    // TEST1411 B (shank 14.11.: "wenn er leer ist sieht er nicht so aus wie wenn ein model drin ist. es sollte leer auch schon so
    // aussehen"): auch ohne Modell, wie 3ds Max in einer leeren Szene - Ansichten mit Raster, ViewCube und Kopfzeile, das Befehlsfeld
    // mit seinen Reitern; bis TEST1411 stand hier nur der Satz "Load a model", jetzt steht er mittig in der aktiven Ansicht.
    drawModellArbeitsflaeche();
}

// drawModelToolbar und drawModelPanel stehen seit rc591 in gui/app_modell.cpp.

// Die Skripte, auf die die geladene Karte verweist.
//
// So haengt eine Mission zusammen: die Karte selbst weiss nichts von
// Skripten, aber ihre Entities tun es - target_scriptrunner nennt ein
// usescript, ein NPC_spawner ein deathscript. Bei md_tfoaj_jedi sind das
// sieben, und alle liegen im selben Archiv.
//
// Damit muss niemand mehr raten, welches Skript zu einer Karte gehoert.
void drawMapScriptList() {
    if (g_app->map.scripts.empty()) {
        ImGui::TextDisabled("%s", tr(Str::MapScriptsNone));
        return;
    }
    for (std::size_t i = 0; i < g_app->map.scripts.size(); ++i) {
        const MapData::ScriptRef& r = g_app->map.scripts[i];
        ImGui::PushID(static_cast<int>(i));

        // Liegt die Datei vor? Erst .txt, dann .ibi - beides kommt vor, und
        // die Endung ist mal gross, mal klein geschrieben. Der Archivindex
        // nimmt beides.
        std::string data;
        std::string found;
        for (const char* ext : {".txt", ".icarus", ".ibi"}) {
            if (readFromArchives("scripts/" + r.path + ext, data)) {
                found = ext;
                break;
            }
        }

        ImGui::BeginDisabled(found.empty());
        // withUnsaved statt confirmDiscard.
        //
        // confirmDiscard gab es einmal - eine Windows-MessageBox antwortet
        // sofort, also konnte man ihr Ergebnis in einer Bedingung benutzen.
        // Seit die Frage im eigenen Stil gestellt wird, dauert sie mehrere
        // Bilder, und was danach geschehen soll, wird MITGEGEBEN.
        //
        // Diese eine Stelle war beim Umbau uebersehen worden - sie stand
        // als einzige nicht in app.cpp. Uebersetzt hat es trotzdem, weil
        // die Erklaerung im Kopf blieb; erst der Bindeschritt haette es
        // gemeldet, und der laeuft hier nicht.
        if (ImGui::Button(r.path.c_str()) && !found.empty()) {
            const std::string dat = data;
            const std::string nm = r.path + found;
            withUnsaved([dat, nm] { oeffneSkriptAusSpeicher(dat, nm); });
        }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip(tr(Str::MapScriptKeyVon), r.key.c_str(), r.owner.c_str());
        }
        if (found.empty()) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", tr(Str::MapScriptMissing));
        }
        ImGui::PopID();
    }
}

// TEST1411 A (shank 14.11.: "wenn der path sowieso hinterlegt ist kannst du auf open mission und er wählt keine pk3 aus sondern die Liste
// der missionen"): "Load mission..." oeffnet keinen Dateidialog mehr, sondern sofort die Missionen des eingerichteten Spiels (bzw. der
// Spielordner dieser Sitzung), nach Archiv gruppiert. Die Kette dahinter wie bisher: Karte, Entities daneben, Skripte aus den Entities,
// Figuren aus den Skripten, Modelle aus den NPC-Typen. Ohne Spielordner geht die Auswahl trotzdem auf, mit Hinweis und drei Knoepfen.
void loadMissionArchive() {
    bool archive = false;
    for (const GamePath& gp : g_app->gamePaths) { archive = archive || !gp.archives.empty(); }
    if (!archive) {
        missionsSucheBeenden();
        g_app->missions.clear();
        g_app->missionArchive.clear();
        g_app->missionsFilter[0] = '\0';
        g_app->missionPickOpen = true;
        return;
    }
    missionenAusArchiv(std::string());
}

// "Archiv oeffnen..." in der Auswahl: der bisherige Weg ueber den Dateidialog fuer eine einzelne heruntergeladene pk3 (ihre Missionen vorn)
void missionArchivOeffnen() {
    const std::string p = platform::openFileDialog(tr(Str::T1aArchivOeffnen), "Game archives (*.pk3)|*.pk3|All files (*.*)|*.*", g_app->settings.lastDir);
    if (!p.empty()) { missionenAusArchiv(p); }
}

namespace {
bool ordnerHatPk3(const std::string& o) {
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(::bhed::utf8Pfad(o), ec)) {
        std::string ext = e.path().extension().string();
        for (char& c : ext) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        if (ext == ".pk3") { return true; }
    }
    return false;
}
}  // namespace

// "Ordner oeffnen...": ein Spiel- oder Mod-Ordner (GameData\base, eine Mod daneben, eine entpackte Mod) - dessen Missionen, die Ordner
// gelten nur fuer diese Sitzung (dieselben Regeln wie fuer ein Archiv: spielordnerFuerOrdner)
void missionSpielordnerOeffnen() {
    const std::string ordner = platform::pickFolder(tr(Str::T1aOrdnerWahl), g_app->settings.lastDir);
    if (ordner.empty()) { return; }
    const bool jk2 = jediOutcastOrdner(ordner);
    const SpielordnerWahl wahl = spielordnerFuerOrdner(ordner, jk2 ? g_app->settings.gamePathsJk2 : g_app->settings.gamePaths, g_app->sitzungsSpielordner, ordnerHatPk3);
    setzeSitzungsSpielordner(wahl.ordner);
    g_app->settings.lastDir = ordner;
    diag::info("Missionen aus dem Ordner " + ordner + " (" + std::to_string(wahl.ordner.size()) + " Spielordner)");
    loadMissionArchive();
}

namespace {
// rc603: die Zeit der letzten Aenderung eines Archivs (fuer den Schluessel).
std::string archivStand(const std::string& pfad) {
    std::error_code ec;
    const auto t = std::filesystem::last_write_time(::bhed::utf8Pfad(pfad), ec);
    return ec ? std::string("?") : std::to_string(static_cast<long long>(t.time_since_epoch().count()));
}

// rc603: der Schluessel einer Karte im Zwischenspeicher missionsVerweise -
// Archiv mit Aenderungszeit, Eintrag, Versatz und Groesse von .bsp und .ent.
// Wird ein Archiv neu gepackt (Save mission), aendert sich seine Zeit.
std::string verweisSchluessel(const MissionsAuftrag& a, const std::string& bspStand, const std::string& entStand) {
    return a.bspArchiv + "@" + bspStand + "|" + a.bsp.name + "|" + std::to_string(a.bsp.localHeaderOffset) + "|" +
           std::to_string(a.bsp.size) + "|" + a.entArchiv + "@" + entStand + "|" + a.ent.name + "|" +
           std::to_string(a.ent.localHeaderOffset) + "|" + std::to_string(a.ent.size);
}

std::string nurDateiname(const std::string& p) {
    const std::size_t s = p.find_last_of("/\\");
    return s == std::string::npos ? p : p.substr(s + 1);
}

DateiGibt skriptGibt() {
    return [](const std::string& n) {
        std::string k = n;
        for (char& c : k) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return g_app->missionsSkriptNamen.count(k) != 0U;
    };
}
}  // namespace

// TEST1411d: der Zwischenspeicher missionsVerweise auf der Platte, bei den anderen Zwischenspeichern des Programms (Einstellungsordner,
// wie shader\pso12.bin) - ab dem zweiten "Load mission" steht die Liste sofort da, auch nach einem Neustart (Movie Duels: rund 3 GB Karten)
std::string missionsVerweisePfad() { return platform::settingsDirectory() + "\\missionsverweise.txt"; }

void missionsVerweiseLaden() {
    if (g_app->missionsVerweiseGeladen) { return; }
    g_app->missionsVerweiseGeladen = true;
    std::ifstream f(::bhed::utf8Pfad(missionsVerweisePfad()), std::ios::binary);
    if (!f) { return; }
    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    const std::size_t vorher = g_app->missionsVerweise.size();
    if (!missionsVerweiseLesen(text, g_app->missionsVerweise)) {
        diag::info("Missionen: Zwischenspeicher " + missionsVerweisePfad() + " nicht lesbar - die Karten werden neu gelesen");
        return;
    }
    diag::detail("Missionen: " + std::to_string(g_app->missionsVerweise.size() - vorher) + " Karten aus dem Zwischenspeicher " + missionsVerweisePfad());
}

void missionsVerweiseSichern() {
    // Nur Karten, deren Archive noch dieselbe Aenderungszeit haben: eine veraenderte oder entfernte pk3 faellt heraus (sonst wuchse die
    // Datei mit jedem neu gepackten Archiv). Schluessel: bspArchiv@Zeit | bsp | Versatz | Groesse | entArchiv@Zeit | ent | Versatz | Groesse
    std::map<std::string, std::string> staende;
    auto stimmt = [&staende](const std::string& teil) {
        const std::size_t at = teil.rfind('@');
        if (at == std::string::npos) { return false; }
        const std::string pfad = teil.substr(0, at);
        if (pfad.empty()) { return true; }   // keine .ent
        auto it = staende.find(pfad);
        if (it == staende.end()) { it = staende.emplace(pfad, archivStand(pfad)).first; }
        return it->second != "?" && it->second == teil.substr(at + 1);
    };
    MissionsVerweise behalten;
    for (const auto& [schluessel, verweise] : g_app->missionsVerweise) {
        std::vector<std::string> teile;
        for (std::size_t ab = 0;;) {
            const std::size_t bis = schluessel.find('|', ab);
            teile.push_back(schluessel.substr(ab, bis == std::string::npos ? std::string::npos : bis - ab));
            if (bis == std::string::npos) { break; }
            ab = bis + 1;
        }
        if (teile.size() == 8 && stimmt(teile[0]) && stimmt(teile[4])) { behalten.emplace(schluessel, verweise); }
    }
    std::string fehler;
    if (!::bhed::sicherSchreiben(missionsVerweisePfad(), missionsVerweiseText(behalten), &fehler)) {
        diag::info("Missionen: Zwischenspeicher nicht geschrieben: " + fehler);
        return;
    }
    diag::detail("Missionen: " + std::to_string(behalten.size()) + " Karten im Zwischenspeicher " + missionsVerweisePfad());
}

void missionsSucheBeenden() {
    if (g_app->missionsSuche) {
        MissionsSuche& su = *g_app->missionsSuche;
        su.abbrechen();
        // Was schon gelesen ist, in den Zwischenspeicher - das naechste "Load
        // mission" desselben Spiels liest es nicht noch einmal.
        std::size_t behalten = 0;
        for (std::size_t i = 0; i < su.gesamt() && i < g_app->missionsSuchSchluessel.size(); ++i) {
            if (su.bearbeitet()[i] != 0 && su.gelesen()[i] != 0) {
                g_app->missionsVerweise[g_app->missionsSuchSchluessel[i]] = su.verweise()[i];
                ++behalten;
            }
        }
        diag::detail("Missionssuche abgebrochen bei " + std::to_string(su.erledigt()) + " von " +
                     std::to_string(su.gesamt()) + " Karten, " + std::to_string(behalten) + " gemerkt");
        g_app->missionsSuche.reset();
        if (behalten != 0U) { missionsVerweiseSichern(); }
    }
    missionsListeOrdnen();   // TEST1411e: die Auswahl ist zu - nichts steht mehr unter der Maus
    g_app->missionsSuchGezeigt.clear();
    g_app->missionsSuchKarten.clear();
    g_app->missionsSuchArchive.clear();
    g_app->missionsSuchGruppen.clear();
    g_app->missionsSuchSchluessel.clear();
}

namespace {
// Eine Karte der Hintergrundsuche in die Auswahl (gelesen; eine Karte, die sich nicht lesen laesst, bleibt ohne Skripte - wie bisher
// in findMissions). TEST1411e: ans Ende - die gezeigten Zeilen bleiben, wo sie sind (bis TEST1411e sortiert eingefuegt: die Zeilen
// rutschten, ein Klick traf die falsche Mission, Lauf t1411e_jk2_rot)
void suchKarteZeigen(const MissionsSuche& su, std::size_t i, const DateiGibt& gibt) {
    if (g_app->missionsNeuAb == static_cast<std::size_t>(-1)) { g_app->missionsNeuAb = g_app->missions.size(); }
    Mission m = missionAus(g_app->missionsSuchKarten[i], su.verweise()[i], gibt);
    m.archivPfad = g_app->missionsSuchArchive[i];
    m.archiv = nurDateiname(m.archivPfad);
    m.gruppe = i < g_app->missionsSuchGruppen.size() ? g_app->missionsSuchGruppen[i] : m.archiv;
    g_app->missions.push_back(std::move(m));
    g_app->missionsSuchGezeigt[i] = 1;
}

// TEST1411d: die schon gelesenen Karten stehen gleich in der Auswahl (die Gruppen wachsen waehrend des Lesens; bis dahin erschien alles
// erst am Ende)
void missionsSucheZwischenstand() {
    if (!g_app->missionsSuche || g_app->missionsSuche->fertig()) { return; }
    const MissionsSuche& su = *g_app->missionsSuche;
    const DateiGibt gibt = skriptGibt();
    for (std::size_t i = 0; i < su.gesamt() && i < g_app->missionsSuchKarten.size() && i < g_app->missionsSuchGezeigt.size(); ++i) {
        if (g_app->missionsSuchGezeigt[i] == 0 && su.istFertig(i)) { suchKarteZeigen(su, i, gibt); }
    }
}
}  // namespace

void missionsListeOrdnen() {
    if (g_app->missionsNeuAb != static_cast<std::size_t>(-1)) { sortiereMissionen(g_app->missions); }
    g_app->missionsNeuAb = static_cast<std::size_t>(-1);
    g_app->missionsOrdnen = false;
}

void missionsSucheUebernehmen() {
    if (!g_app->missionsSuche || !g_app->missionsSuche->fertig()) {
        return;
    }
    const MissionsSuche& su = *g_app->missionsSuche;
    const DateiGibt gibt = skriptGibt();
    std::size_t nichtLesbar = 0;
    for (std::size_t i = 0; i < su.gesamt() && i < g_app->missionsSuchKarten.size(); ++i) {
        if (su.gelesen()[i] != 0) {
            g_app->missionsVerweise[g_app->missionsSuchSchluessel[i]] = su.verweise()[i];
        } else {
            ++nichtLesbar;
        }
        if (i >= g_app->missionsSuchGezeigt.size() || g_app->missionsSuchGezeigt[i] == 0) { suchKarteZeigen(su, i, gibt); }
    }
    g_app->missionsOrdnen = g_app->missionsNeuAb != static_cast<std::size_t>(-1);   // TEST1411e: geordnet wird in drawMissionPicker
    const double ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - g_app->missionsSucheAb).count();
    diag::info("Missionssuche fertig: " + std::to_string(su.gesamt()) + " Karten im Hintergrund gelesen (" +
               std::to_string(static_cast<long>(ms)) + " ms)" +
               (nichtLesbar != 0U ? ", " + std::to_string(nichtLesbar) + " nicht lesbar" : std::string()) + ", " +
               std::to_string(g_app->missions.size()) + " Karten in der Auswahl");
    g_app->missionsSuche.reset();
    g_app->missionsSuchKarten.clear();
    g_app->missionsSuchArchive.clear();
    g_app->missionsSuchGruppen.clear();
    g_app->missionsSuchSchluessel.clear();
    g_app->missionsSuchGezeigt.clear();
    missionsVerweiseSichern();
}

void missionenAusArchiv(const std::string& p, const std::string& wunsch) {
    diag::Step step("Mission suchen: " + (p.empty() ? std::string("(Spielordner)") : p));
    g_app->missionArchive = p;
    missionsSucheBeenden();
    // TEST1411 A: ohne Archiv die Missionen der geltenden Spielordner (keins steht vorn, keine Ordner aendern sich)
    if (!p.empty()) {
        g_app->settings.lastDir = directoryOf(p);

        // Erst pruefen, ob es ueberhaupt ein Archiv ist - vor jeder Aenderung an
        // den Spielordnern.
        {
            Pk3 archive;
            std::string err;
            if (!readPk3Directory(p, archive, &err)) {
                step.fail(err);
                platform::showError(p + "\n" + err, tr(Str::AppTitle));
                return;
            }
        }

        // --- rc603: das Spiel des Archivs --------------------------------------
        //
        // Vorher: addGamePathDirectory(directoryOf(p)) - der Ordner kam DAUERHAFT
        // in die Einstellungen, auch der eines anderen Spiels (JK2), und gewann
        // als spaeterer Ordner sogar gegen die eingerichteten. Jetzt bestimmt
        // spielordnerFuerArchiv die Ordner des Spiels; gehoeren sie nicht zu den
        // eingerichteten, gelten sie nur fuer diese Sitzung.
        // rc604: die eingerichteten Ordner DES Spiels, zu dem das Archiv gehoert -
        // eine JK2-pk3 nie auf den Ordnern von Jedi Academy (und umgekehrt).
        const bool archivJk2 = jediOutcastOrdner(ordnerVonDatei(p));
        const std::vector<std::string>& eingerichtet =
            archivJk2 ? g_app->settings.gamePathsJk2 : g_app->settings.gamePaths;
        const SpielordnerWahl wahl = spielordnerFuerArchiv(p, eingerichtet, g_app->sitzungsSpielordner, ordnerHatPk3);
        // rc604: auch bei "eingerichtet" die Ordner der Wahl - sie gehoeren
        // vielleicht zum anderen Spiel; gleichen sie den geltenden, endet die
        // Sitzung (setzeSitzungsSpielordner).
        setzeSitzungsSpielordner(wahl.ordner);
    }

    // --- Alle Archive des Spiels, in der Suchreihenfolge der Engine ---------
    //
    // Nur die Namen, die hier zaehlen (maps/, scripts/) - so bleibt die
    // Abschrift klein, auch bei 40 Archiven von Movie Duels.
    std::vector<SpielArchiv> spiel;
    std::vector<const Pk3*> pk3s;
    for (const GamePath& gp : g_app->gamePaths) {
        for (const Pk3& a : gp.archives) {
            SpielArchiv sa;
            sa.pfad = a.path;
            for (const Pk3Entry& e : a.entries) {
                const char c = e.name.empty() ? '\0' : static_cast<char>(std::tolower(static_cast<unsigned char>(e.name[0])));
                if (c == 'm' || c == 's') {
                    sa.namen.push_back(e.name);
                }
            }
            spiel.push_back(std::move(sa));
            pk3s.push_back(&a);
        }
    }
    const std::vector<MissionsKarte> karten = missionsKarten(spiel, p);
    std::vector<std::string> staende;
    staende.reserve(pk3s.size());
    for (const Pk3* a : pk3s) {
        staende.push_back(archivStand(a->path));
    }
    g_app->missionsSkriptNamen = skriptNamen(spiel);
    const DateiGibt gibt = skriptGibt();
    missionsVerweiseLaden();   // TEST1411d

    // Je Karte: aus dem Zwischenspeicher, sofort (im gewaehlten Archiv - so
    // viel wie bisher), oder im Hintergrund.
    g_app->missions.clear();
    g_app->missionsNeuAb = static_cast<std::size_t>(-1);
    g_app->missionsOrdnen = false;
    std::vector<MissionsAuftrag> hinten;
    std::size_t sofort = 0;
    std::size_t gemerkt = 0;
    for (const MissionsKarte& k : karten) {
        MissionsAuftrag a;
        const Pk3& bspArc = *pk3s[k.bspArchiv];
        const Pk3Entry* be = bspArc.find(k.bsp);
        if (be == nullptr) {
            continue;
        }
        a.bspArchiv = bspArc.path;
        a.bsp = *be;
        if (!k.ent.empty()) {
            const Pk3& entArc = *pk3s[k.entArchiv];
            if (const Pk3Entry* ee = entArc.find(k.ent)) {
                a.entArchiv = entArc.path;
                a.ent = *ee;
            }
        }
        const std::string schluessel =
            verweisSchluessel(a, staende[k.bspArchiv], a.entArchiv.empty() ? std::string() : staende[k.entArchiv]);
        const auto merk = g_app->missionsVerweise.find(schluessel);
        const bool gesucht = !wunsch.empty() && k.name == wunsch;
        if (merk != g_app->missionsVerweise.end() || k.imGewaehlten || gesucht) {
            std::vector<MapData::ScriptRef> verweise;
            if (merk != g_app->missionsVerweise.end()) {
                verweise = merk->second;
                ++gemerkt;
            } else {
                if (leseSkriptVerweise(a, verweise)) {
                    g_app->missionsVerweise[schluessel] = verweise;
                }
                ++sofort;
            }
            Mission m = missionAus(k, verweise, gibt);
            m.archiv = nurDateiname(a.bspArchiv);
            m.archivPfad = a.bspArchiv;   // TEST1411 A
            m.gruppe = nurDateiname(a.entArchiv.empty() ? a.bspArchiv : a.entArchiv);
            // Aus "zuletzt geoeffnet": die gemerkte Mission, ohne Auswahl
            // (rc599) - auch wenn sie nicht im gewaehlten Archiv liegt.
            if (gesucht) {
                diag::info("Mission \"" + wunsch + "\" aus " + m.archiv + " (zuletzt geoeffnet)");
                g_app->missions.push_back(m);
                loadMission(m);
                return;
            }
            g_app->missions.push_back(std::move(m));
            continue;
        }
        g_app->missionsSuchKarten.push_back(k);
        g_app->missionsSuchArchive.push_back(a.bspArchiv);   // TEST1411 A: der volle Pfad (der Name kommt beim Uebernehmen)
        g_app->missionsSuchGruppen.push_back(nurDateiname(a.entArchiv.empty() ? a.bspArchiv : a.entArchiv));
        g_app->missionsSuchSchluessel.push_back(schluessel);
        g_app->missionsSuchGezeigt.push_back(0);
        hinten.push_back(std::move(a));
    }
    sortiereMissionen(g_app->missions);
    diag::info(std::to_string(karten.size()) + " Karten im Spiel (" + std::to_string(spiel.size()) + " Archive), " +
               std::to_string(sofort) + " gleich gelesen, " + std::to_string(gemerkt) + " gemerkt, " +
               std::to_string(hinten.size()) + " im Hintergrund");
    if (!hinten.empty()) {
        // Faeden: genug, dass auch Movie Duels (rund 3 GB Karten) in wenigen
        // Sekunden durch ist, aber hoechstens 8 - jeder haelt eine ganze
        // Karte (bis ~30 MB) im Speicher, und das Bild soll fluessig bleiben.
        const unsigned kerne = std::max(1U, std::thread::hardware_concurrency());
        const unsigned faeden = std::max(1U, std::min(8U, kerne > 2U ? kerne - 2U : 1U));
        g_app->missionsSucheAb = std::chrono::steady_clock::now();
        g_app->missionsSuche = std::make_unique<MissionsSuche>(std::move(hinten), faeden);
    } else if (sofort != 0U) {
        missionsVerweiseSichern();   // TEST1411d: gleich gelesen und nichts im Hintergrund
    }

    // Genau eine spielbare Mission im ganzen Spiel? Dann direkt laden.
    //
    // Bei mehreren wird gefragt - und das ist der Normalfall. Solange noch im
    // Hintergrund gelesen wird, steht die Zahl nicht fest: dann die Auswahl.
    if (!g_app->missionsSuche) {
        int playable = 0;
        const Mission* only = nullptr;
        for (const Mission& m : g_app->missions) {
            if (m.playable()) {
                ++playable;
                only = &m;
            }
        }
        if (playable == 1 && only != nullptr) {
            const Mission kopie = *only;
            loadMission(kopie);
            return;
        }
    }
    g_app->missionsFilter[0] = '\0';
    g_app->missionPickOpen = true;
}

// Eine Mission einrichten: Karte, Entities, erstes Skript.
void loadMission(const Mission& m) {
    // --- Die Karte des VORIGEN Reiters festhalten -------------------------
    //
    // Gemeldet: eine Mission zu laden oeffnet richtigerweise einen neuen
    // Reiter - aber im ersten war die Karte danach auch geladen.
    //
    // Der Grund liegt in der Reihenfolge: hier wird ERST die Karte geladen,
    // und das Skript danach legt den neuen Reiter an. Beim Anlegen parkt das
    // Programm den alten - und schreibt ihm dabei die Karte zu, die gerade
    // lebt. Das ist inzwischen die neue.
    //
    // Also merken, was der alte Reiter hatte, und es ihm hinterher
    // zurueckgeben. Sauberer waere, den Reiter vor der Karte anzulegen -
    // dazu muesste aber das Anlegen aus dem Skriptoeffnen heraus, und das
    // ist ein eigener Umbau.
    // Geaenderte, nicht gespeicherte Entities derselben Karte gingen beim
    // Neuladen verloren - erst fragen.
    if (g_app->entitiesUngespeichert.count(m.mapFile) != 0U) {
        if (!g_app->frageOffen) {
            char t[600];
            std::snprintf(t, sizeof(t), tr(Str::MissionUnsavedReload), m.name.c_str());
            frage(t, [m] {
                g_app->entitiesUngespeichert.erase(m.mapFile);
                loadMission(m);
            }, [] {});
        }
        return;
    }
    const int vorherTab = g_app->activeTab;
    const std::string vorherMapId = g_app->map.path;
    const std::string vorherMapPath = g_app->settings.mapPath;
    diag::Step step("Mission laden: " + m.name);
    // rc603: die Auswahl ist erledigt - keine Karten mehr im Hintergrund
    // lesen, das Laden braucht die Platte und die Kerne selbst.
    missionsSucheBeenden();

    std::string data;
    std::string archiv;
    if (!readFromArchives(m.mapFile, data, &archiv)) {
        step.fail("Karte nicht lesbar: " + m.mapFile);
        return;
    }
    // Die Mission ausdruecklich laden heisst: ihre .ent, nicht was von
    // frueher gemerkt ist.
    vergissEntities(m.mapFile);
    loadMapFromBytes(data, m.mapFile);
    // Aus einem Archiv gibt es keinen Pfad auf der Platte - aber eine Herkunft (rc609 W2a).
    g_app->settings.mapPath.clear();
    g_app->kartenHerkunft = DateiHerkunft::ausPk3(archiv, m.mapFile);
    g_app->entUndo.clear();
    g_app->entRedo.clear();
    g_app->entUndoStempel.clear();
    g_app->entRedoStempel.clear();

    // Die .ent hat Vorrang: Movie Duels laesst die .bsp unveraendert und
    // legt die Entities daneben. Ohne sie bekaeme man die Entities der
    // Originalkarte - ohne die Figuren der Mission.
    bool entLose = false;
    if (!m.entFile.empty() && readFromArchives(m.entFile, data, &archiv, &entLose)) {
        std::vector<MapEntity> ents;
        parseEntities(data, ents);
        if (!ents.empty()) {
            g_app->map.entities = std::move(ents);
            collectNames(g_app->map);
            merkeEntities();
            entTextQuelle(g_app->map.path, data);   // rc609 W2b
            g_app->entHerkunft = DateiHerkunft::gefunden(archiv, entLose, m.entFile);   // W2b F17: auch lose
            g_app->entHerkunftKarte = g_app->map.path;
            diag::info(std::to_string(g_app->map.entities.size()) +
                       " Entities aus " + m.entFile);
        }
    }

    // --- ALLE Skripte der Mission, jedes in einen eigenen Reiter ----------
    //
    // Gewuenscht: "wenn eine Mission mehrere Cutscenes hat, wuerde ich gerne
    // alle laden koennen und auch umschalten koennen."
    //
    // Vorher stand hier ein `break` nach dem ersten - meistens dem intro.
    // Die Mission kennt aber alle, und seit rc235 teilen sie sich die Karte,
    // ohne sie einander wegzunehmen. Umschalten ist dann das, was es
    // ohnehin schon gibt: das Reiterband, die geteilte Ansicht, das
    // Klappfeld ueber jedem Feld.
    //
    // Eine Obergrenze, weil manche Missionen sehr viele haben: 27 Karten
    // wurden in Ep3 gefunden, und ebenso viele Reiter waeren unbedienbar.
    // Wer mehr braucht, oeffnet sie einzeln.
    // Alle, nicht acht.
    //
    // Gemeldet: "ich muesste alle laden koennen, auch wenn es mehr sind als
    // 8." Bei md_ga_jedi waren es 24 - 16 blieben liegen.
    //
    // Die Grenze war Vorsicht vor unbedienbar vielen Reitern. Die ist
    // unbegruendet: das Reiterband rollt, und wer sie nicht braucht,
    // schliesst sie. Ein Skript, das nicht geladen ist, kann man dagegen
    // gar nicht ansehen - das ist die schlimmere Einschraenkung.
    //
    // Teuer ist es nicht: die Karte wird seit rc235 geteilt, ein weiteres
    // Skript kostet nur das Lesen der Datei.
    constexpr std::size_t kMaxSkripte = 999;
    std::size_t geladen = 0;
    std::size_t uebersprungen = 0;
    g_app->missionErstesSkript.clear();
    // Der Reiter des ERSTEN Skripts - gemerkt, nicht ausgerechnet. Hier
    // stand "Reiter minus geladene": das traf nur, solange alle neuen Reiter
    // hinten am Stueck lagen. Lag ein wiederverwendeter leerer Reiter in der
    // Mitte, oder war das erste Skript schon offen (Mission zum zweiten Mal
    // geladen), stand danach ein fremdes Skript vorn (Selbsttest "mission").
    int erstesReiter = -1;
    // --- rc603: in der Reihenfolge, in der das Spiel die Skripte startet ----
    //
    // Gewuenscht: "kann er die scripts bei load mission in der Reihenfolge
    // als Tab oeffnen, wie sie ingame abgespielt werden?" Bisher kamen sie in
    // der Reihenfolge der Entities - bei t2_trip zuerst common/use_turbo, das
    // erst ein Trigger des Spielers startet, und das Intro an siebter Stelle.
    //
    // Jetzt laeuft die Karte im ICARUS-Nachbau vom Laden an
    // (simuliereKartenstart): spawnscripts, worldspawn, trigger_always,
    // Spawner ohne targetname, die Ziele der Startposition beim ClientSpawn,
    // und alles, was daraus per run, use, Relais, Spawn und kill folgt. Die
    // Reiter oeffnen nach dem ersten Start; was dort nie startet (Trigger
    // beim Betreten, Kampf), steht dahinter in der bisherigen Reihenfolge.
    // Vorn steht das erste.
    const std::vector<std::size_t> folge = [&m] {
        std::vector<std::string> pfade;
        pfade.reserve(m.scripts.size());
        for (const Mission::Script& sc : m.scripts) {
            pfade.push_back(sc.ref);
        }
        const auto ab = std::chrono::steady_clock::now();
        AblaufWelt welt = ablaufWelt();
        welt.spielstufe = regelwerkSpielstufe();
        const auto abSim = std::chrono::steady_clock::now();
        const NavPlanZaehler wegeVorher = navPlanZaehler();
        const Ablauf start = simuliereKartenstart(welt);
        const NavPlanZaehler wegeNachher = navPlanZaehler();
        std::vector<std::size_t> f = skripteNachStart(pfade, start);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - ab).count();
        const double msSim = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - abSim).count();
        diag::detail("Kartenstart: Welt " + std::to_string(static_cast<long>(ms - msSim)) + " ms, Nachbau " +
                     std::to_string(static_cast<long>(msSim)) + " ms, Wege " +
                     std::to_string(wegeNachher.kalt - wegeVorher.kalt) + " neu (" +
                     std::to_string(static_cast<long>(wegeNachher.msKalt - wegeVorher.msKalt)) + " ms)");
        // Fuers Protokoll: die Zeit je Skript (wie skripteNachStart vergleicht -
        // ohne Gross/Klein; die Pfade aus der Karte haben keine Endung).
        const auto gleichOhneFall = [](const std::string& a, const std::string& b) {
            return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
                       return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
                   });
        };
        std::string text;
        for (const std::size_t i : f) {
            double t = -1.0;
            for (std::size_t k = 0; k < start.skripte.size() && k < start.skriptBeginn.size(); ++k) {
                if (gleichOhneFall(start.skripte[k], pfade[i])) {
                    t = start.skriptBeginn[k];
                }
            }
            text += " " + pfade[i] + (t >= 0.0 ? "@" + std::to_string(static_cast<long>(t)) : std::string("@-"));
        }
        char z[160];
        std::snprintf(z, sizeof(z), "Reihenfolge der Skripte (Kartenstart, %.1f ms, %ld Befehle, bis %.0f ms):",
                      ms, static_cast<long>(start.befehle), start.laufMs);
        diag::info(std::string(z) + text);
        for (const std::string& h : start.hinweise) {
            diag::detail("Kartenstart: " + h);
        }
        return f;
    }();
    for (const std::size_t si : folge) {
        const Mission::Script& sc2 = m.scripts[si];
        if (sc2.file.empty()) {
            continue;
        }
        if (g_app->missionErstesSkript.empty()) {
            g_app->missionErstesSkript = sc2.file;
        }
        if (geladen >= kMaxSkripte) {
            ++uebersprungen;
            continue;
        }
        if (readFromArchives(sc2.file, data, &archiv)) {
            // Schon offen (die Mission zum zweiten Mal geladen)? Dann bleibt
            // der Reiter samt Aenderungen und Verlauf - siehe
            // oeffneSkriptAusSpeicher.
            //
            // Auch, wenn es aus dem Missionsordner auf der Platte offen ist
            // (nach Save mission): sonst stand es zweimal da (11.10.).
            int offen = reiterMitSkript(sc2.file);
            if (offen < 0) { offen = reiterFuerSkriptRef(sc2.ref); }
            // mission1: nur ein Reiter DIESER Karte (oder ohne eigene Karte).
            // academy4/academy6 benutzen academy2/studentspawn*, vjun1 die
            // Skripte von hoth2 und common - war die andere Mission offen,
            // wurde deren Reiter samt ihrer Karte mitgenommen, und das
            // Umschalten auf ihn lud die andere Karte zurueck: die neue
            // Mission erschien nicht.
            if (offen >= 0) {
                const std::string karteDes = offen == vorherTab ? vorherMapId
                                             : offen == g_app->activeTab ? g_app->map.path
                                                                          : g_app->tabs[static_cast<std::size_t>(offen)].mapId;
                if (!karteDes.empty() && karteDes != m.mapFile) { offen = -1; }
            }
            if (offen >= 0) {
                if (erstesReiter < 0) { erstesReiter = offen; }
                continue;
            }
            openScriptFromMemory(data, sc2.file, DateiHerkunft::ausPk3(archiv, sc2.file));
            if (erstesReiter < 0) { erstesReiter = g_app->activeTab; }
            ++geladen;
        }
    }
    diag::info("Skripte der Mission: " + std::to_string(geladen) +
               " geladen" +
               (uebersprungen != 0U
                    ? ", " + std::to_string(uebersprungen) +
                          " nicht (Grenze " + std::to_string(kMaxSkripte) + ")"
                    : std::string()));

    // Zurueck auf das ERSTE - meistens das intro, und das will man sehen.
    //
    // Ohne das stuende man im letzten geladenen, was willkuerlich waere.
    if (erstesReiter >= 0 && erstesReiter < static_cast<int>(g_app->tabs.size())) {
        activateTab(erstesReiter);
    }

    // Und jetzt alles auf einmal, statt beim ersten Bewegen.
    prepareScene();
    // Fuer "zuletzt geoeffnete Missionen" (rc599): Archiv und Name. TEST1411 A: aus der Liste des Spiels (kein Archiv gewaehlt) das Archiv,
    // aus dem die Engine die .bsp laedt - mit vollem Pfad; Save mission nimmt es ebenso
    if (g_app->missionArchive.empty()) { g_app->missionArchive = m.archivPfad; }
    if (!g_app->missionArchive.empty()) {
        g_app->settings.noteRecentMission("pk3|" + g_app->missionArchive + "|" + m.name);
    }
    // Dem vorigen Reiter seine Karte zurueckgeben - siehe oben.
    //
    // Nur, wenn wirklich ein NEUER Reiter entstanden ist. Wurde die Mission
    // in denselben geladen (weil er leer und ungeaendert war), gehoert ihm
    // die neue Karte zu Recht.
    if (g_app->activeTab != vorherTab && vorherTab >= 0 &&
        static_cast<std::size_t>(vorherTab) < g_app->tabs.size()) {
        App::Parked& alt = g_app->tabs[static_cast<std::size_t>(vorherTab)];
        alt.mapId = vorherMapId;
        alt.mapPath = vorherMapPath;
        diag::detail("Mission in neuem Reiter: Reiter " +
                     std::to_string(vorherTab) + " behaelt seine Karte \"" +
                     (vorherMapId.empty() ? std::string("(keine)")
                                          : vorherMapId) +
                     "\"");
    }
    g_app->leftMode = 1;
    g_app->missionPickOpen = false;
    missionAusGeladener(m);
    char msg[256];
    std::snprintf(msg, sizeof(msg), trN(Str::MissionLoaded, g_app->map.entities.size(), m.scripts.size()), m.name.c_str(),
                  static_cast<int>(g_app->map.entities.size()),
                  static_cast<int>(m.scripts.size()));
    addStatus(msg);
}

// Die Auswahl der Missionen.
//
// rc603: die Missionen des ganzen Spiels - oben die des gewaehlten Archivs,
// darunter alle weiteren (im Hintergrund gelesen, solange steht dort, wie
// weit). Bei Movie Duels sind das rund 300 Karten: die Liste rollt in einem
// eigenen Feld, Kopf (Spielordner, Filter) und Abbrechen bleiben stehen.
namespace {
// Eine Zeile der Auswahl; true, wenn diese Mission geladen werden soll.
bool missionsZeile(std::size_t i, bool mitGruppe = false) {
    const Mission& m = g_app->missions[i];
    ImGui::PushID(static_cast<int>(i));
    ImGui::BeginDisabled(!m.playable());
    const bool geklickt = ImGui::Button(m.name.c_str(), ImVec2{ImGui::GetFontSize() * 14.0F, 0.0F});
    ImGui::EndDisabled();
    if (geklickt) {
        ImGui::PopID();
        return true;
    }
    ImGui::SameLine();
    if (m.playable()) {
        ImGui::TextDisabled("%d", static_cast<int>(m.scripts.size()));

        // --- Teilen sich mehrere Missionen eine Karte? ----------------
        //
        // Gefragt: "sind das alle Missionen, oder teilen sich davon
        // welche was? Das muesste ich wissen."
        //
        // Die Antwort steht in den Daten - sie wurde nur nicht gezeigt.
        // Jede Mission kennt ihre .bsp; tragen zwei dieselbe, spielen
        // sie auf derselben Karte. Bei Movie Duels ist das der Regelfall:
        // md_afif2_jedi und md_afif2_sith sind dieselbe Karte, einmal
        // aus Sicht des Jedi und einmal des Sith.
        //
        // Das ist keine Nebensache: wer eine davon laedt, sieht die
        // Geometrie der anderen mit, und die Skripte laufen ueber
        // dieselben Entities.
        {
            int gleicheKarte = 0;
            for (const Mission& andere : g_app->missions) {
                if (andere.playable() && andere.mapFile == m.mapFile) {
                    ++gleicheKarte;
                }
            }
            if (gleicheKarte > 1) {
                ImGui::SameLine();
                ImGui::TextDisabled("%s %d", tr(Str::MissionSharesMap), gleicheKarte);
            }
        }
        // Beim Ueberfahren zeigen, WAS geladen wird - Entity-Datei und
        // die Skripte. Sonst raet man am Kartennamen herum.
        if (ImGui::IsItemHovered() || ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(m.mapFile.c_str());
            // rc603: aus welchem Archiv die Engine die Karte laedt.
            if (!m.archiv.empty()) {
                ImGui::TextDisabled(tr(Str::MissionFromArchive), m.archiv.c_str());
            }
            // Und im Hinweisfenster die Namen dazu - so sieht man
            // sofort, WELCHE es sind.
            for (const Mission& andere : g_app->missions) {
                if (andere.playable() && andere.mapFile == m.mapFile && andere.name != m.name) {
                    ImGui::TextDisabled("%s %s", tr(Str::MissionSharesMap), andere.name.c_str());
                }
            }
            if (!m.entFile.empty()) {
                ImGui::TextDisabled("%s", m.entFile.c_str());
            }
            ImGui::Separator();
            for (const Mission::Script& sc : m.scripts) {
                if (sc.file.empty()) {
                    ImGui::TextDisabled("%s  (%s)", sc.ref.c_str(), tr(Str::MapScriptMissing));
                } else {
                    ImGui::TextUnformatted(sc.ref.c_str());
                }
            }
            ImGui::EndTooltip();
        }
    } else {
        ImGui::TextDisabled("%s", tr(Str::MissionDuel));
    }
    if (mitGruppe) {   // TEST1411e: neu gelesen, noch nicht in ihrer Gruppe
        ImGui::SameLine();
        ImGui::TextDisabled("%s", m.gruppe.c_str());
    }
    ImGui::PopID();
    return false;
}

bool passtZumFilter(const Mission& m, const std::string& filter) {
    if (filter.empty()) {
        return true;
    }
    std::string n = m.name + "\n" + m.archiv + "\n" + m.gruppe;   // TEST1411 A: der Filter trifft auch den Archivnamen
    for (char& c : n) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return n.find(filter) != std::string::npos;
}
}  // namespace

void drawMissionPicker() {
    if (!g_app->missionPickOpen) {
        // Zu (Abbrechen, eine Mission gewaehlt, von aussen geschlossen):
        // die Hintergrundsuche wird nicht mehr gebraucht.
        if (g_app->missionsSuche) {
            missionsSucheBeenden();
        }
        if (g_app->missionsOrdnen) { missionsListeOrdnen(); }
        g_app->missionsListeUnterMaus = false;
        return;
    }
    missionsSucheZwischenstand();   // TEST1411d
    missionsSucheUebernehmen();
    // TEST1411e: am Ende der Suche einmal ordnen - steht die Maus ueber der Liste, erst wenn sie sie verlaesst
    if (g_app->missionsOrdnen && !g_app->missionsListeUnterMaus) { missionsListeOrdnen(); }
    ImGui::OpenPopup("##missionpick");
    const ImVec2 centre = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2{0.5F, 0.5F});
    if (!ui::modalBegin("##missionpick", nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize)) {
        return;
    }
    ImGui::TextUnformatted(tr(Str::MissionPick));
    // rc603: welche Spielordner gelten - das Spiel, dessen Missionen hier
    // stehen. Die vollen Pfade im Hinweis.
    {
        std::string kurz;
        for (const GamePath& gp : g_app->gamePaths) {
            kurz += (kurz.empty() ? "" : ", ") + nurDateiname(gp.directory);
        }
        ImGui::TextDisabled("%s %s", tr(Str::MissionGameFolders), kurz.c_str());
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            for (const GamePath& gp : g_app->gamePaths) {
                ImGui::TextUnformatted(gp.directory.c_str());
            }
            ImGui::EndTooltip();
        }
        if (!g_app->sitzungsSpielordner.empty()) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4{0.90F, 0.75F, 0.35F, 1.0F}, "%s", tr(Str::MissionSessionOnly));
        }
    }
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0F);
    ImGui::InputTextWithHint("##missionfilter", tr(Str::Pk3Filter), g_app->missionsFilter,
                             sizeof(g_app->missionsFilter));
    std::string filter = g_app->missionsFilter;
    for (char& c : filter) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    ImGui::Separator();

    std::size_t eigene = 0;
    std::size_t weitere = 0;
    for (const Mission& m : g_app->missions) {
        if (!passtZumFilter(m, filter)) {
            continue;
        }
        (m.imGewaehlten ? eigene : weitere) += 1;
    }
    // TEST1411e: bis geordnet ist, bleibt die Zeile der Suche stehen (sonst rueckte alles darunter um sie hoch)
    const bool sucht = static_cast<bool>(g_app->missionsSuche) || g_app->missionsOrdnen;
    const std::size_t ende = std::min(g_app->missionsNeuAb, g_app->missions.size());   // ab hier die neu gelesenen (am Ende)
    // Hoehe: so viele Zeilen wie da sind, hoechstens 22 - dann rollt das Feld.
    const float zeile = ImGui::GetFrameHeightWithSpacing();
    const float zeilen = static_cast<float>(eigene + weitere) + (eigene > 0 ? 1.5F : 0.0F) +
                         ((weitere > 0 || sucht) ? 1.5F : 0.0F) + (sucht ? 2.0F : 0.0F) + (ende < g_app->missions.size() ? 1.5F : 0.0F);
    const float hoehe = std::max(2.0F, std::min(22.0F, zeilen)) * zeile + ImGui::GetStyle().WindowPadding.y * 2.0F;
    std::optional<Mission> laden;
    const bool anyPlayable =
        std::any_of(g_app->missions.begin(), g_app->missions.end(), [](const Mission& m) { return m.playable(); });
    // Zeitleiste 3: eine neu aufgehende Auswahl beginnt oben. Vorher stand die
    // Liste so weit gerollt wie beim letzten Mal - auch bei einem anderen
    // Spiel, dessen erste Missionen dann ausserhalb des Bilds lagen.
    if (ImGui::IsWindowAppearing()) { ImGui::SetNextWindowScroll(ImVec2{0.0F, 0.0F}); }
    if (ImGui::BeginChild("##missionliste", ImVec2{ImGui::GetFontSize() * 34.0F, hoehe}, ImGuiChildFlags_None)) {
        g_app->missionsListeUnterMaus = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        if (eigene > 0) {
            char kopf[600];
            std::snprintf(kopf, sizeof(kopf), tr(Str::MissionInArchive), nurDateiname(g_app->missionArchive).c_str());
            ImGui::SeparatorText(kopf);
            for (std::size_t i = 0; i < g_app->missions.size() && !laden; ++i) {
                const Mission& m = g_app->missions[i];
                if (m.imGewaehlten && passtZumFilter(m, filter) && missionsZeile(i)) {
                    laden = m;   // loadMission raeumt die Liste auf
                }
            }
        }
        if ((weitere > 0 || sucht) && !laden) {
            if (eigene > 0) { ImGui::SeparatorText(tr(Str::MissionOtherArchives)); }
            if (sucht) {
                // TEST1411e: nach dem Ende der Suche steht sie fertig da, bis geordnet ist (alle Karten der Suche stehen dann am Ende)
                const int neu = static_cast<int>(g_app->missions.size() - ende);
                const int erledigt = g_app->missionsSuche ? static_cast<int>(g_app->missionsSuche->erledigt()) : neu;
                const int gesamt = g_app->missionsSuche ? static_cast<int>(g_app->missionsSuche->gesamt()) : neu;
                char z[200];
                std::snprintf(z, sizeof(z), tr(Str::MissionSearching), erledigt, gesamt);
                ImGui::TextDisabled("%s", z);
                ImGui::ProgressBar(gesamt > 0 ? static_cast<float>(erledigt) / static_cast<float>(gesamt) : 1.0F, ImVec2{ImGui::GetFontSize() * 20.0F, 0.0F}, "");
            }
            // TEST1411 A: je Archiv der spielbaren Missionen eine aufklappbare Gruppe (ab Werk offen, wie Movie Duels MD_Missions_Ep1 ... Ep8),
            // am Ende die Karten ohne Skripte (Duellkarten) in einer eigenen Gruppe, ab Werk zu
            std::vector<std::string> archive;
            std::size_t duelle = 0;
            for (std::size_t i = 0; i < ende; ++i) {
                const Mission& m = g_app->missions[i];
                if (m.imGewaehlten || !passtZumFilter(m, filter)) { continue; }
                if (!m.playable()) {
                    ++duelle;
                } else if (std::find(archive.begin(), archive.end(), m.gruppe) == archive.end()) {
                    archive.push_back(m.gruppe);
                }
            }
            std::sort(archive.begin(), archive.end(), [](const std::string& x, const std::string& y) {
                return std::lexicographical_compare(x.begin(), x.end(), y.begin(), y.end(), [](char c1, char c2) {
                    return std::tolower(static_cast<unsigned char>(c1)) < std::tolower(static_cast<unsigned char>(c2));
                });
            });
            g_app->missionsGruppen = archive;
            for (const std::string& arch : archive) {
                if (laden) { break; }
                std::size_t n = 0;
                for (std::size_t i = 0; i < ende; ++i) {
                    const Mission& m = g_app->missions[i];
                    n += !m.imGewaehlten && m.playable() && m.gruppe == arch && passtZumFilter(m, filter) ? 1U : 0U;
                }
                const std::string kopf = arch + "  (" + std::to_string(n) + ")###mgruppe_" + arch;
                if (!ImGui::CollapsingHeader(kopf.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) { continue; }
                for (std::size_t i = 0; i < ende && !laden; ++i) {
                    const Mission& m = g_app->missions[i];
                    if (!m.imGewaehlten && m.playable() && m.gruppe == arch && passtZumFilter(m, filter) && missionsZeile(i)) { laden = m; }
                }
            }
            if (duelle > 0 && !laden) {
                const std::string kopf = std::string(tr(Str::T1aOhneSkripte)) + "  (" + std::to_string(duelle) + ")###mgruppe_duelle";
                if (ImGui::CollapsingHeader(kopf.c_str())) {
                    for (std::size_t i = 0; i < ende && !laden; ++i) {
                        const Mission& m = g_app->missions[i];
                        if (!m.imGewaehlten && !m.playable() && passtZumFilter(m, filter) && missionsZeile(i)) { laden = m; }
                    }
                }
            }
            // TEST1411e: die neu gelesenen Karten am Ende, in der Reihenfolge des Lesens, mit ihrer Gruppe - eingeordnet wird am Ende der Suche
            if (ende < g_app->missions.size() && !laden) {
                ImGui::SeparatorText(tr(Str::T1eNeuGelesen));
                for (std::size_t i = ende; i < g_app->missions.size() && !laden; ++i) {
                    if (passtZumFilter(g_app->missions[i], filter) && missionsZeile(i, true)) { laden = g_app->missions[i]; }
                }
            }
        }
        // TEST1411 A: nichts eingerichtet - kurzer Hinweis (die drei Knoepfe stehen unten)
        if (g_app->missions.empty() && !sucht) {
            ImGui::PushTextWrapPos(ImGui::GetContentRegionAvail().x);
            cjkTextDisabled("%s", tr(Str::T1aNichtsEingerichtet));
            ImGui::PopTextWrapPos();
        }
    }
    ImGui::EndChild();
    if (laden) {
        // Die Auswahl ist erledigt - auch wenn loadMission erst fragt
        // (ungesicherte Entities derselben Karte). Vorher blieb
        // missionPickOpen dann stehen, und nach der Frage ging die Auswahl
        // wieder auf, hinter jedem weiteren Fenster (rc603, Selbsttest
        // missionsbau: "Cancel" im Fenster Save mission nicht zu finden).
        g_app->missionPickOpen = false;
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        loadMission(*laden);
        return;
    }
    if (!anyPlayable && !sucht && !g_app->missions.empty()) {
        ImGui::TextDisabled("%s", tr(Str::MissionNone));
    }
    ImGui::Separator();
    // TEST1411 A: zwei Wege zu einer anderen Quelle neben Abbrechen; ohne Spielordner dazu "Spielordner einrichten..." (Bearbeiten > Spielordner)
    int weg = 0;
    if (ImGui::Button(tr(Str::T1aOrdnerOeffnen))) { weg = 1; }
    ImGui::SetItemTooltip("%s", tr(Str::T1aOrdnerOeffnenHint));
    ImGui::SameLine();
    if (ImGui::Button(tr(Str::T1aArchivOeffnen))) { weg = 2; }
    ImGui::SetItemTooltip("%s", tr(Str::T1aArchivOeffnenHint));
    if (g_app->missions.empty() && !sucht) {
        ImGui::SameLine();
        if (ImGui::Button(tr(Str::T1aEinrichten))) { weg = 3; }
    }
    ImGui::SameLine();
    if (ImGui::Button(tr(Str::EditorCancel))) {
        g_app->missionPickOpen = false;
        missionsSucheBeenden();
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
    if (weg == 1) { missionSpielordnerOeffnen(); }
    if (weg == 2) { missionArchivOeffnen(); }
    if (weg == 3) {
        g_app->missionPickOpen = false;
        missionsSucheBeenden();
        g_app->pathsOpen = true;
    }
}

// Der Ebenen-Verwalter fuer Entities.
//
// Nach dem Vorbild von 3ds Max: eine Klasse ist eine Ebene, das Auge davor
// schaltet sie um, ein Klick auf den Namen klappt ihre Mitglieder auf. Was
// dort "Layer Explorer" heisst, ist hier nach Klassennamen gruppiert - eine
// Karte hat keine Ebenen, aber classname trennt genauso sauber.
//
// Zwei Griffe aus Max uebernommen:
//   * Alt-Klick auf ein Auge stellt die Gruppe ALLEIN (Solo). In csTools
//     heisst das "Alt+click a button to solo it".
//   * Eine versteckte Ebene versteckt ihre Mitglieder mit, auch wenn deren
//     eigenes Auge offen ist.
namespace {

// Das Auge der Entity-Liste. Die Kennung bleibt "O" (sichtbar) / "-" - so
// hiessen die Knoepfe vorher, und der Selbsttest sucht sie so.
// + zum Aufklappen, - zum Zuklappen (wie im Skriptbaum und im Windows-Explorer).
bool klappKnopf(bool offen) {
    const float h = ImGui::GetTextLineHeight();
    const bool geklickt = ImGui::InvisibleButton("##klapp", ImVec2{h, h});
    const bool ueber = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 f = ImGui::GetColorU32(ueber ? ImGuiCol_Text : ImGuiCol_TextDisabled);
    const float r = std::floor(h * 0.30F);
    const ImVec2 m{std::floor(a.x + h * 0.5F) + 0.5F, std::floor(a.y + h * 0.5F) + 0.5F};
    const float d = std::max(1.0F, h / 14.0F);
    dl->AddRect(ImVec2{m.x - r - 1.0F, m.y - r - 1.0F}, ImVec2{m.x + r + 1.0F, m.y + r + 1.0F}, f, 2.0F, 0, d);
    dl->AddLine(ImVec2{m.x - r + 2.0F, m.y}, ImVec2{m.x + r - 1.0F, m.y}, f, d);
    if (!offen) { dl->AddLine(ImVec2{m.x, m.y - r + 2.0F}, ImVec2{m.x, m.y + r - 1.0F}, f, d); }
    if (ueber) { ImGui::SetTooltip("%s", tr(offen ? Str::EntCollapse : Str::EntExpand)); }
    return geklickt;
}

bool augeKnopf(const char* kennung, bool sichtbar) {
    const float h = ImGui::GetTextLineHeight();
    const bool geklickt = ImGui::InvisibleButton(kennung, ImVec2{h, h});
    const bool ueber = ImGui::IsItemHovered();
    const ImVec2 a = ImGui::GetItemRectMin();
    ImVec4 f = ImGui::GetStyleColorVec4(sichtbar ? ImGuiCol_Text : ImGuiCol_TextDisabled);
    if (!ueber) { f.w *= sichtbar ? 0.75F : 0.6F; }
    uiIcon(ImGui::GetWindowDrawList(), sichtbar ? UiIcon::Sichtbar : UiIcon::Versteckt,
           ImVec2{std::floor(a.x), std::floor(a.y)}, h, ImGui::GetColorU32(f));
    if (ueber) { ImGui::SetTooltip("%s", tr(sichtbar ? Str::EntHide : Str::EntShow)); }
    return geklickt;
}

void listenIcon(UiIcon icon, ImU32 farbe) {
    const float h = ImGui::GetTextLineHeight();
    const ImVec2 a = ImGui::GetCursorScreenPos();
    uiIcon(ImGui::GetWindowDrawList(), icon, ImVec2{std::floor(a.x), std::floor(a.y)}, h, farbe);
    ImGui::Dummy(ImVec2{h, h});
}

}  // namespace

void drawEntityLayers(float height) {
    // --- Die Entities, die man beim Schreiben einer Szene braucht ---------
    //
    // Vorher vier Klassen (waypoint_navgoal, target_position, NPC_spawner,
    // target_scriptrunner). Fuer eine Zwischensequenz fehlten gerade die
    // wichtigsten: die Kameramarken (ref_tag - in md_ga_jedi steht JEDE
    // Kamera auf einer), alle NPC_*-Klassen, Effekte, Lautsprecher, Musik
    // und die Brushes, die ein Skript bewegt.
    //
    // Dazu eine Suche und je Eintrag, was man damit tut: Doppelklick fliegt
    // hin, Rechtsklick setzt den passenden Befehl hinter die gewaehlte Zeile
    // - "Kamera auf diese Marke" (MOVE + PAN mit $tag$), "Laufziel",
    // "Blickziel", "affect-Block", "use". So entsteht eine Szene aus der
    // Karte heraus, ohne Namen abzutippen.
    // Darunter der Inspektor (gui/app_mission.cpp). Die Aufteilung steht
    // immer gleich - auch ohne Auswahl -, damit beim Anklicken nichts springt.
    // `height` ist wie ueberall in der Anordnung meist NEGATIV: "bis unten,
    // abzueglich Fusszeile" (l.frameH). Erst die wirkliche Hoehe ausrechnen.
    const float gesamt = height > 0.0F ? height : ImGui::GetContentRegionAvail().y + height;
    const float listenH = std::max(gesamt * 0.38F, ImGui::GetFontSize() * 7.0F);
    g_app->entFokusListe = false;
    g_app->entListeHover = -1;
    ImGui::BeginChild("entlayers", ImVec2{ImGui::GetFontSize() * kEntitySpalte, listenH},
                      ImGuiChildFlags_Borders);
    g_app->entFokusListe = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
    static char suche[64] = "";
    ImGui::SetNextItemWidth(-1.0F);
    ImGui::InputTextWithHint("##entsuche", tr(Str::EntitySearch), suche, sizeof(suche));
    std::string such = suche;
    for (char& c : such) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    const auto klein = [](std::string x) {
        for (char& c : x) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        return x;
    };
    for (int kat = 0; kat < entityKategorien(); ++kat) {
        // Welche Entities, welche Klassen, wie viele sichtbar?
        std::vector<std::size_t> drin;
        std::set<std::string> klassen;
        int shown = 0;
        for (std::size_t i = 0; i < g_app->map.entities.size(); ++i) {
            const MapEntity& e = g_app->map.entities[i];
            if (entityKategorie(e) != kat) {
                continue;
            }
            const std::string name = entitySkriptName(e);
            if (!such.empty() && klein(name).find(such) == std::string::npos &&
                klein(e.classname).find(such) == std::string::npos) {
                continue;
            }
            drin.push_back(i);
            klassen.insert(e.classname);
            if (g_app->entityVisible(i, e.classname)) {
                ++shown;
            }
        }
        if (drin.empty()) {
            continue;
        }
        const EntityKat& ek = entityKategorieInfo(kat);
        ImGui::PushID(kat);
        bool alleVersteckt = true;
        for (const std::string& k2 : klassen) {
            alleVersteckt = alleVersteckt && g_app->hiddenClasses.count(k2) != 0;
        }
        // Davor + / - zum Auf- und Zuklappen, dann ein Auge statt "O"/"-"
        // (rc588), dann das Icon der Gruppe in ihrer Farbe - dasselbe, das in
        // der Karte ueber der Entity steht. shank: "ein plus machen zum
        // aufklappen und es dann als minus zeigen zum zuklappen und ein auge
        // neben dran".
        const std::string schluessel = "kat" + std::to_string(kat);
        const bool open = (g_app->expandedClass == schluessel) || !such.empty();
        if (klappKnopf(open)) {
            g_app->expandedClass = (g_app->expandedClass == schluessel) ? std::string() : schluessel;
        }
        ImGui::SameLine();
        if (augeKnopf(alleVersteckt ? "-" : "O", !alleVersteckt)) {
            if (ImGui::GetIO().KeyAlt) {
                // Alt+Klick: nur diese Gruppe zeigen (so sagt es der Tooltip
                // der Liste; rc599 - vorher schaltete Alt wie ein Klick).
                for (const MapEntity& e2 : g_app->map.entities) { g_app->hiddenClasses.insert(e2.classname); }
                for (const std::string& k2 : klassen) { g_app->hiddenClasses.erase(k2); }
            } else {
                for (const std::string& k2 : klassen) {
                    if (alleVersteckt) {
                        g_app->hiddenClasses.erase(k2);
                    } else {
                        g_app->hiddenClasses.insert(k2);
                    }
                }
            }
            g_app->mapDirty = true;
        }
        ImGui::SameLine();
        listenIcon(ek.icon, IM_COL32(ek.r, ek.g, ek.b, 255));
        ImGui::SameLine();
        if (ImGui::Selectable(tr(ek.titel), open)) {
            g_app->expandedClass = (g_app->expandedClass == schluessel) ? std::string() : schluessel;
        }
        ImGui::SameLine();
        ImGui::TextDisabled(tr(Str::EntityCount), shown, static_cast<int>(drin.size()));
        if (open) {
            // Um die Breite des Klappknopfs eingerueckt: die Augen der
            // Mitglieder stehen dann unter dem Auge der Gruppe.
            ImGui::Indent(ImGui::GetTextLineHeight() + ImGui::GetStyle().ItemSpacing.x);
            for (const std::size_t i : drin) {
                const MapEntity& e = g_app->map.entities[i];
                ImGui::PushID(static_cast<int>(i));
                const bool own = g_app->hiddenEntities.count(i) != 0;
                ImGui::BeginDisabled(g_app->hiddenClasses.count(e.classname) != 0);
                if (augeKnopf(own ? "-" : "O", !own)) {
                    if (own) {
                        g_app->hiddenEntities.erase(i);
                    } else {
                        g_app->hiddenEntities.insert(i);
                    }
                    g_app->mapDirty = true;
                }
                ImGui::EndDisabled();
                ImGui::SameLine();
                listenIcon(entityIcon(e), IM_COL32(ek.r, ek.g, ek.b, 255));
                ImGui::SameLine();
                const std::string name = entitySkriptName(e);
                const std::string label = name.empty() ? std::string("(") + e.classname + ")" : name;
                if (ImGui::Selectable(label.c_str(), entityIstGewaehlt(static_cast<int>(i)),
                                      ImGuiSelectableFlags_AllowDoubleClick)) {
                    if (ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeyShift) {
                        entityAuswahlUmschalten(static_cast<int>(i));
                    } else {
                        entityAuswahlSetzen(static_cast<int>(i));
                    }
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        zurEntityFliegen(i);
                    }
                }
                // In den Graphen ziehen (rc597): dort erscheint sie als Knoten an
                // der Abwurfstelle.
                if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceNoHoldToOpenOthers)) {
                    const int nr = static_cast<int>(i);
                    ImGui::SetDragDropPayload("bhed_entity", &nr, sizeof(nr));
                    listenIcon(entityIcon(e), IM_COL32(ek.r, ek.g, ek.b, 255));
                    ImGui::SameLine();
                    ImGui::TextUnformatted(label.c_str());
                    ImGui::EndDragDropSource();
                }
                // Ueberfahren in der Liste hebt die Entity in der Ansicht hervor.
                if (ImGui::IsItemHovered()) { g_app->entListeHover = static_cast<int>(i); }
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
                    ImGui::BeginTooltip();
                    ImGui::TextUnformatted(e.classname.c_str());
                    ImGui::TextDisabled("%s", tr(Str::EntityRowHint));
                    ImGui::EndTooltip();
                }
                if (ui::popupKontext("entmenu")) {
                    g_app->pickedEntity = static_cast<int>(i);
                    entityMenue(i);
                    ImGui::EndPopup();
                }
                ImGui::PopID();
            }
            ImGui::Unindent(ImGui::GetTextLineHeight() + ImGui::GetStyle().ItemSpacing.x);
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
    const float rest = gesamt - listenH - ImGui::GetStyle().ItemSpacing.y;
    if (rest > ImGui::GetFontSize() * 3.0F) {
        // Negativ weitergeben, wie es kam: dann endet der Inspektor genau
        // dort, wo die Kartenansicht daneben endet.
        // Kamera gewaehlt (und keine Entity): ihre Einstellungen (rc588).
        if (g_app->cameraSelected && g_app->pickedEntity < 0 && g_app->selectedActor < 0) {
            drawKameraInspector(height > 0.0F ? rest : height);
        } else {
            drawEntityInspector(height > 0.0F ? rest : height);
        }
    }
}

