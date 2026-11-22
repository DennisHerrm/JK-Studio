// navlauf.cpp - Paket bewegung (rc601): Laufen und Wege wie im Spiel. Warum
// so: bhed/navlauf.h. Die Stellen beziehen sich auf MovieDuels-SJE-SP-Rend2
// (code/game, code/Ragl, code/Ratl, code/Ravl); OpenJK code/game ist bis auf
// die vermerkten Stellen gleich.
#include "bhed/navlauf.h"
#include "bhed/mover.h"   // F6b: findeTeams

#include <algorithm>
#include <bit>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <list>
#include <map>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>

namespace bhed {
namespace {

// --- Konstanten ----------------------------------------------------------------
// g_navigator.cpp:101-168
constexpr float kNeighboringDist = 200.0F;            // NEIGHBORING_DIST
constexpr float kSafeNeighboringPointDist = 400.0F;   // SAFE_NEIGHBORINGPOINT_DIST
constexpr int kNumNodes = 1024;                       // NUM_NODES
constexpr int kNumEdges = 3 * kNumNodes;              // NUM_EDGES
constexpr int kEdgesPerNode = 20;                     // NUM_EDGES_PER_NODE
constexpr int kNumRegions = kNumNodes / 3;            // NUM_REGIONS
constexpr int kNumCells = 32;                         // NUM_CELLS
constexpr int kNodesPerCell = 60;                     // NUM_NODES_PER_CELL
constexpr int kNumTargets = 5;                        // NUM_TARGETS
constexpr float kCellRange = 1000.0F;                 // CELL_RANGE
constexpr float kViewRange = 550.0F;                  // VIEW_RANGE
constexpr float kBiasNonWaypoint = 500.0F;            // BIAS_NONWAYPOINT
constexpr int kMaxPathSize = kNumNodes / 7;           // MAX_PATH_SIZE
constexpr float kZCullOffset = 60.0F;                 // Z_CULL_OFFSET
constexpr float kMaxEdgeFloorDist = 60.0F;            // MAX_EDGE_FLOOR_DIST
constexpr float kMaxEdgeAutoLen = 500.0F;             // MAX_EDGE_AUTO_LEN
constexpr int kMinWayNeighbors = 4;                   // MIN_WAY_NEIGHBORS
constexpr int kMaxNonWpNeighbors = 1;                 // MAX_NONWP_NEIGHBORS
constexpr float kScMediumRadius = 20.0F;              // SC_MEDIUM_RADIUS
constexpr float kScMediumHeight = 60.0F;              // SC_MEDIUM_HEIGHT
constexpr float kScLargeRadius = 60.0F;               // SC_LARGE_RADIUS
constexpr float kScLargeHeight = 120.0F;              // SC_LARGE_HEIGHT
// STEER (g_navigator.cpp:170-180)
constexpr float kSteerNeighborRange = 60.0F;          // NEIGHBOR_RANGE
constexpr int kSideLockedTimerMitte = 1250;           // Q_irand(500, SIDE_LOCKED_TIMER 2000), Mitte
// g_nav.h:28-29
constexpr float kMaxRadiusCheck = 1024.0F;            // MAX_RADIUS_CHECK
constexpr int kYawIterations = 16;                    // YAW_ITERATIONS
// bg_public.h:71-92, g_client.cpp:92-94
constexpr float kDefaultMaxs0 = 16.0F;                // DEFAULT_MAXS_0
constexpr float kDefaultMins2 = -24.0F;               // DEFAULT_MINS_2
constexpr float kDefaultMaxs2 = 40.0F;                // DEFAULT_MAXS_2
constexpr float kCrouchMaxs2 = 16.0F;                 // CROUCH_MAXS_2
constexpr float kStepSize = 18.0F;                    // STEPSIZE
constexpr float kMinWalkNormal = 0.7F;                // MIN_WALK_NORMAL
// bg_pmove.cpp:207-219, bg_local.h:32, NPC_spawn.cpp:1928 (ps.friction = 6)
constexpr float kPmStopSpeed = 100.0F;
constexpr float kPmAccelerate = 12.0F;
// Pruefung 3: pm_duckScale (bg_pmove.cpp:163 OJ, codeJK2 und MD gleich)
constexpr float kPmDuckScale = 0.50F;
constexpr float kNpcFriction = 6.0F;
constexpr float kOverclip = 1.001F;
// b_local.h MIN_ANGLE_ERROR
constexpr float kMinAngleErr = 0.01F;
// FindPath: Q_irand(3000, 6000) - fest die Mitte (siehe navlauf.h)
constexpr int kAStarWiederMs = 4500;

constexpr int kSideNone = 0;    // Ravl/CVec.h:90 ESide
constexpr int kSideLeft = 1;
constexpr int kSideRight = 2;

constexpr float kGrad = 57.29577951308232F;

// rc601 (bewegung, Durchsicht 2): navSchnellwegeAn, navPlanZaehler.
std::atomic<bool> gSchnellwege{true};
std::atomic<long> gPlaeneKalt{0};
std::atomic<long> gPlaeneWarm{0};
std::atomic<long long> gPlaeneKaltUs{0};

// rc604 fix604 (JK2 Stufe 3): navJk2Regeln und die Werte von Jedi Outcast.
std::atomic<bool> gJk2Nav{false};
constexpr std::uint32_t kJk2MaskNpcSolid = kNavSolid | kNavMonsterClip | kNavBody;   // codeJK2 bg_public.h:632
constexpr std::uint32_t kJk2MaskDeadSolid = kNavSolid | kNavPlayerClip;              // :633
constexpr int kJk2Unendlich = 16777216;          // Q3_INFINITE (g_local.h:42)
constexpr float kJk2SlowdownDist = 128.0F;       // SLOWDOWN_DIST (g_active.cpp:37)
constexpr float kJk2MinNpcSpeed = 16.0F;         // MIN_NPC_SPEED (g_active.cpp:38)
constexpr int kJk2Beschleunigung = 15;           // stats.acceleration (NPC_stats.cpp:1117; NPCs.cfg setzt nur 15)
constexpr int kJk2WegpunktZeitMitte = 1000;      // Q_irand(500, 1500) - fest die Mitte

// --- Vektoren (Ravl/CVec.cpp, q_math) ------------------------------------------
NavVec plus(const NavVec& a, const NavVec& b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
NavVec minus(const NavVec& a, const NavVec& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
NavVec mal(const NavVec& a, float s) { return {a[0] * s, a[1] * s, a[2] * s}; }
float punkt(const NavVec& a, const NavVec& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
float laenge(const NavVec& a) { return std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); }
float laenge2(const NavVec& a) { return a[0] * a[0] + a[1] * a[1] + a[2] * a[2]; }
float abstand(const NavVec& a, const NavVec& b) { return laenge(minus(a, b)); }
float abstand2(const NavVec& a, const NavVec& b) { return laenge2(minus(a, b)); }
bool istNull(const NavVec& a) { return a[0] == 0.0F && a[1] == 0.0F && a[2] == 0.0F; }
// CVec3::Norm (CVec.cpp:621): ohne Pruefung auf Null.
float norm(NavVec& a) {
    const float l = laenge(a);
    a = {a[0] / l, a[1] / l, a[2] / l};
    return l;
}
// CVec3::SafeNorm (CVec.cpp:632)
float sicherNorm(NavVec& a) {
    const float d = laenge(a);
    if (d > 1E-10F) {
        a = {a[0] / d, a[1] / d, a[2] / d};
        return d;
    }
    a = {0.0F, 0.0F, 0.0F};
    return 0.0F;
}
// CVec3::Truncate (CVec.cpp:667)
float kappen(NavVec& a, float maxlen) {
    float len = laenge(a);
    if (len > maxlen && len > 1E-10F) {
        len = maxlen / len;
        a = {a[0] * len, a[1] * len, a[2] * len};
        return maxlen;
    }
    return len;
}
// CVec3::ProjectToLine (CVec.h:1017): this auf die Gerade, Rueckgabe der Anteil.
float aufGerade(NavVec& p, const NavVec& a, const NavVec& b) {
    const NavVec u = minus(b, a);
    const NavVec q = minus(p, a);
    const float scale = punkt(q, u) / laenge2(u);
    p = plus(mal(u, scale), a);
    return scale;
}
float aufStrecke(NavVec& p, const NavVec& a, const NavVec& b) {
    const float scale = aufGerade(p, a, b);
    if (scale < 0.0F) {
        p = a;
    } else if (scale > 1.0F) {
        p = b;
    }
    return scale;
}
float abstandZurStrecke(const NavVec& p, const NavVec& a, const NavVec& b) {
    NavVec q = p;
    aufStrecke(q, a, b);
    return abstand(p, q);
}
// CVec3::VecToAng (CVec.cpp:731) - nur die Gier, 0..360.
float gierVon(const NavVec& v) {
    if (v[1] == 0.0F && v[0] == 0.0F) { return 0.0F; }
    if (v[0] != 0.0F) {
        float yaw = std::atan2(v[1], v[0]) * kGrad;
        if (yaw < 0.0F) { yaw += 360.0F; }
        return yaw;
    }
    return v[1] > 0.0F ? 90.0F : 270.0F;
}
// vectoangles (q_math.c:616-646 MD) - nur die Gier. Anders gerundet als
// VecToAng: atan2f * 180 in float, dann / M_PI in double.
float qGier(const NavVec& v) {
    if (v[1] == 0.0F && v[0] == 0.0F) { return 0.0F; }
    float yaw = 0.0F;
    if (v[0] != 0.0F) {
        yaw = static_cast<float>(static_cast<double>(std::atan2(v[1], v[0]) * 180.0F) / 3.14159265358979323846);
    } else {
        yaw = v[1] > 0.0F ? 90.0F : 270.0F;
    }
    if (yaw < 0.0F) { yaw += 360.0F; }
    return yaw;
}
// AngleVectors (q_math.c:1291-1321 MD) mit Nick und Rollen 0: der Winkel in
// double gerechnet, dann sinf/cosf. ucmd = floor(Dot * 127) haengt an jeder
// Rundung (bei Gier 90 ist cosf nicht 0, sondern -4,4e-8).
void qAchsen(float gier, NavVec& vorn, NavVec& rechts) {
    const auto winkel = static_cast<float>(static_cast<double>(gier) * (3.14159265358979323846 * 2 / 360));
    const float sy = std::sin(winkel);
    const float cy = std::cos(winkel);
    vorn = {cy, sy, -0.0F};
    rechts = {sy, -cy, -0.0F};
}
// AngleNormalize360 / AngleNormalize180 / AngleDelta (q_math.c)
float winkel360(float a) {
    return (360.0F / 65536.0F) * static_cast<float>(static_cast<int>(a * (65536.0F / 360.0F)) & 65535);
}
float winkelDelta(float a1, float a2) {
    float a = std::fmod(a1 - a2, 360.0F);
    if (a > 180.0F) {
        a -= 360.0F;
    } else if (a < -180.0F) {
        a += 360.0F;
    }
    return a;
}
// CVec3::Reposition (CVec.cpp:1129): erst um z drehen, dann verschieben.
NavVec umsetzen(const NavVec& v, const NavVec& verschiebung, float grad) {
    NavVec r = v;
    if (grad != 0.0F) {
        const float w = grad / kGrad;
        r[0] = v[0] * std::cos(w) - v[1] * std::sin(w);
        r[1] = v[0] * std::sin(w) + v[1] * std::cos(w);
    }
    return plus(r, verschiebung);
}
bool groesserAlle(const NavVec& a, const NavVec& b) { return a[0] > b[0] && a[1] > b[1] && a[2] > b[2]; }
bool kleinerAlle(const NavVec& a, const NavVec& b) { return a[0] < b[0] && a[1] < b[1] && a[2] < b[2]; }

std::string klein(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}
int ganz(const MapEntity& e, const char* key, int vorgabe = 0) {
    const std::string* v = e.find(key);
    return v != nullptr ? std::atoi(v->c_str()) : vorgabe;
}
float zahl(const MapEntity& e, const char* key, float vorgabe = 0.0F) {
    const std::string* v = e.find(key);
    return v != nullptr ? static_cast<float>(std::atof(v->c_str())) : vorgabe;
}
std::string text(const MapEntity& e, const char* key) {
    const std::string* v = e.find(key);
    return v != nullptr ? *v : std::string();
}

// ratl::vector_vs::sort (ratl/vector_vs.h:332): ein Heapsort - NICHT stabil.
// Gleiche Kosten kommen in genau der Reihenfolge heraus wie in der Engine.
template <class T, class Kleiner>
void heapSortieren(std::vector<T>& a, Kleiner kleiner) {
    const int n = static_cast<int>(a.size());
    const auto eltern = [](int i) { return (i - 1) / 2; };
    for (int heap = 1; heap < n; ++heap) {
        int pos = heap;
        int cmp = eltern(pos);
        while (kleiner(a[static_cast<std::size_t>(cmp)], a[static_cast<std::size_t>(pos)])) {
            std::swap(a[static_cast<std::size_t>(cmp)], a[static_cast<std::size_t>(pos)]);
            pos = cmp;
            cmp = eltern(pos);
        }
    }
    const auto groesstesKind = [&](int i, int groesse) {
        const int l = 2 * i + 1;
        const int r = 2 * i + 2;
        if (l < groesse) {
            if (r < groesse) {
                return kleiner(a[static_cast<std::size_t>(r)], a[static_cast<std::size_t>(l)]) ? l : r;
            }
            return l;
        }
        return i;
    };
    for (int heap = n - 1; heap > 0; --heap) {
        std::swap(a[0], a[static_cast<std::size_t>(heap)]);
        int pos = 0;
        int cmp = groesstesKind(pos, heap);
        while (kleiner(a[static_cast<std::size_t>(pos)], a[static_cast<std::size_t>(cmp)])) {
            std::swap(a[static_cast<std::size_t>(cmp)], a[static_cast<std::size_t>(pos)]);
            pos = cmp;
            cmp = groesstesKind(pos, heap);
        }
    }
}

// --- Spuren ------------------------------------------------------------------
NavSpur frei(const NavVec& end) {
    NavSpur s;
    s.endpos = end;
    return s;
}
NavSpur spurDurch(const NavSpurFn& f, const NavVec& a, const NavVec& mins, const NavVec& maxs, const NavVec& b,
                  int ign, std::uint32_t maske) {
    return f ? f(a, mins, maxs, b, ign, maske) : frei(b);
}
bool durch(const NavSpur& s) { return !s.allsolid && !s.startsolid && s.fraction == 1.0F; }
// ViewTrace / ViewNavTrace (g_navigator.cpp:819-851): ein Strahl.
bool sichtFrei(const NavSpurFn& f, const NavVec& a, const NavVec& b, bool botclip, NavSpur* aus = nullptr) {
    const std::uint32_t c = kNavSolid | kNavTerrain | kNavMonsterClip | (botclip ? kNavBotClip : 0U);
    const NavSpur s = spurDurch(f, a, {0, 0, 0}, {0, 0, 0}, b, kNavKeineEntity, c);
    if (aus != nullptr) { *aus = s; }
    return durch(s);
}
// MoveTrace (g_navigator.cpp:853-909)
bool gehFrei(const NavSpurFn& f, const NavVec& a, const NavVec& b, const NavVec& mins, const NavVec& maxs, int ign,
             bool donotenter, bool nochmal, bool ohneKoerper, NavSpur* aus = nullptr) {
    std::uint32_t c = kNavMaskNpcSolid;
    if (donotenter) { c |= kNavBotClip; }
    if (ohneKoerper) { c &= ~kNavBody; }
    NavSpur s = spurDurch(f, a, mins, maxs, b, ign, c);
    if (aus != nullptr) { *aus = s; }
    if (durch(s)) { return true; }
    if (donotenter && nochmal && (s.allsolid || s.startsolid)) {
        c &= ~kNavBotClip;
        s = spurDurch(f, a, mins, maxs, b, ign, c);
        if (aus != nullptr) { *aus = s; }
        if (durch(s)) { return true; }
    }
    return false;
}

}  // namespace

// =============================================================================
// Das Netz
// =============================================================================

int NavNetz::kanteZwischen(int a, int b) const {
    // ragl::graph_vs::get_edge_across (graph_vs.h:594)
    if (a <= 0 || b <= 0 || a >= static_cast<int>(links.size())) { return 0; }
    for (const Nachbar& n : links[static_cast<std::size_t>(a)]) {
        if (n.knoten == b) { return n.kante != 0 ? n.kante : -1; }
    }
    return 0;
}

int NavNetz::zahlKanten() const {
    // Nach dem Bau gezaehlt (baueNavNetz) - NAV::GetNearestNode fragt es in
    // jedem Denkbild ("if (mGraph.size_edges() > 0)").
    if (kantenZahl >= 0) { return kantenZahl; }
    int n = 0;
    for (std::size_t i = 1; i < kanteBenutzt.size(); ++i) {
        if (kanteBenutzt[i]) { ++n; }
    }
    return n;
}

namespace {
// ratl::grid2_vs (grid_vs.h:61 ff.)
void gitterKappen(const NavNetz& n, float& x, float& y) {
    if (x < n.zMin[0]) { x = n.zMin[0]; }
    if (x > n.zMax[0] - 1.0F) { x = n.zMax[0] - 1.0F; }
    if (y < n.zMin[1]) { y = n.zMin[1]; }
    if (y > n.zMax[1] - 1.0F) { y = n.zMax[1] - 1.0F; }
}
int zellIndex(const NavNetz& n, float x, float y) {
    if (n.zMass[0] == 0.0F || n.zMass[1] == 0.0F || n.zellen.empty()) { return -1; }
    gitterKappen(n, x, y);
    const int xi = static_cast<int>((x - n.zMin[0]) / n.zMass[0]);
    const int yi = static_cast<int>((y - n.zMin[1]) / n.zMass[1]);
    if (xi < 0 || yi < 0 || xi >= kNumCells || yi >= kNumCells) { return -1; }
    return xi + yi * kNumCells;
}
void gitterErweitern(NavNetz& n, float x, float y) {
    const float p[2] = {x, y};
    for (int i = 0; i < 2; ++i) {
        if (p[i] < n.zMin[i] || n.zMin[i] == 12345.0F) { n.zMin[i] = p[i]; }
        if (p[i] > n.zMax[i] || n.zMax[i] == 12345.0F) { n.zMax[i] = p[i]; }
    }
    n.zMass[0] = (n.zMax[0] - n.zMin[0]) / static_cast<float>(kNumCells);
    n.zMass[1] = (n.zMax[1] - n.zMin[1]) / static_cast<float>(kNumCells);
}
}  // namespace

const NavNetz::Zelle* NavNetz::zelleBei(float x, float y) const {
    const int i = zellIndex(*this, x, y);
    return i < 0 ? nullptr : &zellen[static_cast<std::size_t>(i)];
}

int NavNetz::knotenNamens(const std::string& name) const {
    for (std::size_t i = 1; i < knoten.size(); ++i) {
        if (!name.empty() && klein(knoten[i].name) == klein(name)) { return static_cast<int>(i); }
    }
    return 0;
}

namespace {

// --- Kanten und Nachbarn (ragl/graph_vs.h:649-850) ----------------------------
int verbinden(NavNetz& n, const NavKante& k, int a, int b) {
    // connect_node (graph_vs.h:696)
    if (a == b || a <= 0 || b <= 0) { return 0; }
    for (const NavNetz::Nachbar& x : n.links[static_cast<std::size_t>(a)]) {
        if (x.knoten == b) { return x.kante; }
    }
    for (const NavNetz::Nachbar& x : n.links[static_cast<std::size_t>(b)]) {
        if (x.knoten == a) { return x.kante; }
    }
    if (static_cast<int>(n.links[static_cast<std::size_t>(a)].size()) >= kEdgesPerNode ||
        static_cast<int>(n.links[static_cast<std::size_t>(b)].size()) >= kEdgesPerNode) {
        return 0;   // "adjacency list full"
    }
    if (static_cast<int>(n.kanten.size()) >= kNumEdges) { return 0; }   // "global edge pool full"
    const int e = static_cast<int>(n.kanten.size());
    n.kanten.push_back(k);
    n.kanteBenutzt.push_back(true);
    n.links[static_cast<std::size_t>(a)].push_back({static_cast<short>(e), static_cast<short>(b)});
    n.links[static_cast<std::size_t>(b)].push_back({static_cast<short>(e), static_cast<short>(a)});
    return e;
}
void kanteStreichen(NavNetz& n, int a, int b) {
    // remove_edge (graph_vs.h:808): erase_swap in beiden Listen
    for (int seite = 0; seite < 2; ++seite) {
        const int von = seite == 0 ? a : b;
        const int zu = seite == 0 ? b : a;
        auto& l = n.links[static_cast<std::size_t>(von)];
        for (std::size_t i = 0; i < l.size(); ++i) {
            if (l[i].knoten == zu) {
                if (l[i].kante != 0 && n.kanteBenutzt[static_cast<std::size_t>(l[i].kante)]) {
                    n.kanteBenutzt[static_cast<std::size_t>(l[i].kante)] = false;
                }
                if (i != l.size() - 1) { std::swap(l[i], l.back()); }
                l.pop_back();
                break;
            }
        }
    }
}
// CGraphUser::setup_edge (g_navigator.cpp:690)
NavKante neueKante(const NavNetz& n, int a, int b) {
    NavKante k;
    k.a = a;
    k.b = b;
    k.laenge = abstand(n.knoten[static_cast<std::size_t>(a)].punkt, n.knoten[static_cast<std::size_t>(b)].punkt);
    k.flags = NavKante::Gueltig;
    return k;
}

// --- Die Zellen fuellen (ragl/graph_vs.h:297-470) ------------------------------
struct SortEintrag {
    float kosten = 0.0F;
    short nummer = 0;
};
void zellenFuellen(NavNetz& n, bool kanten) {
    // I. jede Zelle mit dem, was in ihr liegt
    const std::size_t anzahl = kanten ? n.kanten.size() : n.knoten.size();
    for (std::size_t i = 1; i < anzahl; ++i) {
        if (kanten && !n.kanteBenutzt[i]) { continue; }
        NavVec mitte{};
        if (kanten) {
            const NavKante& k = n.kanten[i];
            mitte = mal(plus(n.knoten[static_cast<std::size_t>(k.a)].punkt, n.knoten[static_cast<std::size_t>(k.b)].punkt),
                        0.5F);
        } else {
            mitte = n.knoten[i].punkt;
        }
        const int z = zellIndex(n, mitte[0], mitte[1]);
        if (z < 0) { continue; }
        auto& liste = kanten ? n.zellen[static_cast<std::size_t>(z)].kanten : n.zellen[static_cast<std::size_t>(z)].knoten;
        liste.push_back(static_cast<short>(i));
        if (static_cast<int>(liste.size()) >= kNodesPerCell) { break; }   // "full" beendet die Schleife
    }
    // scale_by_largest_axis (grid_vs.h): range / groessere Zellweite
    float range = kCellRange;
    range /= (n.zMass[0] > n.zMass[1]) ? n.zMass[0] : n.zMass[1];
    const int iRange = static_cast<int>(range) + 1;
    std::vector<std::vector<short>> neu(static_cast<std::size_t>(kNumCells * kNumCells));
    std::vector<SortEintrag> sort;
    for (int x = 0; x < kNumCells; ++x) {
        for (int y = 0; y < kNumCells; ++y) {
            sort.clear();
            const float cx = static_cast<float>(x) * n.zMass[0] + n.zMin[0] + n.zMass[0] * 0.5F;
            const float cy = static_cast<float>(y) * n.zMass[1] + n.zMin[1] + n.zMass[1] * 0.5F;
            // riterator: Zeilen y von unten, darin x (grid_vs.h:420 ff.)
            const int x0 = std::max(0, x - iRange);
            const int x1 = std::min(kNumCells - 1, x + iRange);
            const int y0 = std::max(0, y - iRange);
            const int y1 = std::min(kNumCells - 1, y + iRange);
            for (int yy = y0; yy <= y1; ++yy) {
                for (int xx = x0; xx <= x1; ++xx) {
                    const NavNetz::Zelle& c = n.zellen[static_cast<std::size_t>(xx + yy * kNumCells)];
                    const auto& liste = kanten ? c.kanten : c.knoten;
                    for (std::size_t i = 0; i < liste.size() && static_cast<int>(sort.size()) < kNodesPerCell * 25; ++i) {
                        NavVec p{};
                        if (kanten) {
                            const NavKante& k = n.kanten[static_cast<std::size_t>(liste[i])];
                            p = mal(plus(n.knoten[static_cast<std::size_t>(k.a)].punkt,
                                         n.knoten[static_cast<std::size_t>(k.b)].punkt),
                                    0.5F);
                        } else {
                            p = n.knoten[static_cast<std::size_t>(liste[i])].punkt;
                        }
                        const float dx = cx - p[0];
                        const float dy = cy - p[1];
                        sort.push_back({dx * dx + dy * dy, liste[i]});
                    }
                }
            }
            heapSortieren(sort, [](const SortEintrag& a, const SortEintrag& b) { return a.kosten < b.kosten; });
            auto& ziel = neu[static_cast<std::size_t>(x + y * kNumCells)];
            for (std::size_t i = 0; i < sort.size() && static_cast<int>(i) < kNodesPerCell; ++i) {
                ziel.push_back(sort[i].nummer);
            }
        }
    }
    for (std::size_t i = 0; i < neu.size(); ++i) {
        (kanten ? n.zellen[i].kanten : n.zellen[i].knoten) = std::move(neu[i]);
    }
}

// --- is_valid / can_be_invalid / cost (g_navigator.cpp:531-688) ---------------
struct Akteur {
    bool da = false;          // mActor gesetzt
    int groesse = 1;          // NAV::ClassifyEntSize (1 MEDIUM, 2 LARGE)
    // rc601 (bewegung, teil 3): die Mover zur Zeit des Denkbilds (is_valid
    // liest moverState und contents zur Laufzeit) und ein Merker, ob eine
    // Tuer-/Wandkante gefragt wurde (fuer den Zwischenspeicher der Plaene).
    const NavMoverPlan* mover = nullptr;
    double t = 0.0;
    bool* gefragt = nullptr;
    bool springen = false;    // rc605: SCF_NAV_CAN_JUMP (LaufWerte::kannSpringen)
};
bool kanteGueltig(const NavKante& k, const Akteur& akt, int endpunkt) {
    if (akt.da && k.hat(NavKante::Fliegen)) { return false; }    // ohne SCF_NAV_CAN_FLY
    // rc605: ohne SCF_NAV_CAN_JUMP ist eine Sprungkante ungueltig
    // (is_valid, g_navigator.cpp:551-556 MD).
    if (akt.da && k.hat(NavKante::Springen) && !akt.springen) { return false; }
    if (akt.da && k.groesse() < akt.groesse && endpunkt != -1) { return false; }
    if (k.entity != kNavKeineEntity) {
        if (k.hat(NavKante::TuerSperrt) || k.hat(NavKante::WandSperrt)) {
            // rc601 (bewegung, teil 3): is_valid zur Laufzeit (g_navigator.cpp:
            // 584-635 MD) mit dem Stand des Movers zu diesem Denkbild.
            if (akt.gefragt != nullptr) { *akt.gefragt = true; }
            const NavMoverPlan::Stand* s = akt.mover != nullptr ? akt.mover->standVon(k.entity, akt.t) : nullptr;
            if (k.hat(NavKante::TuerSperrt)) {
                // "const bool Closed = StartOpen ? ent->moverState == MOVER_POS2
                // : ent->moverState == MOVER_POS1;" - ohne Plan wie beim
                // Spawnen (InitMover: MOVER_POS1).
                const int zustand = s != nullptr ? s->zustand : 0;
                const bool zu = k.tuerStartOffen ? zustand == 1 : zustand == 0;
                if (!zu) { return true; }
                // Besitzer inaktiv/nur fuer den Spieler/USE_BUTTON (beim Bau
                // entschieden), die Tuer selbst als Besitzer verriegelt
                // (MOVER_LOCKED, zur Zeit), MOVER_GOODIE: NPCs haben keinen
                // Schluessel (INV_GoodieKeyCheck) - nur mit Akteur.
                const bool verriegelt = s != nullptr ? s->verriegelt : k.verriegeltAnfang;
                if (k.gesperrt || (k.besitzerIstTuer && verriegelt)) { return false; }
                if (akt.da && k.goodie) { return false; }
                return true;
            }
            // "If This Is A Wall, Check If It Has Contents Now"
            const bool fest = s != nullptr ? s->fest : k.gesperrt;
            return !fest;
        }
    }
    return k.hat(NavKante::Gueltig);
}
float kantenKosten(const NavNetz& n, const NavKante& k, int b) {
    // cost(Edge, B): ohne Gefahr (keine Alarme in Zwischensequenzen)
    if (n.knoten[static_cast<std::size_t>(b)].typ == NavKnoten::Wegpunkt) { return k.laenge; }
    return k.laenge + kBiasNonWaypoint;
}

// --- Regionen (ragl/graph_region.h) --------------------------------------------
void regionZuweisen(NavNetz& n, int knoten) {
    // assign() rekursiv ueber alle Knoten in Nummernfolge - hier mit Stapel,
    // in derselben Reihenfolge (Tiefe zuerst, je Ebene aufsteigend).
    std::vector<std::pair<int, int>> stapel;   // (Knoten, naechster zu pruefender Index)
    n.region[static_cast<std::size_t>(knoten)] = n.regionZahl;
    stapel.emplace_back(knoten, 0);
    while (!stapel.empty()) {
        auto& [k, i] = stapel.back();
        bool weiter = false;
        for (; i < kNumNodes; ++i) {
            if (i >= static_cast<int>(n.region.size())) { break; }
            if (n.region[static_cast<std::size_t>(i)] != -1) { continue; }
            const int e = n.kanteZwischen(k, i);
            if (e != 0 && !(e > 0 && n.kanten[static_cast<std::size_t>(e)].hat(NavKante::KannUngueltig))) {
                n.region[static_cast<std::size_t>(i)] = n.regionZahl;
                const int naechster = i;
                ++i;
                stapel.emplace_back(naechster, 0);
                weiter = true;
                break;
            }
        }
        if (!weiter) { stapel.pop_back(); }
    }
}
bool regionKanteGueltig(const NavNetz& n, int von, int ziel, const Akteur& akt, std::vector<bool>& zu) {
    zu[static_cast<std::size_t>(von)] = true;
    if (von == ziel) { return true; }
    for (int nr = 0; nr < n.regionZahl; ++nr) {
        const short e = n.regionLinks[static_cast<std::size_t>(von * kNumRegions + nr)];
        if (e == -1 || zu[static_cast<std::size_t>(nr)]) { continue; }
        if (von <= n.reserviert) {
            if (regionKanteGueltig(n, nr, ziel, akt, zu)) { return true; }
        } else if (e >= 0) {
            for (const short kante : n.regionKanten[static_cast<std::size_t>(e)]) {
                if (kanteGueltig(n.kanten[static_cast<std::size_t>(kante)], akt, nr == ziel ? -1 : 0)) {
                    if (regionKanteGueltig(n, nr, ziel, akt, zu)) { return true; }
                    break;
                }
            }
        }
    }
    return false;
}
bool gleicheRegionKante(const NavNetz& n, int a, int b, const Akteur& akt) {
    // has_valid_edge (graph_region.h:111)
    const int ra = n.region[static_cast<std::size_t>(a)];
    const int rb = n.region[static_cast<std::size_t>(b)];
    if (ra == rb) { return true; }
    if (ra < 0 || rb < 0) { return false; }
    // rc601 (bewegung, Durchsicht 2): das Ergebnis haengt nur am Netz, den
    // beiden Regionen und dem Akteur (ohne / Groesse) - gemerkt in
    // NavNetz::regionGueltig. Dieselbe Rechnung beim ersten Mal.
    const int r = n.regionZahl;
    std::atomic<signed char>* merk = nullptr;
    // rc601 (bewegung, teil 3): die Regionsverbindungen sind die Kanten, die
    // ungueltig werden koennen (Tueren, Waende) - ihre Gueltigkeit haengt am
    // Stand der Mover. Gemerkt wird nur fuer den Stand beim Spawnen.
    if (akt.gefragt != nullptr) { *akt.gefragt = true; }
    const bool wieAnfang = akt.mover == nullptr || akt.mover->kantenUnveraendert(akt.t);
    if (wieAnfang && gSchnellwege.load(std::memory_order_relaxed) && n.regionGueltig && ra < r && rb < r) {
        // rc605: mit SCF_NAV_CAN_JUMP gelten Sprungkanten (is_valid) - eigene
        // Eintraege 3/4.
        const int art = akt.da ? std::clamp(akt.groesse, 1, 2) + (akt.springen ? 2 : 0) : 0;
        const std::size_t i = (static_cast<std::size_t>(art) * static_cast<std::size_t>(r) + static_cast<std::size_t>(ra)) *
                                  static_cast<std::size_t>(r) +
                              static_cast<std::size_t>(rb);
        if (i < n.regionGueltig->size()) {
            merk = &(*n.regionGueltig)[i];
            const signed char v = merk->load(std::memory_order_relaxed);
            if (v != 0) { return v == 2; }
        }
    }
    std::vector<bool> zu(static_cast<std::size_t>(kNumRegions), false);
    const bool ja = regionKanteGueltig(n, ra, rb, akt, zu);
    if (merk != nullptr) { merk->store(static_cast<signed char>(ja ? 2 : 1), std::memory_order_relaxed); }
    return ja;
}

}  // namespace

// =============================================================================
// baueNavNetz
// =============================================================================
namespace {
std::array<std::uint32_t, 4> md4(const std::string& daten);
std::shared_ptr<NavNetzJk2> baueNavNetzJk2(const std::vector<MapEntity>& ents, const NavBauHilfe& h);

// rc609 W1: was baueNavNetz beim Spawnen der Knoten und beim Pruefen der
// Kanten tut, als eigene Teile. Die Simulation (baueNavNetz, baueNavNetzJk2)
// und der Editor (NavKantenPruefer) benutzen genau diese.
//
// rc601 (bewegung, teil 3): die Brush-Entities so, wie die Engine sie zur
// Zeit jeder Spur hat. Beim Spawnen eines Wegpunkts (SP_waypoint ->
// G_CheckInSolid, waypoint_getRadius, NAV::SpawnedPoint; g_nav.cpp:162-195
// MD) gibt es nur die Entities VOR ihm (G_SpawnEntitiesFromString spawnt in
// Kartenfolge); eine Tuer mit START_OPEN steht dann auf pos1 (InitMover,
// g_mover.cpp:1171-1172 MD), func_wall/func_usable mit START_OFF haben
// keine contents. Den Stand beim Netzbau (PHASE 0) hat h.spur.
struct NavSpawnSicht {
    NavSpawnSicht(const std::vector<MapEntity>& ents, const NavBauHilfe& hilfe);
    [[nodiscard]] NavSpurFn spawnSpur(int ich) const;
    // G_CheckInSolid (g_utils.cpp:1641-1674): Kasten ab dem Ursprung um
    // mins[2] hinab (mins[2] dabei 0); mit fix auf das Ende gesetzt und noch
    // einmal ohne fix.
    [[nodiscard]] bool imFesten(NavVec& ort, const NavVec& mins, const NavVec& maxs, bool fix, int ich,
                                std::uint32_t maske) const;
    const NavBauHilfe& h;
    bool mitSpur = false;
    bool zeitgenau = false;
    std::vector<int> pinselEnts;
    NavVersetzt startOffen;
    std::vector<int> startAus;
};

NavSpawnSicht::NavSpawnSicht(const std::vector<MapEntity>& ents, const NavBauHilfe& hilfe)
    : h(hilfe), mitSpur(static_cast<bool>(hilfe.spur)) {
    zeitgenau = mitSpur && static_cast<bool>(h.spurVersetzt) && static_cast<bool>(h.tuerStellungen);
    if (!zeitgenau) { return; }
    for (std::size_t i = 0; i < ents.size(); ++i) {
        const std::string mdl = text(ents[i], "model");
        if (mdl.size() < 2 || mdl[0] != '*') { continue; }
        pinselEnts.push_back(static_cast<int>(i));
        const std::string kl = klein(ents[i].classname);
        const int sf = ganz(ents[i], "spawnflags");
        if ((sf & 1) == 0) { continue; }
        NavVec p1{};
        NavVec p2{};
        if (kl == "func_door" && h.tuerStellungen(static_cast<int>(i), p1, p2)) {
            startOffen.push_back(NavVersetztEintrag{static_cast<int>(i), p1, true});
        } else if (kl == "func_wall" || kl == "func_usable") {
            startAus.push_back(static_cast<int>(i));
        }
    }
}

NavSpurFn NavSpawnSicht::spawnSpur(int ich) const {
    if (!zeitgenau) { return h.spur; }
    NavVersetzt v;
    for (const int b : pinselEnts) {
        if (b > ich) { v.push_back(NavVersetztEintrag{b, {}, false}); }   // noch nicht gespawnt
    }
    for (const NavVersetztEintrag& o : startOffen) {
        if (o.entity < ich) { v.push_back(o); }
    }
    for (const int w : startAus) {
        if (w < ich) { v.push_back(NavVersetztEintrag{w, {}, false}); }
    }
    return [hp = &h, v](const NavVec& a, const NavVec& mi, const NavVec& ma, const NavVec& b, int ign, std::uint32_t m) {
        return hp->spurVersetzt(a, mi, ma, b, ign, m, v);
    };
}

bool NavSpawnSicht::imFesten(NavVec& ort, const NavVec& mins, const NavVec& maxs, bool fix, int ich,
                             std::uint32_t maske) const {
    if (!mitSpur) { return false; }
    NavVec m0 = mins;
    m0[2] = 0.0F;
    NavVec ende = ort;
    ende[2] += mins[2];
    const NavSpurFn spur = spawnSpur(ich);   // rc601 (bewegung, teil 3)
    NavSpur s = spur(ort, m0, maxs, ende, ich, maske);
    if (s.allsolid || s.startsolid) { return true; }
    if (s.fraction < 1.0F) {
        if (fix) {
            ort = s.endpos;
            ort[2] -= mins[2];
            ende = ort;
            ende[2] += mins[2];
            s = spur(ort, m0, maxs, ende, ich, maske);
            return s.allsolid || s.startsolid || s.fraction < 1.0F;
        }
        return true;
    }
    return false;
}

// SP_waypoint, SP_waypoint_small, SP_waypoint_navgoal, SP_point_combat
// (g_nav.cpp:121-279, NPC_combat.cpp:3347) bis in NAV::SpawnedPoint: der Knoten
// der Entity i, false, wenn die Engine keinen anlegt (keine Klasse des Netzes,
// "in solid"). Einhaengen und NUM_NODES macht der Aufrufer.
bool navKnotenSpawnen(const MapEntity& e, const NavSpawnSicht& sicht, int idx, NavKnoten& aus) {
    // NAV::SpawnedPoint (g_navigator.cpp:2218)
    const auto gesetzt = [&](const NavVec& ort, float radius, int typ) {
        if (sicht.mitSpur) {
            NavVec stop = ort;
            stop[2] += 5.0F;
            if (!gehFrei(sicht.spawnSpur(idx), ort, stop, {-kScMediumRadius, -kScMediumRadius, 0.0F},
                         {kScMediumRadius, kScMediumRadius, kScMediumHeight}, kNavKeineEntity, true, false, false)) {
                return false;   // "ERROR: Nav(%d) in solid"
            }
        }
        NavKnoten k;
        k.punkt = ort;
        k.radius = radius;
        k.typ = typ;
        const int sf = ganz(e, "spawnflags");
        k.zumBoden = typ == NavKnoten::Wegpunkt && (sf & 2) != 0;
        k.keinAuto = (sf & 4) != 0;
        static const char* const kZiele[kNumTargets] = {"target", "target2", "target3", "target4", "targetJump"};
        for (int z = 0; z < kNumTargets; ++z) { k.ziele[static_cast<std::size_t>(z)] = text(e, kZiele[z]); }
        k.name = e.targetname;
        k.entity = idx;
        aus = std::move(k);
        return true;
    };
    const std::string k = klein(e.classname);
    if (e.origin.empty()) { return false; }
    NavVec ort{};
    {
        std::istringstream is(e.origin);
        is >> ort[0] >> ort[1] >> ort[2];
    }
    const int sf = ganz(e, "spawnflags");
    const int ich = idx;
    if (k == "waypoint") {
        // SP_waypoint (g_nav.cpp:169-200)
        NavVec mins{-kDefaultMaxs0, -kDefaultMaxs0, kDefaultMins2};
        NavVec maxs{kDefaultMaxs0, kDefaultMaxs0, kDefaultMaxs2};
        if ((sf & 2) != 0) { ort[2] += 128.0F; }
        if ((sf & 1) == 0 && sicht.imFesten(ort, mins, maxs, true, ich, kNavMaskDeadSolid)) {
            maxs[2] = kCrouchMaxs2;
            if (sicht.imFesten(ort, mins, maxs, true, ich, kNavMaskDeadSolid)) { return false; }   // "Waypoint in solid!"
        }
        // waypoint_getRadius (g_nav.cpp:139-151)
        float minDist = kMaxRadiusCheck + 1.0F;
        if (sicht.mitSpur) {
            const NavSpurFn spur = sicht.spawnSpur(ich);   // rc601 (bewegung, teil 3)
            const NavVec tmins{-kDefaultMaxs0, -kDefaultMaxs0, kDefaultMins2 + kStepSize};
            const NavVec tmaxs{kDefaultMaxs0, kDefaultMaxs0, kDefaultMaxs2};
            for (int y = 0; y < kYawIterations; ++y) {
                const float yaw = 360.0F / static_cast<float>(kYawIterations) * static_cast<float>(y);
                const float w = yaw / kGrad;
                const NavVec ziel{ort[0] + std::cos(w) * minDist, ort[1] + std::sin(w) * minDist, ort[2]};
                const NavSpur s = spur(ort, tmins, tmaxs, ziel, kNavKeineEntity,
                                         kNavSolid | kNavMonsterClip | kNavBotClip);
                const float d = minDist * s.fraction;
                if (d < minDist) { minDist = d; }
            }
        }
        return gesetzt(ort, minDist + kDefaultMaxs0, NavKnoten::Wegpunkt);
    } else if (k == "waypoint_small") {
        // SP_waypoint_small (g_nav.cpp:206-238)
        NavVec mins{-2.0F, -2.0F, kDefaultMins2};
        NavVec maxs{2.0F, 2.0F, kDefaultMaxs2};
        if ((sf & 1) == 0 && sicht.imFesten(ort, mins, maxs, true, ich, kNavMaskDeadSolid)) {
            maxs[2] = kCrouchMaxs2;
            if (sicht.imFesten(ort, mins, maxs, true, ich, kNavMaskDeadSolid)) { return false; }
        }
        return gesetzt(ort, 2.0F, NavKnoten::Wegpunkt);
    } else if (k == "waypoint_navgoal") {
        // SP_waypoint_navgoal (g_nav.cpp:253-279): der Knoten am
        // currentOrigin (ohne die +0.125, die nur s.origin und der TAG
        // bekommen), Radius ent->radius (Schluessel "radius", sonst 0).
        return gesetzt(ort, zahl(e, "radius"), NavKnoten::Ziel);
    } else if (k == "point_combat") {
        // SP_point_combat (NPC_combat.cpp:3347-3379): +0.125, mins/maxs 0
        ort[2] += 0.125F;
        return gesetzt(ort, zahl(e, "radius"), NavKnoten::Kampf);
    }
    return false;
}

// Drop To Floor And Mark Floating (g_navigator.cpp:1573-1595 MD, :1626 OpenJK): nur mit Spur.
void navKnotenAbsetzen(const NavBauHilfe& h, NavKnoten& at) {
    const NavVec dach = at.punkt;
    NavVec boden = at.punkt;
    if (at.zumBoden) { boden[2] -= kMaxEdgeFloorDist; }
    boden[2] -= kMaxEdgeFloorDist * 1.5F;
    NavSpur s;
    const bool amBoden = !sichtFrei(h.spur, dach, boden, false, &s);
    if (at.zumBoden) {
        at.punkt = s.endpos;
        at.punkt[2] += 5.0F;
    } else if (!amBoden && (at.typ == NavKnoten::Wegpunkt || at.typ == NavKnoten::Ziel)) {
        at.schwebend = true;
    }
}

// rc601 (bewegung, teil 3, B6): Ketten wie G_FindTeams (g_main.cpp:674-722
// MD): der erste mit einem "team" ist Meister, jeder spaetere mit demselben
// (strcmp) wird Sklave und vorn in die Kette gehaengt; sein targetname geht
// an den Meister ("make sure that targets only point at the master").
struct NavTeams {
    std::vector<int> meisterVon;
    std::vector<std::vector<int>> kette;
    std::vector<std::string> teamZiel;
};
NavTeams navTeams(const std::vector<MapEntity>& ents) {
    NavTeams tm;
    const KartenTeams kt = findeTeams(ents);   // F6b: dieselbe Zuordnung wie MoverSim und der Nachbau
    tm.meisterVon = kt.meister;
    tm.teamZiel = kt.zielname;
    tm.kette.assign(ents.size(), {});
    for (std::size_t i = 0; i < ents.size(); ++i) {
        if (tm.meisterVon[i] != static_cast<int>(i)) { continue; }
        tm.kette[i].push_back(static_cast<int>(i));
        for (std::size_t j = i + 1; j < ents.size(); ++j) {
            if (tm.meisterVon[j] == static_cast<int>(i)) { tm.kette[i].insert(tm.kette[i].begin() + 1, static_cast<int>(j)); }
        }
    }
    return tm;
}

// PHASE III: Kanten pruefen (TestEdge, g_navigator.cpp:1197-1466)
// `kante` traegt die Groesse (WE_SIZE_LARGE/MEDIUM) und bekommt die Flags.
bool navTestEdge(const std::vector<MapEntity>& ents, const NavBauHilfe& h, const NavTeams& tm, NavKante& kante,
                 const NavKnoten& a, const NavKnoten& b) {
    const bool gross = kante.groesse() == 2;
    const float radius = gross ? kScLargeRadius : kScMediumRadius;
    const float hoehe = gross ? kScLargeHeight : kScMediumHeight;
    const NavVec mins{-radius, -radius, 0.0F};
    const NavVec maxs{radius, radius, hoehe};
    if ((a.typ == NavKnoten::Wegpunkt && a.radius < radius) || (b.typ == NavKnoten::Wegpunkt && b.radius < radius)) {
        return false;   // "Size Too Big"
    }
    if (!h.spur) { return true; }
    NavSpur s;
    bool kannGehen = gehFrei(h.spur, a.punkt, b.punkt, mins, maxs, kNavKeineEntity, true, false, false, &s);
    int getroffen = s.entity;
    if (a.schwebend || b.schwebend) {
        kante.flags |= NavKante::Fliegen;
        if (!a.schwebend || !b.schwebend) { kante.flags |= NavKante::KannUngueltig; }
    }
    if (!kannGehen && !s.startsolid && getroffen >= 0 && getroffen < static_cast<int>(ents.size())) {
        const MapEntity& ent = ents[static_cast<std::size_t>(getroffen)];
        const std::string kl = klein(ent.classname);
        if (kl == "func_door") {
            kante.flags |= NavKante::TuerSperrt;
        } else if (kl == "func_wall" || kl == "func_static" || kl == "func_usable") {
            kante.flags |= NavKante::WandSperrt;
        } else if (kl == "func_glass" || kl == "func_breakable" || kl == "misc_model_breakable") {
            kante.flags |= NavKante::ZerbrechlichSperrt;
        } else {
            return kannGehen;   // "Unable To Ignore Ent, Going A Size Down"
        }
        int besitzEnt = getroffen;   // "ent" der Engine, nach einer Tuer der Meister
        if (kante.hat(NavKante::TuerSperrt)) {
            // rc601 (bewegung, teil 3, B6): wie g_navigator.cpp:1313-1352 MD -
            // den Meister der Kette suchen, die ganze Kette oeffnen ("door_is_
            // start_open ? slave->pos1 : slave->pos2"), MIT allen Entities
            // noch einmal spuren, dann die Kette "schliessen" (pos1 bzw.
            // pos2). Bis teil 3 wurde hier nur die getroffene Tuer
            // uebergangen - eine Kette aus zwei Fluegeln oder eine Tuer,
            // die auch offen im Weg steht, kam anders heraus.
            const int meister = tm.meisterVon[static_cast<std::size_t>(getroffen)] >= 0
                                    ? tm.meisterVon[static_cast<std::size_t>(getroffen)]
                                    : getroffen;
            const bool startOffen = (ganz(ents[static_cast<std::size_t>(meister)], "spawnflags") & 1) != 0;
            NavVersetzt offen;
            bool alle = static_cast<bool>(h.tuerStellungen) && static_cast<bool>(h.spurVersetzt);
            const std::vector<int> glieder =
                tm.kette[static_cast<std::size_t>(meister)].empty() ? std::vector<int>{meister}
                                                                  : tm.kette[static_cast<std::size_t>(meister)];
            for (const int glied : glieder) {
                NavVec p1{};
                NavVec p2{};
                if (!alle || !h.tuerStellungen(glied, p1, p2)) {
                    alle = false;
                    break;
                }
                offen.push_back(NavVersetztEintrag{glied, startOffen ? p1 : p2, true});
            }
            if (alle) {
                // MoveTrace(a.mPoint, b.mPoint, mins, maxs, 0, true, false)
                const NavSpurFn versetzt = [&h, &offen](const NavVec& s0, const NavVec& mi, const NavVec& ma,
                                                        const NavVec& e0, int ign, std::uint32_t m) {
                    return h.spurVersetzt(s0, mi, ma, e0, ign, m, offen);
                };
                // Danach "Close the door again" (pos2 bzw. pos1) - das
                // ist wieder der Stand von PHASE 0, mit dem `spur` spurt.
                kannGehen = gehFrei(versetzt, a.punkt, b.punkt, mins, maxs, kNavKeineEntity, true, false, false);
            } else {
                kannGehen = gehFrei(h.spur, a.punkt, b.punkt, mins, maxs, getroffen, true, false, false);
            }
            if (kannGehen) {
                getroffen = meister;   // "ent = master; ent_hit = master->s.number;"
                besitzEnt = meister;
            }
        } else if (kante.hat(NavKante::ZerbrechlichSperrt)) {
            kannGehen = true;
        } else {
            kannGehen = gehFrei(h.spur, a.punkt, b.punkt, mins, maxs, getroffen, true, false, false);
        }
        if (kannGehen) {
            kante.entity = getroffen;
            kante.flags |= NavKante::KannUngueltig;
            if (kante.hat(NavKante::TuerSperrt)) {
                // rc601 (bewegung, teil 3, B6): der Besitzer wie
                // g_navigator.cpp:1406-1444 MD. "ent" ist jetzt der Meister
                // mit dem targetname nach G_FindTeams.
                const MapEntity& tuer = ents[static_cast<std::size_t>(besitzEnt)];
                const std::string& tn = tm.teamZiel[static_cast<std::size_t>(besitzEnt)];
                const int tsf = ganz(tuer, "spawnflags");
                int besitzer = besitzEnt;      // "at.mOwnerNum = ent->s.number;"
                bool ausloeserTuer = false;    // trigger_door (G_FindDoorTrigger)
                const auto istAusloeser = [&](int j) {
                    const std::string kj = klein(ents[static_cast<std::size_t>(j)].classname);
                    return kj == "trigger_multiple" || kj == "trigger_once";
                };
                // G_Find(from, fieldofs, match): ab der Entity nach `from`,
                // Q_stricmp.
                const auto finde = [&](int ab, const char* feld) {
                    for (std::size_t j = static_cast<std::size_t>(ab + 1); j < ents.size(); ++j) {
                        if (klein(text(ents[j], feld)) == klein(tn)) { return static_cast<int>(j); }
                    }
                    return -1;
                };
                if (!tn.empty()) {
                    int o = finde(-1, "target");
                    if (o >= 0 && istAusloeser(o)) {
                        besitzer = o;
                    } else {
                        o = finde(o, "target2");   // G_Find(owner, FOFS(target2), ...) - nach dem ersten Fund
                        if (o >= 0 && istAusloeser(o)) { besitzer = o; }
                    }
                } else {
                    // G_FindDoorTrigger (g_mover.cpp:1373-1416 MD): der
                    // trigger_door des Meisters. Den spawnt SP_func_door
                    // (g_mover.cpp:1599-1611 MD) fuer einen verriegelten
                    // Meister oder einen ohne targetname/health/PLAYER_USE/
                    // FORCE_ACTIVATE.
                    const bool gesundheit = ganz(tuer, "health") != 0;
                    ausloeserTuer = (tsf & 16) != 0 || !(gesundheit || (tsf & 64) != 0 || (tsf & 2) != 0);
                }
                kante.besitzer = ausloeserTuer ? kNavKeineEntity : besitzer;
                kante.tuerStartOffen = (tsf & 1) != 0;
                // is_valid (g_navigator.cpp:596-622 MD) fuer eine
                // GESCHLOSSENE Tuer: der Teil, der sich nicht aendert.
                if (ausloeserTuer) {
                    // trigger_door: spawnflags und svFlags 0.
                    kante.gesperrt = false;
                } else if (besitzer == besitzEnt) {
                    // SVF_INACTIVE (InitMover: MOVER_INACTIVE 128),
                    // MOVER_PLAYER_USE 64, MOVER_FORCE_ACTIVATE 2; MOVER_LOCKED
                    // 16 zur Zeit (verriegelt), MOVER_GOODIE 32 nur mit Akteur.
                    kante.gesperrt = (tsf & (128 | 64 | 2)) != 0;
                    kante.besitzerIstTuer = true;
                    kante.verriegeltAnfang = (tsf & 16) != 0;
                    kante.goodie = (tsf & 32) != 0;
                } else {
                    // trigger_multiple/_once: SVF_INACTIVE (InitTrigger,
                    // g_trigger.cpp:50-53 MD: spawnflags 128), PLAYERONLY 1,
                    // USE_BUTTON 4; MOVER_GOODIE 32.
                    const int osf = ganz(ents[static_cast<std::size_t>(besitzer)], "spawnflags");
                    kante.gesperrt = (osf & (128 | 1 | 4)) != 0;
                    kante.goodie = (osf & 32) != 0;
                }
            } else if (kante.hat(NavKante::ZerbrechlichSperrt)) {
                kante.flags &= ~NavKante::Gueltig;   // "not valid until broken"
            } else {
                // Wand: gueltig, solange sie nicht fest ist
                // (!(ent->contents & CONTENTS_SOLID)): func_wall und
                // func_usable mit START_OFF sind es nicht.
                const bool aus = (kl == "func_wall" || kl == "func_usable") && (ganz(ent, "spawnflags") & 1) != 0;
                kante.gesperrt = !aus;
            }
        }
    }
    return kannGehen;
}

// Die Schleife um TestEdge (g_navigator.cpp:1843-1862 MD, :1914-1923 OpenJK):
// erst gross, dann eine Groesse kleiner. Sprungkanten prueft das Spiel nicht
// (WE_JUMPING, :1819-1825 MD) - das entscheidet der Aufrufer.
bool navTestEdgeGroessen(const std::vector<MapEntity>& ents, const NavBauHilfe& h, const NavTeams& tm, NavKante& kante,
                         const NavKnoten& a, const NavKnoten& b) {
    kante.flags |= NavKante::GroesseGross;
    bool kann = navTestEdge(ents, h, tm, kante, a, b);
    if (!kann) {
        kante.flags &= ~NavKante::GroesseGross;
        kante.flags |= NavKante::GroesseMittel;
        kann = navTestEdge(ents, h, tm, kante, a, b);
    }
    return kann;
}
}  // namespace

std::shared_ptr<NavNetz> baueNavNetz(const std::vector<MapEntity>& ents, const NavBauHilfe& h) {
    auto netz = std::make_shared<NavNetz>();
    NavNetz& n = *netz;
    // rc604 fix604 (JK2 Stufe 3): mit den Regeln von Jedi Outcast auch dessen Netz.
    if (gJk2Nav.load(std::memory_order_relaxed)) { n.jk2 = baueNavNetzJk2(ents, h); }
    n.knoten.resize(1);
    n.kanten.resize(1);
    n.kanteBenutzt.assign(1, false);
    n.links.resize(1);
    n.zellen.assign(static_cast<std::size_t>(kNumCells * kNumCells), {});
    const bool mitSpur = static_cast<bool>(h.spur);
    const NavSpawnSicht sicht(ents, h);

    for (std::size_t i = 0; i < ents.size(); ++i) {
        // "Max Nav points reached" (g_navigator.cpp:2220 MD: size_nodes() >=
        // NUM_NODES). rc602 kartenpruefung: size_nodes() ist mNodes.size()-1
        // (graph_vs.h:572), und der Pool fasst NUM_NODES Plaetze EINSCHLIESSLICH
        // des Platzhalters [0] (pool_vs<TNODE, MAXNODES>, graph_vs.h:211/540) -
        // er ist schon bei 1023 echten Punkten voll; der 1024. liefe im Spiel
        // in ein volles mNodes.alloc() (assert). Vorher nahm behaved 1024 echte
        // Knoten und schrieb hinter n.region (NUM_NODES Plaetze) - Absturz beim
        // Wechsel auf duel_jt_outside (1100 Wegpunkte).
        if (static_cast<int>(n.knoten.size()) >= kNumNodes) { break; }
        NavKnoten k;
        if (!navKnotenSpawnen(ents[i], sicht, static_cast<int>(i), k)) { continue; }
        gitterErweitern(n, k.punkt[0], k.punkt[1]);
        n.knoten.push_back(std::move(k));
        n.links.emplace_back();
    }

    // --- NAV::LoadFromEntitiesAndSaveToFile (g_navigator.cpp:1469) ------------
    const int zahlKnoten = static_cast<int>(n.knoten.size()) - 1;
    n.region.assign(static_cast<std::size_t>(kNumNodes), -1);
    if (zahlKnoten <= 3) {
        n.kantenZahl = 0;
        return netz;   // "if (mGraph.size_nodes() <= 3) return true;" - kein Netz
    }
    // PHASE 0 (Tueren mit START_OPEN zu, Waende an, g_navigator.cpp:1482-1533
    // MD): so spurt h.spur (rc601 bewegung, teil 3 - vorher die Entities an
    // ihrem Platz beim Laden; START_OFF-Waende fehlten den Kanten ganz).
    zellenFuellen(n, false);

    // Drop To Floor And Mark Floating
    if (mitSpur) {
        for (std::size_t i = 1; i < n.knoten.size(); ++i) { navKnotenAbsetzen(h, n.knoten[i]); }
    }

    std::map<std::string, std::vector<int>> namen;   // TNameToNodeMap (hstring: mit Gross/klein)
    for (std::size_t i = 1; i < n.knoten.size(); ++i) {
        if (!n.knoten[i].name.empty()) { namen[n.knoten[i].name].push_back(static_cast<int>(i)); }
    }
    for (std::size_t ai = 1; ai < n.knoten.size(); ++ai) {
        const int at = static_cast<int>(ai);
        // Connect To Hand Designed Targets
        for (int z = 0; z < kNumTargets; ++z) {
            const std::string ziel = n.knoten[ai].ziele[static_cast<std::size_t>(z)];
            if (ziel.empty()) { continue; }
            n.knoten[ai].ziele[static_cast<std::size_t>(z)].clear();
            const auto it = namen.find(ziel);
            if (it == namen.end()) { continue; }   // "nav unable to locate target"
            for (const int tgt : it->second) {
                if (at == tgt) { continue; }
                const int e = n.kanteZwischen(at, tgt);
                if (e != 0) {
                    if (e > 0) {
                        if (z == kNumTargets - 1) { n.kanten[static_cast<std::size_t>(e)].flags |= NavKante::Springen; }
                        n.kanten[static_cast<std::size_t>(e)].flags |= NavKante::VomDesigner;
                    }
                    continue;
                }
                NavKante k = neueKante(n, at, tgt);
                k.flags |= NavKante::VomDesigner;
                if (z == kNumTargets - 1) { k.flags |= NavKante::Springen; }
                verbinden(n, k, at, tgt);
            }
        }
        // Auto Connect: Kampf- und Zielpunkte zu den naechsten Wegpunkten
        const NavKnoten& atK = n.knoten[ai];
        if (atK.keinAuto || !(atK.typ == NavKnoten::Kampf || atK.typ == NavKnoten::Ziel)) { continue; }
        const NavNetz::Zelle* zelle = n.zelleBei(atK.punkt[0], atK.punkt[1]);
        if (zelle == nullptr) { continue; }
        struct Vergleich {   // ratl::ratl_compare
            float kosten = 0.0F;
            int nummer = 0;
        };
        std::array<Vergleich, kMinWayNeighbors> naechste{};
        int hoechste = 0;
        int nichtWp = 0;
        for (const short tgtS : zelle->knoten) {
            const int tgt = tgtS;
            if (tgt == at || n.kanteZwischen(at, tgt) != 0) { continue; }
            const NavKnoten& nk = n.knoten[static_cast<std::size_t>(tgt)];
            if (std::fabs(nk.punkt[2] - atK.punkt[2]) > kMaxEdgeFloorDist) { continue; }
            const float kosten = abstand(nk.punkt, atK.punkt);
            if (kosten > kMaxEdgeAutoLen) { continue; }
            if (nk.typ == NavKnoten::Kampf || nk.typ == NavKnoten::Ziel) {
                ++nichtWp;
                if (nichtWp > kMaxNonWpNeighbors) { continue; }
                if (kosten > kMaxEdgeAutoLen / 2.0F) { continue; }
            }
            if (naechste[static_cast<std::size_t>(hoechste)].nummer != 0 &&
                naechste[static_cast<std::size_t>(hoechste)].kosten < kosten) {
                continue;
            }
            if (h.pvs && !h.pvs(nk.punkt, atK.punkt)) { continue; }
            naechste[static_cast<std::size_t>(hoechste)].nummer = tgt;
            naechste[static_cast<std::size_t>(hoechste)].kosten = abstand(nk.punkt, atK.punkt);
            for (int i = 0; i < kMinWayNeighbors; ++i) {
                if (naechste[static_cast<std::size_t>(i)].nummer == 0) {
                    hoechste = i;
                    break;
                }
                if (naechste[static_cast<std::size_t>(i)].kosten > naechste[static_cast<std::size_t>(hoechste)].kosten) {
                    hoechste = i;
                }
            }
        }
        for (const Vergleich& v : naechste) {
            if (v.nummer != 0) { verbinden(n, neueKante(n, at, v.nummer), at, v.nummer); }
        }
    }

    // PHASE III: Kanten pruefen (TestEdge, g_navigator.cpp:1197-1466)
    const NavTeams teams = navTeams(ents);
    std::vector<int> streichen;
    for (std::size_t e = 1; e < n.kanten.size(); ++e) {
        if (!n.kanteBenutzt[e]) { continue; }
        NavKante& kante = n.kanten[e];
        if (kante.hat(NavKante::Springen)) {
            kante.flags |= NavKante::GroesseGross | NavKante::KannUngueltig | NavKante::VomDesigner;
            continue;
        }
        const bool kann = navTestEdgeGroessen(ents, h, teams, kante, n.knoten[static_cast<std::size_t>(kante.a)],
                                              n.knoten[static_cast<std::size_t>(kante.b)]);
        if (!kann) { streichen.push_back(static_cast<int>(e)); }
    }
    for (const int e : streichen) {
        const NavKante k = n.kanten[static_cast<std::size_t>(e)];
        kanteStreichen(n, k.a, k.b);
    }
    // Detect Point Islands
    for (std::size_t i = 1; i < n.knoten.size(); ++i) {
        if (n.links[i].empty()) { n.knoten[i].insel = true; }
    }
    // PHASE IV: Regionen (Insel-Region reserviert, dann find_regions)
    n.regionZahl = 0;
    n.reserviert = 0;
    ++n.reserviert;
    ++n.regionZahl;
    const int inselRegion = n.regionZahl;
    for (std::size_t i = 1; i < n.knoten.size(); ++i) {
        if (n.knoten[i].insel) { n.region[i] = inselRegion; }
    }
    for (std::size_t i = 1; i < n.knoten.size(); ++i) {
        if (n.region[i] == -1) {
            if (n.regionZahl >= kNumRegions - 1) { break; }   // "Too Many Regions!"
            ++n.regionZahl;
            regionZuweisen(n, static_cast<int>(i));
        }
    }
    ++n.regionZahl;   // "Size is actually 1 greater than the number of regions"
    n.regionLinks.assign(static_cast<std::size_t>(kNumRegions * kNumRegions), static_cast<short>(-1));
    // rc601 (bewegung, Durchsicht 2): find_region_edges laeuft ueber alle
    // Knotenpaare (a, b) und nimmt die mit einer Kante - hier ueber die
    // Nachbarn von a, aufsteigend nach b: dieselben Paare in derselben
    // Reihenfolge, ohne N*N Mal get_edge_across.
    std::vector<int> nachbarB;
    for (int a = 0; a < static_cast<int>(n.knoten.size()); ++a) {
        const int ra = n.region[static_cast<std::size_t>(a)];
        if (ra == -1) { continue; }
        nachbarB.clear();
        if (gSchnellwege.load(std::memory_order_relaxed)) {
            if (a < static_cast<int>(n.links.size())) {
                for (const NavNetz::Nachbar& x : n.links[static_cast<std::size_t>(a)]) { nachbarB.push_back(x.knoten); }
            }
            std::sort(nachbarB.begin(), nachbarB.end());
            nachbarB.erase(std::unique(nachbarB.begin(), nachbarB.end()), nachbarB.end());
        } else {
            for (int b = 0; b < static_cast<int>(n.knoten.size()); ++b) {
                if (n.kanteZwischen(a, b) != 0) { nachbarB.push_back(b); }
            }
        }
        for (const int b : nachbarB) {
            if (b < 0 || b >= static_cast<int>(n.knoten.size())) { continue; }
            const int rb = n.region[static_cast<std::size_t>(b)];
            const bool reserviert = ra <= n.reserviert || rb <= n.reserviert;
            if (rb == -1 || rb == ra || n.kanteZwischen(a, b) == 0) { continue; }
            short& link = n.regionLinks[static_cast<std::size_t>(ra * kNumRegions + rb)];
            if (link == -1) {
                if (reserviert) {
                    link = -2;
                    n.regionLinks[static_cast<std::size_t>(rb * kNumRegions + ra)] = -2;
                } else {
                    const auto nr = static_cast<short>(n.regionKanten.size());
                    n.regionKanten.push_back({static_cast<short>(n.kanteZwischen(a, b))});
                    link = nr;
                    n.regionLinks[static_cast<std::size_t>(rb * kNumRegions + ra)] = nr;
                }
            } else if (!reserviert && link >= 0) {
                n.regionKanten[static_cast<std::size_t>(link)].push_back(static_cast<short>(n.kanteZwischen(a, b)));
            }
        }
    }
    // PHASE V: die Kanten in die Zellen
    zellenFuellen(n, true);
    n.kantenZahl = n.zahlKanten();
    // rc601 (bewegung, Durchsicht 2): das Gedaechtnis fuer has_valid_edge.
    if (n.regionZahl > 0) {
        const auto r = static_cast<std::size_t>(n.regionZahl);
        n.regionGueltig = std::make_shared<std::vector<std::atomic<signed char>>>(5U * r * r);   // rc605: 5 Arten
    }
    return netz;
}

namespace {
// =============================================================================
// rc604 fix604 (JK2 Stufe 3): das Wegnetz von Jedi Outcast (CNavigator)
// =============================================================================
// Q_stricmp
bool sameNameJk2(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) { return false; }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) { return false; }
    }
    return true;
}

// G_EntIsUnlockedDoor (codeJK2/game/g_mover.cpp:1328-1390) mit dem Stand beim
// Spawnen: der Meister des Teams (G_FindTeams: der erste mit demselben
// "team"), mit targetname nur, wenn ein trigger_multiple ihn per target/
// target2 ausloest und G_TriggerActive ist (g_trigger.cpp:340-376: nicht
// INACTIVE 128, nicht PLAYERONLY 1); sonst nicht INACTIVE (128), ohne
// health, nicht PLAYER_USE (64), FORCE_ACTIVATE (2), LOCKED (16).
std::vector<signed char> jk2TuerFrei(const std::vector<MapEntity>& ents) {
    std::vector<signed char> frei(ents.size(), 0);
    for (std::size_t i = 0; i < ents.size(); ++i) {
        if (klein(ents[i].classname) != "func_door") { continue; }
        std::size_t m = i;
        const std::string team = text(ents[i], "team");
        if (!team.empty()) {
            for (std::size_t j = 0; j < i; ++j) {
                if (text(ents[j], "team") == team) {
                    m = j;
                    break;
                }
            }
        }
        const MapEntity& d = ents[m];
        if (!d.targetname.empty()) {
            bool ja = false;
            for (const MapEntity& o : ents) {
                if (klein(o.classname) != "trigger_multiple") { continue; }
                if (!sameNameJk2(text(o, "target"), d.targetname) && !sameNameJk2(text(o, "target2"), d.targetname)) { continue; }
                const int sf = ganz(o, "spawnflags");
                if ((sf & 128) == 0 && (sf & 1) == 0) {
                    ja = true;
                    break;
                }
            }
            frei[i] = ja ? 1 : 0;
            continue;
        }
        const int sf = ganz(d, "spawnflags");
        frei[i] = ((sf & 128) == 0 && ganz(d, "health") == 0 && (sf & 64) == 0 && (sf & 2) == 0 && (sf & 16) == 0) ? 1 : 0;
    }
    return frei;
}

// CNode::AddEdge (g_navigator.cpp:128-162)
void jk2KanteDazu(NavNetzJk2::Knoten& k, int id, int kosten, unsigned char flags) {
    for (NavNetzJk2::Kante& e : k.kanten) {
        if (e.id == id) {
            e.kosten = kosten;
            e.flags = flags;
            return;
        }
    }
    k.kanten.push_back(NavNetzJk2::Kante{id, kosten, flags});
}

// CNavigator::CalculatePath (g_navigator.cpp:779-842) mit CPriorityQueue
// (std::push_heap/pop_heap, NodeTotalGreater, :2640-2735).
// rc605 (Ende): CalculatePath (g_navigator.cpp:777-841) mit den Kanten zur Zeit
// (nach SetEdgeCost) - dieselbe Rechnung wie jk2Pfad.
template <class KantenVon>
void jk2RaengeMit(const KantenVon& kantenVon, std::size_t zahl, int start, std::vector<int>& raenge) {
    struct CEdge {
        int first;
        int second;
        int cost;
    };
    const auto groesser = [](const CEdge& a, const CEdge& b) { return a.cost > b.cost; };
    raenge.assign(zahl, -1);
    int rang = 0;
    std::vector<CEdge> heap;
    std::vector<unsigned char> geprueft(zahl, 0);
    geprueft[static_cast<std::size_t>(start)] = 1;
    raenge[static_cast<std::size_t>(start)] = rang++;
    for (const NavNetzJk2::Kante& e : kantenVon(start)) {
        geprueft[static_cast<std::size_t>(e.id)] = 1;
        heap.push_back(CEdge{e.id, e.id, e.kosten});
        std::push_heap(heap.begin(), heap.end(), groesser);
    }
    while (!heap.empty()) {
        std::pop_heap(heap.begin(), heap.end(), groesser);
        const CEdge t = heap.back();
        heap.pop_back();
        raenge[static_cast<std::size_t>(t.first)] = rang++;
        for (const NavNetzJk2::Kante& e : kantenVon(t.first)) {
            if (geprueft[static_cast<std::size_t>(e.id)] != 0) { continue; }
            heap.push_back(CEdge{e.id, t.second, t.cost + e.kosten});
            std::push_heap(heap.begin(), heap.end(), groesser);
            geprueft[static_cast<std::size_t>(e.id)] = 1;
        }
    }
}

void jk2Pfad(NavNetzJk2& n, int start) {
    struct CEdge {
        int first;
        int second;
        int cost;
    };
    const auto groesser = [](const CEdge& a, const CEdge& b) { return a.cost > b.cost; };
    NavNetzJk2::Knoten& node = n.knoten[static_cast<std::size_t>(start)];
    int rang = 0;
    std::vector<CEdge> heap;
    std::vector<unsigned char> geprueft(n.knoten.size(), 0);
    geprueft[static_cast<std::size_t>(start)] = 1;
    node.raenge[static_cast<std::size_t>(start)] = rang++;
    for (const NavNetzJk2::Kante& e : node.kanten) {
        geprueft[static_cast<std::size_t>(e.id)] = 1;
        heap.push_back(CEdge{e.id, e.id, e.kosten});
        std::push_heap(heap.begin(), heap.end(), groesser);
    }
    while (!heap.empty()) {
        std::pop_heap(heap.begin(), heap.end(), groesser);
        const CEdge t = heap.back();
        heap.pop_back();
        node.raenge[static_cast<std::size_t>(t.first)] = rang++;
        for (const NavNetzJk2::Kante& e : n.knoten[static_cast<std::size_t>(t.first)].kanten) {
            if (geprueft[static_cast<std::size_t>(e.id)] != 0) { continue; }
            heap.push_back(CEdge{e.id, t.second, t.cost + e.kosten});
            std::push_heap(heap.begin(), heap.end(), groesser);
            geprueft[static_cast<std::size_t>(e.id)] = 1;
        }
    }
}

// Com_BlockChecksum (md4.c): MD4 nach RFC 1320.
std::array<std::uint32_t, 4> md4(const std::string& daten) {
    std::string m = daten;
    const std::uint64_t bits = static_cast<std::uint64_t>(daten.size()) * 8U;
    m.push_back(static_cast<char>(0x80));
    while (m.size() % 64U != 56U) { m.push_back(static_cast<char>(0)); }
    for (int i = 0; i < 8; ++i) { m.push_back(static_cast<char>((bits >> (8 * i)) & 0xffU)); }
    std::uint32_t a = 0x67452301U;
    std::uint32_t b = 0xefcdab89U;
    std::uint32_t c = 0x98badcfeU;
    std::uint32_t d = 0x10325476U;
    const auto rol = [](std::uint32_t v, int s) { return (v << s) | (v >> (32 - s)); };
    const auto f = [](std::uint32_t u, std::uint32_t v, std::uint32_t w) { return (u & v) | (~u & w); };
    const auto g = [](std::uint32_t u, std::uint32_t v, std::uint32_t w) { return (u & v) | (u & w) | (v & w); };
    const auto h = [](std::uint32_t u, std::uint32_t v, std::uint32_t w) { return u ^ v ^ w; };
    static const int r1[4] = {3, 7, 11, 19};
    static const int r2[4] = {3, 5, 9, 13};
    static const int r3[4] = {3, 9, 11, 15};
    static const int i2[16] = {0, 4, 8, 12, 1, 5, 9, 13, 2, 6, 10, 14, 3, 7, 11, 15};
    static const int i3[16] = {0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15};
    for (std::size_t o = 0; o < m.size(); o += 64U) {
        std::uint32_t x[16];
        for (int i = 0; i < 16; ++i) {
            const auto* p = reinterpret_cast<const unsigned char*>(m.data() + o + static_cast<std::size_t>(i) * 4U);
            x[i] = static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
                   (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
        }
        const std::uint32_t aa = a;
        const std::uint32_t bb = b;
        const std::uint32_t cc = c;
        const std::uint32_t dd = d;
        for (int k = 0; k < 16; ++k) {
            const int s = r1[k % 4];
            switch (k % 4) {
                case 0: a = rol(a + f(b, c, d) + x[k], s); break;
                case 1: d = rol(d + f(a, b, c) + x[k], s); break;
                case 2: c = rol(c + f(d, a, b) + x[k], s); break;
                default: b = rol(b + f(c, d, a) + x[k], s); break;
            }
        }
        for (int k = 0; k < 16; ++k) {
            const int s = r2[k % 4];
            const std::uint32_t v = x[i2[k]] + 0x5a827999U;
            switch (k % 4) {
                case 0: a = rol(a + g(b, c, d) + v, s); break;
                case 1: d = rol(d + g(a, b, c) + v, s); break;
                case 2: c = rol(c + g(d, a, b) + v, s); break;
                default: b = rol(b + g(c, d, a) + v, s); break;
            }
        }
        for (int k = 0; k < 16; ++k) {
            const int s = r3[k % 4];
            const std::uint32_t v = x[i3[k]] + 0x6ed9eba1U;
            switch (k % 4) {
                case 0: a = rol(a + h(b, c, d) + v, s); break;
                case 1: d = rol(d + h(a, b, c) + v, s); break;
                case 2: c = rol(c + h(d, a, b) + v, s); break;
                default: b = rol(b + h(c, d, a) + v, s); break;
            }
        }
        a += aa;
        b += bb;
        c += cc;
        d += dd;
    }
    return {a, b, c, d};
}

// SP_waypoint / SP_waypoint_small (codeJK2/game/g_nav.cpp:1251-1340) mit
// NAV_StoreWaypoint, dann NAV_CalculatePaths (:1725-1829: HardConnect je
// target..target4, CheckBlockedEdges) und CNavigator::CalculatePaths
// (g_navigator.cpp:848-886). Gerechnet zur Zeit NAV_CheckCalcPaths
// (START_TIME_NAV_CALC = 4 Bilder nach dem Start, g_main.cpp:704/1214-1237):
// alle Entities gespawnt, START_OPEN-Tueren auf pos1, func_wall/func_usable
// mit START_OFF ohne contents. Mit einer passenden maps/<karte>.nav gilt
// stattdessen die Datei (g_main.cpp:690, CNavigator::Load).
// rc605 (Ende): NAV_TestBestNode (codeJK2/game/g_nav.cpp:1015-1047) - welche
// Blocker eine Kante als gescheitert markieren: G_EntIsDoor (func_door, die nicht
// offen ist), G_EntIsBreakable (g_breakable.cpp:1107-1133), G_EntIsRemovableUsable
// (g_usable.cpp:83-94): 1. Ein Brush mit targetname, dessen contents CONTENTS_
// MONSTERCLIP oder CONTENTS_BOTCLIP haben: 2 (die contents liefert die Spur).
// rc609 W1: die Blocker einzeln - 1 eine Tuer (G_EntIsDoor), 2 zerbrechlich
// oder entfernbar (G_EntIsBreakable, G_EntIsRemovableUsable), 0 sonst.
int jk2Blocker(const MapEntity& x) {
    const std::string kl = klein(x.classname);
    if (kl == "func_door") { return 1; }
    if (kl == "func_breakable" || kl == "func_glass" || kl == "misc_model_breakable" || kl == "misc_maglock") { return 2; }
    if (kl == "func_usable" && (ganz(x, "spawnflags") & 8) == 0 && !x.targetname.empty()) { return 2; }
    return 0;
}
std::vector<unsigned char> jk2KanteSperrt(const std::vector<MapEntity>& ents) {
    std::vector<unsigned char> v(ents.size(), 0);
    for (std::size_t i = 0; i < ents.size(); ++i) {
        const MapEntity& x = ents[i];
        if (jk2Blocker(x) != 0) {
            v[i] = 1;
        } else {
            const std::string mdl = text(x, "model");
            if (!x.targetname.empty() && mdl.size() > 1 && mdl[0] == '*') { v[i] = 2; }
        }
    }
    return v;
}

// rc609 W1: SP_waypoint / SP_waypoint_small in Jedi Outcast (codeJK2/game/
// g_nav.cpp:1251-1340) mit G_CheckInSolid (g_utils.cpp:1075-1111, MASK_DEADSOLID,
// wie G_CheckInSolid von JKA mit fix) - der Knoten der Entity idx, false: keiner.
bool jk2KnotenSpawnen(const MapEntity& e, const NavSpawnSicht& sicht, int idx, NavNetzJk2::Knoten& kn) {
    const std::string k = klein(e.classname);
    const bool klein2 = k == "waypoint_small";
    if ((k != "waypoint" && !klein2) || e.origin.empty()) { return false; }
    NavVec ort{};
    {
        std::istringstream is(e.origin);
        is >> ort[0] >> ort[1] >> ort[2];
    }
    const int sf = ganz(e, "spawnflags");
    const int ich = idx;
    const float b = klein2 ? 2.0F : kDefaultMaxs0;
    const NavVec mins{-b, -b, kDefaultMins2};
    NavVec maxs{b, b, kDefaultMaxs2};
    if ((sf & 1) == 0 && sicht.imFesten(ort, mins, maxs, true, ich, kJk2MaskDeadSolid)) {
        maxs[2] = kCrouchMaxs2;
        if (sicht.imFesten(ort, mins, maxs, true, ich, kJk2MaskDeadSolid)) { return false; }   // "Waypoint ... in solid!", G_FreeEntity
    }
    int radius = 2;
    if (!klein2) {
        // waypoint_getRadius / waypoint_testDirection (g_nav.cpp:1198-1240)
        unsigned int minDist = static_cast<unsigned int>(kMaxRadiusCheck) + 1U;
        if (sicht.mitSpur) {
            const NavSpurFn spur = sicht.spawnSpur(ich);
            const NavVec tmins{-kDefaultMaxs0, -kDefaultMaxs0, kDefaultMins2 + kStepSize};
            const NavVec tmaxs{kDefaultMaxs0, kDefaultMaxs0, kDefaultMaxs2};
            for (int y = 0; y < kYawIterations; ++y) {
                NavVec vorn{};
                NavVec rechts{};
                qAchsen((360.0F / static_cast<float>(kYawIterations)) * static_cast<float>(y), vorn, rechts);
                const auto md = static_cast<float>(minDist);
                const NavVec ziel{ort[0] + vorn[0] * md, ort[1] + vorn[1] * md, ort[2] + vorn[2] * md};
                const NavSpur s = spur(ort, tmins, tmaxs, ziel, kNavKeineEntity, kNavSolid | kNavMonsterClip | kNavBotClip);
                const auto dist = static_cast<unsigned int>(md * s.fraction);
                if (dist < minDist) { minDist = dist; }
            }
        }
        radius = static_cast<int>(minDist);
    }
    kn = NavNetzJk2::Knoten{};
    kn.punkt = ort;
    kn.flags = sf;
    kn.radius = radius;
    return true;
}

// CNavigator::HardConnect (codeJK2/game/g_navigator.cpp:1083-1114): die Spur,
// nach der die Kante EFLAG_BLOCKED bekommt.
NavSpur jk2HardConnectSpur(const NavSpurFn& spaet, const NavVec& p1, const NavVec& p2) {
    const NavVec wpMins{-16.0F, -16.0F, -24.0F + kStepSize};   // g_navigator.cpp:41-42
    const NavVec wpMaxs{16.0F, 16.0F, 32.0F};
    return spurDurch(spaet, p1, wpMins, wpMaxs, p2, kNavKeineEntity, kNavSolid | kNavBotClip | kNavMonsterClip);
}

std::shared_ptr<NavNetzJk2> baueNavNetzJk2(const std::vector<MapEntity>& ents, const NavBauHilfe& h) {
    std::vector<signed char> tuerFrei = jk2TuerFrei(ents);
    if (!h.jk2Nav.empty() && h.jk2SummeDa) {
        int summe = 0;
        std::shared_ptr<NavNetzJk2> geladen = navJk2Laden(h.jk2Nav, summe);
        if (geladen && summe == h.jk2KartenSumme) {
            geladen->tuerFrei = std::move(tuerFrei);
            geladen->kanteSperrt = jk2KanteSperrt(ents);   // rc605 (Ende)
            // rc605: G_InitGame loescht die gescheiterten Kanten, die Load aus der
            // Datei las (ClearAllFailedEdges, codeJK2/game/g_main.cpp:716-719, nur
            // ein geladener Spielstand behaelt sie) - CheckBlockedEdges laeuft mit
            // einer .nav nicht (nur in NAV_CalculatePaths, g_nav.cpp:1802).
            geladen->fehl.clear();
            return geladen;
        }
    }
    auto netz = std::make_shared<NavNetzJk2>();
    NavNetzJk2& n = *netz;
    n.tuerFrei = std::move(tuerFrei);
    n.kanteSperrt = jk2KanteSperrt(ents);   // rc605 (Ende)
    const NavSpawnSicht sicht(ents, h);
    struct Gespeichert {
        std::string name;
        std::array<std::string, 4> ziele;
        int id = 0;
    };
    std::vector<Gespeichert> liste;
    for (std::size_t i = 0; i < ents.size(); ++i) {
        NavNetzJk2::Knoten kn;
        if (!jk2KnotenSpawnen(ents[i], sicht, static_cast<int>(i), kn)) { continue; }
        n.knoten.push_back(std::move(kn));
        const MapEntity& e = ents[i];
        Gespeichert g;
        g.name = e.targetname;
        g.ziele = {text(e, "target"), text(e, "target2"), text(e, "target3"), text(e, "target4")};
        g.id = static_cast<int>(n.knoten.size()) - 1;
        liste.push_back(std::move(g));
    }
    const NavSpurFn spaet = sicht.spawnSpur(static_cast<int>(ents.size()));
    // NAV_GetStoredWaypoint (g_nav.cpp:1706-1723): der erste mit dem Namen
    const auto gespeichert = [&liste](const std::string& name) {
        if (name.empty()) { return -1; }
        for (std::size_t i = 0; i < liste.size(); ++i) {
            if (!liste[i].name.empty() && sameNameJk2(liste[i].name, name)) { return static_cast<int>(i); }
        }
        return -1;
    };
    for (const Gespeichert& g : liste) {
        for (const std::string& z : g.ziele) {
            const int t = gespeichert(z);
            if (t < 0) { continue; }
            // CNavigator::HardConnect (g_navigator.cpp:1083-1114)
            const int b2 = liste[static_cast<std::size_t>(t)].id;
            const NavVec p1 = n.knoten[static_cast<std::size_t>(g.id)].punkt;
            const NavVec p2 = n.knoten[static_cast<std::size_t>(b2)].punkt;
            const NavSpur s = jk2HardConnectSpur(spaet, p1, p2);
            const int kosten = static_cast<int>(abstand(p1, p2));
            const unsigned char flags = (s.fraction != 1.0F || s.startsolid || s.allsolid) ? 1U : 0U;
            jk2KanteDazu(n.knoten[static_cast<std::size_t>(g.id)], b2, kosten, flags);
            jk2KanteDazu(n.knoten[static_cast<std::size_t>(b2)], g.id, kosten, flags);
        }
    }
    // CheckBlockedEdges (g_navigator.cpp:1006-1078) - AddFailedEdge vor
    // CalculatePaths aendert keine Kosten.
    for (std::size_t a = 0; a < n.knoten.size(); ++a) {
        for (const NavNetzJk2::Kante& e : n.knoten[a].kanten) {
            if ((e.flags & 1U) == 0U) { continue; }
            const NavSpur s = jk2HardConnectSpur(spaet, n.knoten[a].punkt, n.knoten[static_cast<std::size_t>(e.id)].punkt);
            if (s.entity < 0 || s.entity >= static_cast<int>(ents.size()) || !(s.fraction < 1.0F || s.startsolid || s.allsolid)) {
                continue;
            }
            // G_EntIsDoor: nur eine Tuer, die nicht von selbst aufgeht; G_EntIsBreakable
            // (g_breakable.cpp:1107-1133), G_EntIsRemovableUsable (g_usable.cpp:83-94).
            const int blocker = jk2Blocker(ents[static_cast<std::size_t>(s.entity)]);
            const bool fehl = blocker == 1 ? n.tuerFrei[static_cast<std::size_t>(s.entity)] == 0 : blocker == 2;
            if (!fehl) { continue; }
            const int ia = static_cast<int>(a);
            if (n.kanteFehl(ia, e.id) >= 0) { continue; }
            if (n.fehl.size() < 32U) { n.fehl.push_back(NavNetzJk2::Fehl{ia, e.id, 1023}); }
        }
    }
    for (NavNetzJk2::Knoten& k : n.knoten) { k.raenge.assign(n.knoten.size(), -1); }
    for (std::size_t i = 0; i < n.knoten.size(); ++i) { jk2Pfad(n, static_cast<int>(i)); }
    return netz;
}
}  // namespace

// --- rc609 W1: NavKantenPruefer ---------------------------------------------------
struct NavKantenPruefer::Innen {
    Innen(const std::vector<MapEntity>& e, const NavBauHilfe& hilfe)
        : ents(e), h(hilfe), sicht(e, hilfe), jk2(gJk2Nav.load(std::memory_order_relaxed)) {}
    const std::vector<MapEntity>& ents;
    const NavBauHilfe& h;
    NavSpawnSicht sicht;
    bool jk2 = false;
    bool teamsDa = false;
    NavTeams teams;
    // Je Entity der Knoten wie im Spiel (nach Drop To Floor); nullopt: keiner.
    std::unordered_map<int, std::optional<NavKnoten>> knoten;
    std::unordered_map<int, std::optional<NavNetzJk2::Knoten>> knotenJk2;
    // rc609 W3a: Knoten an einem Ort (ein waypoint, gespawnt nach allen Entities der Karte), je gerundetem origin.
    std::map<std::array<int, 3>, std::optional<NavKnoten>> ortKnoten;
    std::map<std::array<int, 3>, std::optional<NavNetzJk2::Knoten>> ortKnotenJk2;

    static std::array<int, 3> ortSchluessel(const NavVec& o) {
        return {static_cast<int>(std::lround(o[0])), static_cast<int>(std::lround(o[1])), static_cast<int>(std::lround(o[2]))};
    }
    static MapEntity wegpunktAn(const std::array<int, 3>& o) {
        MapEntity e;
        e.classname = "waypoint";
        e.origin = std::to_string(o[0]) + " " + std::to_string(o[1]) + " " + std::to_string(o[2]);
        e.keys = {{"classname", e.classname}, {"origin", e.origin}};
        return e;
    }
    const NavKnoten* knotenAn(const NavVec& ort) {
        const std::array<int, 3> sch = ortSchluessel(ort);
        auto it = ortKnoten.find(sch);
        if (it == ortKnoten.end()) {
            NavKnoten k;
            std::optional<NavKnoten> o;
            if (navKnotenSpawnen(wegpunktAn(sch), sicht, static_cast<int>(ents.size()), k)) {
                if (sicht.mitSpur) { navKnotenAbsetzen(h, k); }
                o = std::move(k);
            }
            it = ortKnoten.emplace(sch, std::move(o)).first;
        }
        return it->second ? &*it->second : nullptr;
    }
    const NavNetzJk2::Knoten* knotenJk2An(const NavVec& ort) {
        const std::array<int, 3> sch = ortSchluessel(ort);
        auto it = ortKnotenJk2.find(sch);
        if (it == ortKnotenJk2.end()) {
            NavNetzJk2::Knoten k;
            std::optional<NavNetzJk2::Knoten> o;
            if (jk2KnotenSpawnen(wegpunktAn(sch), sicht, static_cast<int>(ents.size()), k)) { o = std::move(k); }
            it = ortKnotenJk2.emplace(sch, std::move(o)).first;
        }
        return it->second ? &*it->second : nullptr;
    }
    // Die Kante zwischen zwei gespawnten Knoten (a traegt das target-Feld).
    NavKantenErgebnis kante(const NavKnoten* a, const NavKnoten* b, bool sprung) {
        NavKantenErgebnis r;
        if (a == nullptr || b == nullptr) { return r; }
        if (sprung) {
            r.begehbar = true;   // WE_JUMPING: WE_SIZE_LARGE, ohne TestEdge
            r.gross = true;
            return r;
        }
        if (!teamsDa) {
            teams = navTeams(ents);
            teamsDa = true;
        }
        NavKante k;
        k.flags = NavKante::Gueltig;
        k.laenge = abstand(a->punkt, b->punkt);
        r.begehbar = navTestEdgeGroessen(ents, h, teams, k, *a, *b);
        r.gross = r.begehbar && k.groesse() == 2;
        r.entity = r.begehbar ? k.entity : kNavKeineEntity;
        return r;
    }
    NavKantenErgebnis kanteJk2(const NavNetzJk2::Knoten* a, const NavNetzJk2::Knoten* b, bool sprung) {
        // HardConnect verbindet immer; EFLAG_BLOCKED nach der Spur (Stand von
        // NAV_CheckCalcPaths, wie baueNavNetzJk2). targetJump kennt JK2 nicht.
        NavKantenErgebnis r;
        if (a == nullptr || b == nullptr || sprung) { return r; }
        const int zahl = static_cast<int>(ents.size());
        const NavSpur s = jk2HardConnectSpur(sicht.spawnSpur(zahl), a->punkt, b->punkt);
        if (!(s.fraction != 1.0F || s.startsolid || s.allsolid)) {
            r.begehbar = true;
        } else if (s.entity >= 0 && s.entity < zahl && jk2Blocker(ents[static_cast<std::size_t>(s.entity)]) != 0) {
            r.begehbar = true;
            r.entity = s.entity;
        }
        r.gross = r.begehbar;
        return r;
    }

    const NavKnoten* knotenVon(int i) {
        auto it = knoten.find(i);
        if (it == knoten.end()) {
            NavKnoten k;
            std::optional<NavKnoten> o;
            if (navKnotenSpawnen(ents[static_cast<std::size_t>(i)], sicht, i, k)) {
                if (sicht.mitSpur) { navKnotenAbsetzen(h, k); }
                o = std::move(k);
            }
            it = knoten.emplace(i, std::move(o)).first;
        }
        return it->second ? &*it->second : nullptr;
    }
    const NavNetzJk2::Knoten* knotenJk2Von(int i) {
        auto it = knotenJk2.find(i);
        if (it == knotenJk2.end()) {
            NavNetzJk2::Knoten k;
            std::optional<NavNetzJk2::Knoten> o;
            if (jk2KnotenSpawnen(ents[static_cast<std::size_t>(i)], sicht, i, k)) { o = std::move(k); }
            it = knotenJk2.emplace(i, std::move(o)).first;
        }
        return it->second ? &*it->second : nullptr;
    }
};

NavKantenPruefer::NavKantenPruefer(const std::vector<MapEntity>& ents, const NavBauHilfe& h)
    : d_(std::make_unique<Innen>(ents, h)) {}
NavKantenPruefer::~NavKantenPruefer() = default;

bool NavKantenPruefer::hatKnoten(int entity) {
    if (entity < 0 || static_cast<std::size_t>(entity) >= d_->ents.size()) { return false; }
    return d_->jk2 ? d_->knotenJk2Von(entity) != nullptr : d_->knotenVon(entity) != nullptr;
}

NavKantenErgebnis NavKantenPruefer::pruefe(int von, int nach, bool sprung) {
    const int zahl = static_cast<int>(d_->ents.size());
    if (von == nach || von < 0 || nach < 0 || von >= zahl || nach >= zahl) { return {}; }
    if (d_->jk2) { return d_->kanteJk2(d_->knotenJk2Von(von), d_->knotenJk2Von(nach), sprung); }
    return d_->kante(d_->knotenVon(von), d_->knotenVon(nach), sprung);
}

bool NavKantenPruefer::knotenAn(const NavVec& ort, float* radius, bool* schwebend) {
    if (schwebend != nullptr) { *schwebend = false; }
    if (d_->jk2) {
        const NavNetzJk2::Knoten* k = d_->knotenJk2An(ort);
        if (radius != nullptr) { *radius = k != nullptr ? static_cast<float>(k->radius) : -1.0F; }
        return k != nullptr;
    }
    const NavKnoten* k = d_->knotenAn(ort);
    if (radius != nullptr) { *radius = k != nullptr ? k->radius : -1.0F; }
    if (schwebend != nullptr && k != nullptr) { *schwebend = k->schwebend; }
    return k != nullptr;
}

NavKantenErgebnis NavKantenPruefer::pruefeOrte(const NavVec& von, const NavVec& nach) {
    if (Innen::ortSchluessel(von) == Innen::ortSchluessel(nach)) { return {}; }
    if (d_->jk2) { return d_->kanteJk2(d_->knotenJk2An(von), d_->knotenJk2An(nach), false); }
    return d_->kante(d_->knotenAn(von), d_->knotenAn(nach), false);
}

// --- rc604 fix604 (JK2 Stufe 3) ------------------------------------------------
// CNavigator::EdgeFailed (codeJK2/game/g_navigator.cpp:1837-1884): erst die
// Eintraege mit startID == a, dann die mit startID == b.
int NavNetzJk2::kanteFehl(int a, int b) const {
    for (std::size_t j = 0; j < fehl.size(); ++j) {
        if (fehl[j].a == a && fehl[j].b == b) { return static_cast<int>(j); }
    }
    for (std::size_t j = 0; j < fehl.size(); ++j) {
        if (fehl[j].a == b && fehl[j].b == a) { return static_cast<int>(j); }
    }
    return -1;
}

// rc605 (Rest): je gescheiterter Kante des JK2-Netzes (failedEdges[j]):
// checkTime und seit wann sie frei ist (ClearFailedEdge), relativ zum Skriptanfang.
struct Jk2FehlStand {
    double pruefAb = kNavJk2FehlErstePruefung;
    double freiAb = -1.0;
};
// rc605 (Rest): CNavigator::CheckFailedEdge (codeJK2/game/g_navigator.cpp:2018-2102)
// fuer eine Kante mit entID ENTITYNUM_NONE (CheckBlockedEdges) zur Zeit t:
// 0 gesperrt (neue checkTime), 1 frei (ClearFailedEdge), 2 im naechsten Bild
// wieder (ausserhalb des PVS, startsolid/allsolid - checkTime bleibt).
int jk2FehlPruefen(const NavWelt& welt, const NavNetzJk2& n, int slot, double t) {
    const NavNetzJk2::Fehl& f = n.fehl[static_cast<std::size_t>(slot)];
    if (f.a < 0 || f.b < 0 || f.a >= static_cast<int>(n.knoten.size()) || f.b >= static_cast<int>(n.knoten.size())) { return 0; }
    const NavVec& p1 = n.knoten[static_cast<std::size_t>(f.a)].punkt;
    const NavVec& p2 = n.knoten[static_cast<std::size_t>(f.b)].punkt;
    if (welt.pvs && !welt.pvs(p1, p2)) { return 2; }   // gi.inPVSIgnorePortals
    // "!ent": DEFAULT_MINS (+ STEPSIZE) / DEFAULT_MAXS, ignore ENTITYNUM_NONE,
    // MASK_NPCSOLID | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP
    const NavVec mi{-kDefaultMaxs0, -kDefaultMaxs0, kDefaultMins2 + kStepSize};
    const NavVec ma{kDefaultMaxs0, kDefaultMaxs0, kDefaultMaxs2};
    const std::uint32_t maske = kJk2MaskNpcSolid | kNavMonsterClip | kNavBotClip;
    NavSpur tr;
    if (welt.spurZeit) {
        tr = welt.spurZeit(p1, mi, ma, p2, kNavKeineEntity, maske, t);
    } else if (welt.spur) {
        tr = welt.spur(p1, mi, ma, p2, kNavKeineEntity, maske);
    } else {
        return 1;
    }
    if (tr.startsolid || tr.allsolid) { return 2; }
    if (tr.entity == kNavKeineEntity) { return 1; }
    // G_EntIsUnlockedDoor (mit dem Schloss zur Zeit, NavNetzJk2::tuerFrei)
    if (tr.entity >= 0 && tr.entity < static_cast<int>(n.tuerFrei.size())) {
        const signed char v = n.tuerFrei[static_cast<std::size_t>(tr.entity)];
        if (v == 3) { return 1; }
        if (v != 0) {
            bool zu = v == 2;
            if (welt.mover) {
                if (const NavMoverPlan::Stand* s = welt.mover->standVon(tr.entity, t)) { zu = s->verriegelt; }
            }
            if (!zu) { return 1; }
        }
    }
    return 0;
}

// CheckAllFailedEdges am Anfang jedes Bilds bis zum Bild `bis` nachholen.
void jk2FehlNachholen(const NavWelt& welt, const NavNetzJk2& n, int slot, Jk2FehlStand& f, double bis) {
    while (f.freiAb < 0.0) {
        // das erste Bild mit level.time > checkTime
        const double tf = kNavDenkMs * (std::floor(f.pruefAb / kNavDenkMs + 1.0e-9) + 1.0);
        if (tf > bis + 0.5) { return; }
        const int r = jk2FehlPruefen(welt, n, slot, tf);
        if (r == 1) {
            f.freiAb = tf;
        } else if (r == 0) {
            f.pruefAb = tf + kNavJk2FehlPause;
        } else {
            f.pruefAb = tf;
        }
    }
}

// --- rc605 (Ende): gescheiterte Kanten zur Laufzeit (NavJk2FehlWelt) -----------
// Der Stand beim Kartenstart: CheckBlockedEdges (gebaut: AddFailedEdge vor
// CalculatePaths, keine Kosten) bzw. Load + ClearAllFailedEdges (aus der Datei:
// alle Plaetze frei, m_edgeLookupMap behaelt die 32 Eintraege).
void jk2FehlWeltAnfang(NavJk2FehlWelt& fw, const NavNetzJk2& n) {
    fw.plaetze.assign(32, NavJk2FehlWelt::Platz{});
    fw.nachschlag.clear();
    for (std::size_t j = 0; j < n.fehlLadeStart.size() && j < 32U; ++j) { fw.nachschlag.emplace_back(n.fehlLadeStart[j], static_cast<int>(j)); }
    for (std::size_t j = 0; j < n.fehl.size() && j < 32U; ++j) {
        NavJk2FehlWelt::Platz& p = fw.plaetze[j];
        p.a = n.fehl[j].a;
        p.b = n.fehl[j].b;
        p.ent = 1023;
        p.pruef = kNavJk2FehlErstePruefung;
        fw.nachschlag.emplace_back(p.a, static_cast<int>(j));
    }
    fw.kanten.clear();
    fw.raenge.clear();
    fw.neuRechnen.assign(n.knoten.size(), 0);
    fw.kostenGeaendert = false;
    fw.laufzeitDazu = 0;
    fw.dazu.clear();
    fw.geprueftBis = -1.0e300;
}
// CNavigator::EdgeFailed (g_navigator.cpp:1837-1859): erst die Eintraege von
// m_edgeLookupMap mit dem Schluessel startID (endID des Platzes == endID), dann die
// mit endID (endID des Platzes == startID). Ein Eintrag bleibt nach ClearFailedEdge.
int jk2FehlKante(const NavJk2FehlWelt& fw, int a, int b) {
    for (const auto& [k, j] : fw.nachschlag) {
        if (k == a && fw.plaetze[static_cast<std::size_t>(j)].b == b) { return j; }
    }
    for (const auto& [k, j] : fw.nachschlag) {
        if (k == b && fw.plaetze[static_cast<std::size_t>(j)].b == a) { return j; }
    }
    return -1;
}
// Die Kanten eines Knotens zur Zeit und der Rang von id zum Knoten ende.
const std::vector<NavNetzJk2::Kante>& jk2KantenVon(const NavJk2FehlWelt* fw, const NavNetzJk2& n, int id) {
    if (fw != nullptr && !fw->kanten.empty()) { return fw->kanten[static_cast<std::size_t>(id)]; }
    return n.knoten[static_cast<std::size_t>(id)].kanten;
}
int jk2RangVon(const NavJk2FehlWelt* fw, const NavNetzJk2& n, int ende, int id) {
    if (fw != nullptr && !fw->raenge.empty() && !fw->raenge[static_cast<std::size_t>(ende)].empty()) {
        return fw->raenge[static_cast<std::size_t>(ende)][static_cast<std::size_t>(id)];
    }
    return n.knoten[static_cast<std::size_t>(ende)].raenge[static_cast<std::size_t>(id)];
}
// CNavigator::SetEdgeCost (g_navigator.cpp:722-746): cost -1 = Distance; dann
// node1->AddEdge(ID2, cost) und node2->AddEdge(ID1, cost) - CNode::AddEdge
// (g_navigator.cpp:128-156) setzt eine vorhandene Kante neu (flags 0) oder haengt
// eine neue an.
void jk2KantenKosten(NavJk2FehlWelt& fw, const NavNetzJk2& n, int a, int b, int kosten) {
    if (a < 0 || b < 0) { return; }
    if (kosten == -1) {
        kosten = static_cast<int>(abstand(n.knoten[static_cast<std::size_t>(a)].punkt, n.knoten[static_cast<std::size_t>(b)].punkt));
    }
    const auto gleich = [&](int von, int nach) {
        for (const NavNetzJk2::Kante& e : jk2KantenVon(&fw, n, von)) {
            if (e.id == nach) { return e.kosten == kosten; }
        }
        return false;
    };
    if (gleich(a, b) && gleich(b, a)) { return; }
    if (fw.kanten.empty()) {
        fw.kanten.resize(n.knoten.size());
        for (std::size_t i = 0; i < n.knoten.size(); ++i) { fw.kanten[i] = n.knoten[i].kanten; }
    }
    const auto setze = [&](int von, int nach) {
        for (NavNetzJk2::Kante& e : fw.kanten[static_cast<std::size_t>(von)]) {
            if (e.id == nach) {
                e.kosten = kosten;
                e.flags = 0;
                return;
            }
        }
        NavNetzJk2::Kante e;
        e.id = nach;
        e.kosten = kosten;
        fw.kanten[static_cast<std::size_t>(von)].push_back(e);
    };
    setze(a, b);
    setze(b, a);
    fw.kostenGeaendert = true;
}
// FlagAllNodes( NF_RECALC ) (g_navigator.cpp:464-472)
void jk2AlleNeu(NavJk2FehlWelt& fw) { std::fill(fw.neuRechnen.begin(), fw.neuRechnen.end(), static_cast<unsigned char>(1)); }
// GetBestPathBetweenEnts: "calc the paths for this node if they're out of date"
// (g_navigator.cpp:1374-1395) - CalculatePath, RemoveFlag( NF_RECALC ).
void jk2RangNeu(NavJk2FehlWelt& fw, const NavNetzJk2& n, int id) {
    if (id < 0 || static_cast<std::size_t>(id) >= fw.neuRechnen.size() || fw.neuRechnen[static_cast<std::size_t>(id)] == 0U) { return; }
    fw.neuRechnen[static_cast<std::size_t>(id)] = 0;
    if (fw.kanten.empty()) { return; }   // keine Kosten geaendert: die Raenge des Netzes
    if (fw.raenge.empty()) { fw.raenge.resize(n.knoten.size()); }
    jk2RaengeMit([&](int k) -> const std::vector<NavNetzJk2::Kante>& { return fw.kanten[static_cast<std::size_t>(k)]; },
                 n.knoten.size(), id, fw.raenge[static_cast<std::size_t>(id)]);
}
// CNavigator::AddFailedEdge (g_navigator.cpp:1886-2016), d_patched 1, nach
// CalculatePaths (pathsCalculated): SetEdgeCost( Q3_INFINITE ), FlagAllNodes.
// checkTime = level.time + CHECK_FAILED_EDGE_INTERVAL + Q_irand( 0, 1000 ) - fest
// die Mitte (kNavJk2FehlPause).
void jk2FehlDazu(NavJk2FehlWelt& fw, const NavNetzJk2& n, int ent, int a, int b, double t) {
    const int zahl = static_cast<int>(n.knoten.size());
    if (zahl == 0 || a == b || a < 0 || a >= zahl || b < 0 || b >= zahl) { return; }
    const int vorhanden = jk2FehlKante(fw, a, b);
    if (vorhanden != -1) {
        fw.plaetze[static_cast<std::size_t>(vorhanden)].ent = ent;   // "just remember this guy instead"
        return;
    }
    for (std::size_t j = 0; j < fw.plaetze.size(); ++j) {
        NavJk2FehlWelt::Platz& p = fw.plaetze[j];
        if (p.a != -1) { continue; }
        p.a = a;
        p.b = b;
        p.pruef = t + kNavJk2FehlPause;
        p.ent = ent;
        fw.nachschlag.emplace_back(a, static_cast<int>(j));
        jk2KantenKosten(fw, n, a, b, kJk2Unendlich);
        jk2AlleNeu(fw);
        ++fw.laufzeitDazu;
        fw.dazu.push_back(NavJk2FehlWelt::Dazu{t, a, b});
        return;
    }
    // "NAV ERROR: too many blocked waypoint connections"
}
// G_EntIsUnlockedDoor zur Zeit t (NavNetzJk2::tuerFrei, das Schloss im Mover-Plan).
bool jk2TuerOffenBei(const NavWelt& welt, const NavNetzJk2& n, int e, double t) {
    if (e < 0 || e >= static_cast<int>(n.tuerFrei.size())) { return false; }
    const signed char v = n.tuerFrei[static_cast<std::size_t>(e)];
    if (v == 0) { return false; }
    if (v == 3) { return true; }
    bool zu = v == 2;
    if (welt.mover) {
        if (const NavMoverPlan::Stand* st = welt.mover->standVon(e, t)) { zu = st->verriegelt; }
    }
    return !zu;
}
// CNavigator::CheckAllFailedEdges / CheckFailedEdge (g_navigator.cpp:2018-2128)
// im Bild t. `spur` spurt zur Zeit t (mit den Figuren, wenn es sie gibt);
// `kasten(ent, mins, maxs, ignore, clipmask)`: der Kasten einer lebenden Figur
// (sonst false: DEFAULT_MINS/MAXS, ENTITYNUM_NONE, MASK_NPCSOLID).
template <class Spur, class Kasten>
void jk2FehlAllePruefen(NavJk2FehlWelt& fw, const NavNetzJk2& n, const NavWelt& welt, double t, const Spur& spur, const Kasten& kasten) {
    if (n.knoten.empty()) { return; }
    bool frei = false;
    for (NavJk2FehlWelt::Platz& p : fw.plaetze) {
        if (!(p.pruef < t) || p.a == -1) { continue; }
        NavVec mi{-kDefaultMaxs0, -kDefaultMaxs0, kDefaultMins2 + kStepSize};
        NavVec ma{kDefaultMaxs0, kDefaultMaxs0, kDefaultMaxs2};
        int ignore = kNavKeineEntity;
        std::uint32_t maske = kJk2MaskNpcSolid;
        if (p.ent != 1023 && kasten(p.ent, mi, ma, ignore, maske)) { mi[2] += kStepSize; }
        if (ma[2] < mi[2]) { ma[2] = mi[2]; }
        const NavVec& start = n.knoten[static_cast<std::size_t>(p.a)].punkt;
        const NavVec& ende = n.knoten[static_cast<std::size_t>(p.b)].punkt;
        if (welt.pvs && !welt.pvs(start, ende)) { continue; }   // gi.inPVSIgnorePortals
        const NavSpur tr = spur(start, mi, ma, ende, ignore, maske | kNavMonsterClip | kNavBotClip);
        if (tr.startsolid || tr.allsolid) { continue; }
        int treffer = tr.entity;
        if (treffer != kNavKeineEntity && treffer < kNavKoerperBasis && jk2TuerOffenBei(welt, n, treffer, t)) {
            treffer = kNavKeineEntity;
        } else if (treffer != kNavKeineEntity && treffer == p.ent) {
            treffer = kNavKeineEntity;   // "don't hit the person who initially marked the edge failed"
        }
        if (treffer == kNavKeineEntity) {
            // ClearFailedEdge (g_navigator.cpp:1796-1826)
            jk2KantenKosten(fw, n, p.a, p.b, -1);
            p = NavJk2FehlWelt::Platz{};
            frei = true;
        } else {
            p.pruef = t + kNavJk2FehlPause;
        }
    }
    if (frei) { jk2AlleNeu(fw); }
}

double navJk2FehlFreiAb(const NavWelt& welt, int slot, double bisMs) {
    if (!welt.netz || !welt.netz->jk2 || slot < 0 || slot >= static_cast<int>(welt.netz->jk2->fehl.size())) { return -1.0; }
    Jk2FehlStand f;
    jk2FehlNachholen(welt, *welt.netz->jk2, slot, f, bisMs);
    return f.freiAb;
}

int navBlockPruefsumme(const std::string& bytes) {
    // Com_BlockChecksum (md4.c): digest[0] ^ digest[1] ^ digest[2] ^ digest[3]
    const std::array<std::uint32_t, 4> d = md4(bytes);
    const std::uint32_t v = d[0] ^ d[1] ^ d[2] ^ d[3];
    int r = 0;
    std::memcpy(&r, &v, sizeof r);
    return r;
}

std::shared_ptr<NavNetzJk2> navJk2Laden(const std::string& bytes, int& summe) {
    // CNavigator::Load / CNode::Load (g_navigator.cpp:398-446, 567-628), wie
    // Raven sie unter Win32 schrieb: long/int 4 Byte, edge_t 12 Byte (int ID,
    // int cost, unsigned char flags, 3 Fuellbytes), failedEdges 32 x 16 Byte.
    std::size_t pos = 0;
    const auto lies = [&bytes, &pos](void* ziel, std::size_t n) {
        if (pos + n > bytes.size()) { return false; }
        std::memcpy(ziel, bytes.data() + pos, n);
        pos += n;
        return true;
    };
    const auto int4 = [&lies](int& v) { return lies(&v, 4); };
    constexpr int kNavKopf = ('J' << 24) | ('N' << 16) | ('V' << 8) | '5';    // NAV_HEADER_ID (g_navigator.h:43)
    constexpr int kKnotenKopf = ('N' << 24) | ('O' << 16) | ('D' << 8) | 'E';  // NODE_HEADER_ID (:44)
    int kopf = 0;
    int zahl = 0;
    if (!int4(kopf) || kopf != kNavKopf || !int4(summe) || !int4(zahl) || zahl < 0 || zahl > 4096) { return nullptr; }
    auto netz = std::make_shared<NavNetzJk2>();
    netz->ausDatei = true;
    netz->knoten.resize(static_cast<std::size_t>(zahl));
    for (int i = 0; i < zahl; ++i) {
        NavNetzJk2::Knoten& k = netz->knoten[static_cast<std::size_t>(i)];
        int nk = 0;
        int id = 0;
        int kanten = 0;
        int raenge = 0;
        if (!int4(nk) || nk != kKnotenKopf || !lies(k.punkt.data(), 12) || !int4(k.flags) || !int4(id) || !int4(k.radius) ||
            !int4(kanten) || kanten < 0 || kanten > 64) {
            return nullptr;
        }
        for (int e = 0; e < kanten; ++e) {
            unsigned char roh[12];
            if (!lies(roh, 12)) { return nullptr; }
            NavNetzJk2::Kante kante;
            std::memcpy(&kante.id, roh, 4);
            std::memcpy(&kante.kosten, roh + 4, 4);
            kante.flags = roh[8];
            if (kante.id < 0 || kante.id >= zahl) { return nullptr; }
            k.kanten.push_back(kante);
        }
        if (!int4(raenge) || raenge != zahl) { return nullptr; }
        k.raenge.resize(static_cast<std::size_t>(raenge));
        for (int r = 0; r < raenge; ++r) {
            if (!int4(k.raenge[static_cast<std::size_t>(r)])) { return nullptr; }
        }
    }
    for (int j = 0; j < 32; ++j) {
        NavNetzJk2::Fehl f;
        int pruefzeit = 0;
        if (!int4(f.a) || !int4(f.b) || !int4(pruefzeit) || !int4(f.entity)) { return nullptr; }
        netz->fehlLadeStart.push_back(f.a);   // rc605 (Ende): m_edgeLookupMap (g_navigator.cpp:612-616)
        if (f.a < 0 || f.a >= zahl || f.b < 0 || f.b >= zahl) { continue; }   // WAYPOINT_NONE: frei
        netz->fehl.push_back(f);
    }
    return netz;
}

// =============================================================================
// A* (ragl/graph_vs.h:1516, handle_heap, search_node)
// =============================================================================
namespace {
struct SuchKnoten {
    int knoten = -1;
    int elternBesuch = -1;
    float zumZiel = -1.0F;
    float vomStart = 0.0F;
    [[nodiscard]] float schaetzung() const { return vomStart + zumZiel; }
};
// operator<: cost_estimate() > t.cost_estimate() - der Heap hat das
// GUENSTIGSTE oben.
bool heapKleiner(const SuchKnoten& a, const SuchKnoten& b) { return a.schaetzung() > b.schaetzung(); }

struct OffeneListe {
    std::vector<SuchKnoten> daten;
    std::vector<int> pos;   // je Knoten, -1 nicht drin
    explicit OffeneListe(std::size_t knoten) : pos(knoten, -1) {}
    [[nodiscard]] bool benutzt(int h) const {
        const int p = pos[static_cast<std::size_t>(h)];
        return p != -1 && daten[static_cast<std::size_t>(p)].knoten == h;
    }
    void tauschen(int a, int b) {
        if (a == b) { return; }
        pos[static_cast<std::size_t>(daten[static_cast<std::size_t>(a)].knoten)] = b;
        pos[static_cast<std::size_t>(daten[static_cast<std::size_t>(b)].knoten)] = a;
        std::swap(daten[static_cast<std::size_t>(a)], daten[static_cast<std::size_t>(b)]);
    }
    void hoch(int p) {
        while (p != 0 && heapKleiner(daten[static_cast<std::size_t>((p - 1) / 2)], daten[static_cast<std::size_t>(p)])) {
            tauschen((p - 1) / 2, p);
            p = (p - 1) / 2;
        }
    }
    [[nodiscard]] int groesstesKind(int i) const {
        const int n = static_cast<int>(daten.size());
        const int l = 2 * i + 1;
        const int r = 2 * i + 2;
        if (l < n) {
            if (r < n) {
                return heapKleiner(daten[static_cast<std::size_t>(r)], daten[static_cast<std::size_t>(l)]) ? l : r;
            }
            return l;
        }
        return i;
    }
    void runter(int p) {
        int k = groesstesKind(p);
        while (k != p && heapKleiner(daten[static_cast<std::size_t>(p)], daten[static_cast<std::size_t>(k)])) {
            tauschen(k, p);
            p = k;
            k = groesstesKind(p);
        }
    }
    void push(const SuchKnoten& s) {
        daten.push_back(s);
        pos[static_cast<std::size_t>(s.knoten)] = static_cast<int>(daten.size()) - 1;
        hoch(static_cast<int>(daten.size()) - 1);
    }
    void pop() {
        const int letzte = static_cast<int>(daten.size()) - 1;
        tauschen(0, letzte);
        pos[static_cast<std::size_t>(daten[static_cast<std::size_t>(letzte)].knoten)] = -1;
        daten.pop_back();
        if (!daten.empty()) { runter(0); }
    }
    void neuSortieren(int h) {
        const int p = pos[static_cast<std::size_t>(h)];
        hoch(p);
        runter(pos[static_cast<std::size_t>(h)]);
    }
};

// Ergebnis: die Knoten vom ZIEL zum Start (path_begin .. path_inc), leer ohne Erfolg.
std::vector<int> aStern(const NavNetz& n, int start, int ende, const Akteur& akt) {
    const std::size_t zahl = n.knoten.size();
    std::vector<SuchKnoten> besucht;
    std::vector<int> knotenBesuch(zahl, -1);
    std::vector<bool> zu(zahl, false);
    OffeneListe offen(zahl);
    int vorher = -1;   // mPrevIndex
    // get_next() fuer den Start
    SuchKnoten next;
    next.knoten = start;
    next.zumZiel = 0.0F;
    next.vomStart = 0.0F;
    next.elternBesuch = -1;
    zu[static_cast<std::size_t>(start)] = true;
    offen.push(next);
    const auto erfolg = [&]() { return ende != 0 && vorher != -1 && vorher == ende; };
    while (!offen.daten.empty() && !erfolg()) {
        // visit(open.top())
        const SuchKnoten oben = offen.daten[0];
        vorher = oben.knoten;
        besucht.push_back(oben);
        knotenBesuch[static_cast<std::size_t>(vorher)] = static_cast<int>(besucht.size()) - 1;
        zu[static_cast<std::size_t>(vorher)] = true;
        next.elternBesuch = static_cast<int>(besucht.size()) - 1;
        offen.pop();
        for (const NavNetz::Nachbar& nb : n.links[static_cast<std::size_t>(vorher)]) {
            const int kante = nb.kante;
            if (kante == -1 || kanteGueltig(n.kanten[static_cast<std::size_t>(kante)], akt, ende)) {
                const int ni = nb.knoten;
                next.knoten = ni;
                next.zumZiel = abstand(n.knoten[static_cast<std::size_t>(ni)].punkt, n.knoten[static_cast<std::size_t>(ende)].punkt);
                next.vomStart = kantenKosten(n, n.kanten[static_cast<std::size_t>(kante)], ni);
                if (next.elternBesuch != -1) { next.vomStart += besucht[static_cast<std::size_t>(next.elternBesuch)].vomStart; }
                const float kosten = next.schaetzung();
                if (offen.benutzt(ni)) {
                    SuchKnoten& alt = offen.daten[static_cast<std::size_t>(offen.pos[static_cast<std::size_t>(ni)])];
                    if (kosten < alt.schaetzung()) {
                        alt = next;
                        offen.neuSortieren(ni);
                    }
                } else if (zu[static_cast<std::size_t>(ni)]) {
                    const int vb = knotenBesuch[static_cast<std::size_t>(ni)];
                    const float bisher = vb != -1 ? besucht[static_cast<std::size_t>(vb)].schaetzung() : -1.0F;
                    if (kosten < bisher) {
                        knotenBesuch[static_cast<std::size_t>(ni)] = -1;   // reopen_next_index
                        zu[static_cast<std::size_t>(ni)] = false;
                        offen.push(next);
                    }
                } else {
                    offen.push(next);
                }
            }
        }
    }
    std::vector<int> pfad;
    if (!erfolg()) { return pfad; }
    for (int v = static_cast<int>(besucht.size()) - 1; v != -1; v = besucht[static_cast<std::size_t>(v)].elternBesuch) {
        pfad.push_back(besucht[static_cast<std::size_t>(v)].knoten);
    }
    return pfad;
}
}  // namespace

bool navAStar(const NavNetz& n, int a, int b, std::vector<int>* pfad, bool springen) {
    if (a <= 0 || b <= 0 || a >= static_cast<int>(n.knoten.size()) || b >= static_cast<int>(n.knoten.size())) {
        return false;
    }
    Akteur akt;
    akt.da = true;
    akt.groesse = 1;
    akt.springen = springen;   // rc605: is_valid fuer Springer (g_navigator.cpp:551-556 MD)
    if (static_cast<int>(n.region.size()) > 0 && n.regionZahl > 0 && !gleicheRegionKante(n, a, b, akt)) { return false; }
    std::vector<int> r = aStern(n, a, b, akt);
    if (r.empty()) { return false; }
    if (pfad != nullptr) {
        pfad->assign(r.rbegin(), r.rend());
    }
    return true;
}

// =============================================================================
// Laufen
// =============================================================================
namespace {

int timerDone(int bis, int jetzt) { return bis == kNavNie || bis < jetzt; }   // TIMER_Done (G_Timer.cpp:357)

struct Lauf {
    const NavWelt& welt;
    const NavNetz* netz;
    const LaufWerte& w;
    LaufZustand& z;
    int jetzt = 0;   // level.time
    Akteur akt;
    NavVec mins{};
    NavVec maxs{};
    // SSteerUser
    NavVec sPos{};
    NavVec sVel{};
    float sSpeed = 0.0F;
    float sMaxSpeed = 0.0F;
    NavVec sSteering{};
    NavVec sSeek{};
    float sDistanz = 0.0F;
    NavVec sProjFwd{};
    NavVec sProjSide{};
    int sIgnore = 0;
    // Ergebnis des Denkbilds
    int stueck = 0;
    NavVec richtung{};
    // rc601 (bewegung, teil 3): wohin die Spuren dieses Denkbilds reichten
    // (LaufTakt::spurMin ...) und ob is_valid eine Tuer-/Wandkante fragte.
    NavVec spMin{1.0e30F, 1.0e30F, 1.0e30F};
    NavVec spMax{-1.0e30F, -1.0e30F, -1.0e30F};
    NavVec kpMin{1.0e30F, 1.0e30F, 1.0e30F};
    NavVec kpMax{-1.0e30F, -1.0e30F, -1.0e30F};
    bool kantenGefragt = false;
    // Jede Spur dieses Denkbilds geht hierueber: mit der Zeit (die Mover dann,
    // NavWelt::spurZeit) und in die Huelle.
    NavSpurFn spurF;
    NavSpur spurMitZeit(const NavVec& a, const NavVec& mi, const NavVec& ma, const NavVec& b, int ign, std::uint32_t m) {
        // SV_Trace (sv_world.cpp): clip.boxmins/boxmaxs = der Kasten um Start
        // und Ende, je 1 weiter - nur Entities darin werden geprueft.
        for (std::size_t k = 0; k < 3; ++k) {
            const float lo = std::min(a[k], b[k]) + mi[k] - 1.0F;
            const float hi = std::max(a[k], b[k]) + ma[k] + 1.0F;
            spMin[k] = std::min(spMin[k], lo);
            spMax[k] = std::max(spMax[k], hi);
            if ((m & kNavBody) != 0U) {
                kpMin[k] = std::min(kpMin[k], lo);
                kpMax[k] = std::max(kpMax[k], hi);
            }
        }
        NavSpur r = welt.spurZeit ? welt.spurZeit(a, mi, ma, b, ign, m, akt.t) : (welt.spur ? welt.spur(a, mi, ma, b, ign, m) : frei(b));
        // rc601 (bewegung, teil 3): die anderen Figuren - wie die Entities in
        // SV_Trace nach der Welt, die naechste Beruehrung gewinnt.
        if (welt.koerper != nullptr && (m & kNavBody) != 0U && !r.allsolid && r.fraction > 0.0F) {
            for (const NavKoerperKasten& k : *welt.koerper) {
                if (kNavKoerperBasis + k.id == ign) { continue; }
                NavVec lo{};
                NavVec hi{};
                for (std::size_t i = 0; i < 3; ++i) {
                    lo[i] = k.ort[i] + k.mins[i];
                    hi[i] = k.ort[i] + k.maxs[i];
                }
                const NavSpur t = kastenGegenKasten(a, mi, ma, b, lo, hi);
                if (t.allsolid) {
                    if (!r.allsolid) { r.entity = kNavKoerperBasis + k.id; }
                    r.allsolid = true;
                } else if (t.startsolid) {
                    if (!r.startsolid) { r.entity = kNavKoerperBasis + k.id; }
                    r.startsolid = true;
                }
                if (t.fraction < r.fraction) {
                    const bool alt = r.startsolid;
                    r.fraction = t.fraction;
                    r.endpos = t.endpos;
                    r.normal = t.normal;
                    r.contents = kNavBody;
                    r.entity = kNavKoerperBasis + k.id;
                    if (t.allsolid) { r.allsolid = true; }
                    if (alt) { r.startsolid = true; }
                }
                if (r.allsolid) { break; }
            }
        }
        return r;
    }
    // CM_TraceThroughBrush (cm_trace.cpp MD) gegen den Kasten einer Figur
    // (CM_TempBoxModel: sechs achsparallele Ebenen), mit dem Kasten der Spur
    // und SURFACE_CLIP_EPSILON 0,125.
    static NavSpur kastenGegenKasten(const NavVec& a, const NavVec& mi, const NavVec& ma, const NavVec& b, const NavVec& lo,
                                     const NavVec& hi) {
        constexpr float kEps = 0.125F;
        NavSpur r;
        r.endpos = b;
        float rein = -1.0F;
        float raus = 1.0F;
        bool startDraussen = false;
        bool endeDraussen = false;
        NavVec normale{};
        for (std::size_t ax = 0; ax < 3; ++ax) {
            for (int sg = 0; sg < 2; ++sg) {
                const float n = sg == 0 ? 1.0F : -1.0F;
                // dist - DotProduct(offsets[signbits], normal)
                const float dist = sg == 0 ? hi[ax] - mi[ax] : -lo[ax] + ma[ax];
                const float d1 = n * a[ax] - dist;
                const float d2 = n * b[ax] - dist;
                if (d2 > 0.0F) { endeDraussen = true; }
                if (d1 > 0.0F) { startDraussen = true; }
                if (d1 > 0.0F && (d2 >= kEps || d2 >= d1)) { return r; }
                if (d1 <= 0.0F && d2 <= 0.0F) { continue; }
                if (d1 > d2) {
                    float f = (d1 - kEps) / (d1 - d2);
                    if (f < 0.0F) { f = 0.0F; }
                    if (f > rein) {
                        rein = f;
                        normale = {0.0F, 0.0F, 0.0F};
                        normale[ax] = n;
                    }
                } else {
                    float f = (d1 + kEps) / (d1 - d2);
                    if (f > 1.0F) { f = 1.0F; }
                    if (f < raus) { raus = f; }
                }
            }
        }
        if (!startDraussen) {
            r.startsolid = true;
            if (!endeDraussen) {
                r.allsolid = true;
                r.fraction = 0.0F;
                r.endpos = a;
            }
            return r;
        }
        if (rein < raus && rein > -1.0F && rein < 1.0F) {
            if (rein < 0.0F) { rein = 0.0F; }
            r.fraction = rein;
            r.normal = normale;
            for (std::size_t i = 0; i < 3; ++i) { r.endpos[i] = a[i] + rein * (b[i] - a[i]); }
        }
        return r;
    }

    Lauf(const NavWelt& wl, const LaufWerte& wr, LaufZustand& zs) : welt(wl), netz(wl.netz.get()), w(wr), z(zs) {
        spurF = [this](const NavVec& a, const NavVec& mi, const NavVec& ma, const NavVec& b, int ign, std::uint32_t m) {
            return spurMitZeit(a, mi, ma, b, ign, m);
        };
        akt.mover = wl.mover.get();
        akt.gefragt = &kantenGefragt;
        mins = {-w.halbBreite, -w.halbBreite, kDefaultMins2};
        // Pruefung 3: PM_SetBounds nimmt gent->maxs - geduckt die crouchheight
        maxs = {w.halbBreite, w.halbBreite, zs.geduckt ? w.hockHoehe : w.hoeheOben};
        akt.da = true;
        akt.springen = w.kannSpringen;   // rc605
        // NAV::ClassifyEntSize (g_navigator.cpp:3654)
        akt.groesse = (w.halbBreite > kScMediumRadius || w.hoeheOben > kScMediumHeight) ? 2 : 1;
    }
    [[nodiscard]] bool hatNetz() const { return netz != nullptr && netz->zahlKanten() > 0; }
    [[nodiscard]] const NavKnoten& knoten(int h) const { return netz->knoten[static_cast<std::size_t>(h)]; }
    [[nodiscard]] const NavKante& kante(int h) const { return netz->kanten[static_cast<std::size_t>(h)]; }

    // --- NAV ----------------------------------------------------------------
    [[nodiscard]] bool gleicheRegion(int a, int b) const {
        // NAV::InSameRegion(A, B) (g_navigator.cpp:3149) - ohne Akteur
        if (netz == nullptr || netz->regionZahl <= 0) { return true; }
        if (a == 0 || b == 0) { return false; }
        if (a == b) { return true; }
        if (a < 0) { a = kante(-a).a; }
        if (b < 0) { b = kante(-b).a; }
        Akteur ohne;
        // rc601 (bewegung, teil 3): ohne mActor, aber mit dem Stand der Mover.
        ohne.mover = akt.mover;
        ohne.t = akt.t;
        ohne.gefragt = akt.gefragt;
        return gleicheRegionKante(*netz, a, b, ohne);
    }
    // NAV::GetNearestNode(position, previous, goal, ...) (g_navigator.cpp:2345)
    [[nodiscard]] int naechster(const NavVec& pos, int vorher, int ziel) const {
        if (!hatNetz()) { return 0; }
        const NavNetz::Zelle* c = netz->zelleBei(pos[0], pos[1]);
        if (c == nullptr || (c->knoten.empty() && c->kanten.empty())) { return 0; }
        struct Sort {
            int h = 0;
            float d = 0.0F;
            bool imRadius = false;
        };
        // mNearestNavSort: ein Puffer je Thread statt einer neuen Liste je
        // Aufruf (das wird in jedem Denkbild gefragt).
        thread_local std::vector<Sort> liste;
        liste.clear();
        liste.reserve(static_cast<std::size_t>(kNodesPerCell));
        for (std::size_t i = 0; i < c->knoten.size() && static_cast<int>(liste.size()) < kNodesPerCell; ++i) {
            const int h = c->knoten[i];
            const NavKnoten& k = knoten(h);
            Sort s;
            s.h = h;
            s.d = abstand2(k.punkt, pos);
            s.imRadius = s.d < k.radius * k.radius;
            const float zOff = std::fabs(k.punkt[2] - pos[2]);
            if (zOff > kViewRange / 4.0F) { continue; }
            if (zOff > 30.0F) { s.d += zOff * zOff; }
            if (s.d > kViewRange * kViewRange) { continue; }
            if (k.insel) { s.d *= 3.0F; }
            if (vorher != 0 && vorher != h && !gleicheRegion(vorher, h)) { s.d += 100.0F * 100.0F; }
            if (vorher > 0 && vorher != h && netz->kanteZwischen(vorher, h) == 0) { s.d += 200.0F * 200.0F; }
            if (ziel != 0 && ziel != h && !gleicheRegion(ziel, h)) { s.d += 300.0F * 300.0F; }
            liste.push_back(s);
        }
        // Abkuerzung, Ergebnis gleich: ist der naechste Eintrag eindeutig (kein
        // anderer gleich weit) und im Radius oder sichtbar, liefert ihn auch
        // die sortierte Liste zuerst - sonst die volle Sortierung.
        if (!liste.empty()) {
            std::size_t best = 0;
            bool eindeutig = true;
            for (std::size_t i = 1; i < liste.size(); ++i) {
                if (liste[i].d < liste[best].d) {
                    best = i;
                    eindeutig = true;
                } else if (liste[i].d == liste[best].d) {
                    eindeutig = false;
                }
            }
            if (eindeutig) {
                const Sort& s = liste[best];
                if (s.imRadius || sichtFrei(spurF, pos, knoten(s.h).punkt, true)) { return s.h; }
            }
        }
        heapSortieren(liste, [](const Sort& a, const Sort& b) { return a.d < b.d; });
        for (const Sort& s : liste) {
            if (s.imRadius) { return s.h; }
            if (sichtFrei(spurF, pos, knoten(s.h).punkt, true)) { return s.h; }
        }
        liste.clear();
        for (std::size_t i = 0; i < c->kanten.size() && static_cast<int>(liste.size()) < kNodesPerCell; ++i) {
            const int h = c->kanten[i];
            const NavKante& k = kante(h);
            const NavVec mitte = mal(plus(knoten(k.a).punkt, knoten(k.b).punkt), 0.5F);
            Sort s;
            s.h = h;
            s.d = abstand2(mitte, pos);
            const float zOff = std::fabs(mitte[2] - pos[2]);
            if (zOff > kViewRange / 4.0F) { continue; }
            if (zOff > 30.0F) { s.d += zOff * zOff; }
            if (s.d > kViewRange * kViewRange) { continue; }
            liste.push_back(s);
        }
        heapSortieren(liste, [](const Sort& a, const Sort& b) { return a.d < b.d; });
        for (const Sort& s : liste) {
            const NavKante& k = kante(s.h);
            NavVec p = pos;
            const float anteil = aufGerade(p, knoten(k.a).punkt, knoten(k.b).punkt);
            if (anteil > 0.0F && anteil < 1.0F && sichtFrei(spurF, pos, p, true)) { return -s.h; }
        }
        return 0;
    }
    // GetNearestNode(ent, forceRecalcNow, goal) (g_navigator.cpp:2316) fuer die Figur
    int figurKnoten(bool sofort, int ziel) {
        if (z.wegpunkt == 0 || sofort || jetzt > z.wegpunktBis) {
            if (z.wegpunkt != 0) { z.letzterWegpunkt = z.wegpunkt; }
            z.wegpunkt = naechster(z.ort, z.wegpunkt, ziel);
            z.wegpunktBis = jetzt + 1000;
        }
        return z.wegpunkt;
    }
    // ... und fuer tempGoal
    int zielKnoten(bool sofort) {
        if (z.zielWegpunkt == 0 || sofort || jetzt > z.zielWegpunktBis) {
            if (z.zielWegpunkt != 0) { z.zielLetzterWegpunkt = z.zielWegpunkt; }
            z.zielWegpunkt = naechster(w.ziel, z.zielWegpunkt, 0);
            z.zielWegpunktBis = jetzt + 1000;
        }
        return z.zielWegpunkt;
    }
    [[nodiscard]] NavVec knotenOrt(int h) const {
        // NAV::GetNodePosition (g_navigator.cpp:3620)
        if (h == 0 || netz == nullptr) { return {0, 0, 0}; }
        return h > 0 ? knoten(h).punkt : knoten(kante(-h).a).punkt;
    }
    [[nodiscard]] bool nachbarn(int a, int b) const {
        // NAV::OnNeighboringPoints (g_navigator.cpp:3189)
        if (a == b) { return true; }
        if (a <= 0 || b <= 0 || netz == nullptr) { return false; }
        const int e = netz->kanteZwischen(a, b);
        return e > 0 && !kante(e).hat(NavKante::Springen) && !kante(e).hat(NavKante::Fliegen) &&
               kante(e).laenge < kSafeNeighboringPointDist;
    }
    [[nodiscard]] bool imSicherenRadius(const NavVec& at, int atNode, int zielNode) const {
        // NAV::InSafeRadius (g_navigator.cpp:3251)
        if (atNode <= 0 || netz == nullptr) { return false; }
        if (abstand(at, knotenOrt(atNode)) < knoten(atNode).radius) { return true; }
        if (zielNode > 0 && atNode != zielNode) {
            if (abstand(at, knotenOrt(zielNode)) < knoten(zielNode).radius) { return true; }
            const int e = netz->kanteZwischen(atNode, zielNode);
            if (e > 0) {
                const NavKante& k = kante(e);
                if (!k.hat(NavKante::Fliegen) && !k.hat(NavKante::Springen) && kanteGueltig(k, akt, zielNode)) {
                    const float d = abstandZurStrecke(at, knoten(k.a).punkt, knoten(k.b).punkt);
                    return k.hat(NavKante::GroesseGross) ? d < kScLargeRadius : d < kScMediumRadius;
                }
            }
        }
        return false;
    }
    // MoveTrace(actor, goal, IgnoreAllEnts) (g_navigator.cpp:911)
    bool figurGehFrei(const NavVec& ziel, bool ohneKoerper, NavSpur* aus = nullptr) const {
        NavVec m = mins;
        m[2] += kStepSize;
        return gehFrei(spurF, z.ort, ziel, m, maxs, kNavKeineEntity, true, true, ohneKoerper, aus);
    }
    [[nodiscard]] bool hatPfad(int ziel) const {
        // NAV::HasPath (g_navigator.cpp:3491)
        return z.pfadDa && z.pfadErfolg && z.pfadGroesse > 0 && (ziel == 0 || z.pfadEnde == ziel);
    }
    void pfadLoeschen() {
        z.pfadDa = false;
        z.pfad.reset();
        z.pfadGroesse = 0;
    }
    [[nodiscard]] const NavPfadPunkt& pfadPunkt(int i) const { return (*z.pfad)[static_cast<std::size_t>(i)]; }

    // NAV::FindPath (g_navigator.cpp:2698)
    bool pfadFinden(int ziel) {
        if (ziel == 0) { return false; }
        int start = figurKnoten(true, ziel);
        if (start == 0) { return false; }
        if (start < 0) { start = kante(-start).a; }   // Q_irand(0,1): fest mNodeA
        if (ziel < 0) { ziel = kante(-ziel).a; }
        if (!z.pfadDa) {
            z.pfadDa = true;
            z.pfadEnde = 0;
            z.pfadErfolg = false;
            z.pfadAStarBis = 0;
            z.pfad.reset();
            z.pfadGroesse = 0;
        }
        if (z.pfadEnde == ziel && jetzt < z.pfadAStarBis) { return z.pfadErfolg; }
        z.pfadEnde = ziel;
        if (netz->regionZahl > 0 && !gleicheRegionKante(*netz, start, ziel, akt)) {
            z.pfadErfolg = false;
            return false;
        }
        const std::vector<int> knotenPfad = aStern(*netz, start, ziel, akt);
        z.pfadAStarBis = jetzt + kAStarWiederMs;
        z.pfadErfolg = !knotenPfad.empty();
        if (!z.pfadErfolg) { return false; }
        NavVec at = z.ort;
        float atZeit = static_cast<float>(jetzt);
        float atTempo = w.maxTempo;   // wie STEER::Activate (SCF_RUNNING/WALKING, BUTTON_WALKING)
        atTempo *= 0.001F;
        atTempo *= 0.25F;
        const float minR = std::min(mins[0], mins[1]);
        const float maxR = std::max(maxs[0], maxs[1]);
        float radius = std::max(std::fabs(minR), maxR);
        if (radius > 20.0F) { radius = 20.0F; }
        auto pfad = std::make_shared<std::vector<NavPfadPunkt>>();
        NavPfadPunkt pp;
        for (const int k : knotenPfad) {
            if (static_cast<int>(pfad->size()) >= kMaxPathSize) { break; }
            pp.knoten = k;
            pp.punkt = knoten(k).punkt;
            pp.tempo = atTempo;
            pp.abbremsRadius = 0.0F;
            float erreicht = std::max(radius * 3.0F, knoten(k).radius * 0.40F);
            if (knoten(k).schwebend) { erreicht = 20.0F; }
            pp.erreichtRadius2 = erreicht * erreicht;
            pp.abstand = 0.0F;
            pp.eta = 0.0F;
            pfad->push_back(pp);
        }
        // "Last Point On The Path Always Gets A Slowing Radius" - mit dem
        // Radius von PPoint.mNode, also dem zuletzt eingetragenen Punkt (dem
        // START), nicht dem Ziel: so steht es in der Engine.
        (*pfad)[0].abbremsRadius = std::max(70.0F, knoten(pp.knoten).radius * 0.75F);
        const float er0 = std::max(radius, knoten(pp.knoten).radius * 0.15F);
        (*pfad)[0].erreichtRadius2 = er0 * er0;
        const int kantenZahl = static_cast<int>(pfad->size()) - 1;
        for (int e = 0; e < kantenZahl; ++e) {
            const NavVec a = (*pfad)[static_cast<std::size_t>(e)].punkt;
            const NavVec b = (*pfad)[static_cast<std::size_t>(e + 1)].punkt;
            NavVec aufKante = at;
            const float anteil = aufStrecke(aufKante, a, b);
            const float d = abstand(aufKante, at);
            if (anteil > 0.1F && anteil < 0.9F) {
                if (d < radius || (d < radius * 20.0F && gehFrei(spurF, at, aufKante, mins, maxs, kNavKeineEntity, true,
                                                               true, false))) {
                    pfad->resize(static_cast<std::size_t>(e + 2));
                    (*pfad)[static_cast<std::size_t>(e + 1)].punkt = aufKante;
                    break;
                }
            }
        }
        for (int i = static_cast<int>(pfad->size()) - 1; i > -1; --i) {
            NavPfadPunkt& p = (*pfad)[static_cast<std::size_t>(i)];
            NavVec zuNaechstem = minus(p.punkt, at);
            if (std::fabs(zuNaechstem[2]) > kZCullOffset) { zuNaechstem[2] = 0.0F; }
            p.abstand = norm(zuNaechstem);
            p.eta = p.abstand / p.tempo;
            p.eta += atZeit;
            if (i != 0 && !knoten(p.knoten).schwebend) {
                NavVec weiter = minus((*pfad)[static_cast<std::size_t>(i - 1)].punkt, p.punkt);
                if (std::fabs(weiter[2]) > kZCullOffset) { weiter[2] = 0.0F; }
                const float weiterAbstand = norm(weiter);
                const float dot = punkt(weiter, zuNaechstem);
                if ((weiterAbstand > 150.0F && p.abstand > 150.0F && dot < 0.64F) || (weiterAbstand > 30.0F && dot < 0.5F)) {
                    p.abbremsRadius = std::max(40.0F, knoten(p.knoten).radius);   // "Force A Stop Here"
                }
            }
            atZeit = p.eta;
            at = p.punkt;
        }
        z.pfad = pfad;
        z.pfadGroesse = static_cast<int>(pfad->size());
        return z.pfadErfolg;
    }
    // NAV::UpdatePath (g_navigator.cpp:3406)
    bool pfadAktualisieren(int ziel) {
        if (!z.pfadDa || !z.pfadErfolg || z.pfadGroesse == 0) { return false; }
        bool erreichtIrgendwas = false;
        bool drin = false;
        do {
            const NavPfadPunkt& p = pfadPunkt(z.pfadGroesse - 1);
            NavVec d = minus(p.punkt, z.ort);
            if (std::fabs(z.ort[2] - p.punkt[2]) < kZCullOffset) { d[2] = 0.0F; }
            drin = laenge2(d) < p.erreichtRadius2;
            if (drin) {
                erreichtIrgendwas = true;
                --z.pfadGroesse;
            }
        } while (drin && z.pfadGroesse > 0);
        if (z.pfadGroesse == 0) { return false; }
        if (erreichtIrgendwas && ziel != 0 && z.pfadEnde != ziel) { return false; }
        if (pfadPunkt(z.pfadGroesse - 1).eta < static_cast<float>(jetzt)) {
            const int ende = z.pfadEnde;
            if (ende == 0) {
                pfadLoeschen();
                return false;
            }
            z.pfadEnde = 0;
            if (!pfadFinden(ende)) {
                z.pfadEnde = ende;
                return false;
            }
            return true;
        }
        return true;
    }

    // --- STEER ----------------------------------------------------------------
    void aktivieren() {
        // STEER::Activate (g_navigator.cpp:3942)
        sPos = z.ort;
        sVel = z.tempoVek;
        sSpeed = laenge(sVel);
        sMaxSpeed = w.maxTempo;
        sSteering = {0, 0, 0};
        z.tempo = 0;   // actor->client->ps.speed = 0
        sProjFwd = plus(sPos, mal(sVel, 1.0F));
        sProjSide = umsetzen(mal(sVel, 0.3F), sPos, z.seiteAusweichen == kSideLeft ? 40.0F : -40.0F);
    }
    void stop(float gewicht = 1.0F) {
        // STEER::Stop (g_navigator.cpp:4601)
        sDistanz = 0.0F;
        sSteering = plus(sSteering, mal(minus(NavVec{0, 0, 0}, sVel), gewicht));
    }
    float seek(const NavVec& ort, float abbremsen, float gewicht = 1.0F, float wunsch = 0.0F) {
        // STEER::Seek (g_navigator.cpp:4655)
        sSeek = ort;
        NavVec dv = minus(sSeek, sPos);
        if (std::fabs(dv[2]) < 10.0F) { dv[2] = 0.0F; }
        sDistanz = sicherNorm(dv);
        if (sDistanz > 0.0F) {
            float tempo = wunsch != 0.0F ? wunsch : sMaxSpeed;
            if (abbremsen != 0.0F && sDistanz < abbremsen) { tempo *= sDistanz / abbremsen; }
            dv = mal(dv, tempo);
        } else {
            dv = {0, 0, 0};
        }
        sSteering = plus(sSteering, mal(minus(dv, sVel), gewicht));
        richtung = ort;
        return sDistanz;
    }
    [[nodiscard]] bool erreicht(const NavVec& ziel, float r) const {
        // STEER::Reached (g_navigator.cpp:5415): absmin/absmax mit dem
        // Epsilon von SV_LinkEntity (sv_world.cpp:290-301)
        const NavVec absMin{z.ort[0] + mins[0] - 1.0F, z.ort[1] + mins[1] - 1.0F, z.ort[2] + mins[2] - 1.0F};
        const NavVec absMax{z.ort[0] + maxs[0] + 1.0F, z.ort[1] + maxs[1] + 1.0F, z.ort[2] + maxs[2] + 1.0F};
        return abstand2(ziel, z.ort) < r * r || (groesserAlle(ziel, absMin) && kleinerAlle(ziel, absMax));
    }
    // TestCollision (g_navigator.cpp:5092) - gegen die Welt und Brush-Entities;
    // andere Figuren kennt die Spur nicht.
    bool kollision(const NavVec& projTempo, float projSpeed, int seite, float gewicht) {
        NavSpur s;
        bool sicher = seite == kSideNone ? figurGehFrei(sProjFwd, false, &s) : figurGehFrei(sProjSide, false, &s);
        // "Doors Are Always Safe" (die Ignore-Entity ist eine Figur - die
        // Spur kennt keine Figuren).
        if (s.entity >= 0 && welt.istTuer && welt.istTuer(s.entity)) { sicher = true; }
        if (s.entity != kNavKeineEntity && s.entity != kNavWeltEntity && s.entity == sIgnore) { sicher = true; }
        NavVec normale = s.normal;
        NavVec kontakt = s.endpos;
        if (!sicher && seite == kSideNone) {
            // rc601 (bewegung, teil 3): "Contact moving / standing"
            // (g_navigator.cpp:5118-5163 MD) - die Spur traf eine Figur.
            const NavKoerperKasten* gegen = nullptr;
            if (s.entity >= kNavKoerperBasis && welt.koerper != nullptr) {
                for (const NavKoerperKasten& k : *welt.koerper) {
                    if (kNavKoerperBasis + k.id == s.entity) { gegen = &k; }
                }
            }
            if (gegen != nullptr) {
                const float kontaktTempo = laenge(gegen->tempo);
                if (kontaktTempo > 0.01F) {
                    if (kontaktTempo < projSpeed) {
                        NavVec meine = projTempo;
                        NavVec seine = gegen->tempo;
                        norm(seine);
                        norm(meine);
                        const float aehnlich = std::fabs(punkt(meine, seine));
                        if (aehnlich > 0.5F) {
                            NavVec wunsch = sVel;
                            kappen(wunsch, kontaktTempo);   // mDesiredVelocity.Truncate(ContactSpeed)
                            sSteering = plus(sSteering, mal(minus(wunsch, projTempo), aehnlich));
                            sIgnore = s.entity;   // "So The Side Trace Does Not Care About This Guy"
                            sicher = true;
                        }
                    }
                } else {
                    const NavVec naechste = hatPfad(0) ? pfadPunkt(z.pfadGroesse - 1).punkt : sSeek;
                    NavVec absMin{};
                    NavVec absMax{};
                    for (std::size_t i = 0; i < 3; ++i) {
                        // absmin/absmax mit dem Epsilon von SV_LinkEntity
                        absMin[i] = gegen->ort[i] + gegen->mins[i] - 1.0F;
                        absMax[i] = gegen->ort[i] + gegen->maxs[i] + 1.0F;
                    }
                    if (groesserAlle(naechste, absMin) && kleinerAlle(naechste, absMax)) {
                        sSteering = minus(sSteering, projTempo);
                        sIgnore = s.entity;
                        sicher = true;   // "We Don't Want To Try And Steer Around"
                    }
                }
            }
            if (!sicher && normale[2] > 0.0F && normale[2] < kMinWalkNormal) { sicher = true; }
            if (!sicher) {
                NavVec projRichtung = projTempo;
                norm(projRichtung);
                // ContactNormal.Cross(CVec3::mZ)
                const NavVec n0 = normale;
                normale = {n0[1] * 1.0F - n0[2] * 0.0F, n0[2] * 0.0F - n0[0] * 1.0F, n0[0] * 0.0F - n0[1] * 0.0F};
                if (z.letzteSeite != kSideNone && z.seiteBis < jetzt) {
                    z.letzteSeite = kSideNone;
                    z.seiteBis = jetzt + kSideLockedTimerMitte;
                }
                if (z.letzteSeite == kSideRight || (z.letzteSeite == kSideNone && punkt(normale, projRichtung) < 0.0F)) {
                    normale = mal(normale, -1.0F);
                    z.letzteSeite = kSideRight;
                } else {
                    z.letzteSeite = kSideLeft;
                }
                normale[2] = 0.0F;
                normale = mal(normale, projSpeed * gewicht * 0.5F);
                kontakt = plus(kontakt, normale);
                // STEER::Seek(actor, ContactPoint, weight): das Gewicht landet
                // im Parameter slowingDistance - so steht es in der Engine.
                const NavVec merk = richtung;
                seek(kontakt, gewicht);
                richtung = merk;
            }
        } else if (sicher && seite == kSideNone) {
            z.letzteSeite = kSideNone;
        }
        return !sicher;
    }
    float ausweichen() {
        // STEER::AvoidCollisions (g_navigator.cpp:5293)
        sIgnore = -5;
        NavVec projSteering = sSteering;
        NavVec projVel = sVel;
        float projSpeed = sSpeed;
        const float newtons = kappen(projSteering, 150.0F);
        if (newtons > 1E-10F) {
            projVel = plus(projVel, projSteering);
            projSpeed = kappen(projVel, sMaxSpeed);
        }
        if (projSpeed > 0.01F) {
            const NavVec seitlich = umsetzen(projVel, {0, 0, 0}, z.seiteAusweichen == kSideLeft ? 40.0F : -40.0F);
            sProjFwd = plus(sPos, mal(projVel, 1.0F));
            sProjSide = plus(sPos, mal(seitlich, 0.3F));
            const bool vorn = kollision(projVel, projSpeed, kSideNone, 1.0F);
            const bool seite = kollision(projVel, projSpeed, z.seiteAusweichen, 0.5F);
            if (!seite) { z.seiteAusweichen = z.seiteAusweichen == kSideLeft ? kSideRight : kSideLeft; }
            if (vorn || seite) { return projSpeed; }
        }
        return 0.0F;
    }
    // STEER::SafeToGoTo (g_navigator.cpp:4337)
    bool sicherHin(const NavVec& zielPos, int zielNode) {
        const int figurNode = figurKnoten(true, zielNode);
        const float d = abstand(z.ort, zielPos);
        if (d < 110.0F && std::fabs(zielPos[2] - z.ort[2]) < 50.0F) { return true; }
        if (d < 500.0F) {
            if (nachbarn(figurNode, zielNode) && imSicherenRadius(z.ort, figurNode, zielNode) &&
                imSicherenRadius(zielPos, zielNode, figurNode)) {
                return true;
            }
            if (d < 400.0F) {
                if (!timerDone(z.safeDauerBis, jetzt)) { return true; }
                if (timerDone(z.safeCheckBis, jetzt)) {
                    z.safeCheckBis = jetzt + 1500;
                    if (figurGehFrei(zielPos, true)) { z.safeDauerBis = jetzt + 2000; }
                }
            }
        }
        return false;
    }
    // STEER::GoTo(actor, target, reachedRadius) (g_navigator.cpp:4407)
    bool steerHin() {
        if (erreicht(w.ziel, w.zielRadius)) {
            pfadLoeschen();
            stop();
            return true;
        }
        const int zn = zielKnoten(false);
        if (!sicherHin(w.ziel, zn)) { return false; }
        pfadLoeschen();
        stueck = 0;
        seek(w.ziel, w.zielRadius * 4.0F);   // Persue: tempGoal hat keinen client
        // rc605: "if (avoidResult != 0.0f) Blocked(actor, target)"
        // (g_navigator.cpp:4462-4468 MD) - target ist das tempGoal.
        if (ausweichen() != 0.0F) { blockiertZiel(); }
        return true;
    }
    // --- rc605: STEER::Blocked (g_navigator.cpp:4563-4585 MD) ----------------
    // suser.mBlocked gilt fuer dieses Denkbild (STEER::Activate loescht es,
    // 3981); STEER::DeActivate macht daraus NPCAI_BLOCKED.
    bool blockJetzt = false;
    bool blockJetztEnt = false;
    NavVec blockJetztOrt{};
    void blockiertZiel() {
        blockJetzt = true;
        blockJetztEnt = true;   // mBlockedTgtEntity = target->s.number (das tempGoal)
        blockJetztOrt = w.ziel;
    }
    void blockiertBei(const NavVec& ort) {
        blockJetzt = true;
        blockJetztEnt = false;   // ENTITYNUM_NONE
        blockJetztOrt = ort;
    }
    // NAV::NextPosition(actor): der naechste Punkt des Pfads.
    [[nodiscard]] NavVec naechsterPfadOrt() const {
        return z.pfadGroesse > 0 ? pfadPunkt(z.pfadGroesse - 1).punkt : w.ziel;
    }
    // STEER::HasBeenBlockedFor (g_navigator.cpp:4588-4592 MD)
    [[nodiscard]] bool blockiertFuer(int dauer) const {
        return z.sprung.blockiert && jetzt - z.sprung.blockiertSeit > dauer;
    }

    // --- rc605: NPC-Spruenge (NPC_move.cpp MD; OpenJK gleich bis auf die
    // Animation, code/game/NPC_move.cpp:59-616) ----------------------------------
    bool sprungJetzt = false;     // NPC_Jump gelang in diesem Denkbild
    NavVec sprungTempo{};
    // NPC_CanTryJump (NPC_move.cpp:327-342): Knockdown und Rolle kommen in
    // einem Weg nicht vor. rc605: SCF_NO_ACROBATICS (Zeile 330, "If Can't Jump
    // At All").
    [[nodiscard]] bool sprungMoeglich() const {
        return w.kannSpringen && !w.keineAkrobatik && !(jetzt < z.sprung.zurueckBis) && !(jetzt < z.sprung.naechsterAb) && !z.sprung.laeuft &&
               z.amBoden;
    }
    // NPC_TryJump(const vec3_t& pos, 0, 0) (NPC_move.cpp:344-381). Q_irand(1000,
    // 2000) fuer jumpNextCheckTime: die Mitte (1500) - nur ein zweiter Versuch
    // haengt daran.
    bool versucheSprungPos(const NavVec& pos) {
        if (!sprungMoeglich()) { return false; }
        z.sprung.naechsterAb = jetzt + 1500;
        z.sprung.ziel = pos;
        // "Can't Try To Jump At A Point In The Air"
        NavVec unten = pos;
        unten[2] += mins[2] * 3.0F;
        const NavSpur boden = spurDurch(spurF, z.sprung.ziel, NavVec{0, 0, 0}, NavVec{0, 0, 0}, unten, kNavKeineEntity, pmMaske());
        if (boden.fraction >= 1.0F) { return false; }
        // jumpTarget = 0; CLASS_ROCKETTROOPER (1200/-1000) fliegt - behaved
        // rechnet keine Flieger (LaufWerte::fallen).
        z.sprung.maxXY = 750.0F;
        z.sprung.maxZ = -450.0F;
        z.sprung.laeuft = false;
        z.sprung.zurueckBis = 0;
        return versucheSprung(false);
    }
    // NPC_TryJump(gentity_t* goal, 0, 0) (NPC_move.cpp:383-411) mit dem tempGoal
    // (blockedTargetEntity) - es hat keinen client. Q_irand(1000, 3000): 2000.
    bool versucheSprungZiel() {
        if (!sprungMoeglich()) { return false; }
        z.sprung.naechsterAb = jetzt + 2000;
        z.sprung.ziel = w.ziel;
        z.sprung.maxXY = 750.0F;
        z.sprung.maxZ = -400.0F;
        z.sprung.laeuft = false;
        z.sprung.zurueckBis = 0;
        return versucheSprung(true);
    }
    // NPC_TryJump() (NPC_move.cpp:536-718)
    bool versucheSprung(bool mitZiel) {
        NavVec ri = minus(z.sprung.ziel, z.ort);
        ri[2] = 0.0F;
        const float abstandXY = vektorNorm(ri);
        const float abstandZ = z.sprung.ziel[2] - z.ort[2];
        if (abstandXY > z.sprung.maxXY || abstandZ < z.sprung.maxZ) { return false; }
        // "Test To See If There Is A Wall Directly In Front Of Actor, If So,
        // Backup Some": NPC_JumpBackingUp laeuft fuer BS_CINEMATIC nicht
        // (OpenJK NPC_RunBehavior prueft BS_CINEMATIC zuerst, NPC.cpp:1855-1867;
        // Movie Duels ruft es gar nicht mehr, NPC.cpp:1710-1745) - die Figur
        // wartet nur jumpBackupTime ab.
        if (timerDone(z.sprung.zurueckSperreBis, jetzt) != 0) {
            const NavVec vor = plus(z.ort, mal(ri, 34.0F));   // NPC_JUMP_PREP_BACKUP_DIST
            const NavSpur tr = spurDurch(spurF, z.ort, NavVec{0, 0, 0}, NavVec{0, 0, 0}, vor, kNavKeineEntity, pmMaske());
            if (tr.fraction < 1.0F || tr.allsolid || tr.startsolid) {
                z.sprung.zurueckBis = jetzt + 1000;
                z.sprung.zurueckSperreBis = jetzt + 5000;
                return true;
            }
        }
        const bool imSprungBereich = std::fabs(abstandZ) > 0.0F || abstandXY > 128.0F;
        if (!imSprungBereich) { return false; }
        // "If There Is Any Chance That This Jump Will Land On An Enemy, Try 8
        // Different Traces Around The Target": minSafeRadius = NPC->maxs[0] *
        // 1.5 + jumpTarget->maxs[0] * 1.5 - das tempGoal traegt als maxs die
        // mins der Figur (NPC_SetMoveGoal, g_nav.cpp:66-68 MD), also 0: der
        // Abstand ist nie kleiner, die acht Versuche kommen nicht vor.
        if (mitZiel) {
            const float r = maxs[0] * 1.5F + mins[0] * 1.5F;
            (void)(abstand2(z.sprung.ziel, w.ziel) < r * r);
        }
        if (sprungBahn(z.sprung.ziel)) {
            // NPC_JumpAnimation/NPC_JumpSound zeigt die Szene (LaufTakt::sprung).
            // rc605 FU4: NPC_JumpAnimation = NPC_SetAnim(SETANIM_BOTH, jumpAnim,
            // SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD) (NPC_move.cpp:506-511 MD,
            // 343-368 OpenJK): beide Timer auf die Laenge (PM_SetAnimFinal,
            // bg_panimate.cpp:6835-6838 MD).
            animSetzen(kSaSprung, true, w.sprungAnimMs);
            z.sprung.zStart = z.ort[2];
            z.sprung.springt = true;   // PMF_JUMPING
            ucmdVor = 0;
            z.sprung.laeuft = true;    // jumpTime = 1
            zBewegung = {0.0F, 0.0F, 0.0F};
            sprungJetzt = true;
            sprungTempo = z.tempoVek;
            return true;
        }
        return false;
    }
    // NPC_Jump (NPC_move.cpp:109-322): rc609 W3b als navNpcSprungBahn herausgeloest (die Sprungkanten des Editors
    // rechnen damit).
    bool sprungBahn(const NavVec& ziel) {
        NavVec tempo{};
        if (!navNpcSprungBahn(spurF, z.ort, mins, maxs, ziel, w.schwerkraft, w.weltSchwerkraft, pmMaske(), &tempo)) { return false; }
        z.tempoVek = tempo;
        return true;
    }
    // --- rc605: NPC_BSJump (NPC_behavior.cpp:717-962 MD; OpenJK gleich ohne
    // die Animationsstile) ------------------------------------------------------
    // jumpState: JS_WAITING 0, JS_FACING 1, JS_CROUCHING 2, JS_JUMPING 3,
    // JS_LANDING 4. Ruft selbst NPC_UpdateAngles (drehen). Gibt true zurueck,
    // wenn UpdateGoal das Ziel erreicht sieht (NPC_ReachedGoal -> TID_MOVE_NAV).
    void bsAnimSetzen(int a) {
        z.sprung.bsAnim = a;
        z.sprung.bsAnimAb = jetzt;
        // rc605 FU4: dieselben Aufrufe auf der Sprungkette - BOTH_CROUCH1 nur
        // SETANIM_LEGS (NPC_behavior.cpp:750 MD), BOTH_INAIR1 SETANIM_BOTH ohne
        // HOLD (899-911), BOTH_LAND1 SETANIM_BOTH mit HOLD (859-884); den Timer
        // der Beine stellt bsSprung selbst (beinTimer).
        if (a == 1) {
            animSetzen(kSaCrouch1, false, -1);
        } else if (a == 2) {
            animSetzen(kSaInAir1, true, 0);
        } else if (a == 3) {
            animSetzen(kSaLand1, true, w.landMs);
        } else {
            z.sprung.beinAnim = kSaKeine;   // "danach waehlt PM_Footsteps"
            z.sprung.beinAnimAb = jetzt;
        }
    }
    // rc605 FU4: PM_SetAnim auf der Sprungkette (PM_SetAnimFinal, bg_panimate.cpp:
    // 6790-6900 MD): dieselbe Animation beginnt ohne SETANIM_FLAG_RESTART nicht
    // neu; HOLD stellt den Timer auf (numFrames - 1) * |frameLerp| (holdMs),
    // ohne HOLD auf 0 (holdMs 0). holdMs < 0: den Timer der Beine nicht anfassen.
    // beide: SETANIM_BOTH, der Oberkoerper zeigt dieselbe Animation (0 = folgt).
    void animSetzen(int code, bool beide, int holdMs) {
        LaufZustand::Sprung& s = z.sprung;
        if (s.beinAnim != code) {
            s.beinAnim = code;
            s.beinAnimAb = jetzt;
        }
        if (holdMs >= 0) { s.beinTimer = holdMs; }
        if (beide) {
            s.torsoGesetztAb = jetzt;   // rc605 (Rest)
            if (holdMs > 0 && code == kSaSprung) {
                // Ein eigener Oberkoerper, solange PM_JumpForDir die Beine aendern kann.
                if (s.torsoAnim != code) { s.torsoAnimAb = jetzt; }
                s.torsoAnim = code;
            } else {
                s.torsoAnim = kSaKeine;
            }
            s.torsoTimer = std::max(0, holdMs);
        }
    }
    // PM_ForceJumpingAnim (bg_pmove.cpp:10161-10186 MD): nur die FORCE-Sprungfolgen
    // (BOTH_FORCEJUMP1, BOTH_FORCEINAIR1, BOTH_FORCELAND1 und ihre BACK/LEFT/RIGHT).
    // rc605 (Rest): bis hier standen BOTH_JUMP1/BOTH_INAIR1 mit darin - die gehoeren
    // zu PM_JumpingAnim (10188 ff.), nicht hierher.
    [[nodiscard]] bool kraftSprungAnim(int code) const {
        return (code == kSaSprung && w.sprungAnimArt == 0) || code == kSaForceLand1 || code == kSaForceInAir1 ||
               code == kSaForceInAirBack1 || code == kSaForceInAirLeft1 || code == kSaForceInAirRight1 ||
               code == kSaForceLandBack1 || code == kSaForceLandLeft1 || code == kSaForceLandRight1;
    }
    // rc605 (Rest): HOLD-Laenge einer Landeanimation (PM_SetAnimFinal).
    [[nodiscard]] int landHalten(int code) const {
        if (code == kSaLand1) { return w.landMs; }
        if (code == kSaForceLand1) { return w.forceLandMs; }
        return (code >= 0 && code < static_cast<int>(w.landeMs.size())) ? w.landeMs[static_cast<std::size_t>(code)] : 0;
    }
    // rc605 (Rest): der Uebergang in den freien Fall - PM_GroundTraceMissed
    // (bg_pmove.cpp:7149-7397 MD; 2865-3135 codeJK2 gleich; OpenJK gleich ohne
    // die Animationsstile) fuer eine Figur, die gerade noch stand
    // (groundEntityNum != ENTITYNUM_NONE): ausser in Rolle, Drehung, Flip oder
    // Spezialsprung (unter den Codes nur der Flip aus NPC_JumpAnimation) die
    // Spur 64 nach unten; trifft sie nichts, bei vz <= 0 (PMF_JUMP_HELD setzen
    // NPCs nie) BOTH_INAIR1 / INAIRBACK1 / INAIRRIGHT1 / INAIRLEFT1 nach der
    // Bewegung gegen die Blickrichtung (Gier), unter FP_LEVITATION die
    // FORCE-Folge (PM_ForceJumpAnimForJumpAnim, 6442 ff.), sonst ohne
    // FP_LEVITATION BOTH_JUMP1 bzw. BOTH_JUMPBACK1 (forwardmove < 0, dann
    // PMF_BACKWARDS_JUMP). SETANIM_LEGS mit OVERRIDE, ohne HOLD. Immer:
    // jumpZStart = origin[2]. Der Sturz in den Tod (PM_FallToDeath, 6852-7006)
    // ist nicht nachgebildet.
    void inDenFall() {
        LaufZustand::Sprung& s = z.sprung;
        const bool flip = s.beinAnim == kSaSprung && w.sprungAnimArt == 1;
        const bool schweben = s.laeuft;   // forcePowersActive & (1 << FP_LEVITATION)
        // Pruefung 4a: eine Leiche setzt keine Animation (PM_SetAnim kehrt bei
        // PM_DEAD zurueck) - jumpZStart aber schon (PM_CrashLand liest es)
        if (!flip && !w.tot) {
            NavVec tief = z.ort;
            tief[2] -= 64.0F;
            const NavSpur tr = kastenSpur(z.ort, tief, pmMaske());
            if (tr.fraction == 1.0F) {
                if (z.tempoVek[2] <= 0.0F) {
                    NavVec dir{z.tempoVek[0], z.tempoVek[1], 0.0F};
                    const float l = laenge(dir);
                    if (l > 0.0F) { dir = mal(dir, 1.0F / l); }   // VectorNormalize
                    const float g = z.gier * 3.14159265358979323846F / 180.0F;
                    const NavVec blick{std::cos(g), std::sin(g), 0.0F};
                    const NavVec rechts{std::sin(g), -std::cos(g), 0.0F};   // AngleVectors right
                    int anim = kSaInAir1;
                    float dot = punkt(dir, blick);
                    if (dot > 0.5F) {
                        anim = kSaInAir1;
                    } else if (dot < -0.5F) {
                        anim = kSaInAirBack1;
                    } else {
                        dot = punkt(dir, rechts);
                        if (dot > 0.5F) {
                            anim = kSaInAirRight1;
                        } else if (dot < -0.5F) {
                            anim = kSaInAirLeft1;
                        }
                    }
                    if (schweben) {
                        anim = anim == kSaInAirBack1    ? kSaForceInAirBack1
                               : anim == kSaInAirLeft1  ? kSaForceInAirLeft1
                               : anim == kSaInAirRight1 ? kSaForceInAirRight1
                                                        : kSaForceInAir1;
                    }
                    animSetzen(anim, false, 0);
                    s.rueckwaerts = false;
                } else if (!schweben) {
                    if (ucmdVor >= 0) {
                        animSetzen(kSaJump1, false, 0);
                        s.rueckwaerts = false;
                    } else {
                        animSetzen(kSaJumpBack1, false, 0);
                        s.rueckwaerts = true;
                    }
                }
            }
        }
        s.jumpZStart = z.ort[2];
    }
    // rc605 FU4: nach den Bewegungen des Pmove PM_Footsteps (bg_pmove.cpp:
    // 34374-34378 MD) und PM_TorsoAnimation (34391-34395). PM_Footsteps laesst
    // Beine in der Luft stehen ("airborne leaves position in cycle intact"); am
    // Boden spielt seine Stand-/Laufanimation ohne OVERRIDE, sobald der Timer
    // der Beine abgelaufen ist (PM_SetAnimFinal: !legsAnimTimer). Im Stand von
    // BS_JUMP (leerer ucmd) ist das BOTH_STAND1, sonst waehlt die Szene den Gang.
    // PM_TorsoAnimation: mit abgelaufenem Timer folgt der Oberkoerper den Beinen
    // (PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL) fuer
    // PM_JumpingAnim(legsAnim), bg_panimate.cpp:10445-10449, 10492-10496 MD).
    void footstepsTorso() {
        LaufZustand::Sprung& s = z.sprung;
        if (z.amBoden && s.beinAnim != kSaKeine && s.beinTimer <= 0) {
            const int neu = (w.bsJump && ucmdVor == 0 && ucmdSeit == 0) ? kSaStand1 : kSaKeine;
            if (s.beinAnim != neu) {
                s.beinAnim = neu;
                s.beinAnimAb = jetzt;
            }
        }
        if (s.torsoAnim != kSaKeine && s.torsoTimer <= 0) {
            s.torsoAnim = kSaKeine;
            s.torsoAnimAb = jetzt;
        }
    }
    // rc605 FU4 / rc605 (Rest): PM_CrashLand (bg_pmove.cpp:5835-6125 MD; OpenJK
    // 3967 ff. gleich ohne die Animationsstile; codeJK2 2514-2640) bei JEDER
    // Landung - nach dem "kickoff" (jumpZStart 0), nach einem Uebergang in den
    // freien Fall (Kante, zu flacher Sprung: jumpZStart gesetzt) und nach einem
    // Spawn in der Luft (groundEntityNum war ENTITYNUM_NONE: jumpZStart 0).
    //  - delta: "JET"-Klassen 1 (forceJumpZStart -> force_landing); sonst mit
    //    jumpZStart und FP_LEVITATION >= 1: hoeher gelandet 0, sonst (Fall -
    //    max(128, forceJumpHeight[FP_TableLevel(lev)])) / 2 und force_landing
    //    ab einem Fall ueber forceJumpHeight[1] (96), mindestens 1; ohne das
    //    PM_CrashLandDelta(previous_velocity) = |vz| / 10 (waterlevel 0).
    //  - kein PMF_DUCKED (upmove 0) - keine Rolle; "delta < 1": nichts.
    //  - CLASS_ROCKETTROOPER (MD/OpenJK): immer die Landeanimation, unter
    //    RANK_LT der ganze Koerper; sonst nur bei delta > 10, PMF_BACKWARDS_JUMP,
    //    aktivem FP_LEVITATION (NPC_TryJump, NPC_move.cpp:707 MD) oder
    //    force_landing.
    //  - PM_GetLandingAnim (5039-5420 MD): JUMP/INAIR -> LAND, FORCEJUMP/FORCEINAIR
    //    -> FORCELAND (je BACK/LEFT/RIGHT), sonst (Laufen, Stand, Flips) BOTH_LAND1
    //    bzw. mit PMF_BACKWARDS_JUMP BOTH_LANDBACK1; jedes Mal "stick landings
    //    some": velocity x/y halb (g_allowBunnyhopping 0, g_main.cpp:857 MD;
    //    OpenJK ohne Cvar; Jedi Outcast nicht).
    //  - SETANIM_BOTH, wenn PM_ForceJumpingAnim(Beine) und Oberkoerper == Beine
    //    (Jedi Outcast: immer SETANIM_LEGS), sonst SETANIM_LEGS; OVERRIDE | HOLD.
    void landeAnim() {
        LaufZustand::Sprung& s = z.sprung;
        s.abgehoben = false;
        static constexpr float kForceJumpHeight[4] = {32.0F, 96.0F, 192.0F, 384.0F};   // wp_saber.cpp:442 MD
        const bool schweben = s.laeuft;   // forcePowersActive & (1 << FP_LEVITATION)
        float delta = 0.0F;
        bool forceLanding = false;
        if (!jk2Pm && w.landKlasse != 0) {
            if (s.zStart != 0.0F) { forceLanding = true; }   // forceJumpZStart
            delta = 1.0F;
        } else if (s.jumpZStart != 0.0F && w.levitation >= 1) {
            if (z.ort[2] >= s.jumpZStart) {
                if (s.zStart != 0.0F) { forceLanding = true; }
                delta = 0.0F;
            } else {
                delta = s.jumpZStart - z.ort[2];
                // FP_TableLevel (wp_saber.h:269 MD); OpenJK/JK2 lesen ungeklemmt.
                float erlaubt = kForceJumpHeight[std::clamp(w.levitation, 0, 3)];
                if (erlaubt < 128.0F) { erlaubt = 128.0F; }
                if (delta > kForceJumpHeight[1]) { forceLanding = true; }
                delta = (delta - erlaubt) / 2.0F;
            }
            if (delta < 1.0F) { delta = 1.0F; }
        }
        if (delta == 0.0F) { delta = std::fabs(vorherTempo[2]) / 10.0F; }
        if (delta < 1.0F) { return; }   // "delta < 1": nur AddSoundEvent
        const bool rakete = !jk2Pm && (w.landKlasse == 2 || w.landKlasse == 3);
        if (!rakete && !(delta > 10.0F || s.rueckwaerts || schweben || forceLanding)) { return; }
        // PM_GetLandingAnim
        int anim = kSaLand1;
        switch (s.beinAnim) {
            case kSaForceInAirLeft1: anim = kSaForceLandLeft1; break;
            case kSaForceInAirRight1: anim = kSaForceLandRight1; break;
            case kSaForceInAir1: anim = kSaForceLand1; break;
            case kSaForceInAirBack1: anim = kSaForceLandBack1; break;
            case kSaInAirLeft1: anim = kSaLandLeft1; break;
            case kSaInAirRight1: anim = kSaLandRight1; break;
            case kSaJump1: case kSaInAir1: anim = kSaLand1; break;
            case kSaJumpBack1: case kSaInAirBack1: anim = kSaLandBack1; break;
            case kSaSprung:
                if (w.sprungAnimArt == 0) { anim = kSaForceLand1; break; }   // BOTH_FORCEJUMP1
                if (w.sprungAnimArt == 2) { anim = kSaLand1; break; }        // BOTH_JUMP1
                anim = s.rueckwaerts ? kSaLandBack1 : kSaLand1;               // Flips: default
                break;
            default: anim = s.rueckwaerts ? kSaLandBack1 : kSaLand1; break;
        }
        if (!jk2Pm) {
            z.tempoVek[0] *= 0.5F;
            z.tempoVek[1] *= 0.5F;
        }
        const int halten = landHalten(anim);
        const int torso = s.torsoAnim == kSaKeine ? s.beinAnim : s.torsoAnim;
        if (rakete) {
            animSetzen(anim, w.landKlasse == 2, halten);   // "rockettroopers are simpler"
            return;
        }
        // "PM_FlippingAnim(torsoAnim) ... interrupt these": torsoAnimTimer = 0
        if (torso == kSaSprung && w.sprungAnimArt == 1) { s.torsoTimer = 0; }
        if (!jk2Pm && kraftSprungAnim(s.beinAnim) && torso == s.beinAnim) {
            animSetzen(anim, true, halten);   // SETANIM_BOTH, OVERRIDE | HOLD
        } else {
            animSetzen(anim, false, halten);  // SETANIM_LEGS, OVERRIDE | HOLD
        }
    }

    bool bsSprung() {
        LaufZustand::Sprung& s = z.sprung;
        if (s.bsZustand != 3 && s.bsZustand != 4) {
            const NavVec d = minus(w.ziel, z.ort);
            z.wunschGier = winkel360(gierVon(d));   // vectoangles(dir)[YAW]
        }
        drehen();
        // yaw_error = AngleDelta(viewangles[YAW], desiredYaw) - mit Vorzeichen
        const float fehler = winkelDelta(z.gier, z.wunschGier);
        switch (s.bsZustand) {
        case 1:   // JS_FACING
            if (fehler < kMinAngleErr) {
                bsAnimSetzen(1);   // NPC_SetAnim(SETANIM_LEGS, BOTH_CROUCH1, OVERRIDE | HOLD)
                s.beinTimer = w.hockeMs;
                s.bsZustand = 2;
            }
            break;
        case 2: {   // JS_CROUCHING
            if (s.beinTimer > 0) { return false; }
            NavVec p1 = z.ort;
            NavVec p2 = w.ziel;
            if (z.ort[2] < w.ziel[2]) {
                p1 = w.ziel;
                p2 = z.ort;
            }
            NavVec dir = minus(p2, p1);
            dir[2] = 0.0F;
            float xy = vektorNorm(dir);
            float hz = p1[2] - p2[2];
            constexpr float kApexHoehe = 200.0F / 2.0F;   // APEX_HEIGHT / 2
            hz = std::sqrt(kApexHoehe + hz) - std::sqrt(kApexHoehe);
            if (xy > 0.0F) {
                xy -= hz;
                xy *= 0.5F;
            }
            NavVec apex = plus(p1, mal(dir, xy));
            apex[2] += kApexHoehe;
            const float hoehe = apex[2] - z.ort[2];
            if (w.schwerkraft <= 0.0F || hoehe <= 0.0F) { return false; }
            const auto zeit = static_cast<float>(std::sqrt(static_cast<double>(hoehe) / (0.5 * static_cast<double>(w.schwerkraft))));
            if (zeit == 0.0F) { return false; }
            NavVec v = minus(apex, z.ort);
            v[2] = 0.0F;
            const float weit = vektorNorm(v);
            v = mal(v, weit / zeit);
            v[2] = zeit * w.schwerkraft;
            z.tempoVek = v;
            s.bsZustand = 3;
            sprungJetzt = true;
            sprungTempo = v;
            break;
        }
        case 3:   // JS_JUMPING
            if (z.amBoden) {
                z.tempoVek = {0.0F, 0.0F, 0.0F};
                bsAnimSetzen(3);   // BOTH_LAND1, OVERRIDE | HOLD
                s.beinTimer = w.landMs;
                s.bsZustand = 4;
            } else if (s.beinTimer > 0) {
            } else if (s.bsAnim != 2) {
                bsAnimSetzen(2);   // BOTH_INAIR1, OVERRIDE (dieselbe Animation beginnt nicht neu)
            }
            break;
        case 4:   // JS_LANDING
            if (s.beinTimer > 0) { return false; }
            s.bsZustand = 0;
            bsAnimSetzen(0);   // danach waehlt PM_Footsteps
            // UpdateGoal: erreicht -> NPC_ReachedGoal (TID_MOVE_NAV fertig);
            // sonst bleibt TID_MOVE_NAV offen und sie springt noch einmal.
            return erreicht(w.ziel, w.zielRadius);
        default:   // JS_WAITING
            s.bsZustand = 1;
            break;
        }
        return false;
    }

    // NPC_Jumping (NPC_move.cpp:719-743): in der Luft schaut sie zum Ziel
    // (NPC_FacePosition, von Ursprung zu Ursprung wie NPC_FaceEntity unten).
    bool springtNoch() {
        if (!z.sprung.laeuft) { return false; }
        if (!z.sprung.springt) {   // PMF_TRIGGER_PUSHED kommt in einem Weg nicht vor
            z.sprung.laeuft = false;   // "landed"
            return false;
        }
        const NavVec d = minus(z.sprung.ziel, z.ort);
        if (d[0] != 0.0F || d[1] != 0.0F) { z.wunschGier = winkel360(gierVon(d)); }
        return true;
    }

    // STEER::Path (g_navigator.cpp:4931)
    float steerPfad() {
        if (!hatPfad(0)) { return 0.0F; }
        const NavPfadPunkt& next = pfadPunkt(z.pfadGroesse - 1);
        const int cur = figurKnoten(false, 0);
        const int e = cur > 0 ? netz->kanteZwischen(cur, next.knoten) : -cur;
        const bool springen = e > 0 && kante(e).hat(NavKante::Springen);
        // rc605: "Start Jumping If Next Point Is A Jump" (g_navigator.cpp:
        // 4963-4972 MD): gelingt NPC_TryJump(NextPosition), ist das Stueck
        // getan; sonst geht sie auf den Punkt zu wie sonst.
        if (springen && versucheSprungPos(next.punkt)) { return 1.0F; }
        stueck = next.knoten;
        return seek(next.punkt, next.abbremsRadius);
    }
    // NAV::GoTo(actor, target) (g_navigator.cpp:981)
    bool navHin() {
        int zn = zielKnoten(true);
        if (zn == 0) { zn = z.zielLetzterWegpunkt; }
        if (zn == 0) {
            blockiertZiel();   // rc605: "No Waypoint Near" -> STEER::Blocked(actor, target)
            return false;
        }
        if (zn < 0) { zn = kante(-zn).a; }   // Q_irand(0,1): fest mNodeA
        bool hat = hatPfad(0);
        if (hat) { hat = pfadAktualisieren(zn); }
        if (!hat) { hat = pfadFinden(zn); }
        if (hat) {
            hat = steerPfad() != 0.0F;
            if (hat) {
                // rc605: "Have A Path, Currently Blocked By Something"
                if (ausweichen() != 0.0F) { blockiertBei(naechsterPfadOrt()); }
            } else {
                blockiertZiel();
            }
        } else {
            blockiertZiel();   // "Nope, No Path At All...  Bad"
        }
        return hat;
    }
    // STEER::DeActivate (g_navigator.cpp:4091)
    void deaktivieren(bool& bewegt, bool& gehTaste) {
        const float newtons = kappen(sSteering, 150.0F);   // mMaxForce, mMass 1
        if (newtons > 1E-10F) {
            sVel = plus(sVel, sSteering);
            sSpeed = kappen(sVel, sMaxSpeed);
        }
        if (sSpeed < 10.0F) { sSpeed = 0.0F; }
        bewegt = false;
        gehTaste = false;
        ucmdVor = 0;    // rc601 (bewegung, teil 3): fuer PM_AirMove/PM_CrashLand
        ucmdSeit = 0;
        // rc605: PHASE II-IV nur "if (!NPC_Jumping())" (g_navigator.cpp:4131
        // MD / 4250 OpenJK) - in der Luft bleiben ps.moveDir und ps.speed, wie
        // STEER::Activate sie leerte, und der ucmd leer.
        if (springtNoch()) { return; }
        NavVec moveDir = sVel;
        float gier = z.pfadGier;
        if (sSpeed > 0.0F && !istNull(moveDir)) {
            norm(moveDir);
            gier = gierVon(sVel);
        }
        zBewegung = moveDir;
        z.tempo = static_cast<int>(sSpeed);   // ps.speed ist int
        z.pfadGier = gier;
        z.wunschGier = winkel360(gier);
        if (sSpeed > 0.0F) {
            NavVec vorn{};
            NavVec rechts{};
            qAchsen(z.gier, vorn, rechts);   // AngleVectors( currentAngles )
            const float fDot = std::clamp(punkt(vorn, moveDir) * 127.0F, -127.0F, 127.0F);
            const float rDot = std::clamp(punkt(rechts, moveDir) * 127.0F, -127.0F, 127.0F);
            const auto fwd = static_cast<signed char>(std::floor(fDot));
            const auto rgt = static_cast<signed char>(std::floor(rDot));
            bewegt = fwd != 0 || rgt != 0;
            ucmdVor = fwd;
            ucmdSeit = rgt;
            gehTaste = sSpeed < w.gehTempo + 5.0F;
            if (fwd < 0) {
                // "Slow Down If Going Backwards"
                z.tempo = static_cast<int>(static_cast<float>(z.tempo) * 0.75F);
                sSpeed *= 0.75F;
            }
        }
        // rc605: PHASE IV - "UPDATE BLOCKING INFORMATION" (g_navigator.cpp:
        // 4216-4245 MD / 4335-4372 OpenJK).
        if (blockJetzt) {
            if (!z.sprung.blockiert) {
                z.sprung.blockiert = true;
                z.sprung.blockiertSeit = jetzt;
            }
            z.sprung.blockiertEnt = blockJetztEnt;
            z.sprung.blockiertOrt = blockJetztOrt;
        } else if (z.sprung.blockiert) {
            z.sprung.blockiert = false;
            z.sprung.blockiertSeit = 0;
            z.sprung.blockiertEnt = false;
        }
        // "If We've Been Blocked For More Than 2 Seconds, May Want To Take
        // Corrective Action" (4247-4310 MD): SCF_NAV_CAN_JUMP (Flieger rechnet
        // behaved nicht). Nach 8 s zum letzten Wegpunkt; das Versetzen dorthin
        // nach 15 s haengt am Spieler (gi.inPVS) - die Vorschau kennt ihn
        // nicht und nimmt immer den Sprung.
        if (w.kannSpringen && blockiertFuer(2000)) {
            if (blockiertFuer(8000) && (z.wegpunkt == 0 || abstand(knotenOrt(z.wegpunkt), z.ort) > 150.0F) &&
                z.letzterWegpunkt != 0) {
                (void)versucheSprungPos(knotenOrt(z.letzterWegpunkt));
            } else if (z.sprung.blockiertEnt) {
                (void)versucheSprungZiel();
            } else {
                (void)versucheSprungPos(z.sprung.blockiertOrt);
            }
            // NPC_TryJump nach PHASE III: ucmd.forwardmove = 0, ps.moveDir leer
            // (rightmove und ps.speed bleiben).
            if (sprungJetzt) { bewegt = ucmdSeit != 0; }
        }
    }
    NavVec zBewegung{};   // ps.moveDir dieses Denkbilds

    // NPC_UpdateAngles (NPC_utils.cpp:340-367): Gier
    void drehen() {
        float fehler = winkelDelta(z.gier, z.wunschGier);
        if (std::fabs(fehler) > kMinAngleErr) {
            const float abbau = w.drehRate * 0.05F;   // (60 + 3*yawSpeed) * 50/1000
            if (fehler < 0.0F) {
                fehler += abbau;
                if (fehler > 0.0F) { fehler = 0.0F; }
            } else {
                fehler -= abbau;
                if (fehler < 0.0F) { fehler = 0.0F; }
            }
        }
        // rc601 (bewegung, teil 3): ANGLE2SHORT/SHORT2ANGLE (navGierQuant).
        z.gier = navGierQuant(z.wunschGier + fehler);
    }

    // --- rc601 (bewegung, Durchsicht 2): Pmove gegen die Waende ---------------
    //
    // Bis zur Durchsicht 2 bewegte das Pmove des Plans die Figur ohne Waende
    // (z.ort += vel * frametime) - STEER lenkt zwar mit AvoidCollisions
    // vorher ab, aber wo es eine Wand trifft (ein Ziel unter 110 hinter einer
    // Wand, enge Ecken des Wegnetzes), ging die Figur in der Vorschau
    // hindurch. Im Spiel schieben PM_StepSlideMove/PM_SlideMove
    // (bg_slidemove.cpp MD) den Kasten der Figur (mins/maxs, pm->tracemask =
    // clipmask MASK_NPCSOLID, NPC_spawn.cpp:1897, g_active.cpp:11036) an der
    // Wand entlang und steigen Stufen bis step_size hinauf.
    //
    // Was hier fehlt, steht in NOTIZEN Abschnitt 9: andere Figuren (CONTENTS_BODY
    // kennt die Spur nicht), Patches, und das Fallen ueber mehr als eine
    // Stufe (der Plan haelt dann die Hoehe; gezeichnet wird die Schwerkraft).
    // rc601 (bewegung, teil 3): "Falling more than one step inside the walk
    // plan" - PmoveSingle (bg_pmove.cpp:33950-34110 MD) mit PM_GroundTrace vor
    // und nach der Bewegung, PM_WalkMove am Boden, PM_AirMove in der Luft
    // (pm_airaccelerate 4, keine Reibung, PM_StepSlideMove(1) mit der
    // Schwerkraft), PM_CrashLand beim Aufsetzen, PM_CorrectAllSolid statt
    // des Anhebens um eine Stufe. Bis teil 3 hielt der Plan die Hoehe, wo der
    // Boden mehr als eine Stufe tiefer lag, und hob eine steckende Figur an.
    NavVec bodenNormale{0.0F, 0.0F, 1.0F};   // pml.groundTrace.plane.normal
    bool gehend = false;          // pml.walking
    bool bodenFlaeche = false;    // pml.groundPlane
    NavVec vorherTempo{};         // pml.previous_velocity
    float frameZeit = 0.05F;      // pml.frametime
    int frameMs = 50;             // pml.msec
    float schwer = 800.0F;        // ps.gravity
    signed char ucmdVor = 0;      // ucmd.forwardmove aus STEER::DeActivate
    signed char ucmdSeit = 0;     // ucmd.rightmove
    bool jk2Pm = false;           // rc604 fix604: PM_WalkMove von JK2 (ohne moveDir aus ucmd)
    float landeDelta = -1.0F;     // rc608 Teil 5: in diesem Pmove aufgesetzt (PM_CrashLandDelta), sonst -1
    // Stufe 8b Punkt 3: ein Spieler statt eines NPC (navSpielerPmove)
    bool spieler = false;
    bool spielerGeduckt = false;  // PMF_DUCKED
    signed char ucmdHoch = 0;     // ucmd.upmove
    bool* spielerSprungGehalten = nullptr;   // PMF_JUMP_HELD
    bool* spielerSpringt = nullptr;          // PMF_JUMPING
    // Stufe 9 Punkt 4: der Machtsprung des Spielers (forcePowerLevel[FP_LEVITATION],
    // forcePowersActive & FP_LEVITATION, forceJumpZStart)
    int spielerMachtStufe = 0;
    bool* spielerLevitation = nullptr;
    float* spielerMachtStart = nullptr;
    // forceJumpHeight / forceJumpStrength (wp_saber.cpp:217-231 OpenJK, codeJK2 142-156, MD 442
    // gleich); MD liest mit FP_TableLevel (hoechstens Stufe 3), OpenJK/JK2 kennen nur 0..3
    static constexpr float kMachtHoehe[4] = {32.0F, 96.0F, 192.0F, 384.0F};
    static constexpr float kMachtStaerke[4] = {225.0F, 420.0F, 590.0F, 840.0F};
    // PM_CheckJump, Teil METROID_JUMP (bg_pmove.cpp:1090-1416 OpenJK, codeJK2 620-795 gleich):
    // am Anfang von PM_AirMove. PM_ForceJumpingUp: in der Luft, PMF_JUMPING und velocity[2] > 0,
    // FP_LEVITATION > 0 (forceJumpCharge 0, keine Sonder-/Rad-/Schmetterlingssprung-Animation,
    // keine Zwischensequenz); dazu PMF_JUMP_HELD. Kraft (forcePower) ist da (volle Leiste).
    void spielerMachtsprung() {
        if (spielerMachtStart == nullptr || schwer <= 0.0F || spielerMachtStufe <= 0) { return; }   // gravity > 0
        if (z.amBoden || spielerSpringt == nullptr || !*spielerSpringt || z.tempoVek[2] <= 0.0F) { return; }
        if (spielerSprungGehalten == nullptr || !*spielerSprungGehalten) { return; }
        const int l = std::clamp(spielerMachtStufe, 0, 3);
        const float hoehe = z.ort[2] - *spielerMachtStart;   // curHeight
        float& vz = z.tempoVek[2];
        if ((hoehe <= kMachtHoehe[0] || ucmdHoch >= 10) && hoehe < kMachtHoehe[l]) {
            // "passed normal jump height": FP_LEVITATION an (Ton, Salto - hier ohne Animation)
            if (hoehe > kMachtHoehe[0] && spielerLevitation != nullptr) { *spielerLevitation = true; }
            vz = (kMachtHoehe[l] - hoehe) / kMachtHoehe[l] * kMachtStaerke[l];
            vz /= 10.0F;
            vz += 225.0F;   // JUMP_VELOCITY
            *spielerSprungGehalten = true;
        } else if (hoehe > kMachtHoehe[0] && hoehe < kMachtHoehe[l] - kMachtHoehe[0]) {
            if (vz > 225.0F) { vz = 225.0F; }   // "still have some headroom, don't totally stop it"
        } else {
            vz = 0.0F;
        }
        ucmdHoch = 0;
    }
    // PM_AirMove vor PM_StepSlideMove (bg_pmove.cpp:2998-3008 OpenJK, codeJK2 1811-1829): "I am
    // force jumping and I'm not holding the button anymore" - oben angekommen: velocity[2] = 0
    void spielerMachtKappe() {
        if (spielerMachtStart == nullptr || spielerMachtStufe <= 0 || *spielerMachtStart == 0.0F || z.tempoVek[2] <= 0.0F) { return; }
        const float hoehe = z.ort[2] - *spielerMachtStart + z.tempoVek[2] * frameZeit;
        if (hoehe >= kMachtHoehe[std::clamp(spielerMachtStufe, 0, 3)]) { z.tempoVek[2] = 0.0F; }
    }
    // PM_ClipVelocity (bg_pmove.cpp OpenJK): beim Spieler mit g_stepSlideFix 1
    // an einem zu steilen Hang am Boden kein Hinaufgleiten (out[2] = oldInZ).
    void abgleitenSp(NavVec& v, const NavVec& n, float overbounce) const {
        const float altZ = v[2];
        abgleiten(v, n, overbounce);
        if (spieler && !jk2Pm && n[2] < kMinWalkNormal && z.amBoden) { v[2] = altZ; }
    }
    // PM_CheckJump (bg_pmove.cpp:1062-1477 OpenJK) fuer einen Spieler ohne
    // Machtsprung: upmove < 10 -> nein; PMF_JUMP_HELD -> upmove = 0, nein; am
    // Boden JUMP_VELOCITY, forceJumpZStart, PMF_JUMPING; dann groundPlane,
    // walking aus, PMF_JUMP_HELD, groundEntityNum NONE.
    bool spielerSprung() {
        if (ucmdHoch < 10) { return false; }
        if (spielerSprungGehalten != nullptr && *spielerSprungGehalten) {
            ucmdHoch = 0;   // "clear upmove so cmdscale doesn't lower running speed"
            return false;
        }
        if (!z.amBoden) { return false; }
        z.tempoVek[2] = 225.0F;   // JUMP_VELOCITY
        z.sprung.zStart = z.ort[2];
        if (spielerMachtStart != nullptr) { *spielerMachtStart = z.ort[2]; }   // forceJumpZStart
        if (spielerSpringt != nullptr) { *spielerSpringt = true; }
        bodenFlaeche = false;
        gehend = false;
        if (spielerSprungGehalten != nullptr) { *spielerSprungGehalten = true; }
        z.amBoden = false;
        return true;
    }
    [[nodiscard]] NavSpur kastenSpur(const NavVec& a, const NavVec& b, std::uint32_t maske) const {
        return spurDurch(spurF, a, mins, maxs, b, kNavKeineEntity, maske);
    }
    // PM_ClipVelocity (bg_pmove.cpp:743 MD; die g_stepSlideFix-Ecke gilt nur
    // fuer Spieler).
    static void abgleiten(NavVec& v, const NavVec& n, float overbounce) {
        float backoff = punkt(v, n);
        backoff = backoff < 0.0F ? backoff * overbounce : backoff / overbounce;
        for (std::size_t i = 0; i < 3; ++i) { v[i] -= n[i] * backoff; }
    }
    // rc604 fix604: pm.tracemask = ent->clipmask (g_active.cpp:11036 MD / 5393
    // OpenJK; G_CheckInSolid ebenso, g_utils.cpp:1645 MD) - ohne CONTENTS_BODY
    // nach SET_SOLID false oder mit SFB_NOTSOLID (NavWelt::pmOhneKoerper).
    // Pruefung 3: PM_CheckDuck (bg_pmove.cpp:5684-5880 OJ, codeJK2 gleich im
    // Teil fuer upmove) fuer eine Figur. upmove < 0: maxs[2] = crouchheight,
    // PMF_DUCKED; in der Luft hebt das Ducken die Fuesse ("origin[2] +=
    // oldHeight - maxs[2]"). Sonst aufstehen, wenn der Kasten mit
    // standheight frei ist (in der Luft mit gesenkten Fuessen).
    void npcDucken() {
        const float alt = maxs[2];   // oldHeight (pm->maxs aus PM_SetBounds)
        // Pruefung 4a: "if ( PM_InRoll( pm->ps ) )" - maxs[2] = crouchheight,
        // PMF_DUCKED (bg_pmove.cpp:5746-5763 OJ)
        if (navInRolle(z.sprung) || ucmdHoch < 0) {
            maxs[2] = w.hockHoehe;
            if (!z.amBoden) { z.ort[2] += alt - maxs[2]; }
            z.geduckt = true;
            return;
        }
        if (z.geduckt) {
            maxs[2] = w.hoeheOben;
            if (!z.amBoden) {
                z.ort[2] += alt - maxs[2];
                if (!kastenSpur(z.ort, z.ort, pmMaske()).allsolid) {
                    z.geduckt = false;
                } else {
                    z.ort[2] -= alt - maxs[2];   // "Put us back"
                }
            } else if (!kastenSpur(z.ort, z.ort, pmMaske()).allsolid) {
                z.geduckt = false;
            }
        }
        maxs[2] = z.geduckt ? w.hockHoehe : w.hoeheOben;
    }
    [[nodiscard]] std::uint32_t pmMaske() const {
        if (spieler) { return kNavMaskPlayerSolid; }   // Stufe 8b Punkt 3: pm->tracemask des Spielers
        const std::uint32_t m = welt.pmOhneKoerper ? (kNavMaskNpcSolid & ~kNavBody) : kNavMaskNpcSolid;
        // Pruefung 4a: player_die - "clipmask &= ~(CONTENTS_MONSTERCLIP|CONTENTS_BOTCLIP);
        // //so dead NPC can fly off ledges" (g_combat.cpp:4120 OJ)
        return w.tot ? (m & ~(kNavMonsterClip | kNavBotClip)) : m;
    }
    // PM_GroundTrace (bg_pmove.cpp:7385-7560 MD) fuer einen NPC zu Fuss (kein
    // Fahrzeug, kein Wandlauf, kein Halten durch Rancor/Wampa).
    void bodenSpur() {
        NavVec tief = z.ort;
        tief[2] -= 0.25F;
        const NavSpur tr = kastenSpur(z.ort, tief, pmMaske());
        if (tr.allsolid) {
            // PM_CorrectAllSolid (bg_pmove.cpp:6323-6333 MD): "FIXME: jitter
            // around" - nur kein Boden, kein Gehen.
            z.amBoden = false;
            bodenFlaeche = false;
            gehend = false;
            return;
        }
        if (tr.fraction == 1.0F || schwer <= 0.0F) {
            // "if the trace didn't hit anything, we are in free fall" -
            // PM_GroundTraceMissed setzt groundEntityNum = ENTITYNUM_NONE.
            // Pruefung 4a: schon in der Luft - PM_FallToDeath pruefen
            if (z.amBoden) {
                inDenFall();   // rc605 (Rest): der Uebergang
            } else {
                fallTodPruefen();
            }
            z.amBoden = false;
            bodenFlaeche = false;
            gehend = false;
            return;
        }
        bodenNormale = tr.normal;
        // "check if getting thrown off the ground" - Pruefung 4a: auch mit
        // PMF_TIME_KNOCKBACK schon ab velocity[2] > 0 (der Kantenwurf)
        if (((z.tempoVek[2] > 0.0F && z.rueckstoss) || z.tempoVek[2] > 100.0F) && punkt(z.tempoVek, tr.normal) > 10.0F) {
            if (w.tot) {   // PM_JumpForDir -> PM_SetAnim: nichts fuer PM_DEAD
                z.amBoden = false;
                bodenFlaeche = false;
                gehend = false;
                return;
            }
            // rc605 FU4: "go into jump animation" (bg_pmove.cpp:7487-7513 MD,
            // 5216-5246 OpenJK): ausser bei PM_FlippingAnim(legsAnim) (und
            // Spezialspruengen, Knockdown, Rolle, Tritt, Rancor/Wampa - nicht in
            // einem Weg) PM_JumpForDir (1340-1432 MD, 1007-1045 OpenJK): ohne
            // forwardmove/rightmove BOTH_JUMP1 (g_ActivateAnimationStyle 0),
            // PMF_BACKWARDS_JUMP weg, SETANIM_LEGS mit OVERRIDE ohne HOLD.
            z.sprung.abgehoben = true;
            const bool dreht = z.sprung.beinAnim == kSaSprung && w.sprungAnimArt == 1;
            if (!dreht) {
                // NPC_TryJump und NPC_BSJump springen mit leerem ucmd (ucmdVor 0).
                animSetzen(kSaJump1, false, 0);
            }
            z.amBoden = false;
            bodenFlaeche = false;
            gehend = false;
            return;
        }
        if (tr.normal[2] < kMinWalkNormal) {
            // "slopes that are too steep will not be considered onground"
            z.amBoden = false;
            bodenFlaeche = true;
            gehend = false;
            return;
        }
        bodenFlaeche = true;
        gehend = true;
        // rc605 (Ende): groundEntityNum = trace.entityNum - ein neuer Boden
        // traegt erst ab diesem Bild (navMoverTraegt).
        if (!z.amBoden || tr.entity != z.bodenEnt) { z.bodenAbMs = akt.t; }
        z.bodenEnt = tr.entity;
        if (!z.amBoden) {
            // "just hit the ground": PM_CrashLand; "don't do landing time if
            // we were just going down a slope"; ohne Vorwaerts/Seitwaerts im
            // ucmd "velocity[2] = 0".
            if (vorherTempo[2] < -200.0F) { z.pmZeit = 250; }   // PMF_TIME_LAND
            if (ucmdVor == 0 && ucmdSeit == 0) { z.tempoVek[2] = 0.0F; }
            landeDelta = std::fabs(vorherTempo[2]) / 10.0F;   // PM_CrashLandDelta, waterlevel 0
            if (!w.tot && !z.aufprallTod) { landeAnim(); }   // rc605 FU4: PM_CrashLand
        }
        z.amBoden = true;
    }
    // PM_SlideMove(grav_mod) (bg_slidemove.cpp:47-357 MD) fuer einen NPC.
    bool schieben(float gravMod) {
        NavVec& vel = z.tempoVek;
        // Do-not-enter-Brushes zaehlen nur fuer einen NPC, der geht.
        // rc604 fix604 (JK2): PM_SlideMove von Jedi Outcast spurt nur mit
        // pm->tracemask - kein CONTENTS_BOTCLIP fuer gehende NPCs
        // (codeJK2/game/bg_slidemove.cpp:47-90 gegen code/game/bg_slidemove.cpp:54-100).
        std::uint32_t inhalt = pmMaske() | ((gehend && !jk2Pm && !spieler) ? kNavBotClip : 0U);
        constexpr int kMaxEbenen = 5;   // MAX_CLIP_PLANES
        NavVec ebenen[kMaxEbenen]{};
        NavVec primal = vel;
        NavVec endTempo = vel;
        if (gravMod != 0.0F) {
            // KAMPF a4: "if ( !(pm->ps->eFlags&EF_FORCE_GRIPPED) && !(pm->ps->eFlags&EF_FORCE_DRAINED) )" (bg_slidemove.cpp:103 OJ)
            if (!z.gegriffen) { endTempo[2] -= schwer * frameZeit * gravMod; }
            vel[2] = (vel[2] + endTempo[2]) * 0.5F;
            primal[2] = endTempo[2];
            if (bodenFlaeche) { abgleitenSp(vel, bodenNormale, kOverclip); }   // PM_GroundSlideOkay: ja
        }
        float zeitRest = frameZeit;
        int zahl = 0;
        if (bodenFlaeche) { ebenen[zahl++] = bodenNormale; }
        {
            // "never turn against original velocity" (VectorNormalize2)
            NavVec v = vel;
            const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            if (l != 0.0F) {
                const float il = 1.0F / l;
                v = {v[0] * il, v[1] * il, v[2] * il};
            } else {
                v = {0.0F, 0.0F, 0.0F};
            }
            ebenen[zahl++] = v;
        }
        int stoss = 0;
        for (; stoss < 4; ++stoss) {
            const NavVec ende = plus(z.ort, mal(vel, zeitRest));
            NavSpur tr = kastenSpur(z.ort, ende, inhalt);
            if ((tr.contents & kNavBotClip) != 0U && (inhalt & kNavBotClip) != 0U) {
                if (tr.allsolid || tr.startsolid) {
                    inhalt &= ~kNavBotClip;
                    tr = kastenSpur(z.ort, ende, inhalt);
                } else if (tr.normal[2] > 0.0F) {
                    tr = kastenSpur(z.ort, ende, inhalt & ~kNavBotClip);
                }
            }
            if (tr.allsolid) {
                vel[2] = 0.0F;   // "don't build up falling damage, but allow sideways acceleration"
                return true;
            }
            if (tr.fraction > 0.0F) { z.ort = tr.endpos; }
            if (tr.fraction == 1.0F) { break; }
            zeitRest -= zeitRest * tr.fraction;
            if (zahl >= kMaxEbenen) {
                vel = {0.0F, 0.0F, 0.0F};
                return true;
            }
            const NavVec normale = tr.normal;
            int i = 0;
            for (; i < zahl; ++i) {
                if (punkt(normale, ebenen[i]) > 0.99F) {
                    vel = plus(normale, vel);   // "nudge velocity out along it"
                    break;
                }
            }
            if (i < zahl) { continue; }
            ebenen[zahl++] = normale;
            for (i = 0; i < zahl; ++i) {
                if (punkt(vel, ebenen[i]) >= 0.1F) { continue; }
                NavVec clip = vel;
                NavVec endClip = endTempo;
                abgleitenSp(clip, ebenen[i], kOverclip);
                abgleitenSp(endClip, ebenen[i], kOverclip);
                bool tot = false;
                for (int j = 0; j < zahl && !tot; ++j) {
                    if (j == i) { continue; }
                    if (punkt(clip, ebenen[j]) >= 0.1F) { continue; }
                    abgleitenSp(clip, ebenen[j], kOverclip);
                    abgleitenSp(endClip, ebenen[j], kOverclip);
                    if (punkt(clip, ebenen[i]) >= 0.0F) { continue; }
                    // "slide the original velocity along the crease"
                    const NavVec& a = ebenen[i];
                    const NavVec& b = ebenen[j];
                    NavVec dir{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
                    (void)vektorNorm(dir);
                    clip = mal(dir, punkt(dir, vel));
                    NavVec dir2{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
                    (void)vektorNorm(dir2);
                    endClip = mal(dir2, punkt(dir2, endTempo));
                    for (int k = 0; k < zahl; ++k) {
                        if (k == i || k == j) { continue; }
                        if (punkt(clip, ebenen[k]) >= 0.1F) { continue; }
                        vel = {0.0F, 0.0F, 0.0F};   // "stop dead at a triple plane interaction"
                        return true;
                    }
                }
                vel = clip;
                endTempo = endClip;
                break;
            }
        }
        if (gravMod != 0.0F) { vel = endTempo; }
        if (z.pmZeit != 0) { vel = primal; }   // "don't change velocity if in a timer"
        return stoss != 0;
    }
    // PM_StepSlideMove(grav_mod) (bg_slidemove.cpp:360-628 MD, g_stepSlideFix 1).
    void stufenSchieben(float gravMod) {
        NavVec& vel = z.tempoVek;
        const NavVec startO = z.ort;
        const NavVec startV = vel;
        if (!schieben(gravMod)) { return; }   // "we got exactly where we wanted to go first try"
        const float stufe = w.stufe;   // R6: je Klasse
        NavVec unten = startO;
        unten[2] -= stufe;
        NavSpur tr = kastenSpur(startO, unten, pmMaske());
        if (vel[2] > 0.0F && (tr.fraction == 1.0F || tr.normal[2] < 0.7F)) { return; }
        if (vel[0] == 0.0F && vel[1] == 0.0F) { return; }
        const NavVec untenO = z.ort;
        const NavVec untenV = vel;
        NavVec oben = startO;
        oben[2] += stufe;
        tr = kastenSpur(startO, oben, pmMaske());
        if (tr.allsolid || tr.startsolid || tr.fraction == 0.0F) { return; }   // "can't step up"
        const NavVec obenEnde = tr.endpos;
        z.ort = obenEnde;
        vel = startV;
        (void)schieben(gravMod);
        const NavVec schiebeWeg = minus(untenO, startO);
        const NavVec stufenWeg = minus(obenEnde, z.ort);
        if (std::fabs(stufenWeg[0]) < 0.1F && std::fabs(stufenWeg[1]) < 0.1F && laenge2(schiebeWeg) > laenge2(stufenWeg)) {
            z.ort = untenO;   // "slideMove was better, use it"
            vel = untenV;
            return;
        }
        unten = z.ort;
        unten[2] -= stufe;
        tr = kastenSpur(z.ort, unten, pmMaske());
        if (jk2Pm) {
            // rc604 fix604 (JK2): codeJK2/game/bg_slidemove.cpp:350-371 - ohne
            // allsolid auf den Boden, abgleiten in jedem Fall (kein
            // g_stepSlideFix-Ruecksprung).
            if (!tr.allsolid) { z.ort = tr.endpos; }
            if (tr.fraction < 1.0F) { abgleiten(vel, tr.normal, kOverclip); }
            return;
        }
        // Stufe 8b Punkt 3: g_stepSlideFix beim Spieler - "normal players cannot
        // step up slopes that are too steep to walk on!" (bg_slidemove.cpp OpenJK)
        bool stufeAuslassen = false;
        if (spieler && tr.normal[2] < kMinWalkNormal) {
            NavVec stufenVek = minus(tr.endpos, untenO);
            (void)vektorNorm(stufenVek);
            if (stufenVek[2] > (1.0F - kMinWalkNormal)) { stufeAuslassen = true; }
        }
        if (!tr.allsolid && !stufeAuslassen) {
            z.ort = tr.endpos;
            if (tr.fraction < 1.0F) { abgleitenSp(vel, tr.normal, kOverclip); }
        } else {
            z.ort = untenO;
            vel = untenV;
        }
    }
    // PM_Friction (bg_pmove.cpp:790-940 MD): am Boden (nicht SURF_SLICK) mit
    // Reibung; in der Luft nur "if (speed < 1) vel[0] = vel[1] = 0".
    void reibung(bool amBodenReiben) {
        NavVec& vel = z.tempoVek;
        NavVec vec = vel;
        if (gehend) { vec[2] = 0.0F; }   // "ignore slope movement"
        const float speed = laenge(vec);
        if (speed < 1.0F) {
            vel[0] = 0.0F;
            vel[1] = 0.0F;
            return;
        }
        // "if getting knocked back, no friction"; ps.friction der Leiche
        if (!amBodenReiben || z.rueckstoss) { return; }
        const float control = speed < kPmStopSpeed ? kPmStopSpeed : speed;
        const float drop = control * (w.tot ? z.reibung : kNpcFriction) * frameZeit;
        float neu = speed - drop;
        if (neu < 0.0F) { neu = 0.0F; }
        neu /= speed;
        vel = mal(vel, neu);
    }
    // PM_Accelerate (bg_pmove.cpp:949 MD)
    void beschleunigen(const NavVec& wishdir, float wishspeed, float accel) {
        NavVec& vel = z.tempoVek;
        const float aktuell = punkt(vel, wishdir);
        const float dazu = wishspeed - aktuell;
        if (dazu <= 0.0F) { return; }
        float acc = accel * frameZeit * wishspeed;
        if (acc > dazu) { acc = dazu; }
        vel = plus(vel, mal(wishdir, acc));
    }
    // rc604 fix604 (JK2): PM_WalkMove (codeJK2/game/bg_pmove.cpp:1920-1988) -
    // mit ps.moveDir wishdir = moveDir, wishspeed = ps.speed; ohne (NPC_MoveToGoal
    // setzt es nur seitwaerts, G_UcmdMoveForDir) wishvel aus ucmd und
    // pml.forward/right (flach, auf die Bodenebene geklippt, normiert),
    // wishspeed * PM_CmdScale (:382-406).
    void jk2Beschleunigen(const NavVec& normale) {
        // Pruefung 4a: "If The UCmds Were Set, But Never Converted Into A MoveDir,
        // Then Make The WishDir From UCmds" (bg_pmove.cpp:2704-2729 OJ) - die Rolle
        // leert moveDir und setzt den ucmd (nur sie; die anderen Wege halten moveDir)
        const bool ausUcmd = navInRolle(z.sprung) && istNull(zBewegung) && (ucmdVor != 0 || ucmdSeit != 0);
        if (((!jk2Pm && !spieler) && !ausUcmd) || !istNull(zBewegung)) {
            // wishspeed = ps.speed; Pruefung 3: "clamp the speed lower if ducking"
            // (bg_pmove.cpp:3229-3236 OJ, codeJK2 :1960-1966): ps.speed * pm_duckScale
            float wunsch = static_cast<float>(z.tempo);
            if (!spieler && z.geduckt && wunsch > static_cast<float>(z.tempo) * kPmDuckScale) {
                wunsch = static_cast<float>(z.tempo) * kPmDuckScale;
            }
            beschleunigen(zBewegung, wunsch, kPmAccelerate);
            return;
        }
        NavVec vorn{};
        NavVec rechts{};
        qAchsen(z.gier, vorn, rechts);
        vorn[2] = 0.0F;
        rechts[2] = 0.0F;
        abgleiten(vorn, normale, kOverclip);
        abgleiten(rechts, normale, kOverclip);
        (void)vektorNorm(vorn);
        (void)vektorNorm(rechts);
        const auto fm = static_cast<float>(ucmdVor);
        const auto sm = static_cast<float>(ucmdSeit);
        int maxm = std::abs(static_cast<int>(ucmdVor));
        if (std::abs(static_cast<int>(ucmdSeit)) > maxm) { maxm = std::abs(static_cast<int>(ucmdSeit)); }
        // Stufe 8b Punkt 3: PM_CmdScale zaehlt upmove mit (Pruefung 3: auch das
        // -127 von SCF_CROUCHED einer Figur)
        const int hoch = static_cast<int>(ucmdHoch);
        if (std::abs(hoch) > maxm) { maxm = std::abs(hoch); }
        float scale = 0.0F;
        if (maxm != 0) {
            const auto total = static_cast<float>(std::sqrt(static_cast<double>(ucmdVor * ucmdVor + ucmdSeit * ucmdSeit + hoch * hoch)));
            scale = static_cast<float>(z.tempo) * static_cast<float>(maxm) / (127.0F * total);
        }
        NavVec wishdir{vorn[0] * fm + rechts[0] * sm, vorn[1] * fm + rechts[1] * sm, vorn[2] * fm + rechts[2] * sm};
        float wishspeed = vektorNorm(wishdir);
        wishspeed *= scale;
        // pm_duckScale (PM_WalkMove): geduckt hoechstens die Haelfte
        const bool duckt = spieler ? spielerGeduckt : z.geduckt;
        if (duckt && wishspeed > static_cast<float>(z.tempo) * kPmDuckScale) { wishspeed = static_cast<float>(z.tempo) * kPmDuckScale; }
        beschleunigen(wishdir, wishspeed, kPmAccelerate);
    }
    // PM_WalkMove (bg_pmove.cpp:4251-4530 MD) fuer NPCs mit moveDir.
    void gehBewegung() {
        NavVec& vel = z.tempoVek;
        // Stufe 8b Punkt 3: "if ( PM_CheckJump () ) { jumped away ... PM_AirMove(); return; }"
        if (spieler && spielerSprung()) {
            luftBewegung();
            return;
        }
        reibung(true);
        jk2Beschleunigen(bodenNormale);
        // PM_ClipVelocity auf den Boden, Laenge behalten (4515-4522)
        const float l = laenge(vel);
        abgleitenSp(vel, bodenNormale, kOverclip);
        const float l2 = laenge(vel);
        if (l2 > 0.0F) { vel = mal(vel, l / l2); }
        if (vel[0] == 0.0F && vel[1] == 0.0F) { return; }   // "don't do anything if standing still"
        stufenSchieben(0.0F);
    }
    // PM_AirMove (bg_pmove.cpp:4058-4245 MD): wishvel aus ucmd mit
    // PM_CmdScale (ps.speed), pml.forward/right flach, pm_airaccelerate,
    // pm_airDecelRate gegen die Richtung, dann PM_StepSlideMove(1).
    void luftBewegung() {
        if (spieler) { spielerMachtsprung(); }   // Stufe 9 Punkt 4: METROID_JUMP
        reibung(false);
        int maxm = std::abs(static_cast<int>(ucmdVor));
        if (std::abs(static_cast<int>(ucmdSeit)) > maxm) { maxm = std::abs(static_cast<int>(ucmdSeit)); }
        const int hoch = static_cast<int>(ucmdHoch);   // Stufe 8b Punkt 3 / Pruefung 3: PM_CmdScale mit upmove
        if (std::abs(hoch) > maxm) { maxm = std::abs(hoch); }
        float scale = 0.0F;
        if (maxm != 0) {
            const float total = std::sqrt(static_cast<float>(ucmdVor * ucmdVor + ucmdSeit * ucmdSeit + hoch * hoch));
            scale = static_cast<float>(z.tempo) * static_cast<float>(maxm) / (127.0F * total);
        }
        NavVec vorn{};
        NavVec rechts{};
        qAchsen(z.gier, vorn, rechts);
        vorn[2] = 0.0F;
        rechts[2] = 0.0F;
        (void)vektorNorm(vorn);
        (void)vektorNorm(rechts);
        // fmove/smove sind die ROHEN ucmd-Werte, PM_CmdScale kommt erst mit
        // wishspeed (VectorNormalize(wishdir) * scale - wie PM_NoclipMove).
        NavVec wishvel{vorn[0] * static_cast<float>(ucmdVor) + rechts[0] * static_cast<float>(ucmdSeit),
                       vorn[1] * static_cast<float>(ucmdVor) + rechts[1] * static_cast<float>(ucmdSeit), 0.0F};
        NavVec wishdir = wishvel;
        float wishspeed = vektorNorm(wishdir);
        wishspeed *= scale;
        if (punkt(z.tempoVek, wishdir) < 0.0F) { wishspeed *= 1.35F; }   // pm_airDecelRate
        beschleunigen(wishdir, wishspeed, 4.0F);                          // pm_airaccelerate
        if (bodenFlaeche) { abgleitenSp(z.tempoVek, bodenNormale, kOverclip); }
        if (spieler) { spielerMachtKappe(); }   // Stufe 9 Punkt 4
        stufenSchieben(1.0F);
    }

    // Pmove: PmoveSingle (mit Spuren: Boden, Luft, Schwerkraft - siehe oben;
    // ohne Spuren der Boden aus welt.boden wie bis teil 2).
    // PM_DeadMove (bg_pmove.cpp OJ): "extra friction" am Boden.
    void totBewegung() {
        if (!gehend) { return; }
        NavVec& vel = z.tempoVek;
        const float l = laenge(vel);
        const float neu = l - 20.0F;
        if (neu <= 0.0F) {
            vel = NavVec{0.0F, 0.0F, 0.0F};
        } else {
            vel = mal(vel, neu / l);
        }
    }
    // PM_GroundTraceMissed (bg_pmove.cpp:4785-4935 OJ, 6818-7006 MD, codeJK2 2860-3000): ein lebender
    // NPC in der Luft sagt seinen Aufprall 400 voraus. PM_FallToDeath, wenn es unten nichts gibt (mehr
    // als 256 tief) oder der Aufprall auf Architektur toedlich waere.
    void fallTodPruefen() {
        const LaufWerte::FallTod& f = w.fallTod;
        if (!f.pruefen || w.tot || spieler || z.aufprallTod || z.sprung.laeuft || z.sprung.springt || !(schwer > 0.0F)) { return; }
        if (!(akt.t - (z.gesetztSpawn ? z.gesetztMs : 0.0) > 2000.0)) { return; }
        if (z.sprung.zStart != 0.0F && !(z.sprung.zStart > z.ort[2])) { return; }
        NavVec vel = z.tempoVek;
        float speed = laenge(vel);
        if (speed == 0.0F) { speed = 1.0F; }
        vel[2] -= 0.5F * (400.0F / speed) * schwer;
        speed = laenge(vel);
        if (speed == 0.0F) { speed = 1.0F; }
        const NavVec punktVor = plus(z.ort, mal(vel, 400.0F / speed));
        const NavSpur tr = kastenSpur(z.ort, punktVor, pmMaske());
        if (tr.allsolid || tr.startsolid || z.ort[2] - tr.endpos[2] < 128.0F) { return; }
        bool stirbt = false;
        if (tr.fraction == 1.0F) {
            stirbt = z.tempoVek[2] < 0.0F && z.ort[2] - punktVor[2] > 256.0F;
        } else if (!w.schwert && !f.jediSchutz) {
            // "hit architecture, find impact force"
            NavVec v2 = z.tempoVek;
            const float zeit = laenge(minus(tr.endpos, z.ort)) / std::max(laenge(v2), 1.0e-3F);
            v2[2] -= 0.5F * zeit * schwer;
            float dmg = 0.0F;
            if (tr.normal[2] > 0.5F) {
                // PM_CrashLandDelta (waterlevel 0), ab 30; PM_DamageForDelta: bei NPCs delta selbst
                const float delta = std::fabs(v2[2]) / 10.0F;
                dmg = delta >= 30.0F ? delta : 0.0F;
            } else {
                dmg = 10.0F * laenge(z.tempoVek) * 0.01875F;
            }
            stirbt = dmg >= static_cast<float>(f.gesundheit);
        }
        if (!stirbt || f.raketen) { return; }   // PM_RocketeersAvoidDangerousFalls: Jetpack statt Fall
        z.aufprallTod = true;
        LaufZustand::Sprung& s = z.sprung;
        const int nun = static_cast<int>(std::lround(akt.t));
        s.beinAnim = f.hatFallDeath1 ? kSaFallDeath1 : kSaDeath1;
        s.beinAnimAb = nun;
        s.beinTimer = f.animMs;
    }
    void pmove(float dt = 0.05F, int ms = 50) {
        frameZeit = dt;
        frameMs = ms;
        schwer = w.schwerkraft;
        NavVec& vel = z.tempoVek;
        const bool amBoden = static_cast<bool>(welt.boden);
        const bool mitWaenden = amBoden && (static_cast<bool>(welt.spur) || static_cast<bool>(welt.spurZeit)) && w.fallen;
        if (mitWaenden) {
            if (!spieler && !w.tot) { npcDucken(); }   // Pruefung 3: PM_CheckDuck vor PM_GroundTrace (bg_pmove.cpp:14873-14879 OJ)
            const NavVec vorher = z.ort;
            vorherTempo = vel;               // pml.previous_velocity
            bodenSpur();                     // PM_GroundTrace
            // PM_DropTimers (bg_pmove.cpp:33160-33175 MD)
            if (z.pmZeit != 0) {
                z.pmZeit = frameMs >= z.pmZeit ? 0 : z.pmZeit - frameMs;
                if (z.pmZeit == 0) { z.rueckstoss = false; }   // pm_flags &= ~PMF_ALL_TIMES
            }
            // rc605: "drop legs animation counter" (bg_pmove.cpp:33203-33214 MD)
            if (z.sprung.beinTimer > 0) { z.sprung.beinTimer = std::max(0, z.sprung.beinTimer - frameMs); }
            // rc605 FU4: "drop torso animation counter" (bg_pmove.cpp:33190-33201 MD)
            if (z.sprung.torsoTimer > 0) { z.sprung.torsoTimer = std::max(0, z.sprung.torsoTimer - frameMs); }
            if (w.tot) { totBewegung(); }
            if (gehend) {
                gehBewegung();
            } else {
                luftBewegung();   // ps.gravity > 0; FLY_NORMAL/PM_FlyMove rechnet behaved nicht (w.fallen)
            }
            if (z.ort != vorher) { bodenSpur(); }
            footstepsTorso();   // rc605 FU4
            // rc605: "on ground" - forceJumpZStart = 0, PMF_JUMPING weg
            // (PmoveSingle, bg_pmove.cpp:34141-34150 MD).
            if (z.amBoden) {
                z.sprung.springt = false;
                z.sprung.zStart = 0.0F;
                z.sprung.jumpZStart = 0.0F;   // rc605 (Rest): bg_pmove.cpp:34146 MD
            }
            return;
        }
        // --- ohne Spuren (oder ohne Fallen): wie bis teil 2 ---------------------
        if (!spieler) { npcDucken(); }   // Pruefung 3: ohne Spuren kann nichts das Aufstehen hindern
        // PM_Friction (bg_pmove.cpp:790): pml.walking -> vec[2] = 0
        {
            NavVec vec = vel;
            if (amBoden) { vec[2] = 0.0F; }
            const float speed = laenge(vec);
            if (speed < 1.0F) {
                vel[0] = 0.0F;
                vel[1] = 0.0F;
            } else {
                const float control = speed < kPmStopSpeed ? kPmStopSpeed : speed;
                const float drop = control * kNpcFriction * dt;
                float neu = speed - drop;
                if (neu < 0.0F) { neu = 0.0F; }
                neu /= speed;
                vel = mal(vel, neu);
            }
        }
        jk2Beschleunigen(NavVec{0.0F, 0.0F, 1.0F});   // rc604 fix604 (JK2), sonst moveDir
        if (amBoden) {
            const float l = laenge(vel);
            float backoff = vel[2];
            backoff = backoff < 0.0F ? backoff * kOverclip : backoff / kOverclip;
            vel[2] -= backoff;
            const float l2 = laenge(vel);
            if (l2 > 0.0F) { vel = mal(vel, l / l2); }
            if (vel[0] == 0.0F && vel[1] == 0.0F) { return; }
        } else if (istNull(vel)) {
            return;
        }
        z.ort = plus(z.ort, mal(vel, dt));
        if (amBoden) {
            // Auf dem Boden bleiben (ohne Spuren gibt es nur welt.boden).
            float b = 0.0F;
            if (welt.boden(z.ort[0], z.ort[1], z.ort[2] + w.stufe, z.ort[2] - w.stufe - 1.0F, b)) {
                z.ort[2] = b - kDefaultMins2;
            }
        }
    }


    // =========================================================================
    // rc604 fix604 (JK2 Stufe 3): NPC_MoveToGoal von Jedi Outcast
    // (codeJK2/game/NPC_move.cpp, g_navnew.cpp, g_nav.cpp, g_navigator.cpp).
    // Die Wegpunkte in LaufZustand zaehlen hier Knoten + 1 (0: WAYPOINT_NONE).
    // =========================================================================
    [[nodiscard]] const NavNetzJk2* jk2Netz() const { return netz != nullptr ? netz->jk2.get() : nullptr; }
    [[nodiscard]] int jk2Zahl() const {
        const NavNetzJk2* n = jk2Netz();
        return n != nullptr ? static_cast<int>(n->knoten.size()) : 0;
    }
    [[nodiscard]] const NavNetzJk2::Knoten& jk2Knoten(int id) const { return jk2Netz()->knoten[static_cast<std::size_t>(id)]; }
    // NPC->clipmask: MASK_NPCSOLID (NPC_Begin), SET_SOLID false ohne CONTENTS_BODY
    [[nodiscard]] std::uint32_t jk2Clipmaske() const { return welt.pmOhneKoerper ? (kJk2MaskNpcSolid & ~kNavBody) : kJk2MaskNpcSolid; }
    [[nodiscard]] int jk2ZielRadius() const { return static_cast<int>(w.zielRadius); }
    // navInfo_t (g_nav.h)
    struct Jk2Info {
        NavVec richtung{};
        NavVec pfadRichtung{};
        float abstand = 0.0F;
        NavSpur spur;
    };
    // CheckedNodes - G_RunFrame leert sie in jedem Bild (g_main.cpp:1278).
    std::map<int, unsigned char> jk2GeprueftIch;
    std::map<int, unsigned char> jk2GeprueftZiel;
    std::vector<signed char> jk2FehlJetzt;   // je failedEdge: -1 offen, 0 frei, 1 gesperrt

    // G_EntIsUnlockedDoor mit dem Schloss zur Zeit (NavNetzJk2::tuerFrei).
    [[nodiscard]] bool jk2TuerOffen(int e) const {
        const NavNetzJk2* n = jk2Netz();
        if (n == nullptr || e < 0 || e >= static_cast<int>(n->tuerFrei.size())) { return false; }
        const signed char v = n->tuerFrei[static_cast<std::size_t>(e)];
        if (v == 0) { return false; }
        if (v == 3) { return true; }
        bool zu = v == 2;
        if (welt.mover) {
            if (const NavMoverPlan::Stand* s = welt.mover->standVon(e, akt.t)) { zu = s->verriegelt; }
        }
        return !zu;
    }
    // NAV_HitNavGoal (g_nav.cpp:156-205), flying = qfalse
    static bool jk2Getroffen(const NavVec& p, const NavVec& mi, const NavVec& ma, const NavVec& dest, int radius, bool mitRadius) {
        if (mitRadius) {
            NavVec d = minus(p, dest);
            if (std::fabs(d[2]) <= 24.0F) { d[2] = 0.0F; }
            return laenge2(d) <= static_cast<float>(radius * radius);
        }
        // G_BoundsOverlap (NPC_goal.cpp:117-139)
        for (std::size_t i = 0; i < 3; ++i) {
            const float dmin = -static_cast<float>(radius) + dest[i];
            const float dmax = static_cast<float>(radius) + dest[i];
            if (p[i] + mi[i] > dmax || p[i] + ma[i] < dmin) { return false; }
        }
        return true;
    }
    // ReachedGoal (NPC_goal.cpp:159-254)
    [[nodiscard]] bool jk2Erreicht() const { return jk2Getroffen(z.ort, mins, maxs, w.ziel, jk2ZielRadius(), w.zielMitRadius); }
    // NAV_CheckAhead (g_nav.cpp:482-534)
    bool jk2Voraus(const NavVec& ende, NavSpur& tr, std::uint32_t maske) {
        NavVec mi = mins;
        mi[2] += kStepSize;
        tr = spurDurch(spurF, z.ort, mi, maxs, ende, kNavKeineEntity, maske);
        if (tr.startsolid && (tr.contents & kNavBotClip) != 0U) {
            maske &= ~kNavBotClip;
            tr = spurDurch(spurF, z.ort, mi, maxs, ende, kNavKeineEntity, maske);
        }
        if (!tr.allsolid && !tr.startsolid && tr.fraction == 1.0F) { return true; }
        if (std::fabs(z.ort[2] - ende[2]) > 48.0F) { return false; }
        const float radius = maxs[0] > maxs[1] ? maxs[0] : maxs[1];
        const float dist = abstand(z.ort, ende);
        const float tFrac = 1.0F - (radius / dist);
        if (tr.fraction >= tFrac) { return true; }
        if (tr.entity >= 0 && tr.entity < kNavKoerperBasis && jk2TuerOffen(tr.entity)) {
            return !(abstand2(z.ort, tr.endpos) < 16.0F * 16.0F);   // MIN_DOOR_BLOCK_DIST_SQR
        }
        return false;
    }
    // NAV_ClearPathToPoint (g_nav.cpp:211-335) fuer die Figur (self->client)
    bool jk2FigurFrei(const NavVec& punkt, std::uint32_t maske) {
        if (welt.pvs && !welt.pvs(z.ort, punkt)) { return false; }
        NavVec mi = mins;
        mi[2] += kStepSize;
        if (mi[2] > maxs[2]) { mi[2] = maxs[2]; }
        NavSpur tr = spurDurch(spurF, z.ort, mi, maxs, punkt, kNavKeineEntity, maske | kNavMonsterClip | kNavBotClip);
        if (tr.startsolid && (tr.contents & kNavBotClip) != 0U) {
            tr = spurDurch(spurF, z.ort, mi, maxs, punkt, kNavKeineEntity, maske | kNavMonsterClip);
        }
        // okToHitEntNum ist das tempGoal - es haelt keine Spur auf.
        return !tr.startsolid && !tr.allsolid && tr.fraction == 1.0F;
    }
    // ... fuer das Ziel: TestNodePath(goal, ..., qfalse) - goal->clipmask ist
    // die der Figur (NPC_SetMoveGoal), ohne CONTENTS_BODY. Ein TAG-Ziel hat
    // SVF_NAVGOAL: der Kasten des Besitzers, vom Knoten zum Ziel.
    bool jk2ZielFrei(const NavVec& punkt) {
        const NavVec& ziel = w.ziel;
        if (welt.pvs && !welt.pvs(ziel, punkt)) { return false; }
        const std::uint32_t maske = jk2Clipmaske() & ~kNavBody;
        if (w.zielNavgoal) {
            NavVec mi = mins;
            mi[2] += kStepSize;
            if (mi[2] > maxs[2]) { mi[2] = maxs[2]; }
            NavSpur tr = spurDurch(spurF, punkt, mi, maxs, ziel, kNavKeineEntity, (maske | kNavMonsterClip | kNavBotClip) & ~kNavBody);
            if (tr.startsolid && (tr.contents & kNavBotClip) != 0U) {
                tr = spurDurch(spurF, punkt, mi, maxs, ziel, kNavKeineEntity, (maske | kNavMonsterClip) & ~kNavBody);
            }
            if (tr.startsolid || tr.allsolid) { return false; }
            if (tr.fraction == 1.0F) { return true; }
            return jk2Getroffen(ziel, mins, maxs, tr.endpos, jk2ZielRadius(), w.zielMitRadius);
        }
        // Ein Ziel ohne SVF_NAVGOAL (G_Find): sein Kasten - als Punkt-Entity 0.
        const NavVec null{};
        NavSpur tr = spurDurch(spurF, ziel, null, null, punkt, kNavKeineEntity, maske | kNavMonsterClip | kNavBotClip);
        if (tr.startsolid && (tr.contents & kNavBotClip) != 0U) {
            tr = spurDurch(spurF, ziel, null, null, punkt, kNavKeineEntity, maske | kNavMonsterClip);
        }
        return !tr.startsolid && !tr.allsolid && tr.fraction == 1.0F;
    }
    // CNavigator::CheckFailedEdge (g_navigator.cpp:2018-2102): rc605 (Rest) mit
    // der Pause von CheckAllFailedEdges (navJk2FehlFreiAb) - gesperrt, bis eine
    // Pruefung im ersten Bild nach checkTime die Verbindung frei findet, dann
    // frei (ClearFailedEdge). Ohne den Stand des Plans (jk2FehlStand) wie bis
    // rc605: jedes Bild neu geprueft.
    std::vector<Jk2FehlStand>* jk2FehlStand = nullptr;
    // rc605 (Ende): die gescheiterten Kanten zur Laufzeit (NavJk2FehlWelt) - im
    // gemeinsamen Takt die aller Figuren, sonst die des Plans.
    NavJk2FehlWelt* fehlWelt = nullptr;
    std::vector<NavJk2FehlWelt::Dazu>* dazuLog = nullptr;   // LaufPlan::jk2Dazu
    [[nodiscard]] const std::vector<NavNetzJk2::Kante>& jk2Kanten(int id) const { return jk2KantenVon(fehlWelt, *jk2Netz(), id); }
    [[nodiscard]] int jk2Rang(int ende, int id) const { return jk2RangVon(fehlWelt, *jk2Netz(), ende, id); }
    [[nodiscard]] int jk2KanteFehlt(int a, int b) const {
        return fehlWelt != nullptr ? jk2FehlKante(*fehlWelt, a, b) : jk2Netz()->kanteFehl(a, b);
    }
    // Die rechnende Figur als entID (s.number): im gemeinsamen Takt ihr Koerper.
    [[nodiscard]] int jk2IchEnt() const { return welt.ich >= 0 ? kNavKoerperBasis + welt.ich : kNavJk2Selbst; }
    // CNavigator::AddFailedEdge( self->s.number, startID, endID )
    void jk2KanteScheitern(int a, int b) {
        if (fehlWelt == nullptr) { return; }
        const std::size_t vor = fehlWelt->dazu.size();
        jk2FehlDazu(*fehlWelt, *jk2Netz(), jk2IchEnt(), a, b, static_cast<double>(jetzt));
        if (dazuLog != nullptr && fehlWelt->dazu.size() > vor) { dazuLog->push_back(fehlWelt->dazu.back()); }
    }
    // CNavigator::NodesAreNeighbors (g_navigator.cpp:1774-1794)
    [[nodiscard]] bool jk2Nachbarn(int a, int b) const {
        if (a == b) { return false; }
        for (const NavNetzJk2::Kante& e : jk2Kanten(a)) {
            if (e.id == b) { return true; }
        }
        return false;
    }
    // NAVNEW_TestNodeConnectionBlocked( wp1, wp2, self, goal, qfalse, qtrue )
    // (codeJK2/game/g_navnew.cpp:540-588): nur CONTENTS_BODY, der eigene Kasten.
    bool jk2VerbindungBlockiert(int wp1, int wp2) {
        NavVec mi = mins;
        mi[2] += kStepSize;
        if (mi[2] > maxs[2]) { mi[2] = maxs[2]; }
        const NavSpur tr = spurDurch(spurF, jk2Knoten(wp1).punkt, mi, maxs, jk2Knoten(wp2).punkt,
                                     welt.ich >= 0 ? kNavKoerperBasis + welt.ich : kNavKeineEntity, kNavBody);
        return !(tr.fraction >= 1.0F);   // goalEntNum: ein Navgoal ist kein Koerper
    }
    bool jk2KanteGesperrt(int a, int b) {
        const NavNetzJk2* n = jk2Netz();
        if (fehlWelt != nullptr) { return jk2FehlKante(*fehlWelt, a, b) != -1; }   // rc605 (Ende)
        const int j = n->kanteFehl(a, b);
        if (j < 0) { return false; }
        if (jk2FehlStand != nullptr) {
            std::vector<Jk2FehlStand>& v = *jk2FehlStand;
            if (v.size() != n->fehl.size()) { v.assign(n->fehl.size(), Jk2FehlStand{}); }
            Jk2FehlStand& f = v[static_cast<std::size_t>(j)];
            jk2FehlNachholen(welt, *n, j, f, static_cast<double>(jetzt));
            return !(f.freiAb >= 0.0 && f.freiAb <= static_cast<double>(jetzt) + 0.5);
        }
        if (jk2FehlJetzt.size() != n->fehl.size()) { jk2FehlJetzt.assign(n->fehl.size(), -1); }
        signed char& c = jk2FehlJetzt[static_cast<std::size_t>(j)];
        if (c >= 0) { return c != 0; }
        const NavNetzJk2::Fehl& f = n->fehl[static_cast<std::size_t>(j)];
        const NavVec& p1 = jk2Knoten(f.a).punkt;
        const NavVec& p2 = jk2Knoten(f.b).punkt;
        c = 1;
        if (welt.pvs && !welt.pvs(p1, p2)) { return true; }
        const NavVec mi{-kDefaultMaxs0, -kDefaultMaxs0, kDefaultMins2 + kStepSize};
        const NavVec ma{kDefaultMaxs0, kDefaultMaxs0, kDefaultMaxs2};
        const NavSpur tr = spurDurch(spurF, p1, mi, ma, p2, kNavKeineEntity, kJk2MaskNpcSolid | kNavMonsterClip | kNavBotClip);
        if (tr.startsolid || tr.allsolid) { return true; }
        if (tr.entity == kNavKeineEntity || (tr.entity >= 0 && tr.entity < kNavKoerperBasis && jk2TuerOffen(tr.entity))) { c = 0; }
        return c != 0;
    }
    // CollectNearestNodes (g_navigator.cpp:1219-1284), Radius 512, hoechstens 16
    struct Jk2Naechster {
        int id = 0;
        unsigned int abstand = 0;   // nodeList_t::distance
    };
    [[nodiscard]] std::vector<Jk2Naechster> jk2Sammeln(const NavVec& ort) const {
        std::vector<Jk2Naechster> kette;
        const int n = jk2Zahl();
        for (int i = 0; i < n; ++i) {
            const float dist = abstand2(jk2Knoten(i).punkt, ort);
            if (dist > static_cast<float>(512 * 512)) { continue; }
            const Jk2Naechster neu{i, static_cast<unsigned int>(dist)};
            if (kette.empty()) {
                kette.insert(kette.begin(), neu);
                continue;
            }
            bool dazu = false;
            for (auto it = kette.begin(); it != kette.end(); ++it) {
                if (dist < static_cast<float>(it->abstand)) {
                    kette.insert(it, neu);
                    dazu = true;
                    if (kette.size() > 16U) { kette.pop_back(); }
                    break;
                }
            }
            if (!dazu && kette.size() < 16U) { kette.push_back(neu); }
        }
        return kette;
    }
    // rc609 W4: NAV_FindClosestWaypointForPoint(point) (codeJK2/game/g_nav.cpp:373-397) -> CNavigator::GetNearestNode
    // (g_navigator.cpp:1484-1590) mit lastID und targetID WAYPOINT_NONE (TestBestFirst gibt dann NODE_NONE), flags
    // NF_CLEAR_PATH. Der Marker ist keine Figur (NAV_ClearPathToPoint ohne STEPSIZE, g_nav.cpp:298-307); G_Spawn gibt
    // ihn beim Laden jedes Mal mit derselben Nummer (freetime < 2000, g_utils.cpp:758), und nodeChecked wird erst im
    // naechsten Bild geleert (ClearCheckedNodes, g_main.cpp:1278): ein CHECKED_FAILED gilt fuer alle folgenden Punkte
    // (`gescheitert`). -1: WAYPOINT_NONE.
    [[nodiscard]] int jk2MarkerWegpunkt(const NavVec& ort, std::vector<char>& gescheitert) const {
        if (jk2Zahl() == 0) { return -1; }
        gescheitert.resize(static_cast<std::size_t>(jk2Zahl()), 0);
        const NavVec mi{-16.0F, -16.0F, -6.0F};
        const NavVec ma{16.0F, 16.0F, 32.0F};
        // TestNodePath(marker, ENTITYNUM_NONE, position, qfalse): clipmask ohne CONTENTS_BODY
        const std::uint32_t maske = kJk2MaskNpcSolid & ~kNavBody;
        const auto frei = [&](const NavVec& punkt) {
            if (welt.pvs && !welt.pvs(ort, punkt)) { return false; }
            NavSpur tr = spurDurch(spurF, ort, mi, ma, punkt, kNavKeineEntity, maske | kNavMonsterClip | kNavBotClip);
            if (tr.startsolid && (tr.contents & kNavBotClip) != 0U) {
                tr = spurDurch(spurF, ort, mi, ma, punkt, kNavKeineEntity, maske | kNavMonsterClip);
            }
            return !tr.startsolid && !tr.allsolid && tr.fraction == 1.0F;
        };
        for (const Jk2Naechster& n : jk2Sammeln(ort)) {
            const NavNetzJk2::Knoten& k = jk2Knoten(n.id);
            if (static_cast<int>(n.abstand) < k.radius * k.radius && std::fabs(k.punkt[2] - ort[2]) < 18.0F) { return n.id; }   // MAX_Z_DELTA
            if (gescheitert[static_cast<std::size_t>(n.id)] != 0) { continue; }
            if (!frei(k.punkt)) {
                gescheitert[static_cast<std::size_t>(n.id)] = 1;
                continue;
            }
            return n.id;   // "first one we find is fine"
        }
        return -1;
    }
    // CNavigator::GetPathCost (g_navigator.cpp:2496-2566)
    [[nodiscard]] int jk2PfadKosten(int start, int ende) const {
        const int n = jk2Zahl();
        if (start < 0 || start >= n || ende < 0 || ende >= n) { return kJk2Unendlich; }
        if (jk2Kanten(start).empty()) { return kJk2Unendlich; }
        int move = start;
        int kosten = 0;
        int schritte = 0;
        while (move != ende) {
            int bestRang = 131072;   // WORLD_SIZE
            int best = -1;
            int bestKosten = 0;
            for (const NavNetzJk2::Kante& e : jk2Kanten(move)) {
                if (e.id == ende) { return kosten + e.kosten; }
                const int r = jk2Rang(ende, e.id);
                if (r == -1) { return kJk2Unendlich; }
                if (r < bestRang) {
                    best = e.id;
                    bestRang = r;
                    bestKosten = e.kosten;
                }
            }
            kosten += bestKosten;
            if (best < 0 || ++schritte > n) { return kJk2Unendlich; }   // (kann im Spiel nicht vorkommen)
            move = best;
        }
        return kosten;
    }
    // CNavigator::RouteBlocked (g_navigator.cpp:2130-2213)
    bool jk2WegGesperrt(int start, int test, int ende, int rejectRang) {
        if (jk2KanteGesperrt(start, test)) { return true; }
        if (test == ende) { return false; }
        int next = test;
        int last = start;
        int bestNext = -1;
        int bestRang = rejectRang;
        int schritte = 0;
        while (true) {
            bool alleGesperrt = true;
            for (const NavNetzJk2::Kante& e : jk2Kanten(next)) {
                const int id = e.id;
                if (id == last || id == start) { continue; }
                if (jk2KanteGesperrt(next, id)) { continue; }
                if (id == ende) { return false; }
                const int r = jk2Rang(ende, id);
                if (r < 0) { continue; }
                if (r < bestRang) {
                    bestNext = id;
                    bestRang = r;
                    alleGesperrt = false;
                }
            }
            if (alleGesperrt) { return true; }
            last = next;
            next = bestNext;
            if (++schritte > jk2Zahl()) { return true; }
        }
    }
    // CNavigator::GetBestNodeAltRoute (g_navigator.cpp:2221-2320), d_altRoutes 1
    int jk2BesterKnoten(int start, int ende, int& pfadKosten, int reject) {
        const int n = jk2Zahl();
        if (n == 0 || start < 0 || start >= n || ende < 0 || ende >= n) { return -1; }
        if (start == ende) { return jk2KanteFehlt(start, ende) == -1 ? start : -1; }
        const std::vector<NavNetzJk2::Kante>& sk = jk2Kanten(start);
        int best = -1;
        int bestRang = kJk2Unendlich;
        int rejectRang = kJk2Unendlich;
        int bestKosten = kJk2Unendlich;
        pfadKosten = 0;
        if (reject != -1) {
            for (const NavNetzJk2::Kante& e : sk) {
                if (e.id == reject) {
                    rejectRang = jk2PfadKosten(start, ende);
                    break;
                }
            }
        }
        for (const NavNetzJk2::Kante& e : sk) {
            const int id = e.id;
            const int r = jk2PfadKosten(id, ende);
            if (r >= rejectRang) { continue; }
            if (id == ende) {
                if (!jk2WegGesperrt(start, id, ende, rejectRang)) {
                    pfadKosten += e.kosten;
                    return id;
                }
                continue;
            }
            if (r == -1) {
                pfadKosten = kJk2Unendlich;
                return -1;
            }
            if (r < bestRang && !jk2WegGesperrt(start, id, ende, rejectRang)) {
                best = id;
                bestRang = r;
                bestKosten = e.kosten + r;
            }
        }
        pfadKosten = bestKosten;
        return best;
    }
    // CNavigator::GetBestPathBetweenEnts (g_navigator.cpp:1290-1478),
    // NF_CLEAR_PATH, d_altRoutes 1. ichWp/zielWp: ent->waypoint, goal->waypoint.
    int jk2BesterWeg(int& ichWp, int& zielWp) {
        if (jk2Zahl() == 0) { return -1; }
        const std::vector<Jk2Naechster> k1 = jk2Sammeln(z.ort);
        const std::vector<Jk2Naechster> k2 = jk2Sammeln(w.ziel);
        int bestKosten = kJk2Unendlich;
        int best = -1;
        ichWp = -1;
        zielWp = -1;
        for (const Jk2Naechster& a : k1) {
            const NavNetzJk2::Knoten& na = jk2Knoten(a.id);
            const auto g = jk2GeprueftIch.find(a.id);
            if (g != jk2GeprueftIch.end() && g->second == 1) { continue; }   // CHECKED_FAILED
            if (g == jk2GeprueftIch.end()) {
                if (jk2KnotenGescheitert(a.id)) {   // NodeFailed (g_navigator.cpp:1762-1772)
                    jk2GeprueftIch[a.id] = 1;
                    continue;
                }
                if (static_cast<int>(a.abstand) >= na.radius * na.radius || std::fabs(na.punkt[2] - z.ort[2]) >= 18.0F) {
                    if (welt.pvs && !welt.pvs(z.ort, na.punkt)) {
                        jk2GeprueftIch[a.id] = 1;
                        continue;
                    }
                    if (!jk2FigurFrei(na.punkt, jk2Clipmaske())) {   // TestNodePath(ent, goal, position, qtrue)
                        jk2GeprueftIch[a.id] = 1;
                        continue;
                    }
                }
                jk2GeprueftIch[a.id] = 2;   // CHECKED_PASSED
            }
            // rc605 (Ende): "calc the paths for this node if they're out of date"
            // (g_navigator.cpp:1374-1381)
            if (fehlWelt != nullptr) { jk2RangNeu(*fehlWelt, *jk2Netz(), a.id); }
            for (const Jk2Naechster& b : k2) {
                if (fehlWelt != nullptr) { jk2RangNeu(*fehlWelt, *jk2Netz(), b.id); }   // ... node2 (1388-1395)
                const NavNetzJk2::Knoten& nb = jk2Knoten(b.id);
                int kosten = static_cast<int>(std::floor(abstand(z.ort, na.punkt) + abstand(w.ziel, nb.punkt)));
                int pfad = 0;
                const int next = jk2BesterKnoten(a.id, b.id, pfad, best);
                kosten += pfad;
                if (kosten >= bestKosten) { continue; }
                const auto g2 = jk2GeprueftZiel.find(b.id);
                if (g2 != jk2GeprueftZiel.end() && g2->second == 1) { continue; }
                if (g2 == jk2GeprueftZiel.end()) {
                    if (static_cast<int>(b.abstand) >= nb.radius * nb.radius || std::fabs(nb.punkt[2] - w.ziel[2]) >= 18.0F) {
                        if (welt.pvs && !welt.pvs(w.ziel, nb.punkt)) {
                            jk2GeprueftZiel[b.id] = 1;
                            continue;
                        }
                        if (!jk2ZielFrei(nb.punkt)) {
                            jk2GeprueftZiel[b.id] = 1;
                            continue;
                        }
                    }
                    jk2GeprueftZiel[b.id] = 2;
                }
                bestKosten = kosten;
                best = next;
                ichWp = a.id;
                zielWp = b.id;
            }
        }
        return best;
    }
    // NAV_TestBestNode (g_nav.cpp:951-1057) - nur gegen die Architektur.
    // AddFailedEdge bei gesperrten Tueren usw. fuehrt behaved nicht (NOTIZEN).
    int jk2TesteKnoten(int start, int ende) {
        const NavVec end = jk2Knoten(ende).punkt;
        std::uint32_t maske = (jk2Clipmaske() & ~kNavBody) | kNavBotClip;
        NavVec mi = mins;
        mi[2] += kStepSize;
        NavSpur tr = spurDurch(spurF, z.ort, mi, maxs, end, kNavKeineEntity, maske);
        if (tr.startsolid && (tr.contents & kNavBotClip) != 0U) {
            maske &= ~kNavBotClip;
            tr = spurDurch(spurF, z.ort, mi, maxs, end, kNavKeineEntity, maske);
        }
        if (!tr.allsolid && !tr.startsolid && tr.fraction == 1.0F) { return ende; }
        const bool zuHoch = !w.schwert && std::fabs(z.ort[2] - end[2]) > 48.0F;
        if (!zuHoch) {
            const float radius = maxs[0] > maxs[1] ? maxs[0] : maxs[1];
            const float dist = abstand(z.ort, end);
            const float tFrac = 1.0F - (radius / dist);
            if (tr.fraction >= tFrac) { return ende; }
        }
        if (tr.entity >= 0 && tr.entity < kNavKoerperBasis && jk2TuerOffen(tr.entity)) {
            if (abstand2(z.ort, tr.endpos) < 16.0F * 16.0F) { return start; }
            if (!zuHoch) { return ende; }
        } else if (tr.entity >= 0 && tr.entity < kNavKoerperBasis) {
            // rc605 (Ende): eine verschlossene Tuer, Zerbrechliches, ein entfernbares
            // func_usable oder ein Brush mit targetname aus Monster-/Botclip: die Kante
            // ist gescheitert (failEdge qtrue, g_nav.cpp:1015-1047).
            const NavNetzJk2& n = *jk2Netz();
            const unsigned char art = static_cast<std::size_t>(tr.entity) < n.kanteSperrt.size() ? n.kanteSperrt[static_cast<std::size_t>(tr.entity)] : 0U;
            if (art == 1U || (art == 2U && (tr.contents & (kNavMonsterClip | kNavBotClip)) != 0U)) { jk2KanteScheitern(start, ende); }
        }
        return start;
    }
    // NAV_TestForBlocked (g_nav.cpp:857-879): der Blocker steht auf dem Ziel
    bool jk2BlockiertAmZiel(const NavKoerperKasten& k, float abstandZiel) {
        if (!jk2Getroffen(k.ort, k.mins, k.maxs, w.ziel, 12, false)) { return false; }
        if (abstandZiel <= 64.0F) {   // MIN_STOP_DIST
            // NPC_Blocked, NPC_FaceEntity: zum Blocker drehen (von Ursprung zu
            // Ursprung statt Augen zu Augen - die Gier ist dieselbe Richtung).
            z.wunschGier = winkel360(qGier(minus(k.ort, z.ort)));
            return true;
        }
        return false;
    }
    [[nodiscard]] const NavKoerperKasten* jk2Koerper(int entity) const {
        if (welt.koerper == nullptr || entity < kNavKoerperBasis) { return nullptr; }
        for (const NavKoerperKasten& k : *welt.koerper) {
            if (kNavKoerperBasis + k.id == entity) { return &k; }
        }
        return nullptr;
    }
    // NAVNEW_SidestepBlocker (g_navnew.cpp:243-366)
    bool jk2Seitwaerts(const NavKoerperKasten& k, const NavVec& blockRichtung, float blockAbstand, NavVec& moveDir) {
        NavVec mi = mins;
        mi[2] += kStepSize;
        const float gier = qGier(blockRichtung);
        const float avoidRadius = std::sqrt(k.maxs[0] * k.maxs[0] + k.maxs[1] * k.maxs[1]) +
                                  std::sqrt(maxs[0] * maxs[0] + maxs[1] * maxs[1]);
        float bogen = (blockAbstand <= avoidRadius) ? 135.0F : ((avoidRadius / blockAbstand) * 90.0F);
        const std::uint32_t maske = jk2Clipmaske() | kNavBotClip;
        const auto probe = [&](float g, NavVec& dir) {
            NavVec rechts{};
            qAchsen(winkel360(g), dir, rechts);
            const NavVec ziel = plus(z.ort, mal(dir, blockAbstand));
            return spurDurch(spurF, z.ort, mi, maxs, ziel, kNavKeineEntity, maske);
        };
        if (z.seiteBis > jetzt) {   // sideStepHoldTime
            if (z.letzteSeite == -1) { bogen *= -1.0F; }
            const NavSpur tr = probe(gier + bogen, moveDir);
            return tr.fraction == 1.0F && !tr.allsolid && !tr.startsolid;
        }
        NavVec rechtsDir{};
        NavVec linksDir{};
        float rechtsGut = 0.0F;
        float linksGut = 0.0F;
        NavSpur tr = probe(gier + bogen, rechtsDir);
        if (!tr.allsolid && !tr.startsolid) {
            if (tr.fraction >= 1.0F) {
                moveDir = rechtsDir;
                z.letzteSeite = 1;
                z.seiteBis = jetzt + 2000;
                return true;
            }
            rechtsGut = tr.fraction;
        }
        bogen *= -1.0F;
        tr = probe(gier + bogen, linksDir);
        if (!tr.allsolid && !tr.startsolid) {
            if (tr.fraction >= 1.0F) {
                moveDir = linksDir;
                z.letzteSeite = -1;
                z.seiteBis = jetzt + 2000;
                return true;
            }
            linksGut = tr.fraction;
        }
        if (linksGut == 0.0F && rechtsGut == 0.0F) { return false; }
        if (rechtsGut * blockAbstand >= avoidRadius || linksGut * blockAbstand >= avoidRadius) {
            if (rechtsGut >= linksGut) {
                moveDir = rechtsDir;
                z.letzteSeite = 1;
            } else {
                moveDir = linksDir;
                z.letzteSeite = -1;
            }
            z.seiteBis = jetzt + 2000;
            return true;
        }
        return false;
    }
    // NAVNEW_ResolveEntityCollision / NAVNEW_Bypass (g_navnew.cpp:368-460).
    // NAVNEW_PushBlocker schiebt den anderen - das rechnet behaved nicht (der
    // andere hat seinen eigenen Plan); NAVNEW_CheckDoubleBlock fragt dessen
    // blockingEntNum, den behaved nicht kennt (beides NOTIZEN_jk2.md).
    // rc605 (Ende): der Laufzeitstand einer Figur im gemeinsamen Takt (oder nullptr).
    [[nodiscard]] NavJk2Laufzeit* jk2Stand(int id) const {
        if (welt.jk2Laufzeit == nullptr || id < 0 || static_cast<std::size_t>(id) >= welt.jk2Laufzeit->size()) { return nullptr; }
        return &(*welt.jk2Laufzeit)[static_cast<std::size_t>(id)];
    }
    // NPC_SetBlocked / NPC_ClearBlocked (g_navnew.cpp:56-73)
    void jk2Blockiert(int blockerId) const {
        if (NavJk2Laufzeit* ich = jk2Stand(welt.ich)) { ich->blockiert = blockerId; }
    }
    // NAVNEW_PushBlocker (g_navnew.cpp:106-192): den Blocker zur Seite schieben -
    // erst links (-right), dann rechts, Spur mit seinem Kasten (mins[2] +
    // STEPSIZE), seiner clipmask | CONTENTS_BOTCLIP, ohne ihn selbst.
    void jk2Schieben(const NavKoerperKasten& k, const NavVec& rechts, bool merken) {
        NavJk2Laufzeit* ich = jk2Stand(welt.ich);
        NavJk2Laufzeit* er = jk2Stand(k.id);
        if (ich == nullptr || er == nullptr) { return; }
        if (ich->schubZahl > 30) { return; }   // "don't push for more than 3 seconds"
        if (k.spieler) { return; }              // rc605 (Ende): "never push the player" (g_navnew.cpp:113-116)
        if (!istNull(er->schub)) { return; }    // "someone else is pushing him"
        NavVec mi = k.mins;
        mi[2] += kStepSize;
        const float weit = (maxs[1] + k.maxs[1]) * 1.2F;
        const auto probe = [&](float seite) {
            const NavVec ende = plus(k.ort, mal(rechts, seite * weit));
            NavSpur tr = spurMitZeit(k.ort, mi, k.maxs, ende, kNavKoerperBasis + k.id, kNavMaskNpcSolid | kNavBotClip);
            // Die rechnende Figur steht nicht in welt.koerper - ihr Kasten dazu.
            const NavSpur t2 = kastenGegenKasten(k.ort, mi, k.maxs, ende, plus(z.ort, mins), plus(z.ort, maxs));
            if (t2.startsolid) { tr.startsolid = true; }
            if (t2.allsolid) { tr.allsolid = true; }
            if (t2.fraction < tr.fraction) { tr.fraction = t2.fraction; }
            return (!tr.startsolid && !tr.allsolid) ? tr.fraction : 0.0F;
        };
        const float links = probe(-1.0F);
        if (links >= 1.0F) {
            er->schub = mal(rechts, -weit);
            er->schubBis = jetzt + 2000;
        } else {
            const float rechtsFrei = probe(1.0F);
            if (links == 0.0F && rechtsFrei == 0.0F) {
                er->schubBis = 0;   // d_patched: "use patch-style navigation"
                return;
            }
            er->schub = (rechtsFrei >= 1.0F || links < rechtsFrei) ? mal(rechts, weit) : mal(rechts, -weit);
            er->schubBis = jetzt + 2000;
        }
        if (merken) { ++ich->schubZahl; }
    }
    bool jk2Ausweichen(int blocker, NavVec& moveDir, bool merken) {
        // Die Spur mit CONTENTS_BODY trifft nur Figuren (die func_door-Ausnahme
        // von NAVNEW_ResolveEntityCollision greift hier nie).
        const NavKoerperKasten* k = jk2Koerper(blocker);
        if (k == nullptr) { return false; }
        NavVec blockRichtung = minus(k->ort, z.ort);
        const float blockAbstand = vektorNorm(blockRichtung);
        // NAVNEW_DanceWithBlocker (g_navnew.cpp:200-237): vectoangles(movedir),
        // Rollen 0, AngleVectors -> right
        NavVec vorn{};
        NavVec rechts{};
        qAchsen(qGier(moveDir), vorn, rechts);
        if (!istNull(k->tempo)) {
            NavVec bm = k->tempo;
            bm[2] = 0.0F;
            const float dot = punkt(bm, rechts);
            if (dot > 50.0F) {
                moveDir = minus(moveDir, rechts);
                (void)vektorNorm(moveDir);
                return true;
            }
            if (dot > -50.0F) {
                moveDir = plus(rechts, moveDir);
                (void)vektorNorm(moveDir);
                return true;
            }
        }
        if (jk2Seitwaerts(*k, blockRichtung, blockAbstand, moveDir)) { return true; }
        // rc605 (Ende): "Neither side is clear, tell him to step aside"
        // (NAVNEW_Bypass, g_navnew.cpp:395), dann NAVNEW_CheckDoubleBlock - blockiert
        // er mich auch, gehe ich weiter (g_navnew.cpp:443-446) - sonst NPC_SetBlocked.
        jk2Schieben(*k, rechts, merken);
        if (const NavJk2Laufzeit* er = jk2Stand(k->id); er != nullptr && er->blockiert == welt.ich) { return true; }
        if (merken) { jk2Blockiert(k->id); }
        return false;
    }
    // NAVNEW_AvoidCollision (g_navnew.cpp:462-538)
    bool jk2Kollision(Jk2Info& info, bool blockiertMerken, int grenze) {
        if (info.abstand > 128.0F) { info.abstand = 128.0F; }   // MAX_COLL_AVOID_DIST
        const NavVec movepos = plus(z.ort, mal(info.richtung, info.abstand));
        NavVec moveDir = info.richtung;
        if (!jk2Voraus(movepos, info.spur, kNavBody)) {
            const int blocker = info.spur.entity;
            if (blockiertMerken) {
                if (z.jk2Blockiert > grenze) {
                    ++z.jk2Blockiert;   // d_patched 1
                    if (blocker >= kNavKoerperBasis) { jk2Blockiert(blocker - kNavKoerperBasis); }   // rc605 (Ende): NPC_SetBlocked
                    return false;
                }
                ++z.jk2Blockiert;
            }
            if (const NavKoerperKasten* k = jk2Koerper(blocker)) {
                if (jk2BlockiertAmZiel(*k, info.abstand)) { return false; }
            }
            if (!jk2Ausweichen(blocker, moveDir, blockiertMerken)) { return false; }
            info.richtung = moveDir;
            return true;
        }
        if (blockiertMerken) { z.jk2Blockiert = 0; }
        return true;
    }
    [[nodiscard]] static int jk2Wp(int gespeichert) { return gespeichert - 1; }
    // NAVNEW_MoveToGoal (g_navnew.cpp:594-880). Gibt den Knoten oder -1.
    int jk2Makro(Jk2Info& info) {
        int best = -1;
        const int ichWp = jk2Wp(z.wegpunkt);
        const int zielWp = jk2Wp(z.zielWegpunkt);
        if (ichWp == -1 && z.wegpunktBis > jetzt) { return -1; }
        if (zielWp == -1 && z.zielWegpunktBis > jetzt) { return -1; }
        if (z.wegpunktBis > jetzt && z.zielWegpunktBis > jetzt) {
            int junk = 0;
            best = jk2BesterKnoten(ichWp, zielWp, junk, -1);
        } else {
            int a = -1;
            int b = -1;
            best = jk2BesterWeg(a, b);
            z.wegpunkt = a + 1;
            z.zielWegpunkt = b + 1;
            if (best == -1) {
                // Q_irand(500, 1500) - fest die Mitte
                if (a == -1) { z.wegpunktBis = jetzt + kJk2WegpunktZeitMitte; }
                if (b == -1) { z.zielWegpunktBis = jetzt + kJk2WegpunktZeitMitte; }
                return -1;
            }
            if (z.zielWegpunktBis < jetzt) { z.zielWegpunktBis = jetzt + kJk2WegpunktZeitMitte; }
        }
        bool merken = true;
        int versuche = 0;
        bool frei = false;
        Jk2Info probe = info;
        while (!frei) {
            if (best == -1) { return -1; }
            NavVec ort = jk2Knoten(best).punkt;
            const int meiner = jk2Wp(z.wegpunkt);
            if (best != meiner) {
                best = jk2TesteKnoten(meiner, best);
                if (best == meiner) { ort = jk2Knoten(best).punkt; }
            }
            probe = info;
            probe.richtung = minus(ort, z.ort);
            (void)vektorNorm(probe.richtung);
            frei = jk2Kollision(probe, merken, 5);
            if (frei) {
                jk2Blockiert(-1);   // rc605 (Ende): NPC_ClearBlocked (g_navnew.cpp:737)
                info = probe;
                if (w.schwert && info.richtung[2] * info.abstand > 64.0F) { return -1; }
            } else {
                merken = false;
                if (best != meiner) {
                    // d_altRoutes, d_patched: AddFailedEdge, wenn die beiden keine
                    // Nachbarn sind oder ein Koerper die Verbindung sperrt (g_navnew.cpp:
                    // 774-791) - rc605 (Ende); weiter zum eigenen Wegpunkt.
                    if (fehlWelt != nullptr && (!jk2Nachbarn(meiner, best) || jk2VerbindungBlockiert(meiner, best))) {
                        jk2KanteScheitern(meiner, best);
                    }
                    best = meiner;
                } else {
                    jk2KnotenScheitern(meiner);   // AddFailedNode (g_navnew.cpp:836-840)
                    return -1;
                }
                if (++versuche >= 10) { return -1; }
            }
        }
        if (NavJk2Laufzeit* ich = jk2Stand(welt.ich)) { ich->schubZahl = 0; }   // rc605 (Ende): shoveCount = 0 (g_navnew.cpp:846)
        if (z.wegpunktBis < jetzt) { z.wegpunktBis = jetzt + kJk2WegpunktZeitMitte; }
        stueck = best + 1;
        return best;
    }
    // NPC_ClearPathToGoal (NPC_move.cpp:43-83)
    bool jk2FreiZumZiel() {
        NavSpur tr;
        if (jk2Voraus(w.ziel, tr, (jk2Clipmaske() & ~kNavBody) | kNavBotClip)) { return true; }
        if (std::fabs(z.ort[2] - w.ziel[2]) > 48.0F) { return false; }
        const float radius = maxs[0] > maxs[1] ? maxs[0] : maxs[1];
        const float dist = abstand(z.ort, w.ziel);
        const float tFrac = 1.0F - (radius / dist);
        if (tr.fraction >= tFrac) { return true; }
        if (w.zielNavgoal && jk2Getroffen(tr.endpos, mins, maxs, w.ziel, jk2ZielRadius(), w.zielMitRadius)) { return true; }
        return false;
    }
    // NPC_GetMoveDirectionAltRoute (NPC_move.cpp:226-315), tryStraight qtrue
    bool jk2Richtung(NavVec& dir, float& abstandZiel) {
        Jk2Info info;
        info.richtung = minus(w.ziel, z.ort);
        info.abstand = vektorNorm(info.richtung);
        info.pfadRichtung = info.richtung;
        abstandZiel = info.abstand;
        const auto gesicht = [&]() {
            z.wunschGier = winkel360(qGier(info.richtung));   // "Can't reach goal, just face"
            dir = info.richtung;
            abstandZiel = info.abstand;
            return false;
        };
        if (!jk2FreiZumZiel()) {
            if (jk2Makro(info) == -1) { return gesicht(); }
        } else {
            Jk2Info probe = info;
            if (!jk2Kollision(probe, true, 5)) {
                if (jk2Makro(info) == -1) { return gesicht(); }
            } else {
                info = probe;
            }
        }
        dir = info.richtung;
        abstandZiel = info.abstand;
        return true;
    }
    // NPC_MoveToGoal (NPC_move.cpp:389-474), aufgerufen aus NPC_BSCinematic.
    // kampf: NPC_CheckCombatMove (ein Watchtarget, das nicht das Ziel ist).
    void jk2ZumZiel(bool kampf) {
        ucmdVor = 0;
        ucmdSeit = 0;
        NavVec dir{};
        float abstandZiel = 0.0F;
        if (!jk2Richtung(dir, abstandZiel)) {
            richtung = dir;
            return;
        }
        z.jk2ZielAbstand = abstandZiel;
        richtung = dir;
        const float pfadGier = qGier(dir);   // vectoangles -> lastPathAngles
        z.pfadGier = pfadGier;
        if (kampf) {
            // G_UcmdMoveForDir (NPC_move.cpp:322-366) mit currentAngles
            NavVec vorn{};
            NavVec rechts{};
            qAchsen(z.gier, vorn, rechts);
            NavVec d = dir;
            d[2] = 0.0F;
            (void)vektorNorm(d);
            zBewegung = d;
            const float f = std::clamp(punkt(vorn, d) * 127.0F, -127.0F, 127.0F);
            const float r = std::clamp(punkt(rechts, d) * 127.0F, -127.0F, 127.0F);
            ucmdVor = static_cast<signed char>(std::floor(f));
            ucmdSeit = static_cast<signed char>(std::floor(r));
        } else {
            z.wunschGier = winkel360(pfadGier);
            ucmdVor = 127;
        }
    }
    // ClientThink_real fuer NPCs (codeJK2/game/g_active.cpp:2358-2484) mit
    // NPC_Accelerate (:1537-1597, fullWalkAcc/fullRunAcc qfalse). gierVorher:
    // currentAngles[YAW] vor dem Pmove dieses Bilds. letzterVor/Seit:
    // NPCInfo->last_ucmd.
    void jk2Tempo(float gierVorher, signed char letzterVor, signed char letzterSeit, bool& bewegt, bool& gehTaste) {
        int wunsch = 0;   // NPCInfo->desiredSpeed
        if (ucmdVor != 0 || ucmdSeit != 0) {
            wunsch = static_cast<int>(w.maxTempo);   // BUTTON_WALKING ? walkSpeed : runSpeed
            if (z.jk2Tempo >= 80) {
                if (z.jk2ZielAbstand < kJk2SlowdownDist) {   // NPCAI_NO_SLOWDOWN setzt kein Skript
                    if (static_cast<float>(wunsch) > kJk2MinNpcSpeed) {
                        const float langsam = static_cast<float>(wunsch) * z.jk2ZielAbstand / kJk2SlowdownDist;
                        wunsch = static_cast<int>(std::ceil(langsam));
                        if (static_cast<float>(wunsch) < kJk2MinNpcSpeed) { wunsch = static_cast<int>(kJk2MinNpcSpeed); }
                    }
                }
            }
        }
        // NPC_Accelerate
        const int geh = static_cast<int>(w.gehTempo);
        int& cur = z.jk2Tempo;
        if (wunsch <= geh) {
            if (wunsch > cur + kJk2Beschleunigung) {
                cur += kJk2Beschleunigung;
            } else if (wunsch > cur) {
                cur = wunsch;
            } else if (wunsch < cur) {
                cur = wunsch;   // "stop on a dime"
            }
        } else if (wunsch > cur) {
            cur = wunsch;   // "accelerate instantly"
        } else if (wunsch < cur) {
            cur = wunsch;
        }
        if (cur <= 24 && wunsch < cur) {
            z.tempo = 0;
            cur = 0;
            ucmdVor = 0;
            ucmdSeit = 0;
        } else {
            gehTaste = cur <= geh;
            if (cur > 0 && ucmdVor == 0 && ucmdSeit == 0) {
                ucmdVor = letzterVor;   // "force them to take a couple more steps"
                ucmdSeit = letzterSeit;
            }
            z.tempo = cur;
            const float dreh = (180.0F - std::fabs(winkelDelta(gierVorher, z.wunschGier))) / 180.0F;
            if (dreh < 0.75F) {
                z.tempo = 0;
            } else if (z.jk2ZielAbstand < 100.0F && dreh < 1.0F) {
                z.tempo = static_cast<int>(std::floor(static_cast<float>(z.tempo) * dreh));
            }
        }
        bewegt = ucmdVor != 0 || ucmdSeit != 0;
    }
    // CNavigator::NodeFailed / AddFailedNode (g_navigator.cpp:1729-1772)
    [[nodiscard]] bool jk2KnotenGescheitert(int id) const {
        for (const short k : z.jk2FehlKnoten) {
            if (k - 1 == id) { return true; }
        }
        return false;
    }
    void jk2KnotenScheitern(int id) {
        constexpr int kErst = 5000;   // CHECK_FAILED_EDGE_INTITIAL
        std::size_t j = 0;
        for (; j < z.jk2FehlKnoten.size(); ++j) {
            if (z.jk2FehlKnoten[j] == 0) {
                z.jk2FehlKnoten[j] = static_cast<short>(id + 1);
                if (z.jk2FehlPruefBis == 0) { z.jk2FehlPruefBis = jetzt + kErst; }
                return;
            }
            if (z.jk2FehlKnoten[j] == id + 1) { return; }
        }
        for (j = 0; j + 1 < z.jk2FehlKnoten.size(); ++j) { z.jk2FehlKnoten[j] = z.jk2FehlKnoten[j + 1]; }
        z.jk2FehlKnoten.back() = static_cast<short>(id + 1);
        if (z.jk2FehlPruefBis == 0) { z.jk2FehlPruefBis = jetzt + kErst; }
    }
    // CNavigator::CheckFailedNodes (g_navigator.cpp:1685-1727), in G_RunFrame je
    // Bild: frei von Architektur UND Figuren -> vergessen; durch Architektur zu
    // -> auch vergessen (gegen Figuren laesst es sich nicht pruefen). Neue
    // Pruefung nach CHECK_FAILED_EDGE_INTERVAL + Q_irand(0, 1000) - fest 1500.
    void jk2KnotenPruefen() {
        if (z.jk2FehlPruefBis == 0 || z.jk2FehlPruefBis >= jetzt || jk2Zahl() == 0) { return; }
        int noch = 0;
        for (short& k : z.jk2FehlKnoten) {
            if (k == 0) { continue; }
            ++noch;
            const NavVec& p = jk2Knoten(k - 1).punkt;
            if (!jk2FigurFrei(p, kNavSolid | kNavMonsterClip | kNavBotClip)) {
                k = 0;
                --noch;
            } else if (jk2FigurFrei(p, kNavBody)) {
                k = 0;
                --noch;
            }
        }
        z.jk2FehlPruefBis = noch == 0 ? 0 : jetzt + 1500;
    }
    // G_RunFrame (g_main.cpp:1282-1300): ein alter Wegpunkt verfaellt.
    void jk2WegpunkteAltern() {
        if (z.wegpunkt != 0 && z.wegpunktBis < jetzt) {
            z.letzterWegpunkt = z.wegpunkt;
            z.wegpunkt = 0;
        }
        if (z.zielWegpunkt != 0 && z.zielWegpunktBis < jetzt) {
            z.zielLetzterWegpunkt = z.zielWegpunkt;
            z.zielWegpunkt = 0;
        }
    }

    // --- BS_NOCLIP -------------------------------------------------------------
    // VectorNormalize (q_math): mit dem Kehrwert malnehmen, Null bleibt Null.
    static float vektorNorm(NavVec& v) {
        const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (l != 0.0F) {
            const float il = 1.0F / l;
            v = {v[0] * il, v[1] * il, v[2] * il};
        }
        return l;
    }
    // NPC_BSNoClip (NPC_behavior.cpp:1182-1212 MD), Zweig mit Ziel: desiredYaw
    // = vectoangles(Ziel - Ort), ucmd aus den Achsen von currentAngles VOR
    // dem Drehen (Nick 0 - NPC_BSNoClip setzt kein desiredPitch).
    void ohneKoerperZiel(signed char& vor, signed char& seit, signed char& hoch) {
        NavVec dir = minus(w.ziel, z.ort);
        z.wunschGier = qGier(dir);
        NavVec vorn{};
        NavVec rechts{};
        qAchsen(z.gier, vorn, rechts);
        (void)vektorNorm(dir);
        vor = static_cast<signed char>(std::floor(punkt(vorn, dir) * 127.0F));
        seit = static_cast<signed char>(std::floor(punkt(rechts, dir) * 127.0F));
        hoch = static_cast<signed char>(std::floor(dir[2] * 127.0F));
    }
    // PM_NoclipMove (bg_pmove.cpp:4860-4939 MD) mit pml.forward/right aus
    // ps.viewangles NACH NPC_UpdateAngles. Kein Boden, keine Waende.
    void pmoveOhneKoerper(signed char vor, signed char seit, signed char hoch) {
        const float dt = 0.05F;
        NavVec& vel = z.tempoVek;
        // Reibung: pm_friction * 1.5 ("extra friction"), control mindestens
        // pm_stopspeed
        const float speed = laenge(vel);
        if (speed < 1.0F) {
            vel = {0.0F, 0.0F, 0.0F};
        } else {
            constexpr float kReibung = 6.0F * 1.5F;
            const float control = speed < kPmStopSpeed ? kPmStopSpeed : speed;
            const float drop = control * kReibung * dt;
            float neu = speed - drop;
            if (neu < 0.0F) { neu = 0.0F; }
            neu /= speed;
            vel = mal(vel, neu);
        }
        // PM_CmdScale (bg_pmove.cpp:980-1003): ps.speed * max / (127 * total)
        int maxm = std::abs(static_cast<int>(vor));
        if (std::abs(static_cast<int>(seit)) > maxm) { maxm = std::abs(static_cast<int>(seit)); }
        if (std::abs(static_cast<int>(hoch)) > maxm) { maxm = std::abs(static_cast<int>(hoch)); }
        float scale = 0.0F;
        if (maxm != 0) {
            const float total = std::sqrt(static_cast<float>(vor * vor + seit * seit + hoch * hoch));
            scale = static_cast<float>(z.tempo) * static_cast<float>(maxm) / (127.0F * total);
        }
        NavVec vorn{};
        NavVec rechts{};
        qAchsen(z.gier, vorn, rechts);   // pml.forward/right aus ps.viewangles
        NavVec wishvel{};
        for (std::size_t i = 0; i < 3; ++i) {
            wishvel[i] = vorn[i] * static_cast<float>(vor) + rechts[i] * static_cast<float>(seit);
        }
        wishvel[2] += static_cast<float>(hoch);
        NavVec wishdir = wishvel;
        float wishspeed = vektorNorm(wishdir);
        wishspeed *= scale;
        // PM_Accelerate (bg_pmove.cpp:949) mit pm_accelerate
        const float aktuell = punkt(vel, wishdir);
        const float dazu = wishspeed - aktuell;
        if (dazu > 0.0F) {
            float acc = kPmAccelerate * dt * wishspeed;
            if (acc > dazu) { acc = dazu; }
            vel = plus(vel, mal(wishdir, acc));
        }
        // VectorMA (ps.origin, frametime, velocity)
        z.ort = plus(z.ort, mal(vel, dt));
    }
};

}  // namespace

std::shared_ptr<const NavWelt> navWeltAusEntities(const std::vector<MapEntity>& ents) {
    // Nach dem Inhalt der Entities, die das Netz bilden.
    std::uint64_t h = 1469598103934665603ULL;
    const auto dazu = [&h](const std::string& t) {
        for (const char c : t) { h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ULL; }
        h = (h ^ 0xffU) * 1099511628211ULL;
    };
    // rc604 fix604: mit den Regeln von Jedi Outcast ein anderes Netz.
    const bool jk2 = gJk2Nav.load(std::memory_order_relaxed);
    if (jk2) { dazu("jk2"); }
    for (const MapEntity& e : ents) {
        const std::string k = klein(e.classname);
        if (k != "waypoint" && k != "waypoint_small" && k != "waypoint_navgoal" && k != "point_combat" && !(jk2 && k == "func_door")) { continue; }
        dazu(k);
        dazu(e.origin);
        dazu(e.targetname);
        for (const char* key : {"target", "target2", "target3", "target4", "targetJump", "spawnflags", "radius"}) {
            dazu(text(e, key));
        }
    }
    static std::mutex m;
    static std::map<std::uint64_t, std::shared_ptr<const NavWelt>> speicher;
    const std::lock_guard<std::mutex> lock(m);
    const auto it = speicher.find(h);
    if (it != speicher.end()) { return it->second; }
    auto w = std::make_shared<NavWelt>();
    w->netz = baueNavNetz(ents, NavBauHilfe{});
    w->kennung = h | 1ULL;
    if (speicher.size() > 64) { speicher.clear(); }
    speicher[h] = w;
    return w;
}

int navNaechsterKnoten(const NavWelt& welt, const NavVec& pos, int vorher, int ziel) {
    LaufWerte w;
    LaufZustand z;
    Lauf l(welt, w, z);
    return l.naechster(pos, vorher, ziel);
}

std::vector<NavKampfPunkt> navKampfPunkte(const std::vector<MapEntity>& ents, const NavWelt& welt) {
    constexpr int kMaxCombatPoints = 512;   // MAX_COMBAT_POINTS (g_local.h:138, codeJK2 ebenso)
    std::vector<NavKampfPunkt> aus;
    LaufWerte w;
    LaufZustand z;
    Lauf l(welt, w, z);
    const NavNetz* netz = welt.netz.get();
    const bool jk2 = netz != nullptr && netz->jk2 != nullptr;
    std::map<int, int> knotenVon;   // Entity -> PT_COMBATNODE
    if (netz != nullptr && !jk2) {
        for (std::size_t k = 1; k < netz->knoten.size(); ++k) {
            if (netz->knoten[k].typ == NavKnoten::Kampf) { knotenVon[netz->knoten[k].entity] = static_cast<int>(k); }
        }
    }
    std::vector<char> gescheitert;   // Jedi Outcast: nodeChecked des Markers ueber alle Punkte
    int zahl = 0;
    for (std::size_t i = 0; i < ents.size(); ++i) {
        if (klein(ents[i].classname) != "point_combat") { continue; }
        NavKampfPunkt p;
        p.entity = static_cast<int>(i);
        if (zahl >= kMaxCombatPoints) {
            p.zuViele = true;
            aus.push_back(p);
            continue;
        }
        ++zahl;
        // G_SpawnVector("origin", "0 0 0")
        std::istringstream is(ents[i].origin);
        is >> p.ort[0] >> p.ort[1] >> p.ort[2];
        p.ort[2] += 0.125F;
        const auto kv = knotenVon.find(p.entity);
        p.knoten = kv != knotenVon.end() ? kv->second : 0;
        if (jk2) {
            const int id = l.jk2MarkerWegpunkt(p.ort, gescheitert);
            p.zuordnung = id;
            p.ohneWegpunkt = id < 0;
            if (id >= 0) { p.zuOrt = netz->jk2->knoten[static_cast<std::size_t>(id)].punkt; }
        } else {
            const int h = l.naechster(p.ort, 0, 0);
            p.zuordnung = h;
            p.ohneWegpunkt = h == 0;
            if (h > 0) {
                p.zuOrt = netz->knoten[static_cast<std::size_t>(h)].punkt;
                p.zuEntity = netz->knoten[static_cast<std::size_t>(h)].entity;
            } else if (h < 0) {
                // PointOnEdge (ProjectToLine), wie GetNearestNode ihn prueft
                const NavKante& k = netz->kanten[static_cast<std::size_t>(-h)];
                p.zuOrt = p.ort;
                (void)aufGerade(p.zuOrt, netz->knoten[static_cast<std::size_t>(k.a)].punkt, netz->knoten[static_cast<std::size_t>(k.b)].punkt);
            }
        }
        aus.push_back(p);
    }
    return aus;
}

// --- Stufe 8b Punkt 3: ein Spieler (siehe navlauf.h) ----------------------------

namespace {
// AngleVectors (q_math.c) mit Nick, ohne Rollen
void winkelAchsen(float nick, float gier, NavVec& vorn, NavVec& rechts, NavVec& oben) {
    const float g = gier * (3.14159265358979323846F * 2.0F / 360.0F);
    const float n = nick * (3.14159265358979323846F * 2.0F / 360.0F);
    const float sy = std::sin(g);
    const float cy = std::cos(g);
    const float sp = std::sin(n);
    const float cp = std::cos(n);
    vorn = {cp * cy, cp * sy, -sp};
    rechts = {sy, -cy, 0.0F};   // -1*sr*sp*cy + -1*cr*-sy mit sr = 0, cr = 1
    oben = {sp * cy, sp * sy, cp};
}
}  // namespace

float navSpielerAugenhoehe(const NavSpieler& s) { return (s.geduckt ? 16.0F : 40.0F) - 4.0F; }

void navSpielerPmove(NavSpieler& s, const NavSpurFn& spur, const NavSpielerEingabe& e, int msec) {
    if (msec < 1) { return; }
    if (msec > 200) { msec = 200; }   // PmoveSingle: "if ( pml.msec > 200 ) pml.msec = 200"
    const float dt = static_cast<float>(msec) * 0.001F;
    // PmoveSingle: "if ( pm->cmd.upmove < 10 ) pm->ps->pm_flags &= ~PMF_JUMP_HELD"
    if (e.hoch < 10) { s.sprungGehalten = false; }
    if (s.noclip) {
        // PM_NoclipMove (bg_pmove.cpp:3374-3486 OpenJK)
        s.geduckt = false;
        s.amBoden = false;
        const float speed = std::sqrt(s.tempo[0] * s.tempo[0] + s.tempo[1] * s.tempo[1] + s.tempo[2] * s.tempo[2]);
        if (speed < 1.0F) {
            s.tempo = {0.0F, 0.0F, 0.0F};
        } else {
            const float friction = kNpcFriction * 1.5F;   // pm_friction * 1.5 "extra friction"
            const float control = speed < kPmStopSpeed ? kPmStopSpeed : speed;
            const float drop = control * friction * dt;
            float neu = speed - drop;
            if (neu < 0.0F) { neu = 0.0F; }
            neu /= speed;
            s.tempo = {s.tempo[0] * neu, s.tempo[1] * neu, s.tempo[2] * neu};
        }
        // PM_CmdScale
        int maxm = std::abs(static_cast<int>(e.vor));
        maxm = std::max(maxm, std::abs(static_cast<int>(e.seit)));
        maxm = std::max(maxm, std::abs(static_cast<int>(e.hoch)));
        float scale = 0.0F;
        if (maxm != 0) {
            const float total = std::sqrt(static_cast<float>(e.vor * e.vor + e.seit * e.seit + e.hoch * e.hoch));
            scale = static_cast<float>(s.geschwindigkeit) * static_cast<float>(maxm) / (127.0F * total);
        }
        NavVec vorn{};
        NavVec rechts{};
        NavVec oben{};
        winkelAchsen(s.nick, s.gier, vorn, rechts, oben);
        const auto fm = static_cast<float>(e.vor);
        const auto sm = static_cast<float>(e.seit);
        NavVec wishvel{vorn[0] * fm + rechts[0] * sm, vorn[1] * fm + rechts[1] * sm, vorn[2] * fm + rechts[2] * sm};
        wishvel[2] += static_cast<float>(e.hoch);
        NavVec wishdir = wishvel;
        float wishspeed = Lauf::vektorNorm(wishdir);
        wishspeed *= scale;
        // PM_Accelerate (pm_accelerate)
        const float aktuell = punkt(s.tempo, wishdir);
        const float dazu = wishspeed - aktuell;
        if (dazu > 0.0F) {
            float acc = kPmAccelerate * dt * wishspeed;
            if (acc > dazu) { acc = dazu; }
            s.tempo = plus(s.tempo, mal(wishdir, acc));
        }
        s.ort = plus(s.ort, mal(s.tempo, dt));   // "move"
        return;
    }
    NavWelt welt;
    welt.spur = spur;
    welt.boden = [](float, float, float, float, float&) { return false; };   // nur fuer "mit Spuren": Lauf::pmove fragt welt.boden nicht
    LaufWerte w;
    w.halbBreite = 16.0F;   // DEFAULT_MINS_0 -16 (g_client.cpp)
    w.hoeheOben = 40.0F;    // DEFAULT_MAXS_2
    w.stufe = 18.0F;        // STEPSIZE
    w.schwerkraft = s.schwerkraft;
    w.fallen = true;
    LaufZustand z;
    z.ort = s.ort;
    z.tempoVek = s.tempo;
    z.tempo = s.geschwindigkeit;
    z.gier = s.gier;
    z.amBoden = s.amBoden;
    z.pmZeit = s.pmZeit;
    Lauf l(welt, w, z);
    l.spieler = true;
    l.jk2Pm = s.jk2;
    l.ucmdVor = e.vor;
    l.ucmdSeit = e.seit;
    l.ucmdHoch = e.hoch;
    l.spielerSprungGehalten = &s.sprungGehalten;
    l.spielerSpringt = &s.springt;
    l.spielerMachtStufe = s.machtStufe;   // Stufe 9 Punkt 4
    l.spielerLevitation = &s.levitation;
    l.spielerMachtStart = &s.machtStart;
    // PM_CheckDuck (bg_pmove.cpp:5684 OpenJK): upmove < 0 duckt; sonst aufstehen,
    // wenn der Kasten in voller Hoehe frei ist
    if (e.hoch < 0) {
        s.geduckt = true;
    } else if (s.geduckt) {
        NavVec hoch = l.maxs;
        hoch[2] = 40.0F;
        const NavSpur tr = spurDurch(spur, s.ort, l.mins, hoch, s.ort, kNavKeineEntity, kNavMaskPlayerSolid);
        if (!tr.allsolid) { s.geduckt = false; }
    }
    if (s.geduckt) { l.maxs[2] = 16.0F; }   // CROUCH_MAXS_2
    l.spielerGeduckt = s.geduckt;
    l.pmove(dt, msec);
    s.ort = z.ort;
    s.tempo = z.tempoVek;
    s.amBoden = z.amBoden;
    s.pmZeit = z.pmZeit;
    if (s.amBoden) {   // "on ground": forceJumpZStart 0, PMF_JUMPING weg; FP_LEVITATION endet (WP_ForcePowerStop)
        s.springt = false;
        s.machtStart = 0.0F;
        s.levitation = false;
    }
}

namespace {
// --- Zwischenspeicher der Plaene ----------------------------------------------
std::uint64_t mische(std::uint64_t h, std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    return h;
}
std::uint64_t bits(float f) {
    std::uint32_t u = 0;
    static_assert(sizeof(u) == sizeof(f));
    std::memcpy(&u, &f, sizeof(u));
    return u;
}
std::uint64_t planSchluessel(const NavWelt& welt, const LaufZustand& z, const LaufWerte& w, double ab, double grenze) {
    std::uint64_t h = welt.kennung;
    for (const float f : z.ort) { h = mische(h, bits(f)); }
    for (const float f : z.tempoVek) { h = mische(h, bits(f)); }
    for (const float f : {z.gier, z.wunschGier, z.pfadGier, w.zielRadius, w.maxTempo, w.gehTempo, w.drehRate,
                          w.halbBreite, w.hoeheOben, w.stufe, static_cast<float>(w.gangSchalter),
                          w.geduckt ? w.hockHoehe : -1.0F, z.geduckt ? 1.0F : 0.0F}) {   // Pruefung 3
        h = mische(h, bits(f));
    }
    for (const float f : w.ziel) { h = mische(h, bits(f)); }
    for (const int i : {z.tempo, z.seiteAusweichen, z.letzteSeite, z.seiteBis, z.safeCheckBis, z.safeDauerBis, z.wegpunkt,
                        z.letzterWegpunkt, z.wegpunktBis, z.zielWegpunkt, z.zielLetzterWegpunkt, z.zielWegpunktBis,
                        z.pfadEnde, z.pfadAStarBis, z.pfadGroesse, static_cast<int>(z.pfadDa), static_cast<int>(z.pfadErfolg),
                        static_cast<int>(w.zielGesetzt), static_cast<int>(w.ohneKoerper)}) {
        h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i)));
    }
    // rc601 (bewegung, teil 3): Boden, Fallen, Vorlauf.
    for (const int i : {static_cast<int>(z.amBoden), z.pmZeit, static_cast<int>(w.fallen), static_cast<int>(w.spawnVorlauf),
                        static_cast<int>(w.spawnImFesten), z.bodenEnt}) {   // rc605 (Ende): bodenEnt
        h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i)));
    }
    h = mische(h, static_cast<std::uint64_t>(std::bit_cast<std::uint64_t>(z.bodenAbMs)));   // rc605 (Ende)
    h = mische(h, bits(w.schwerkraft));
    h = mische(h, static_cast<std::uint64_t>(std::llround(std::max(-1.0e12, w.zielAbMs) * 16.0)));
    // rc605: BS_JUMP
    if (w.bsJump || z.sprung.bsAktiv) {
        for (const int i : {0x42534a, static_cast<int>(w.bsJump), w.hockeMs, w.landMs, static_cast<int>(z.sprung.bsAktiv),
                            z.sprung.bsZustand, z.sprung.beinTimer, z.sprung.bsAnim, z.sprung.bsAnimAb}) {
            h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i)));
        }
    }
    // rc605 FU4: die Sprungkette (Animationen, Timer, Absprung).
    {
        const LaufZustand::Sprung& sk = z.sprung;
        if (sk.beinAnim != 0 || sk.torsoAnim != 0 || sk.torsoTimer != 0 || sk.abgehoben || w.kannSpringen || w.bsJump ||
            sk.jumpZStart != 0.0F || sk.rueckwaerts || sk.torsoGesetztAb >= 0 || sk.rennt || w.darfRollen) {
            for (const int i : {0x4b4554, sk.beinAnim, sk.beinAnimAb, sk.torsoAnim, sk.torsoAnimAb, sk.torsoTimer,
                                static_cast<int>(sk.abgehoben), sk.beinTimer, w.sprungAnimArt, w.sprungAnimMs, w.landMs,
                                w.forceLandMs, static_cast<int>(sk.rueckwaerts), sk.torsoGesetztAb, static_cast<int>(bits(sk.jumpZStart)),
                                static_cast<int>(sk.rennt), static_cast<int>(w.darfRollen), static_cast<int>(w.keineAkrobatik)}) {
                h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i)));
            }
        }
        // rc605 (Rest): was PM_CrashLand bei jeder Landung liest.
        for (const int i : {0x4c4e44, w.levitation, w.landKlasse}) { h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i))); }
        // rc608 Teil 5: PM_FallToDeath, die Lunge
        for (const int i : {0x4c5453, static_cast<int>(w.fallTod.pruefen), w.fallTod.gesundheit,
                            static_cast<int>(w.fallTod.jediSchutz), static_cast<int>(w.fallTod.raketen), static_cast<int>(w.fallTod.hatFallDeath1),
                            w.fallTod.animMs, static_cast<int>(w.lungeBeimRollen)}) {
            h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i)));
        }
        for (const int i : w.landeMs) { h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i))); }
    }
    // rc605: Spruenge und der Merker "blockiert" (nur mit SCF_NAV_CAN_JUMP).
    if (w.kannSpringen) {
        h = mische(h, w.keineAkrobatik ? 0x4e4f4143ULL : 0x41434fULL);   // rc605: SET_NO_ACROBATICS
        const LaufZustand::Sprung& sp = z.sprung;
        for (const int i : {0x535052, static_cast<int>(sp.springt), static_cast<int>(sp.laeuft), sp.zurueckBis, sp.zurueckSperreBis,
                            sp.naechsterAb, static_cast<int>(sp.blockiert), sp.blockiertSeit, static_cast<int>(sp.blockiertEnt)}) {
            h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i)));
        }
        for (const float f : {sp.ziel[0], sp.ziel[1], sp.ziel[2], sp.maxXY, sp.maxZ, sp.zStart, sp.blockiertOrt[0], sp.blockiertOrt[1],
                              sp.blockiertOrt[2], w.weltSchwerkraft}) {
            h = mische(h, bits(f));
        }
    }
    // rc604 fix604 (JK2 Stufe 3)
    if (gJk2Nav.load(std::memory_order_relaxed)) {
        for (const short k : z.jk2FehlKnoten) { h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint16_t>(k))); }
        for (const int i : {0x4a4b32, z.jk2Tempo, z.jk2Blockiert, z.jk2FehlPruefBis, static_cast<int>(w.zielMitRadius), static_cast<int>(w.zielNavgoal),
                            static_cast<int>(w.schwert), static_cast<int>(static_cast<bool>(w.fremdGier))}) {
            h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i)));
        }
        h = mische(h, bits(z.jk2ZielAbstand));
    }
    // rc601 integ: Takt des Verhaltens (OpenJK) und was er weiterbenutzt.
    if (w.verhaltenTaktMs > static_cast<int>(kNavDenkMs)) {
        h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(w.verhaltenTaktMs)));
        h = mische(h, static_cast<std::uint64_t>(std::llround(std::max(-1.0e12, z.denkNullMs) * 16.0)));
        for (const float f : z.letzteBewegung) { h = mische(h, bits(f)); }
        for (const int i : {static_cast<int>(z.letzterVor), static_cast<int>(z.letzterSeit), static_cast<int>(z.letzterHoch),
                            static_cast<int>(z.letzteGehTaste)}) {
            h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(i)));
        }
    }
    // Der Pfad mit seinem Inhalt (nicht dem Zeiger): ein Plan nach einem
    // Weg ueber das Netz beginnt fast immer mit einem Pfad.
    if (z.pfad) {
        for (const NavPfadPunkt& pp : *z.pfad) {
            for (const float f : {pp.punkt[0], pp.punkt[1], pp.punkt[2], pp.tempo, pp.abbremsRadius, pp.erreichtRadius2,
                                  pp.abstand, pp.eta}) {
                h = mische(h, bits(f));
            }
            h = mische(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(pp.knoten)));
        }
    }
    h = mische(h, static_cast<std::uint64_t>(std::llround(ab * 16.0)));
    h = mische(h, static_cast<std::uint64_t>(std::llround(grenze)));
    return h;
}
// rc601 (bewegung, teil 3): ein Eintrag merkt sich, mit welchem Stand der
// Mover er gerechnet wurde.
struct PlanEintrag {
    std::shared_ptr<const LaufPlan> plan;
    std::shared_ptr<const NavMoverPlan> mover;
};
struct PlanSpeicher {
    std::mutex m;
    std::list<std::pair<std::uint64_t, PlanEintrag>> lru;
    std::unordered_map<std::uint64_t, decltype(lru)::iterator> index;
};
PlanSpeicher& planSpeicher() {
    static PlanSpeicher s;
    return s;
}

// rc601 (bewegung, teil 3): Gilt ein Plan, der mit den Movern `alt` gerechnet
// wurde, auch mit `neu`? Ja, wenn in keinem Denkbild eine Spur einen Mover
// beruehrt, der zu dieser Zeit anders steht (beide Stellungen, mit dem Radius
// um den Ursprung - wie die grobe Pruefung der Spur), und kein Denkbild, das
// is_valid einer Tuer-/Wandkante fragte, einen anderen moverState/contents
// sieht. Eine Spur haengt nur an dem, was ihren Kasten beruehrt; is_valid nur
// an diesen Zustaenden - also rechnete die Engine dann Bit fuer Bit dasselbe.
bool planGiltMit(const LaufPlan& p, const NavMoverPlan* alt, const NavMoverPlan* neu, const NavNetz* netz) {
    if (alt == neu) { return true; }
    if ((alt == nullptr || alt->mover.empty()) && (neu == nullptr || neu->mover.empty())) { return true; }
    if (alt != nullptr && neu != nullptr && alt->kennung != 0 && alt->kennung == neu->kennung) { return true; }
    // Alle Mover, die in einem der beiden Plaene stehen.
    std::vector<int> ents;
    for (const NavMoverPlan* mp : {alt, neu}) {
        if (mp == nullptr) { continue; }
        for (const NavMoverPlan::Mover& m : mp->mover) {
            if (std::find(ents.begin(), ents.end(), m.entity) == ents.end()) { ents.push_back(m.entity); }
        }
    }
    const auto standIn = [](const NavMoverPlan* mp, int e, double t, const NavMoverPlan::Stand*& s, float& r) {
        if (mp == nullptr) { return false; }
        const NavMoverPlan::Stand* x = mp->standVon(e, t);
        if (x == nullptr) { return false; }
        s = x;
        r = mp->mover[static_cast<std::size_t>(mp->nachEntity[static_cast<std::size_t>(e)])].radius;
        return true;
    };
    // is_valid liest den Stand nur fuer die Entity einer Tuer-/Wandkante.
    std::vector<char> anKante(ents.size(), 0);
    if (netz != nullptr) {
        for (std::size_t i = 1; i < netz->kanten.size(); ++i) {
            const NavKante& kn = netz->kanten[i];
            if (!(kn.hat(NavKante::TuerSperrt) || kn.hat(NavKante::WandSperrt))) { continue; }
            for (std::size_t j = 0; j < ents.size(); ++j) {
                if (ents[j] == kn.entity) { anKante[j] = 1; }
            }
        }
    }
    for (const LaufTakt& k : p.takte) {
        for (std::size_t ei = 0; ei < ents.size(); ++ei) {
            const int e = ents[ei];
            const NavMoverPlan::Stand* sa = nullptr;
            const NavMoverPlan::Stand* sn = nullptr;
            float ra = 0.0F;
            float rn = 0.0F;
            const bool inAlt = standIn(alt, e, k.t, sa, ra);
            const bool inNeu = standIn(neu, e, k.t, sn, rn);
            // Wer nur in einem Plan steht, steht im anderen wie am Anfang.
            if (!inAlt) {
                const NavMoverPlan::Mover& m = neu->mover[static_cast<std::size_t>(neu->nachEntity[static_cast<std::size_t>(e)])];
                sa = &m.anfang;
                ra = m.radius;
            }
            if (!inNeu) {
                const NavMoverPlan::Mover& m = alt->mover[static_cast<std::size_t>(alt->nachEntity[static_cast<std::size_t>(e)])];
                sn = &m.anfang;
                rn = m.radius;
            }
            if (sa->gleich(*sn)) { continue; }
            if (k.kantenGefragt && anKante[ei] != 0 &&
                (sa->zustand != sn->zustand || sa->fest != sn->fest || sa->verriegelt != sn->verriegelt)) {
                return false;
            }
            const NavMoverPlan* mp = inNeu ? neu : alt;
            const NavMoverPlan::Mover& mv = mp->mover[static_cast<std::size_t>(mp->nachEntity[static_cast<std::size_t>(e)])];
            for (const auto& [s, r] : {std::pair{sa, ra}, std::pair{sn, rn}}) {
                if (!s->fest) { continue; }   // ohne contents hielt er keine Spur auf
                // Ohne Drehung der Kasten des Modells (absmin/absmax mit dem
                // Epsilon 1 aus SV_LinkEntity), sonst die Kugel um den Ursprung.
                const bool gedreht = s->winkel[0] != 0.0F || s->winkel[1] != 0.0F || s->winkel[2] != 0.0F || !mv.kastenDa;
                bool trifft = true;
                for (std::size_t a = 0; a < 3; ++a) {
                    const float lo = gedreht ? s->ort[a] - r : s->ort[a] + mv.kastenMin[a] - 1.0F;
                    const float hi = gedreht ? s->ort[a] + r : s->ort[a] + mv.kastenMax[a] + 1.0F;
                    if (hi < k.spurMin[a] || lo > k.spurMax[a]) { trifft = false; }
                }
                if (trifft) { return false; }
            }
        }
    }
    return true;
}
}  // namespace

// --- rc601 (bewegung, teil 3): NavMoverPlan ------------------------------------
const NavMoverPlan::Stand& NavMoverPlan::bei(const Mover& m, double t) const {
    if (m.takte.empty()) { return m.anfang; }
    const double f = std::floor((t + 0.5) / kNavDenkMs);
    if (f <= 0.0) { return m.takte.front(); }
    const auto i = static_cast<std::size_t>(f);
    return i < m.takte.size() ? m.takte[i] : m.takte.back();
}
const NavMoverPlan::Stand* NavMoverPlan::standVon(int entity, double t) const {
    if (entity < 0 || static_cast<std::size_t>(entity) >= nachEntity.size()) { return nullptr; }
    const int i = nachEntity[static_cast<std::size_t>(entity)];
    if (i < 0) { return nullptr; }
    return &bei(mover[static_cast<std::size_t>(i)], t);
}
bool NavMoverPlan::kantenUnveraendert(double t) const {
    if (kantenWieAnfang.empty()) { return true; }
    const double f = std::floor((t + 0.5) / kNavDenkMs);
    const std::size_t i = f <= 0.0 ? 0U : std::min(static_cast<std::size_t>(f), kantenWieAnfang.size() - 1U);
    return kantenWieAnfang[i];
}
void NavMoverPlan::fertig(std::size_t entities) {
    nachEntity.assign(entities, -1);
    std::size_t takte = 0;
    std::uint64_t h = 1469598103934665603ULL;
    const auto dazu = [&h](const void* p, std::size_t n) {
        const auto* b = static_cast<const unsigned char*>(p);
        for (std::size_t i = 0; i < n; ++i) { h = (h ^ b[i]) * 1099511628211ULL; }
    };
    for (std::size_t i = 0; i < mover.size(); ++i) {
        const Mover& m = mover[i];
        if (m.entity >= 0 && static_cast<std::size_t>(m.entity) < entities) { nachEntity[static_cast<std::size_t>(m.entity)] = static_cast<int>(i); }
        takte = std::max(takte, m.takte.size());
        dazu(&m.entity, sizeof(m.entity));
        for (const Stand& s : m.takte) {
            dazu(s.ort.data(), sizeof(float) * 3);
            dazu(s.winkel.data(), sizeof(float) * 3);
            const unsigned char z[3] = {static_cast<unsigned char>(s.fest), static_cast<unsigned char>(s.zustand),
                                        static_cast<unsigned char>(s.verriegelt)};
            dazu(z, 3);
        }
    }
    kantenWieAnfang.assign(std::max<std::size_t>(takte, 1U), true);
    for (std::size_t f = 0; f < kantenWieAnfang.size(); ++f) {
        for (const Mover& m : mover) {
            const Stand& s = m.takte.empty() ? m.anfang : m.takte[std::min(f, m.takte.size() - 1U)];
            if (s.zustand != m.anfang.zustand || s.fest != m.anfang.fest || s.verriegelt != m.anfang.verriegelt) {
                kantenWieAnfang[f] = false;
                break;
            }
        }
    }
    kennung = mover.empty() ? 0U : (h | 1U);
}

namespace {
// rc601 (bewegung, teil 3): die Rechnung eines Plans Denkbild fuer Denkbild,
// damit mehrere Figuren im selben Takt rechnen koennen (navKoerperLauf) -
// planeLauf ruft schritt() bis fertig.
struct LaufRechner {
    const NavWelt& welt;
    LaufPlan plan;
    LaufZustand z;
    LaufWerte w;
    bool zielDa = false;
    double t = 0.0;
    double grenzeMs = 0.0;
    int ersteMs = 50;
    bool ersterZielTakt = true;
    NavVec ruheOrt{};
    double ruheSeit = 0.0;
    bool fertig = false;
    bool ohneNie = false;   // kein Abbruch, wenn sie lange steht (andere Figuren koennen den Weg freigeben)
    std::vector<Jk2FehlStand> jk2Fehl;   // rc605 (Rest): CheckAllFailedEdges (je Plan aus der Zeit nachgerechnet)
    // rc605 (Ende): allein (ohne NavWelt::jk2FehlWelt) die gescheiterten Kanten
    // dieses Plans ab dem Kartenstart, CheckAllFailedEdges in jedem Bild.
    std::unique_ptr<NavJk2FehlWelt> eigeneFehl;
    // rc605 (Ende): G_TestEntityPosition (g_mover.cpp:108-151 MD) fuer einen
    // Mitfahrer - der Kasten an ort, clipmask, mit den Movern und Koerpern im Bild ms.
    [[nodiscard]] std::function<bool(const NavVec&, double)> freiFn() const {
        const NavVec mi{-w.halbBreite, -w.halbBreite, kDefaultMins2};
        const NavVec ma{w.halbBreite, w.halbBreite, w.hoeheOben};
        const NavWelt* wl = &welt;
        const int ign = welt.ich >= 0 ? kNavKoerperBasis + welt.ich : kNavKeineEntity;
        return [wl, mi, ma, ign](const NavVec& p, double ms) {
            NavSpur r;
            const std::uint32_t maske = kNavMaskNpcSolid;
            if (wl->spurZeit) {
                r = wl->spurZeit(p, mi, ma, p, ign, maske, ms);
            } else if (wl->spur) {
                r = wl->spur(p, mi, ma, p, ign, maske);
            }
            if (r.startsolid || r.allsolid) { return false; }
            if (wl->koerper != nullptr) {
                for (const NavKoerperKasten& k : *wl->koerper) {
                    if (kNavKoerperBasis + k.id == ign) { continue; }
                    bool drin = true;
                    for (std::size_t i = 0; i < 3; ++i) {
                        if (p[i] + ma[i] <= k.ort[i] + k.mins[i] || p[i] + mi[i] >= k.ort[i] + k.maxs[i]) { drin = false; }
                    }
                    if (drin) { return false; }
                }
            }
            return true;
        };
    }
    NavJk2FehlWelt* fehlWeltBis(double bis) {
        if (welt.jk2FehlWelt != nullptr) { return welt.jk2FehlWelt; }
        if (!gJk2Nav.load(std::memory_order_relaxed) || !welt.netz || !welt.netz->jk2 || w.ohneKoerper) { return nullptr; }
        const NavNetzJk2& n = *welt.netz->jk2;
        if (!eigeneFehl) {
            eigeneFehl = std::make_unique<NavJk2FehlWelt>();
            jk2FehlWeltAnfang(*eigeneFehl, n);
        }
        NavJk2FehlWelt& fw = *eigeneFehl;
        const NavVec selbstMi{-w.halbBreite, -w.halbBreite, kDefaultMins2};
        const NavVec selbstMa{w.halbBreite, w.halbBreite, w.hoeheOben};
        const auto kasten = [&](int ent, NavVec& mi, NavVec& ma, int& ign, std::uint32_t& m) {
            if (ent != kNavJk2Selbst) { return false; }
            mi = selbstMi;
            ma = selbstMa;
            ign = kNavKeineEntity;
            m = kJk2MaskNpcSolid;
            return true;
        };
        // Bilder, in denen kein Platz faellig ist, aendern nichts - zum naechsten
        // faelligen (das erste Bild mit level.time > checkTime).
        for (;;) {
            double naechstes = 1.0e300;
            for (const NavJk2FehlWelt::Platz& p : fw.plaetze) {
                if (p.a == -1) { continue; }
                double tf = kNavDenkMs * (std::floor(p.pruef / kNavDenkMs + 1.0e-9) + 1.0);
                if (tf <= fw.geprueftBis + 0.5) { tf = fw.geprueftBis + kNavDenkMs; }
                naechstes = std::min(naechstes, tf);
            }
            if (naechstes > bis + 0.5) { break; }
            const double tf = naechstes;
            const auto spur = [&](const NavVec& a, const NavVec& mi, const NavVec& ma, const NavVec& b, int ign, std::uint32_t m) {
                if (welt.spurZeit) { return welt.spurZeit(a, mi, ma, b, ign, m, tf); }
                if (welt.spur) { return welt.spur(a, mi, ma, b, ign, m); }
                NavSpur r;
                r.endpos = b;
                return r;
            };
            jk2FehlAllePruefen(fw, n, welt, tf, spur, kasten);
            fw.geprueftBis = tf;
        }
        fw.geprueftBis = std::max(fw.geprueftBis, bis);
        return &fw;
    }
    LaufRechner(const NavWelt& wl, const LaufZustand& start, const LaufWerte& werte, double abMs, double grenze)
        : welt(wl), grenzeMs(grenze) {
        plan.abMs = abMs;
        plan.anfang = start;
        plan.hoeheGilt = welt.boden && (welt.spur || welt.spurZeit) && werte.fallen && !werte.ohneKoerper;
        z = start;
        w = werte;
        zielDa = w.zielGesetzt;
        z.vorlaufErledigt();   // rc601 (bewegung, teil 3): dieser Plan hat ihn
        // rc605: Q3_SetBState(BS_JUMP) setzt jumpState = JS_FACING
        // (Q3_Interface.cpp:2684-2687 MD); ohne BS_JUMP gilt die Folge nicht mehr.
        if (werte.bsJump && !z.sprung.bsAktiv) {
            z.sprung.bsAktiv = true;
            z.sprung.bsZustand = 1;
        } else if (!werte.bsJump) {
            z.sprung.bsAktiv = false;
            z.sprung.bsZustand = 0;
            z.sprung.bsAnim = 0;
        }
        // rc605 (Ende): stand sie seit dem letzten Plan auf einem Mover, der sich
        // bewegt, hat G_MoverPush sie bis hierher mitgenommen.
        if (welt.mover && z.amBoden && z.bodenEnt >= 0 && !werte.ohneKoerper &&
            welt.mover->standVon(z.bodenEnt, abMs) != nullptr && z.bodenAbMs > -1.0e299) {
            const auto frei = freiFn();
            if (navMoverTraegt(*welt.mover, z.bodenEnt, z.bodenAbMs, abMs, z.ort, z.gier, &frei) != 0) { z.bodenEnt = -1; }
            z.bodenAbMs = abMs;
        }
        // Das erste Denkbild nach abMs auf dem 50-ms-Raster.
        t = kNavDenkMs * (std::floor((abMs + 0.5) / kNavDenkMs) + 1.0);
        // rc601 (bewegung, teil 3): Vorlauf ab dem Spawn - G_CheckInSolid
        // (g_utils.cpp:1641-1674: der Kasten ab dem Ursprung um mins[2] hinab,
        // mins[2] dabei 0; trifft er, kommt der Ursprung dorthin), ein Pmove von
        // 200 ms in NPC_Begin, das erste NPC_Think 150 ms spaeter mit 200 ms.
        if (w.spawnVorlauf && !w.ohneKoerper) {
            Lauf l0(welt, w, z);
            l0.jk2Pm = gJk2Nav.load(std::memory_order_relaxed);   // rc604 fix604
            l0.jetzt = static_cast<int>(std::lround(abMs));
            l0.akt.t = abMs;
            // rc605 (Ende): gespawnt auf einem Mover, der sich bewegt (vjun3: die
            // Soldaten auf dem Aufzug) - G_MoverPush nimmt sie vom Spawn (NPC_Begin
            // laesst sie auf ihn fallen) bis zu diesem Plan mit. Der Boden: die
            // Spur 64 unter dem Spawnort zur Zeit des Spawns.
            if (welt.mover && z.gesetztSpawn && welt.spurZeit) {
                const double t0 = std::max(z.gesetztMs, 0.0);
                l0.akt.t = t0;
                NavVec unten = z.ort;
                unten[2] -= 64.0F;
                const NavSpur s = spurDurch(l0.spurF, z.ort, l0.mins, l0.maxs, unten, kNavKeineEntity, l0.pmMaske());
                if (!s.startsolid && !s.allsolid && s.fraction < 1.0F && s.entity >= 0 &&
                    welt.mover->standVon(s.entity, t0) != nullptr && t0 < abMs) {
                    const auto frei = freiFn();
                    (void)navMoverTraegt(*welt.mover, s.entity, t0, abMs, z.ort, z.gier, &frei);
                }
                l0.akt.t = abMs;
            }
            if (w.spawnImFesten && (welt.spur || welt.spurZeit)) {
                NavVec m0 = l0.mins;
                m0[2] = 0.0F;
                NavVec ende = z.ort;
                ende[2] += l0.mins[2];
                const NavSpur s = spurDurch(l0.spurF, z.ort, m0, l0.maxs, ende, kNavKeineEntity, l0.pmMaske());
                if (!s.allsolid && !s.startsolid && s.fraction < 1.0F) {
                    z.ort = s.endpos;
                    z.ort[2] -= l0.mins[2];
                }
            }
            l0.zBewegung = {0, 0, 0};
            l0.pmove(0.2F, 200);
            LaufTakt takt;
            takt.t = abMs;
            takt.msec = 200;   // rc603 fix603
            takt.ort = z.ort;
            takt.tempo = z.tempo;
            takt.zustandWunschGier = z.wunschGier;
            takt.spurMin = l0.spMin;
            takt.spurMax = l0.spMax;
            takt.koerperMin = l0.kpMin;
            takt.koerperMax = l0.kpMax;
            plan.takte.push_back(takt);
            plan.zustaende.push_back(z);
            t = abMs + 150.0;
            ersteMs = 200;
        }
        ruheOrt = z.ort;
        ruheSeit = t;
        fertig = !(t <= grenzeMs + 0.5);
    }
    // Pruefung 4a: PM_Footsteps nach der Bewegung (bg_pmove.cpp:8381-8404 OJ,
    // MD :14660-14680, codeJK2 :5180-5195): geduckt, am Boden, mit Bewegung im
    // ucmd und nicht schon in der Rolle (oder sie ist aus und SCF_CROUCHED haelt
    // upmove < 0) - kommt die Figur aus einer Laufanimation (PM_RunningAnim),
    // versucht PM_TryRoll die Rolle (G_StartRoll: SETANIM_BOTH mit OVERRIDE|HOLD|
    // HOLDLESS). Danach: liefen die Beine nach diesem PM_Footsteps?
    void rolleVersuchen(Lauf& l, bool bewegt, bool gehAnim, double jetztMs) {
        LaufZustand::Sprung& s = z.sprung;
        const bool rolle = s.beinAnim >= kSaRollF && s.beinAnim <= kSaRollL;   // PM_InRollIgnoreTimer
        if (z.geduckt && z.amBoden && (l.ucmdVor != 0 || l.ucmdSeit != 0) && (!rolle || (s.beinTimer <= 0 && l.ucmdHoch < 0)) &&
            s.rennt) {
            rolleVersuchenJetzt(l, jetztMs);
        }
        const bool kette = s.beinAnim != kSaKeine && s.beinTimer > 0;
        // in der Luft bleibt die Animation der Beine ("airborne leaves position in cycle intact")
        if (z.amBoden) { s.rennt = !z.geduckt && bewegt && !gehAnim && !kette; }
    }
    // PM_TryRoll (bg_pmove.cpp:3782-3929 OJ) fuer einen NPC
    void rolleVersuchenJetzt(Lauf& l, double jetztMs) {
        const bool md = navMovieDuelsRegeln();
        if (md && w.lungeBeimRollen) {
            NavVec lungeVorn{};
            NavVec lungeRechts{};
            qAchsen(z.gier, lungeVorn, lungeRechts);
            z.tempoVek = NavVec{lungeVorn[0] * 150.0F, lungeVorn[1] * 150.0F, 50.0F};
        }
        if (!w.darfRollen) { return; }
        if (!md && w.keineAkrobatik) { return; }   // SCF_NO_ACROBATICS (Movie Duels fragt nicht)
        int code = kSaKeine;
        float weg = 192.0F;   // rollDist
        float seite = 0.0F;
        if (l.ucmdVor != 0) {
            code = l.ucmdVor < 0 ? kSaRollB : kSaRollF;   // PMF_BACKWARDS_RUN: forwardmove < 0
            if (code == kSaRollB) { weg = -weg; }
        } else if (l.ucmdSeit > 0) {
            code = kSaRollR;
            seite = weg;
            weg = 0.0F;
        } else {
            code = kSaRollL;
            seite = -weg;
            weg = 0.0F;
        }
        NavVec vorn{};
        NavVec rechts{};
        qAchsen(z.gier, vorn, rechts);   // fwdAngles = {0, viewangles[YAW], 0}
        const NavVec ziel{z.ort[0] + vorn[0] * weg + rechts[0] * seite, z.ort[1] + vorn[1] * weg + rechts[1] * seite, z.ort[2]};
        const NavVec mi{-w.halbBreite, -w.halbBreite, kDefaultMins2 + kStepSize};
        const NavVec ma{w.halbBreite, w.halbBreite, w.hockHoehe};
        bool rollen = false;
        const NavSpur tr = l.spurMitZeit(z.ort, mi, ma, ziel, kNavKeineEntity, kNavSolid | kNavMonsterClip | kNavBotClip);
        if (tr.fraction >= 1.0F) {
            // "check for a bottomless drop"
            const NavVec unten{ziel[0], ziel[1], ziel[2] - 256.0F};
            rollen = l.spurMitZeit(ziel, mi, ma, unten, kNavKeineEntity, kNavSolid).fraction < 1.0F;
        } else {
            // "NPCs don't care about rolling into walls, just off ledges"
            rollen = (tr.contents & kNavBotClip) == 0U;
        }
        if (!rollen) { return; }
        // G_StartRoll -> NPC_SetAnim(SETANIM_BOTH, ...): PM_HasAnimation, sonst bleibt alles
        const int dauer = w.landeMs[static_cast<std::size_t>(code)];
        if (dauer <= 0) { return; }
        LaufZustand::Sprung& s = z.sprung;
        const int ms = static_cast<int>(std::lround(jetztMs));
        s.beinAnim = code;
        s.beinAnimAb = ms;
        s.beinTimer = dauer;
        s.torsoAnim = code;
        s.torsoAnimAb = ms;
        s.torsoTimer = dauer;
        s.torsoGesetztAb = ms;
    }
    void schritt() {
        if (fertig) { return; }
        // rc605 (Ende): G_RunMover laeuft im Bild vor dem NPC (die Mover der Karte
        // haben kleinere Nummern als die spaeter gespawnten NPCs): steht sie auf
        // einem Mover, nimmt G_MoverPush sie mit.
        if (welt.mover && z.amBoden && z.bodenEnt >= 0 && !w.ohneKoerper && z.bodenAbMs < t &&
            welt.mover->standVon(z.bodenEnt, t) != nullptr) {
            const auto frei = freiFn();
            if (navMoverTraegt(*welt.mover, z.bodenEnt, z.bodenAbMs, t, z.ort, z.gier, &frei) != 0) { z.bodenEnt = -1; }
            z.bodenAbMs = t;
        }
        Lauf l(welt, w, z);
        l.jetzt = static_cast<int>(std::lround(t));
        l.akt.t = t;   // rc601 (bewegung, teil 3): die Mover in diesem Denkbild
        l.jk2FehlStand = &jk2Fehl;   // rc605 (Rest): CheckAllFailedEdges ueber die Bilder des Plans
        // rc605 (Ende): die gescheiterten Kanten zur Laufzeit (AddFailedEdge,
        // CheckAllFailedEdges zu Beginn des Bilds, g_main.cpp:1274-1277).
        l.fehlWelt = fehlWeltBis(t);
        l.dazuLog = &plan.jk2Dazu;
        bool bewegt = false;
        bool gehTaste = false;
        l.zBewegung = {0, 0, 0};   // NPC_Think: VectorClear(ps.moveDir)
        // rc601 (bewegung, teil 3): vor zielAbMs nur der Vorlauf (kein Ziel).
        const bool zielZeit = t > w.zielAbMs + 0.5;
        // rc601 integ: laeuft in diesem Denkbild das Verhalten (nextBStateThink
        // <= level.time)? Movie Duels immer; OpenJK alle 100 ms ab dem ersten
        // NPC_Think nach dem Spawn (denkNullMs), siehe npcVerhaltenTaktMs.
        const bool mitTakt = w.verhaltenTaktMs > static_cast<int>(kNavDenkMs);
        const bool verhalten = !mitTakt || [&] {
            const double r = std::fmod(t - z.denkNullMs, static_cast<double>(w.verhaltenTaktMs));
            const double rr = r < 0.0 ? r + static_cast<double>(w.verhaltenTaktMs) : r;
            return rr < 0.5 || rr > static_cast<double>(w.verhaltenTaktMs) - 0.5;
        }();
        const bool zielJetzt = zielDa && zielZeit && verhalten;
        // rc604 fix604 (JK2 Stufe 3): Jedi Outcast - NPC_MoveToGoal mit dem alten
        // Navigator, das Tempo aus ClientThink_real (bhed/navlauf.h).
        const bool jk2 = gJk2Nav.load(std::memory_order_relaxed) && !w.ohneKoerper;
        l.jk2Pm = jk2;
        if (jk2) {
            l.jk2WegpunkteAltern();
            l.jk2KnotenPruefen();   // CheckFailedNodes, ebenfalls in G_RunFrame
        }
        // UpdateGoal (NPC_goal.cpp:173; JK2 ReachedGoal, codeJK2/game/NPC_goal.cpp:159-254)
        // rc605: in BS_JUMP prueft nur NPC_BSJump das Ziel (JS_LANDING).
        const bool bsJump = w.bsJump && !w.ohneKoerper && !jk2;
        if (zielJetzt && !bsJump && (jk2 ? l.jk2Erreicht() : l.erreicht(w.ziel, w.zielRadius))) {
            zielDa = false;
            plan.ankunftMs = t;
            if (ersterZielTakt) { plan.zielAnfangsErreicht = true; }
        }
        if (zielZeit) { ersterZielTakt = false; }
        signed char vor = 0;
        signed char seit = 0;
        signed char hoch = 0;
        int wegArt = 0;
        bool bsGedreht = false;   // rc605: NPC_BSJump drehte schon (NPC_UpdateAngles)
        if (!verhalten) {
            // rc601 integ: OpenJK ohne Verhalten in diesem Denkbild
            // (NPC.cpp:2502-2526): "VectorCopy(oldMoveDir, ps.moveDir)",
            // NPC_UpdateAngles(qtrue, qtrue) mit dem alten desiredYaw und
            // ClientThink mit NPCInfo->last_ucmd. ps.speed bleibt (STEER
            // setzt es nur im Verhalten; ClientAlterSpeed laeuft fuer NPCs
            // mit USENEWNAVSYSTEM nicht, g_active.cpp:5227-5230).
            l.zBewegung = z.letzteBewegung;
            l.ucmdVor = z.letzterVor;
            l.ucmdSeit = z.letzterSeit;
            bewegt = z.letzterVor != 0 || z.letzterSeit != 0;
            gehTaste = z.letzteGehTaste;
            if (w.ohneKoerper) {
                // NPC_BSNoClip lief nicht: der letzte ucmd (forward/right/up)
                // geht in PM_NoclipMove (memcpy( &ucmd, &NPCInfo->last_ucmd ),
                // NPC.cpp:2518 OpenJK; JK2 NPC.cpp:2114).
                vor = z.letzterVor;
                seit = z.letzterSeit;
                hoch = z.letzterHoch;
            }
        } else if (w.ohneKoerper) {
            // NPC_BSNoClip: mit Ziel ucmd gerade darauf, sonst "Cut
            // velocity" (VectorClear(ps.velocity)). ps.speed bleibt, wie es
            // ist - STEER laeuft nicht.
            if (zielDa && zielZeit) {
                l.ohneKoerperZiel(vor, seit, hoch);
            } else {
                z.tempoVek = {0.0F, 0.0F, 0.0F};
            }
        } else if (jk2) {
            // NPC_BSCinematic (codeJK2/game/NPC_behavior.cpp:232-263): mit Ziel
            // NPC_MoveToGoal(qtrue); NPC_CheckCombatMove: ein Watchtarget, das
            // nicht das Ziel ist, laesst die Figur seitwaerts gehen.
            if (zielDa && zielZeit) { l.jk2ZumZiel(static_cast<bool>(w.fremdGier)); }
            gehTaste = w.gangSchalter == 1;   // NPC_ApplyScriptFlags (NPC.cpp:885-898)
        } else if (bsJump) {
            // rc605: NPC_BehaviorSet_Default -> NPC_BSJump (NPC.cpp:1138-1140 MD);
            // kein STEER, der ucmd bleibt leer.
            if (zielDa && zielZeit) {
                bsGedreht = true;
                if (l.bsSprung()) {
                    zielDa = false;
                    plan.ankunftMs = t;
                }
            }
        } else if (zielDa && zielZeit) {
            // NPC_MoveToGoal (NPC_move.cpp:892-955)
            l.aktivieren();
            bool ok = l.steerHin();
            wegArt = 1;
            if (!ok) {
                ok = l.navHin();
                wegArt = 2;
                if (!ok) {
                    l.stop();
                    wegArt = 3;
                }
            }
            if (l.blockJetzt) { wegArt += 10; }
            l.deaktivieren(bewegt, gehTaste);
        }
        // NPC_BSCinematic: ein Watchtarget ueberschreibt desiredYaw (nur im
        // Verhalten - rc601 integ, OpenJK-Takt)
        if (w.fremdGier && !w.ohneKoerper && zielZeit && verhalten) {
            float g = 0.0F;
            if (w.fremdGier(t, z.ort, g)) { z.wunschGier = g; }
        }
        const float gierVorher = z.gier;
        // rc604 fix604 (JK2): ohne Verhalten ueberschreibt memcpy(&ucmd,
        // &NPCInfo->last_ucmd) die Winkel, die NPC_UpdateAngles eben gerechnet
        // hat (codeJK2/game/NPC.cpp:2113-2115) - die Figur dreht sich nur in den
        // Denkbildern mit Verhalten (alle 100 ms um den Schritt von 50 ms).
        // rc604 fix604b (A1): OpenJK tut dasselbe - NPC_UpdateAngles(qtrue,
        // qtrue), dann memcpy(&ucmd, &NPCInfo->last_ucmd) (code/game/NPC.cpp:
        // 2515-2520), last_ucmd aus NPC_ExecuteBState (NPC.cpp:2279). Movie
        // Duels hat in jedem Denkbild Verhalten (verhalten ist immer wahr).
        if (verhalten && !bsGedreht) { l.drehen(); }
        // rc604 fix604 (JK2): last_ucmd vor ClientThink (NPC.cpp:1903-1909), dann
        // das Tempo in ClientThink_real - in jedem Denkbild.
        const signed char jk2Vor = l.ucmdVor;
        const signed char jk2Seit = l.ucmdSeit;
        const bool jk2Geh = gehTaste;
        if (jk2) { l.jk2Tempo(gierVorher, jk2Vor, jk2Seit, bewegt, gehTaste); }
        // rc605 (Ende): BG_AddPushVecToUcmd (codeJK2/game/g_active.cpp:1502-1535,
        // aus ClientThink 2653): ein anderer schiebt diese Figur (NAVNEW_PushBlocker).
        if (jk2 && welt.jk2Laufzeit != nullptr && welt.ich >= 0 && static_cast<std::size_t>(welt.ich) < welt.jk2Laufzeit->size()) {
            NavJk2Laufzeit& e = (*welt.jk2Laufzeit)[static_cast<std::size_t>(welt.ich)];
            if (!istNull(e.schub)) {
                NavVec vorn{};
                NavVec rechts{};
                qAchsen(z.gier, vorn, rechts);   // AngleVectors( ps.viewangles )
                const float sp = static_cast<float>(z.tempo);
                NavVec md = plus(mal(vorn, static_cast<float>(l.ucmdVor) / 127.0F * sp), mal(rechts, static_cast<float>(l.ucmdSeit) / 127.0F * sp));
                md = plus(md, e.schub);
                const float lmd = laenge(md);   // VectorNormalize
                if (lmd != 0.0F) { md = {md[0] / lmd, md[1] / lmd, md[2] / lmd}; }
                z.tempo = static_cast<int>(lmd);
                l.ucmdVor = static_cast<signed char>(std::floor(127.0F * punkt(vorn, md)));
                l.ucmdSeit = static_cast<signed char>(std::floor(127.0F * punkt(rechts, md)));
                bewegt = l.ucmdVor != 0 || l.ucmdSeit != 0;
                if (e.schubBis < l.jetzt) { e.schub = {0.0F, 0.0F, 0.0F}; }
            }
        }
        // Pruefung 4a: ClientThink in der Rolle (g_active.cpp:3964-3982 OJ, codeJK2
        // :1456-1467, MD :6100-6121): PM_CmdForRoll, VectorClear(moveDir), ps.speed
        // 400; G_CheckRollSafety ist fuer BOTH_ROLL_* immer qtrue ("default")
        if (!w.ohneKoerper && navInRolle(z.sprung)) {
            const int r = z.sprung.beinAnim;
            l.ucmdVor = static_cast<signed char>(r == kSaRollF ? 127 : r == kSaRollB ? -127 : 0);
            l.ucmdSeit = static_cast<signed char>(r == kSaRollR ? 127 : r == kSaRollL ? -127 : 0);
            l.zBewegung = {0.0F, 0.0F, 0.0F};
            z.tempo = 400;
            bewegt = true;
        }
        if (!w.ohneKoerper) {
            // Pruefung 3: NPC_ApplyScriptFlags (NPC.cpp:977-987 OJ): SCF_CROUCHED
            // -> ucmd.upmove = -127, im Denkbild mit Verhalten; ohne Verhalten
            // (OpenJK) kommt es mit NPCInfo->last_ucmd.
            hoch = verhalten ? static_cast<signed char>(w.geduckt ? -127 : 0) : z.letzterHoch;
            l.ucmdHoch = hoch;
        }
        if (w.ohneKoerper) {
            // PmoveSingle: PM_NOCLIP -> PM_NoclipMove, PM_DropTimers, return -
            // kein PM_Footsteps, die Beine behalten ihre Animation (bewegt
            // bleibt false).
            l.pmoveOhneKoerper(vor, seit, hoch);
        } else {
            l.pmove(static_cast<float>(ersteMs) * 0.001F, ersteMs);
        }
        if (!w.ohneKoerper) { rolleVersuchen(l, bewegt, gehTaste, t); }
        // rc603 fix603: LaufTakt::msec (PM_NoclipMove rechnet hier fest 50).
        const int bildMs = w.ohneKoerper ? 50 : ersteMs;
        ersteMs = 50;
        if (mitTakt) {
            // rc601 integ: oldMoveDir fuer das naechste Denkbild; last_ucmd nur
            // aus einem Denkbild mit Verhalten (NPC.cpp:2279 memcpy nach
            // NPC_ExecuteBState). Ohne Ziel ist der ucmd dort leer.
            z.letzteBewegung = l.zBewegung;
            if (verhalten) {
                z.letzterVor = w.ohneKoerper ? vor : (jk2 ? jk2Vor : l.ucmdVor);
                z.letzterSeit = w.ohneKoerper ? seit : (jk2 ? jk2Seit : l.ucmdSeit);
                z.letzterHoch = hoch;
                z.letzteGehTaste = jk2 ? jk2Geh : gehTaste;
            }
        }
        LaufTakt takt;
        takt.t = t;
        takt.msec = bildMs;
        takt.ort = z.ort;
        takt.tempo = z.tempo;
        takt.bewegt = bewegt;
        takt.vor = l.ucmdVor;      // KAMPF
        takt.seit = l.ucmdSeit;
        takt.gehTaste = gehTaste;
        // rc604 fix604 (JK2): BUTTON_WALKING aus ClientThink_real (currentSpeed <=
        // walkSpeed) - nach NPC_ApplyScriptFlags (g_active.cpp:2421-2428).
        takt.gehAnim = jk2 ? gehTaste : (w.gangSchalter == 2 ? false : (w.gangSchalter == 1 ? true : gehTaste));
        takt.stueck = l.stueck;
        takt.richtung = l.richtung;
        takt.zustandWunschGier = z.wunschGier;
        takt.spurMin = l.spMin;   // rc601 (bewegung, teil 3)
        takt.spurMax = l.spMax;
        takt.koerperMin = l.kpMin;
        takt.koerperMax = l.kpMax;
        takt.kantenGefragt = l.kantenGefragt;
        takt.sprung = l.sprungJetzt;   // rc605
        takt.bsAnim = z.sprung.bsAnim;
        takt.bsAnimAb = z.sprung.bsAnimAb;
        takt.beinAnim = z.sprung.beinAnim;   // rc605 FU4
        takt.beinAnimAb = z.sprung.beinAnimAb;
        takt.torsoAnim = z.sprung.torsoAnim;
        takt.torsoAnimAb = z.sprung.torsoAnimAb;
        takt.torsoGesetztAb = z.sprung.torsoGesetztAb;   // rc605 (Rest)
        // Die Folge von NPC_BSJump zeigt die Szene als Bewegung (wegBewegtBei).
        if (bsJump && z.sprung.bsAnim != 0) { takt.bewegt = true; }
        // rc605 FU4: ebenso jede Animation der Sprungkette (die Szene zeigt sie im Weg).
        if (z.sprung.beinAnim != kSaKeine) { takt.bewegt = true; }
        takt.weg = wegArt;
        takt.geduckt = z.geduckt;   // Pruefung 3
        takt.sprungTempo = l.sprungTempo;
        takt.landung = l.landeDelta;
        takt.aufprall = z.aufprallTod && z.amBoden;
        if (z.aufprallTod && plan.fallTodMs < 0.0) { plan.fallTodMs = t; }
        if (takt.aufprall) {
            // PM_CrashLandDamage(1000): die Figur stirbt, hier endet der Plan.
            plan.aufprallMs = t;
            plan.aufprallTempo = l.vorherTempo;
            fertig = true;
        }
        plan.takte.push_back(takt);
        plan.zustaende.push_back(z);
        // Ende? (In BS_NOCLIP gibt es keinen Boden - alle drei Achsen.)
        // rc601 (bewegung, teil 3): mit Spuren steht nur, wer auf dem Boden
        // ist und nicht faellt.
        const bool mitFallen = welt.boden && (welt.spur || welt.spurZeit) && w.fallen && !w.ohneKoerper;
        // rc605 FU4: solange eine Animation der Sprungkette ihren Timer hat
        // (BOTH_LAND1 nach PM_CrashLand), laeuft der Plan weiter - sonst schnitte
        // die Szene sie am Wegende ab.
        const bool ketteHaelt = z.sprung.beinAnim != kSaKeine && z.sprung.beinAnim != kSaStand1 && z.sprung.beinTimer > 0;
        const bool steht = z.tempoVek[0] == 0.0F && z.tempoVek[1] == 0.0F && !ketteHaelt &&
                           (mitFallen ? (z.amBoden && z.tempoVek[2] == 0.0F)
                                      : ((welt.boden && !w.ohneKoerper) || z.tempoVek[2] == 0.0F));
        if (!zielZeit) {
            // Vorlauf: liegt sie still, aendert sich bis zum Befehl nichts mehr -
            // weiter mit dem Denkbild nach zielAbMs.
            if (steht) {
                const double weiter = kNavDenkMs * (std::floor((w.zielAbMs + 0.5) / kNavDenkMs) + 1.0);
                t = std::max(t + kNavDenkMs, weiter);
                ruheOrt = z.ort;
                ruheSeit = t;
                fertig = !(t <= grenzeMs + 0.5);
                return;
            }
            t += kNavDenkMs;
            fertig = !(t <= grenzeMs + 0.5);
            return;
        }
        if (!zielDa) {
            if (steht) {
                plan.ruheMs = t;
                fertig = true;
                return;
            }
        } else {
            if (steht && z.ort == ruheOrt) {
                // Mit Ziel, ohne Bewegung: so lange, dass sich weder die
                // Spur-Timer (1,5/2 s) noch der A*-Speicher (4,5 s) aendern.
                // rc605: eine Figur, die springen kann, versucht es nach 2 s
                // und nach 8 s blockiert (zum letzten Wegpunkt) - erst danach,
                // mit dem naechsten jumpNextCheckTime (hoechstens 2 s) und
                // jumpBackupTime, aendert sich nichts mehr.
                const bool sprungOffen = w.kannSpringen && !w.keineAkrobatik && z.sprung.blockiert && t <= z.sprung.blockiertSeit + 11000.0;
                if (!ohneNie && !sprungOffen && t - ruheSeit >= 7000.0) {
                    plan.nie = true;
                    fertig = true;
                    return;
                }
            } else {
                ruheOrt = z.ort;
                ruheSeit = t;
            }
        }
        t += kNavDenkMs;
        fertig = !(t <= grenzeMs + 0.5);
    }
};

}  // namespace

LaufPlan planeLauf(const NavWelt& welt, const LaufZustand& start, const LaufWerte& werte, double abMs, double grenzeMs) {
    const bool speichern = welt.kennung != 0 && !werte.fremdGier;
    std::uint64_t schluessel = 0;
    if (speichern) {
        schluessel = planSchluessel(welt, start, werte, abMs, grenzeMs);
        PlanSpeicher& ps = planSpeicher();
        const std::lock_guard<std::mutex> lock(ps.m);
        const auto it = ps.index.find(schluessel);
        // rc601 (bewegung, teil 3): nur, wenn der Plan mit dem Stand der Mover
        // jetzt nachweislich derselbe ist (planGiltMit).
        if (it != ps.index.end() &&
            planGiltMit(*it->second->second.plan, it->second->second.mover.get(), welt.mover.get(), welt.netz.get())) {
            ps.lru.splice(ps.lru.begin(), ps.lru, it->second);
            gPlaeneWarm.fetch_add(1, std::memory_order_relaxed);
            return *it->second->second.plan;
        }
    }
    const auto uhrAb = std::chrono::steady_clock::now();
    LaufRechner rechner(welt, start, werte, abMs, grenzeMs);
    while (!rechner.fertig) { rechner.schritt(); }
    LaufPlan plan = std::move(rechner.plan);
    gPlaeneKalt.fetch_add(1, std::memory_order_relaxed);
    gPlaeneKaltUs.fetch_add(
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - uhrAb).count(),
        std::memory_order_relaxed);
    if (speichern) {
        PlanSpeicher& ps = planSpeicher();
        const std::lock_guard<std::mutex> lock(ps.m);
        const auto alt = ps.index.find(schluessel);
        if (alt != ps.index.end()) {
            // rc601 (bewegung, teil 3): mit anderen Movern neu gerechnet.
            ps.lru.erase(alt->second);
            ps.index.erase(alt);
        }
        {
            ps.lru.emplace_front(schluessel, PlanEintrag{std::make_shared<const LaufPlan>(plan), welt.mover});
            ps.index[schluessel] = ps.lru.begin();
            while (ps.lru.size() > 4096) {
                ps.index.erase(ps.lru.back().first);
                ps.lru.pop_back();
            }
        }
    }
    return plan;
}

LaufPlan planeTotenlauf(const NavWelt& welt, const LaufZustand& start, const LaufWerte& werte, double abMs, double grenzeMs) {
    LaufPlan plan;
    plan.abMs = abMs;
    plan.anfang = start;
    LaufWerte w = werte;
    w.tot = true;
    w.fallen = true;
    plan.hoeheGilt = welt.boden && (welt.spur || welt.spurZeit);
    if (!plan.hoeheGilt) { return plan; }
    LaufZustand z = start;
    double t = std::floor(abMs / 50.0) * 50.0 + 50.0;
    int ruhig = 0;
    bool erstes = true;
    while (t <= grenzeMs && ruhig < 3) {
        Lauf l(welt, w, z);
        l.akt.t = t;
        if (erstes) {
            l.pmove(0.001F, 1);
            erstes = false;
        } else {
            l.pmove();
        }
        LaufTakt takt;
        takt.t = t;
        takt.msec = 50;
        takt.ort = z.ort;
        takt.landung = l.landeDelta;
        plan.takte.push_back(takt);
        plan.zustaende.push_back(z);
        ruhig = (z.amBoden && z.tempoVek[0] == 0.0F && z.tempoVek[1] == 0.0F && z.tempoVek[2] == 0.0F) ? ruhig + 1 : 0;
        t += 50.0;
    }
    return plan;
}

void stossAnwenden(LaufZustand& z, const LaufStoss& s) {
    if (s.setzen) {
        // KAMPF a4: der Griff - VectorSubtract( gripOrg, gripEntOrg, ps.velocity ), pm_time = 2000 mit PMF_TIME_KNOCKBACK,
        // EF_FORCE_GRIPPED (wp_saber.cpp:13650-13706 OJ); beim Loslassen die gekappte Geschwindigkeit (WP_ForcePowerStop)
        z.tempoVek = s.tempo;
        z.pmZeit = s.pmZeit;
        z.rueckstoss = s.pmZeit > 0;
        z.gegriffen = s.gegriffen;
        return;
    }
    for (std::size_t k = 0; k < 3; ++k) { z.tempoVek[k] += s.tempo[k]; }
    if (z.pmZeit == 0) {   // "if ( targ->client && !targ->client->ps.pm_time )"
        z.pmZeit = s.pmZeit;
        z.rueckstoss = true;
    }
}

void stossSchritt(const NavWelt& welt, const LaufWerte& werte, LaufZustand& z, double t) {
    Lauf l(welt, werte, z);
    l.akt.t = t;
    l.pmove();
}

LaufPlan planeStosslauf(const NavWelt& welt, const LaufZustand& start, const LaufWerte& werte, const std::vector<LaufStoss>& stoesse, double grenzeMs) {
    LaufPlan plan;
    plan.anfang = start;
    plan.hoeheGilt = welt.boden && (welt.spur || welt.spurZeit);
    if (!plan.hoeheGilt || stoesse.empty()) { return plan; }
    plan.abMs = stoesse.front().ms;
    LaufWerte w = werte;
    w.fallen = true;
    LaufZustand z = start;
    double t = std::floor(plan.abMs / 50.0) * 50.0 + 50.0;
    int ruhig = 0;
    std::size_t naechster = 0;
    while (t <= grenzeMs && (ruhig < 3 || naechster < stoesse.size())) {
        while (naechster < stoesse.size() && stoesse[naechster].ms <= t) { stossAnwenden(z, stoesse[naechster++]); }
        stossSchritt(welt, w, z, t);
        LaufTakt takt;
        takt.t = t;
        takt.msec = 50;
        takt.ort = z.ort;
        plan.takte.push_back(takt);
        plan.zustaende.push_back(z);
        ruhig = (z.amBoden && z.tempoVek[0] == 0.0F && z.tempoVek[1] == 0.0F && z.tempoVek[2] == 0.0F) ? ruhig + 1 : 0;
        t += 50.0;
    }
    return plan;
}

LaufZustand zustandBei(const LaufPlan& p, double t) {
    LaufZustand z = p.anfang;
    for (std::size_t i = 0; i < p.takte.size(); ++i) {
        if (p.takte[i].t > t + 0.5) { break; }
        z = p.zustaende[i];
    }
    return z;
}

int navMoverTraegt(const NavMoverPlan& mp, int entity, double vonMs, double bisMs, NavVec& ort, float& gier,
                   const std::function<bool(const NavVec& ort, double ms)>* frei) {
    if (!(bisMs > vonMs)) { return 0; }
    const double raster = kNavDenkMs;
    for (double k = std::floor(vonMs / raster + 1e-9) + 1.0; k * raster <= bisMs + 1e-6; k += 1.0) {
        const NavMoverPlan::Stand* s0 = mp.standVon(entity, (k - 1.0) * raster);
        const NavMoverPlan::Stand* s1 = mp.standVon(entity, k * raster);
        if (s0 == nullptr || s1 == nullptr) { return 0; }
        NavVec move{};
        NavVec amove{};
        for (std::size_t i = 0; i < 3; ++i) {
            move[i] = s1->ort[i] - s0->ort[i];
            amove[i] = s1->winkel[i] - s0->winkel[i];
        }
        if (move == NavVec{} && amove == NavVec{}) { continue; }
        // "we need this for pushing things later": AngleVectors(-amove)
        const auto rad = [](float g) { return static_cast<double>(g) * 3.14159265358979323846 / 180.0; };
        const double sp = std::sin(rad(-amove[0]));
        const double cp = std::cos(rad(-amove[0]));
        const double sy = std::sin(rad(-amove[1]));
        const double cy = std::cos(rad(-amove[1]));
        const double sr = std::sin(rad(-amove[2]));
        const double cr = std::cos(rad(-amove[2]));
        const NavVec vorn{static_cast<float>(cp * cy), static_cast<float>(cp * sy), static_cast<float>(-sp)};
        const NavVec rechts{static_cast<float>(-1.0 * sr * sp * cy + -1.0 * cr * -sy),
                            static_cast<float>(-1.0 * sr * sp * sy + -1.0 * cr * cy), static_cast<float>(-1.0 * sr * cp)};
        const NavVec oben{static_cast<float>(cr * sp * cy + -sr * -sy), static_cast<float>(cr * sp * sy + -sr * cy),
                          static_cast<float>(cr * cp)};
        // trBase += move; org = trBase - pusher->currentOrigin (schon verschoben)
        NavVec p = ort;
        for (std::size_t i = 0; i < 3; ++i) { p[i] += move[i]; }
        NavVec org{};
        for (std::size_t i = 0; i < 3; ++i) { org[i] = p[i] - s1->ort[i]; }
        const NavVec org2{org[0] * vorn[0] + org[1] * vorn[1] + org[2] * vorn[2],
                          -(org[0] * rechts[0] + org[1] * rechts[1] + org[2] * rechts[2]),
                          org[0] * oben[0] + org[1] * oben[1] + org[2] * oben[2]};
        NavVec neu{};
        for (std::size_t i = 0; i < 3; ++i) { neu[i] = p[i] + (org2[i] - org[i]); }
        // rc605 (Ende): G_TryPushingEntity (g_mover.cpp:217-262 MD) - G_TestEntityPosition
        // am neuen Ort; sonst der alte ("only relevent for riding entities").
        const int mi = entity >= 0 && static_cast<std::size_t>(entity) < mp.nachEntity.size() ? mp.nachEntity[static_cast<std::size_t>(entity)] : -1;
        const bool blockierbar = mi < 0 || mp.mover[static_cast<std::size_t>(mi)].blockierbar;
        if (frei != nullptr && blockierbar && !(*frei)(neu, k * raster)) {
            return (*frei)(ort, k * raster) ? 1 : 2;
        }
        ort = neu;
        gier += amove[1];   // ps.delta_angles[YAW] += ANGLE2SHORT(amove[YAW])
    }
    return 0;
}

NavVec ortBei(const LaufPlan& p, double t) {
    NavVec vorher = p.anfang.ort;
    double tv = p.abMs;
    for (const LaufTakt& k : p.takte) {
        if (k.t >= t) {
            // Vor dem ersten Denkbild bewegt sich nichts (das Pmove kommt erst
            // mit ihm); dazwischen linear.
            const double t0 = std::max(tv, k.t - kNavDenkMs);
            if (t <= t0) { return vorher; }
            const auto f = static_cast<float>((t - t0) / (k.t - t0));
            return plus(vorher, mal(minus(k.ort, vorher), f));
        }
        vorher = k.ort;
        tv = k.t;
    }
    return vorher;
}

// --- rc601 (bewegung, Durchsicht 2) -------------------------------------------
void navSchnellwegeAn(bool an) { gSchnellwege.store(an, std::memory_order_relaxed); }
// rc601 (bewegung, teil 3): siehe bhed/navlauf.h.
namespace {
std::atomic<bool> gMovieDuels{true};
}  // namespace
// rc601 integ: siehe bhed/navlauf.h.
int npcVerhaltenTaktMs(bool movieDuels, const std::string& waffe, int spielstufe, const std::string& rang) {
    // Movie Duels NPC.cpp:2359-2368: FRAMETIME/4 bzw. FRAMETIME/2 - beides
    // greift in jedem NPC_Think (nextthink = level.time + FRAMETIME/2).
    if (movieDuels) { return 50; }
    // OpenJK NPC.cpp:2481-2488: "Jedi think faster on hard difficulty,
    // except low-rank (reborn)". TranslateRankName (NPC_stats.cpp:222-268,
    // Q_stricmp): RANK_LT (4), RANK_LT_COMM, RANK_COMMANDER, RANK_CAPTAIN
    // liegen ueber RANK_LT_JG (3); alles andere ist RANK_CIVILIAN (0).
    const std::string r = klein(rang);
    const bool hoch = r == "lt" || r == "ltcomm" || r == "commander" || r == "captain";
    if (klein(waffe) == "wp_saber" && spielstufe >= 2 && hoch) { return 50; }
    return 100;
}

// rc605: NPC_JumpAnimation (NPC_move.cpp:413-511 MD / 343-368 OpenJK).
std::string npcSprungAnim(bool movieDuels, const std::string& klasse, const std::string& waffe, const std::string& rang) {
    const std::string k = klein(klasse);
    const bool schwert = klein(waffe) == "wp_saber";
    // "NPCInfo->rank != RANK_CREWMAN && NPCInfo->rank <= RANK_LT_JG" -
    // TranslateRankName (NPC_stats.cpp:222-268): civilian (auch unbekannt),
    // ensign, ltjg.
    const std::string r = klein(rang);
    const bool tiefRang = !(r == "crewman" || r == "lt" || r == "ltcomm" || r == "commander" || r == "captain");
    bool keineAkrobatik = k == "class_bobafett" || (k == "class_reborn" && !schwert) || k == "class_rockettrooper" || tiefRang;
    if (movieDuels) {
        keineAkrobatik = keineAkrobatik || k == "class_mandalorian" || k == "class_jango" || k == "class_jangodual" ||
                         (k == "class_calonord" && !schwert);
    }
    if (keineAkrobatik) { return "BOTH_FORCEJUMP1"; }   // "can't do acrobatics"
    if (k == "class_howler") { return "BOTH_JUMP1"; }
    if (k == "class_alora") { return "BOTH_ALORA_FLIP_2"; }
    return "BOTH_FLIP_F";
}

// rc605 (Rest): siehe navlauf.h.
const char* sprungAnimName(int code) {
    switch (code) {
        case kSaJump1: return "BOTH_JUMP1";
        case kSaLand1: return "BOTH_LAND1";
        case kSaCrouch1: return "BOTH_CROUCH1";
        case kSaInAir1: return "BOTH_INAIR1";
        case kSaForceLand1: return "BOTH_FORCELAND1";
        case kSaStand1: return "BOTH_STAND1";
        case kSaInAirBack1: return "BOTH_INAIRBACK1";
        case kSaInAirLeft1: return "BOTH_INAIRLEFT1";
        case kSaInAirRight1: return "BOTH_INAIRRIGHT1";
        case kSaForceInAir1: return "BOTH_FORCEINAIR1";
        case kSaForceInAirBack1: return "BOTH_FORCEINAIRBACK1";
        case kSaForceInAirLeft1: return "BOTH_FORCEINAIRLEFT1";
        case kSaForceInAirRight1: return "BOTH_FORCEINAIRRIGHT1";
        case kSaJumpBack1: return "BOTH_JUMPBACK1";
        case kSaLandBack1: return "BOTH_LANDBACK1";
        case kSaLandLeft1: return "BOTH_LANDLEFT1";
        case kSaLandRight1: return "BOTH_LANDRIGHT1";
        case kSaForceLandBack1: return "BOTH_FORCELANDBACK1";
        case kSaForceLandLeft1: return "BOTH_FORCELANDLEFT1";
        case kSaForceLandRight1: return "BOTH_FORCELANDRIGHT1";
        case kSaRollF: return "BOTH_ROLL_F";
        case kSaRollB: return "BOTH_ROLL_B";
        case kSaRollR: return "BOTH_ROLL_R";
        case kSaRollL: return "BOTH_ROLL_L";
        case kSaFallDeath1: return "BOTH_FALLDEATH1";
        case kSaDeath1: return "BOTH_DEATH1";
        default: return nullptr;
    }
}

bool npcDarfRollen(bool movieDuels, bool jk2, const std::string& waffe, const std::string& klasse, const std::string& rang) {
    if (movieDuels) { return true; }
    // TranslateRankName: RANK_CREWMAN (1) oder ab RANK_LT_JG (3); ohne "rank" in
    // der .npc gilt RANK_CIVILIAN (NPC_ParseParms)
    const std::string r = klein(rang);
    const bool rangOk = r == "crewman" || r == "ltjg" || r == "lt" || r == "ltcomm" || r == "commander" || r == "captain";
    const std::string w = klein(waffe);
    const bool schwert = w == "wp_saber";
    const bool leer = w.empty() || w == "wp_none";
    if (jk2) { return (schwert || leer) && rangOk; }
    if (schwert) { return rangOk; }
    if (leer) { return true; }
    const std::string k = klein(klasse);
    return k == "class_bobafett" || k == "class_reborn";
}

void npcFallTodKlasse(bool movieDuels, bool jk2, const std::string& klasse, LaufWerte::FallTod& f) {
    const std::string k = klein(klasse);
    // "desann never falls to his death" (OJ/JK2); Movie Duels auch CLASS_SITHLORD und CLASS_VADER
    f.pruefen = k != "class_desann" && !(movieDuels && (k == "class_sithlord" || k == "class_vader"));
    if (jk2) {
        // codeJK2: nur "pm->ps->weapon != WP_SABER" (LaufWerte::schwert), kein Jetpack
        f.jediSchutz = false;
        f.raketen = false;
        return;
    }
    const bool mando = movieDuels && (k == "class_mandalorian" || k == "class_jango" || k == "class_jangodual");
    f.raketen = k == "class_bobafett" || k == "class_rockettrooper" || mando;
    f.jediSchutz = f.raketen || k == "class_reborn";
}

int npcLandKlasse(bool movieDuels, bool jk2, const std::string& klasse, const std::string& rang) {
    if (jk2) { return 0; }   // codeJK2 PM_CrashLand kennt keine Klassen
    const std::string k = klein(klasse);
    if (k == "class_rockettrooper") {
        // TranslateRankName: RANK_LT (4) und darueber
        const std::string r = klein(rang);
        const bool abLt = r == "lt" || r == "ltcomm" || r == "commander" || r == "captain";
        return abLt ? 3 : 2;
    }
    if (k == "class_bobafett") { return 1; }
    if (movieDuels && (k == "class_mandalorian" || k == "class_jango" || k == "class_jangodual")) { return 1; }
    return 0;
}

// rc609 W3b: NPC_Jump (NPC_move.cpp:59-260 OpenJK, :108-320 Movie Duels 9, gleich) als eigene Funktion - bis zu 10
// Bahnen, jede in Stuecken von 250 ms mit dem Kasten der Figur gespurt (clipmask | CONTENTS_BOTCLIP). Die Simulation
// (sprungBahn) und die Sprungkanten des Editors (navNpcSprungMoeglich) rechnen damit.
bool navNpcSprungBahn(const NavSpurFn& spur, const NavVec& ort, const NavVec& mins, const NavVec& maxs, const NavVec& ziel,
                      float schwerkraft, float weltSchwerkraft, std::uint32_t pmMaske, NavVec* tempo) {
    constexpr float kMinShot = 30.0F;
    constexpr float kMaxShot = 500.0F;
    constexpr int kMaxHits = 10;
    constexpr int kSchritt = 250;
    float besterTreffer = 16777216.0F;   // Q3_INFINITE
    bool untenZu = false;
    bool obenZu = false;
    int treffer = 0;
    int obenVersuche = 0;
    int untenVersuche = 0;
    NavVec ri = minus(ziel, ort);
    // VectorNormalize (q_math): mit dem Kehrwert malnehmen, Null bleibt Null
    const float abstandZiel = std::sqrt(ri[0] * ri[0] + ri[1] * ri[1] + ri[2] * ri[2]);
    if (abstandZiel != 0.0F) { ri = mal(ri, 1.0F / abstandZiel); }
    const float ersteGeschw = std::clamp(abstandZiel, kMinShot, kMaxShot);
    float geschw = ersteGeschw;
    NavVec schuss{};
    const std::uint32_t maske = pmMaske | kNavBotClip;
    while (treffer < kMaxHits) {
        schuss = mal(ri, geschw);
        float flugZeit = abstandZiel / geschw;
        // "shotVel[2] += travelTime * 0.5 * NPC->client->ps.gravity" (double)
        schuss[2] = static_cast<float>(static_cast<double>(schuss[2]) +
                                       static_cast<double>(flugZeit) * 0.5 * static_cast<double>(schwerkraft));
        NavVec letzter = ort;
        bool blockiert = false;
        flugZeit *= 1000.0F;
        const float ende = std::floor(flugZeit);
        for (int t = kSchritt; static_cast<float>(t) < ende + static_cast<float>(kSchritt); t += kSchritt) {
            if (static_cast<float>(t) > flugZeit) { t = static_cast<int>(ende); }
            // EvaluateTrajectory TR_GRAVITY mit g_gravity (bg_misc.cpp:323-327)
            const float dt = static_cast<float>(t) * 0.001F;
            NavVec test{ort[0] + dt * schuss[0], ort[1] + dt * schuss[1], ort[2] + dt * schuss[2]};
            test[2] -= 0.5F * weltSchwerkraft * dt * dt;
            NavSpur tr = spurDurch(spur, letzter, mins, maxs, test, kNavKeineEntity, maske);
            if (tr.allsolid || tr.startsolid) { return false; }   // "you're hosed, dude"
            if (tr.fraction < 1.0F) {
                // trace.entityNum == goalEntNum: das tempGoal (ohne
                // contents) oder die Figur selbst - trifft die Spur nie.
                if ((tr.contents & kNavBotClip) != 0U) {
                    blockiert = true;
                    break;
                }
                if (tr.normal[2] > 0.7F && abstand2(tr.endpos, ziel) < 4096.0F) { break; }   // "close enough!"
                const float d = abstand2(tr.endpos, ziel);
                if (d < besterTreffer) { besterTreffer = d; }
                blockiert = true;
                break;
            }
            if (static_cast<float>(t) == ende) {
                // "hmm, make sure we'll land on the ground..."
                NavVec unten = tr.endpos;
                unten[2] -= 128.0F;
                tr = spurDurch(spur, tr.endpos, mins, maxs, unten, kNavKeineEntity, pmMaske);
                if (tr.fraction >= 1.0F) { blockiert = true; }   // "would fall too far"
                break;
            }
            letzter = test;
        }
        if (!blockiert) { break; }   // "made it!"
        ++treffer;
        if ((treffer % 2) != 0 && !untenZu) {
            ++untenVersuche;
            geschw = ersteGeschw - static_cast<float>(untenVersuche) * 50.0F;
        } else if (!obenZu) {
            ++obenVersuche;
            geschw = ersteGeschw + static_cast<float>(obenVersuche) * 50.0F;
        } else {
            treffer = kMaxHits;
            break;
        }
        if (geschw > kMaxShot) {
            geschw = kMaxShot;
            obenZu = true;
        } else if (geschw < kMinShot) {
            geschw = kMinShot;
            untenZu = true;
        }
    }
    if (treffer >= kMaxHits) { return false; }
    if (tempo != nullptr) { *tempo = schuss; }
    return true;
}

// rc609 W3b: NPC_TryJump(pos, 0, 0) (NPC_move.cpp:290-318 OpenJK, :343-380 MD9) und NPC_TryJump() (:388-571 OpenJK,
// :535-716 MD9) bis NPC_Jump, fuer eine Figur auf dem Boden, die springen darf (SCF_NAV_CAN_JUMP), mit dem Kasten
// DEFAULT_MINS/MAXS und ps.gravity = g_gravity 800 (g_main.cpp:628 OpenJK). STEER::Path springt so zum naechsten Punkt einer
// Sprungkante (g_navigator.cpp:5027-5034 OpenJK).
bool navNpcSprungMoeglich(const NavSpurFn& spur, const NavVec& ort, const NavVec& ziel, std::uint32_t pmMaske) {
    const NavVec mins{-16.0F, -16.0F, -24.0F};
    const NavVec maxs{16.0F, 16.0F, 40.0F};
    // "Can't Try To Jump At A Point In The Air": groundTest[2] += NPC->mins[2] * 3
    NavVec unten = ziel;
    unten[2] += mins[2] * 3.0F;
    if (spurDurch(spur, ziel, NavVec{0, 0, 0}, NavVec{0, 0, 0}, unten, kNavKeineEntity, pmMaske).fraction >= 1.0F) { return false; }
    // jumpMaxXYDist 750, jumpMazZDist -450 (ohne CLASS_ROCKETTROOPER)
    NavVec ri = minus(ziel, ort);
    ri[2] = 0.0F;
    const float abstandXY = std::sqrt(ri[0] * ri[0] + ri[1] * ri[1]);
    if (abstandXY != 0.0F) { ri = mal(ri, 1.0F / abstandXY); }
    const float abstandZ = ziel[2] - ort[2];
    if (abstandXY > 750.0F || abstandZ < -450.0F) { return false; }
    // "Test To See If There Is A Wall Directly In Front Of Actor, If So, Backup Some" (NPC_JUMP_PREP_BACKUP_DIST 34):
    // die Figur weicht zurueck und springt von dort - die Kante zaehlt nur, wenn sie von ihrem Punkt aus springt.
    const NavSpur vor = spurDurch(spur, ort, NavVec{0, 0, 0}, NavVec{0, 0, 0}, plus(ort, mal(ri, 34.0F)), kNavKeineEntity, pmMaske);
    if (vor.fraction < 1.0F || vor.allsolid || vor.startsolid) { return false; }
    // WithinForceJumpRange
    if (!(std::fabs(abstandZ) > 0.0F || abstandXY > 128.0F)) { return false; }
    return navNpcSprungBahn(spur, ort, mins, maxs, ziel, 800.0F, 800.0F, pmMaske, nullptr);
}

// rc605: "anyone who has any force jump can jump" / "These jokers can jump"
// (NPC_spawn.cpp:588-602 MD, 386-400 OpenJK).
bool npcKannSpringen(const std::string& klasse, int levitation) {
    return levitation > 0 || klein(klasse) == "class_howler";
}

// rc605 FU4: was die Sprungkette von der Animation aus NPC_JumpAnimation wissen
// muss - PM_FlippingAnim (bg_pmove.cpp:10260-10330 MD: BOTH_FLIP_F, die
// BOTH_ALORA_FLIP_*) laesst PM_JumpForDir aus, BOTH_FORCEJUMP1 landet in
// PM_GetLandingAnim auf BOTH_FORCELAND1, BOTH_JUMP1 (CLASS_HOWLER) auf BOTH_LAND1.
int npcSprungAnimArt(const std::string& anim) {
    const std::string a = klein(anim);
    if (a == "both_jump1") { return 2; }
    if (a == "both_forcejump1") { return 0; }
    return 1;   // BOTH_FLIP_F, BOTH_ALORA_FLIP_1..3
}

void navMovieDuelsRegeln(bool an) { gMovieDuels.store(an, std::memory_order_relaxed); }
void navJk2Regeln(bool an) { gJk2Nav.store(an, std::memory_order_relaxed); }
bool navJk2Regeln() { return gJk2Nav.load(std::memory_order_relaxed); }
bool navMovieDuelsRegeln() { return gMovieDuels.load(std::memory_order_relaxed); }

NavPlanZaehler navPlanZaehler() {
    NavPlanZaehler z;
    z.kalt = gPlaeneKalt.load(std::memory_order_relaxed);
    z.warm = gPlaeneWarm.load(std::memory_order_relaxed);
    z.msKalt = static_cast<double>(gPlaeneKaltUs.load(std::memory_order_relaxed)) / 1000.0;
    return z;
}

float gierBei(const LaufPlan& p, double t) {
    float vorher = p.anfang.gier;
    double tv = p.abMs;
    for (std::size_t i = 0; i < p.takte.size(); ++i) {
        const LaufTakt& k = p.takte[i];
        if (k.t >= t) {
            const double t0 = std::max(tv, k.t - kNavDenkMs);
            if (t <= t0) { return vorher; }
            const auto f = static_cast<float>((t - t0) / (k.t - t0));
            // LerpAngle (q_math.c): der kuerzere Weg.
            float nach = p.zustaende[i].gier;
            if (nach - vorher > 180.0F) { nach -= 360.0F; }
            if (nach - vorher < -180.0F) { nach += 360.0F; }
            return vorher + f * (nach - vorher);
        }
        vorher = p.zustaende[i].gier;
        tv = k.t;
    }
    return vorher;
}

double planGenauAb(const LaufPlan& p, double t) {
    float vorher = p.anfang.gier;
    for (std::size_t i = 0; i < p.takte.size(); ++i) {
        const LaufTakt& k = p.takte[i];
        if (k.t > t + 0.5 && std::fabs(winkelDelta(vorher, p.zustaende[i].wunschGier)) <= kMinAngleErr) { return k.t; }
        vorher = p.zustaende[i].gier;
    }
    return -1.0;
}

// =============================================================================
// rc601 (bewegung, teil 3): alle Figuren im selben Takt (navKoerperLauf)
// =============================================================================
std::uint64_t navPlanSchluessel(const NavWelt& welt, const LaufZustand& z, const LaufWerte& w, double abMs, double grenzeMs) {
    return planSchluessel(welt, z, w, abMs, grenzeMs);
}

namespace {
// Den Beginn eines Abschnitts aus dem Stand der Figur im gemeinsamen Takt:
// was der Befehl geaendert hat (der Abschnitt weicht vom Plan ohne die
// anderen an dieser Stelle ab), bleibt; der Rest kommt aus dem Takt.
LaufZustand abschnittsBeginn(const LaufZustand& satz, const LaufZustand& alleinBeiSchnitt, const LaufZustand& jetzt) {
    LaufZustand z = satz;
    const auto nimm = [](auto& ziel, const auto& s, const auto& a, const auto& j) {
        if (s == a) { ziel = j; }
    };
    nimm(z.ort, satz.ort, alleinBeiSchnitt.ort, jetzt.ort);
    nimm(z.tempoVek, satz.tempoVek, alleinBeiSchnitt.tempoVek, jetzt.tempoVek);
    nimm(z.tempo, satz.tempo, alleinBeiSchnitt.tempo, jetzt.tempo);
    nimm(z.gier, satz.gier, alleinBeiSchnitt.gier, jetzt.gier);
    nimm(z.wunschGier, satz.wunschGier, alleinBeiSchnitt.wunschGier, jetzt.wunschGier);
    nimm(z.pfadGier, satz.pfadGier, alleinBeiSchnitt.pfadGier, jetzt.pfadGier);
    nimm(z.seiteAusweichen, satz.seiteAusweichen, alleinBeiSchnitt.seiteAusweichen, jetzt.seiteAusweichen);
    nimm(z.letzteSeite, satz.letzteSeite, alleinBeiSchnitt.letzteSeite, jetzt.letzteSeite);
    nimm(z.seiteBis, satz.seiteBis, alleinBeiSchnitt.seiteBis, jetzt.seiteBis);
    nimm(z.safeCheckBis, satz.safeCheckBis, alleinBeiSchnitt.safeCheckBis, jetzt.safeCheckBis);
    nimm(z.safeDauerBis, satz.safeDauerBis, alleinBeiSchnitt.safeDauerBis, jetzt.safeDauerBis);
    nimm(z.wegpunkt, satz.wegpunkt, alleinBeiSchnitt.wegpunkt, jetzt.wegpunkt);
    nimm(z.letzterWegpunkt, satz.letzterWegpunkt, alleinBeiSchnitt.letzterWegpunkt, jetzt.letzterWegpunkt);
    nimm(z.wegpunktBis, satz.wegpunktBis, alleinBeiSchnitt.wegpunktBis, jetzt.wegpunktBis);
    nimm(z.zielWegpunkt, satz.zielWegpunkt, alleinBeiSchnitt.zielWegpunkt, jetzt.zielWegpunkt);
    nimm(z.zielLetzterWegpunkt, satz.zielLetzterWegpunkt, alleinBeiSchnitt.zielLetzterWegpunkt, jetzt.zielLetzterWegpunkt);
    nimm(z.zielWegpunktBis, satz.zielWegpunktBis, alleinBeiSchnitt.zielWegpunktBis, jetzt.zielWegpunktBis);
    nimm(z.amBoden, satz.amBoden, alleinBeiSchnitt.amBoden, jetzt.amBoden);
    nimm(z.pmZeit, satz.pmZeit, alleinBeiSchnitt.pmZeit, jetzt.pmZeit);
    nimm(z.sprung, satz.sprung, alleinBeiSchnitt.sprung, jetzt.sprung);   // rc605
    if (satz.pfadDa == alleinBeiSchnitt.pfadDa && satz.pfad == alleinBeiSchnitt.pfad &&
        satz.pfadGroesse == alleinBeiSchnitt.pfadGroesse) {
        z.pfadDa = jetzt.pfadDa;
        z.pfadEnde = jetzt.pfadEnde;
        z.pfadErfolg = jetzt.pfadErfolg;
        z.pfadAStarBis = jetzt.pfadAStarBis;
        z.pfad = jetzt.pfad;
        z.pfadGroesse = jetzt.pfadGroesse;
    }
    return z;
}
bool beruehrt(const NavVec& lo, const NavVec& hi, const NavKoerperKasten& k) {
    // SV_AreaEntities: absmin/absmax der Figur (SV_LinkEntity, +-1) gegen den
    // Kasten der Spur (der schon +-1 hat).
    for (std::size_t i = 0; i < 3; ++i) {
        if (k.ort[i] + k.maxs[i] + 1.0F < lo[i] || k.ort[i] + k.mins[i] - 1.0F > hi[i]) { return false; }
    }
    return true;
}
}  // namespace

NavKoerperErgebnis navKoerperLauf(const NavWelt& welt, const std::vector<NavFigurKoerper>& figuren,
                                  const std::vector<NavAbschnitt>& abschnitte) {
    NavKoerperErgebnis aus;
    aus.plaene.resize(abschnitte.size());
    for (std::size_t i = 0; i < abschnitte.size(); ++i) { aus.plaene[i] = abschnitte[i].allein; }
    // rc605 (Ende, Jedi Outcast): markiert ein Plan zur Laufzeit eine Kante als
    // gescheitert, gilt das fuer alle - auch fuer die naechsten Plaene derselben Figur.
    bool jk2Dazu = false;
    for (const NavAbschnitt& a : abschnitte) { jk2Dazu = jk2Dazu || (a.allein && !a.allein->jk2Dazu.empty()); }
    if (abschnitte.empty() || figuren.empty() || (figuren.size() < 2 && !(jk2Dazu && gJk2Nav.load(std::memory_order_relaxed)))) {
        return aus;
    }
    NavWelt kw = welt;
    kw.kennung = 0;
    std::vector<NavKoerperKasten> kaesten;
    kw.koerper = &kaesten;
    // rc605 (Ende): Jedi Outcast - der gemeinsame Laufzeitstand (NavJk2Laufzeit).
    const bool jk2Takt = gJk2Nav.load(std::memory_order_relaxed);
    std::vector<NavJk2Laufzeit> jk2Stand(figuren.size());
    if (jk2Takt) { kw.jk2Laufzeit = &jk2Stand; }
    // rc605 (Ende, Jedi Outcast): die gescheiterten Kanten aller Figuren (NavJk2FehlWelt).
    // Ein Plan ohne die anderen sah nur seine eigenen und die Kartenstart-Kanten ohne
    // Figuren (alleinFrei); weicht das Gemeinsame davon ab, rechnen alle selbst.
    NavJk2FehlWelt geteilt;
    std::vector<Jk2FehlStand> alleinFrei;
    const NavNetzJk2* jk2n = (jk2Takt && welt.netz && welt.netz->jk2) ? welt.netz->jk2.get() : nullptr;
    if (jk2n != nullptr) {
        jk2FehlWeltAnfang(geteilt, *jk2n);
        kw.jk2FehlWelt = &geteilt;
        alleinFrei.assign(jk2n->fehl.size(), Jk2FehlStand{});
    }
    bool weltAnders = false;

    enum class Art : std::uint8_t { Keiner, Folgt, Rechnet, Fertig };
    struct Stand {
        std::vector<std::size_t> abs;   // Abschnitte nach abMs
        std::size_t naechster = 0;      // Index in abs
        int aktuell = -1;               // Abschnitt
        Art art = Art::Keiner;
        std::size_t k = 0;              // naechster Takt des Plans ohne die anderen
        std::unique_ptr<LaufRechner> rechner;
        std::shared_ptr<LaufPlan> bau;  // Plan im gemeinsamen Takt (nur wenn abgewichen)
        bool abgewichen = false;
        bool hatZustand = false;
        LaufZustand z;                  // Stand nach dem letzten Denkbild
        double zT = -1.0e300;
        // rc605 (Ende, Jedi Outcast): geschoben ohne laufenden Plan (NavSchub) -
        // NPC_Think ohne Ziel, BG_AddPushVecToUcmd, Pmove bis zum Stillstand.
        std::unique_ptr<LaufRechner> schubRechner;
        std::shared_ptr<LaufPlan> schubBau;
        bool schubDazwischen = false;   // seit dem letzten Abschnitt geschoben
        std::size_t rDazu = 0;          // rc605 (Ende): AddFailedEdge des Rechners, schon im Bau
    };
    std::vector<Stand> st(figuren.size());
    double tAb = 1.0e300;
    for (std::size_t i = 0; i < abschnitte.size(); ++i) {
        const NavAbschnitt& a = abschnitte[i];
        if (a.figur < 0 || static_cast<std::size_t>(a.figur) >= figuren.size() || !a.allein) { continue; }
        st[static_cast<std::size_t>(a.figur)].abs.push_back(i);
        tAb = std::min(tAb, a.abMs);
    }
    for (Stand& s : st) {
        std::stable_sort(s.abs.begin(), s.abs.end(),
                         [&](std::size_t x, std::size_t y) { return abschnitte[x].abMs < abschnitte[y].abMs; });
    }
    std::vector<std::size_t> reihe(figuren.size());
    for (std::size_t i = 0; i < reihe.size(); ++i) { reihe[i] = i; }
    std::stable_sort(reihe.begin(), reihe.end(), [&](std::size_t x, std::size_t y) { return figuren[x].reihe < figuren[y].reihe; });

    // rc604 fix604: contents und clipmask jeder Figur zur Zeit (NavFigurKoerper::
    // fest). NPC_Begin: CONTENTS_BODY und MASK_NPCSOLID, mit SFB_NOTSOLID
    // contents 0 und MASK_NPCSOLID & ~CONTENTS_BODY (NPC_spawn.cpp:1895-1904 MD
    // / 1152-1161 OpenJK).
    struct FestStand {
        bool koerper = true;            // contents & CONTENTS_BODY
        bool clip = true;               // clipmask & CONTENTS_BODY
        std::size_t naechster = 0;      // naechster Wechsel in fest
        double versuch = -1.0;          // SolidifyOwner denkt hier wieder (< 0: keiner)
    };
    std::vector<FestStand> fz(figuren.size());
    for (std::size_t f = 0; f < figuren.size(); ++f) {
        fz[f].koerper = !figuren[f].sfbNichtFest;
        fz[f].clip = !figuren[f].sfbNichtFest;
    }
    // Wo ist Figur f (ob Koerper oder nicht)?
    const auto ortVon = [&](std::size_t f, double t, NavKoerperKasten& k) {
        const NavFigurKoerper& fg = figuren[f];
        if (t < fg.daAbMs - 0.5 || t >= fg.daBisMs - 0.5) { return false; }
        const Stand& s = st[f];
        double best = -1.0e300;
        bool da = false;
        if (s.hatZustand) {
            k.ort = s.z.ort;
            k.tempo = s.z.tempoVek;
            best = s.zT;
            da = true;
        }
        for (const auto& [ms, ort] : fg.orte) {
            if (ms <= t + 0.5 && ms > best) {
                best = ms;
                k.ort = ort;
                k.tempo = {0.0F, 0.0F, 0.0F};
                da = true;
            }
        }
        if (!da) { return false; }
        k.id = static_cast<int>(f);
        k.spieler = fg.spieler;   // rc605 (Ende)
        k.mins = {-fg.halbBreite, -fg.halbBreite, kDefaultMins2};
        k.maxs = {fg.halbBreite, fg.halbBreite, fg.hoeheOben};
        return true;
    };
    // Wo ist Figur f, und ist sie ein Koerper?
    const auto kastenVon = [&](std::size_t f, double t, NavKoerperKasten& k) {
        return fz[f].koerper && ortVon(f, t, k);
    };
    // SpotWouldTelefrag2(mover, currentOrigin) mit mover->contents =
    // CONTENTS_BODY (g_client.cpp:320-341 MD / 158 OpenJK): gi.EntitiesInBox
    // ueber den Kasten der Figur (SV_AreaEntities gegen absmin/absmax der
    // anderen, je 1 weiter) - trifft er einen anderen Koerper?
    const auto telefrag = [&](std::size_t f, double t) {
        NavKoerperKasten ich;
        if (!ortVon(f, t, ich)) { return false; }
        NavVec lo{};
        NavVec hi{};
        for (std::size_t i = 0; i < 3; ++i) {
            lo[i] = ich.ort[i] + ich.mins[i];
            hi[i] = ich.ort[i] + ich.maxs[i];
        }
        for (std::size_t g = 0; g < figuren.size(); ++g) {
            NavKoerperKasten k;
            if (g != f && kastenVon(g, t, k) && beruehrt(lo, hi, k)) { return true; }
        }
        return false;
    };
    // Die Wechsel bis zum Denkbild t, in der Zeitfolge mit SolidifyOwner.
    const auto festBis = [&](std::size_t f, double t) {
        const std::vector<std::pair<double, signed char>>& w = figuren[f].fest;
        FestStand& z = fz[f];
        for (;;) {
            const double tw = z.naechster < w.size() ? w[z.naechster].first : 1.0e300;
            const double tv = z.versuch >= 0.0 ? z.versuch : 1.0e300;
            if (std::min(tw, tv) > t + 0.5) { break; }
            if (tv <= tw) {
                // SolidifyOwner (Q3_Interface.cpp:6031-6056 MD / 5589-5615 OpenJK):
                // telefrag - in FRAMETIME wieder; sonst Koerper, die clipmask
                // nur ohne SFB_NOTSOLID.
                if (telefrag(f, tv)) {
                    z.versuch = tv + 100.0;
                } else {
                    z.koerper = true;
                    if (!figuren[f].sfbNichtFest) { z.clip = true; }
                    z.versuch = -1.0;
                }
                continue;
            }
            const signed char art = w[z.naechster].second;
            ++z.naechster;
            if (art == kNavFestUnsichtbar) {
                z.koerper = false;   // Q3_SetInvisible(true): contents = 0
            } else if (art == kNavFestNicht) {
                z.koerper = false;   // Q3_SetSolid(false): CONTENTS_CORPSE bzw. 0
                z.clip = false;      // ... clipmask &= ~CONTENTS_BODY (NPC)
            } else if (telefrag(f, tw)) {
                // Q3_SetSolid(true): contents bleibt, ein solidifier denkt in
                // FRAMETIME (100 ms, g_local.h) - auch ein SET_SOLID false
                // danach haelt ihn nicht auf.
                z.versuch = z.versuch >= 0.0 ? std::min(z.versuch, tw + 100.0) : tw + 100.0;
            } else {
                z.koerper = true;
                z.clip = true;       // clipmask |= CONTENTS_BODY
            }
        }
    };
    const auto andere = [&](std::size_t ich, double t) {
        kaesten.clear();
        for (std::size_t f = 0; f < figuren.size(); ++f) {
            if (f == ich) { continue; }
            NavKoerperKasten k;
            if (kastenVon(f, t, k)) { kaesten.push_back(k); }
        }
    };
    const auto frei = [&](const LaufTakt& tk) {
        for (const NavKoerperKasten& k : kaesten) {
            if (beruehrt(tk.koerperMin, tk.koerperMax, k)) { return false; }
        }
        return true;
    };
    // Den Abschnitt ab hier selbst rechnen: ein Rechner ab dem Stand der Figur.
    const auto abweichen = [&](Stand& s, double t) {
        const NavAbschnitt& a = abschnitte[static_cast<std::size_t>(s.aktuell)];
        const LaufPlan& allein = *a.allein;
        // rc603 fix603: pml.msec des Denkbilds t - dieselbe Bildzeit wie im Plan
        // ohne die anderen (LaufTakt::msec). Bis fix603 war es die Zeit seit dem
        // letzten Takt: nach dem Stillstehen bis zum Befehl (eine Luecke in den
        // Takten) rechnete das erste Laufdenkbild ein Pmove ueber Sekunden -
        // dooku5 in md_gd_jedi (cin4_jedi) spurte 1020 weit statt 7,5. Im Spiel
        // denkt ein NPC jedes Bild (NPC_Think: nextthink = level.time +
        // FRAMETIME/2, NPC.cpp:2213 MD / 2369 OpenJK; ucmd.serverTime =
        // level.time - 50, NPC.cpp:2147 MD / 2278 OpenJK, ohne Verhalten
        // last_ucmd.serverTime ebenso, 2514 OpenJK), pml.msec ist nie mehr als
        // 200 (bg_pmove.cpp:33781-33789 MD / 14756-14761 OpenJK).
        int bildMs = 50;
        if (s.k < allein.takte.size() && std::fabs(allein.takte[s.k].t - t) < 0.5) { bildMs = allein.takte[s.k].msec; }
        // rc603 fix603: schon der Vorlauf von NPC_Begin (der Takt bei abMs)
        // beruehrt einen anderen - ihn rechnet der Rechner wie planeLauf
        // (G_CheckInSolid, Pmove von 200 ms, das erste NPC_Think 150 ms spaeter
        // mit 200 ms), mit den Kaesten der anderen.
        const bool beimSpawn = !s.abgewichen && s.k == 0 && a.werte.spawnVorlauf && !a.werte.ohneKoerper &&
                               !allein.takte.empty() && std::fabs(allein.takte[0].t - a.abMs) < 0.5 &&
                               std::fabs(a.abMs - t) < 0.5;
        if (beimSpawn) {
            s.bau = std::make_shared<LaufPlan>();
            s.bau->abMs = allein.abMs;
            s.bau->anfang = allein.anfang;
            s.bau->hoeheGilt = allein.hoeheGilt;
            s.bau->fallTodMs = allein.fallTodMs;
            s.bau->aufprallMs = allein.aufprallMs;
            s.bau->aufprallTempo = allein.aufprallTempo;
            s.abgewichen = true;
            s.rechner = std::make_unique<LaufRechner>(kw, allein.anfang, a.werte, a.abMs, a.grenzeMs);
            s.rDazu = 0;
            s.rechner->ohneNie = true;
            for (std::size_t i = 0; i < s.rechner->plan.takte.size(); ++i) {
                s.bau->takte.push_back(s.rechner->plan.takte[i]);
                s.bau->zustaende.push_back(s.rechner->plan.zustaende[i]);
            }
            if (!s.rechner->plan.zustaende.empty()) {
                s.z = s.rechner->plan.zustaende.back();
                s.zT = s.rechner->plan.takte.back().t;
                s.hatZustand = true;
            }
            s.art = Art::Rechnet;
            return;
        }
        if (!s.abgewichen) {
            s.bau = std::make_shared<LaufPlan>();
            const LaufPlan& al = *a.allein;
            s.bau->abMs = al.abMs;
            s.bau->anfang = al.anfang;
            s.bau->hoeheGilt = al.hoeheGilt;
            s.bau->fallTodMs = al.fallTodMs;
            s.bau->aufprallMs = al.aufprallMs;
            s.bau->aufprallTempo = al.aufprallTempo;
            for (std::size_t i = 0; i < s.k && i < al.takte.size(); ++i) {
                s.bau->takte.push_back(al.takte[i]);
                s.bau->zustaende.push_back(al.zustaende[i]);
            }
            for (const NavJk2FehlWelt::Dazu& d : al.jk2Dazu) {   // rc605 (Ende): was davon schon galt
                if (d.t < t - 0.5) { s.bau->jk2Dazu.push_back(d); }
            }
            if (al.ankunftMs >= 0.0 && al.ankunftMs < t - 0.5) {
                s.bau->ankunftMs = al.ankunftMs;
                s.bau->zielAnfangsErreicht = al.zielAnfangsErreicht;
            }
            s.abgewichen = true;
        }
        LaufWerte w = a.werte;
        w.spawnVorlauf = false;
        const bool angekommen = s.bau->ankunftMs >= 0.0;
        if (angekommen) { w.zielGesetzt = false; }
        const double vorher = s.hatZustand ? s.zT : a.abMs;
        s.rechner = std::make_unique<LaufRechner>(kw, s.hatZustand ? s.z : s.bau->anfang, w, vorher, a.grenzeMs);
        s.rDazu = 0;
        s.rechner->ohneNie = true;
        s.rechner->t = t;
        s.rechner->ersteMs = bildMs;
        s.rechner->ersterZielTakt = !(vorher > a.werte.zielAbMs + 0.5) && !angekommen;
        s.rechner->fertig = !(t <= a.grenzeMs + 0.5);
        s.art = Art::Rechnet;
    };
    const auto abschliessen = [&](Stand& s) {
        if (s.aktuell < 0) { return; }
        if (s.abgewichen && s.bau) {
            aus.plaene[static_cast<std::size_t>(s.aktuell)] = s.bau;
            ++aus.geaendert;
        }
        s.rechner.reset();
        s.bau.reset();
        s.abgewichen = false;
    };

    // rc605 (Ende, Jedi Outcast): CheckAllFailedEdges im Bild t mit allen Figuren
    // (CheckFailedEdge spurt mit MASK_NPCSOLID, also auch gegen Koerper).
    const auto fehlPruefen = [&](double t) {
        if (jk2n == nullptr) { return; }
        kaesten.clear();
        for (std::size_t f = 0; f < figuren.size(); ++f) {
            NavKoerperKasten k;
            if (kastenVon(f, t, k)) { kaesten.push_back(k); }
        }
        const auto spur = [&](const NavVec& a, const NavVec& mi, const NavVec& ma, const NavVec& b, int ign, std::uint32_t m) {
            NavSpur r;
            if (kw.spurZeit) {
                r = kw.spurZeit(a, mi, ma, b, ign, m, t);
            } else if (kw.spur) {
                r = kw.spur(a, mi, ma, b, ign, m);
            } else {
                r.endpos = b;
            }
            if ((m & kNavBody) == 0U || r.allsolid || !(r.fraction > 0.0F)) { return r; }
            for (const NavKoerperKasten& k : kaesten) {
                if (kNavKoerperBasis + k.id == ign) { continue; }
                NavVec lo{};
                NavVec hi{};
                for (std::size_t i = 0; i < 3; ++i) {
                    lo[i] = k.ort[i] + k.mins[i];
                    hi[i] = k.ort[i] + k.maxs[i];
                }
                const NavSpur q = Lauf::kastenGegenKasten(a, mi, ma, b, lo, hi);
                if (q.allsolid) {
                    if (!r.allsolid) { r.entity = kNavKoerperBasis + k.id; }
                    r.allsolid = true;
                } else if (q.startsolid) {
                    if (!r.startsolid) { r.entity = kNavKoerperBasis + k.id; }
                    r.startsolid = true;
                }
                if (q.fraction < r.fraction) {
                    const bool alt = r.startsolid;
                    r.fraction = q.fraction;
                    r.endpos = q.endpos;
                    r.normal = q.normal;
                    r.contents = kNavBody;
                    r.entity = kNavKoerperBasis + k.id;
                    if (q.allsolid) { r.allsolid = true; }
                    if (alt) { r.startsolid = true; }
                }
                if (r.allsolid) { break; }
            }
            return r;
        };
        const auto kasten = [&](int ent, NavVec& mi, NavVec& ma, int& ign, std::uint32_t& m) {
            const int f = ent - kNavKoerperBasis;
            if (f < 0 || static_cast<std::size_t>(f) >= figuren.size()) { return false; }
            NavKoerperKasten k;
            if (!kastenVon(static_cast<std::size_t>(f), t, k)) { return false; }
            mi = k.mins;
            ma = k.maxs;
            ign = ent;
            m = fz[static_cast<std::size_t>(f)].clip ? kJk2MaskNpcSolid : (kJk2MaskNpcSolid & ~kNavBody);
            return true;
        };
        jk2FehlAllePruefen(geteilt, *jk2n, kw, t, spur, kasten);
        geteilt.geprueftBis = t;
        for (std::size_t j = 0; j < alleinFrei.size(); ++j) {
            jk2FehlNachholen(kw, *jk2n, static_cast<int>(j), alleinFrei[j], t);
            const NavJk2FehlWelt::Platz& p = geteilt.plaetze[j];
            const bool nochGeteilt = p.a == jk2n->fehl[j].a && p.b == jk2n->fehl[j].b;
            const bool nochAllein = !(alleinFrei[j].freiAb >= 0.0 && alleinFrei[j].freiAb <= t + 0.5);
            if (nochGeteilt != nochAllein) { weltAnders = true; }
        }
    };
    // Sieht eine Figur, die ihrem Plan ohne die anderen folgt, andere gescheiterte
    // Kanten als dieser Plan? (Eine zur Laufzeit dazugekommene: immer.)
    const auto fehlAnders = [&]() { return jk2n != nullptr && (weltAnders || geteilt.laufzeitDazu > 0); };
    // Ein Plan, dem eine Figur folgt, markierte in diesem Bild eine Kante: nachtragen.
    const auto fehlNachtragen = [&](std::size_t f, const LaufPlan& al, double t) {
        if (jk2n == nullptr) { return; }
        for (const NavJk2FehlWelt::Dazu& d : al.jk2Dazu) {
            if (std::fabs(d.t - t) < 0.5) { jk2FehlDazu(geteilt, *jk2n, kNavKoerperBasis + static_cast<int>(f), d.a, d.b, t); }
        }
    };

    // rc605 (Ende, Jedi Outcast): Schub ohne laufenden Plan.
    // Hat Figur f keinen Abschnitt, der sie gerade fuehrt (noch keiner, oder der
    // letzte ist geschnitten)?
    const auto ohnePlan = [&](std::size_t f, double t) {
        const Stand& s = st[f];
        if (s.aktuell < 0 || s.art == Art::Keiner) { return true; }
        const NavAbschnitt& a = abschnitte[static_cast<std::size_t>(s.aktuell)];
        return t > a.schnittMs + 0.5 || (s.art == Art::Fertig && t > a.grenzeMs + 0.5);
    };
    // Kann sie hier geschoben werden? Ein Client (jede Figur hier), nicht der
    // Spieler, da und ein Koerper; ohne Plan braucht es ihre Werte, mit Plan
    // nur, dass er zu Ende ist (Fertig).
    const auto schiebbar = [&](std::size_t f, double t) {
        if (figuren[f].spieler) { return false; }
        NavKoerperKasten k;
        if (!kastenVon(f, t, k)) { return false; }
        if (ohnePlan(f, t)) { return figuren[f].stehWerteDa; }
        return st[f].art == Art::Fertig;
    };
    const auto schubFertig = [&](std::size_t f) {
        Stand& s = st[f];
        if (!s.schubRechner) { return; }
        if (s.schubBau && !s.schubBau->takte.empty()) {
            if (s.schubRechner->fertig) { s.schubBau->ruheMs = s.schubRechner->plan.ruheMs; }
            aus.schub.push_back(NavSchub{static_cast<int>(f), s.schubBau});
        }
        s.schubRechner.reset();
        s.schubBau.reset();
    };
    const auto schubSchritt = [&](std::size_t f, double t) {
        Stand& s = st[f];
        LaufRechner& r = *s.schubRechner;
        NavKoerperKasten da;
        if (!ortVon(f, t, da) || r.fertig) {
            schubFertig(f);
            return;
        }
        if (r.t > t + 0.5) { return; }
        andere(f, t);
        kw.ich = static_cast<int>(f);
        kw.pmOhneKoerper = !fz[f].clip;
        const std::size_t vor = r.plan.takte.size();
        r.schritt();
        for (std::size_t i = vor; i < r.plan.takte.size(); ++i) {
            s.schubBau->takte.push_back(r.plan.takte[i]);
            s.schubBau->zustaende.push_back(r.plan.zustaende[i]);
        }
        if (!r.plan.zustaende.empty()) {
            s.z = r.plan.zustaende.back();
            s.zT = r.plan.takte.back().t;
            s.hatZustand = true;
        }
        if (r.fertig) { schubFertig(f); }
    };
    // Der Schub beginnt: ab ihrem Ort (bzw. dem Stand nach ihrem letzten Plan),
    // ohne Ziel, in diesem Denkbild.
    const auto schubBeginn = [&](std::size_t f, double t) {
        Stand& s = st[f];
        NavKoerperKasten k;
        if (!ortVon(f, t, k)) { return false; }
        LaufZustand z0;
        if (s.hatZustand) { z0 = s.z; }
        if (!s.hatZustand || z0.ort != k.ort) {
            z0 = LaufZustand{};
            z0.ort = k.ort;
            z0.amBoden = true;
            z0.gier = figuren[f].stehGier;
            z0.wunschGier = z0.gier;
        }
        LaufWerte w = figuren[f].stehWerte;
        w.zielGesetzt = false;
        w.spawnVorlauf = false;
        w.zielAbMs = -1.0e300;
        w.fremdGier = nullptr;
        s.schubRechner = std::make_unique<LaufRechner>(kw, z0, w, t - kNavDenkMs, t + 120000.0);
        s.schubRechner->ohneNie = true;
        s.schubRechner->t = t;
        s.schubBau = std::make_shared<LaufPlan>();
        s.schubBau->abMs = t - kNavDenkMs;
        s.schubBau->anfang = z0;
        s.schubBau->hoeheGilt = s.schubRechner->plan.hoeheGilt;
        s.schubDazwischen = true;
        schubSchritt(f, t);
        return true;
    };

    double t = kNavDenkMs * std::floor((tAb + 0.5) / kNavDenkMs);
    // rc605 (Ende, Jedi Outcast): CheckAllFailedEdges der Bilder vor dem ersten Plan.
    if (jk2n != nullptr) {
        for (double tf = kNavDenkMs; tf < t - 0.5; tf += kNavDenkMs) {
            bool faellig = false;
            for (const NavJk2FehlWelt::Platz& p : geteilt.plaetze) { faellig = faellig || (p.a != -1 && p.pruef < tf); }
            for (const Jk2FehlStand& a : alleinFrei) { faellig = faellig || (a.freiAb < 0.0 && a.pruefAb < tf); }
            if (!faellig) { continue; }
            for (const std::size_t f : reihe) { festBis(f, tf); }
            fehlPruefen(tf);
        }
    }
    int ruhig = 0;
    for (int schritt = 0; schritt < 200000; ++schritt, t += kNavDenkMs) {
        bool tutWas = false;
        for (const std::size_t f : reihe) { festBis(f, t); }   // rc604 fix604
        fehlPruefen(t);   // rc605 (Ende): CheckAllFailedEdges vor allen Figuren
        for (const std::size_t f : reihe) {
            Stand& s = st[f];
            // Ein neuer Abschnitt beginnt mit dem Denkbild nach seinem abMs.
            // rc603 fix603: einer mit dem Vorlauf von NPC_Begin schon bei abMs -
            // sein erster Takt (G_CheckInSolid, Pmove von 200 ms) liegt dort und
            // wird wie jeder andere gegen die Kaesten geprueft. Bis fix603 ging
            // er ungeprueft durch, und der Stand blieb der vor dem Spawn: wich
            // die Figur beim ersten NPC_Think ab, begann sie wieder oben.
            const auto beginnt = [&](const NavAbschnitt& a) {
                if (a.abMs < t - 0.5) { return true; }
                return a.werte.spawnVorlauf && !a.werte.ohneKoerper && a.allein && !a.allein->takte.empty() &&
                       std::fabs(a.allein->takte.front().t - a.abMs) < 0.5 && std::fabs(a.abMs - t) < 0.5;
            };
            while (s.naechster < s.abs.size() && beginnt(abschnitte[s.abs[s.naechster]])) {
                const std::size_t ai = s.abs[s.naechster];
                const NavAbschnitt& a = abschnitte[ai];
                LaufZustand beginn = a.start;
                bool folgt = true;
                schubFertig(f);   // rc605 (Ende): ein laufender Schub ohne Plan endet hier
                if (s.aktuell >= 0 && !a.sprung && s.hatZustand && !s.schubDazwischen) {
                    const NavAbschnitt& vor = abschnitte[static_cast<std::size_t>(s.aktuell)];
                    const LaufZustand alleinBei = zustandBei(*vor.allein, a.abMs);
                    LaufZustand jetzt = s.z;
                    if (!s.abgewichen) { jetzt = alleinBei; }
                    beginn = abschnittsBeginn(a.start, alleinBei, jetzt);
                    folgt = !s.abgewichen;
                }
                abschliessen(s);
                s.schubDazwischen = false;
                s.aktuell = static_cast<int>(ai);
                s.k = 0;
                ++s.naechster;
                s.art = Art::Folgt;
                s.z = beginn;
                s.zT = a.abMs;
                s.hatZustand = true;
                if (!folgt) {
                    // Schon abgewichen: dieser Abschnitt beginnt anders als der
                    // Plan ohne die anderen - gleich selbst rechnen.
                    s.bau = std::make_shared<LaufPlan>();
                    s.bau->abMs = a.abMs;
                    s.bau->anfang = beginn;
                    s.bau->hoeheGilt = a.allein->hoeheGilt;
                    s.abgewichen = true;
                    s.z = beginn;
                    s.zT = a.abMs;
                    s.hatZustand = true;
                    LaufWerte w = a.werte;
                    s.rechner = std::make_unique<LaufRechner>(kw, beginn, w, a.abMs, a.grenzeMs);
                    s.rDazu = 0;
                    s.rechner->ohneNie = true;
                    s.art = Art::Rechnet;
                }
            }
            // rc605 (Ende, Jedi Outcast): eine stehende Figur, die ein anderer schiebt
            // (NAVNEW_PushBlocker setzt pushVec), denkt im Spiel trotzdem jedes Bild:
            // NPC_Think ohne Ziel (ucmd ohne Bewegung), dann BG_AddPushVecToUcmd
            // (codeJK2/game/g_active.cpp:1502-1535, aus ClientThink 2653) und Pmove.
            if (jk2Takt) {
                if (s.schubRechner) {
                    schubSchritt(f, t);
                    tutWas = true;
                    continue;
                }
                if (!istNull(jk2Stand[f].schub) && schiebbar(f, t)) {
                    if (ohnePlan(f, t)) {
                        if (schubBeginn(f, t)) {
                            tutWas = true;
                            continue;
                        }
                    } else {
                        // Plan zu Ende (angekommen, in Ruhe): ab hier selbst rechnen, ohne Ziel.
                        andere(f, t);
                        kw.ich = static_cast<int>(f);
                        kw.pmOhneKoerper = !fz[f].clip;
                        abweichen(s, t);
                        if (s.bau) { s.bau->ruheMs = -1.0; }
                    }
                }
            }
            if (s.aktuell < 0 || s.art == Art::Fertig || s.art == Art::Keiner) { continue; }
            const NavAbschnitt& a = abschnitte[static_cast<std::size_t>(s.aktuell)];
            if (t > a.schnittMs + 0.5) { continue; }   // der naechste Abschnitt uebernimmt
            andere(f, t);
            kw.ich = static_cast<int>(f);   // rc605 (Ende)
            kw.pmOhneKoerper = !fz[f].clip;   // rc604 fix604: pm.tracemask = ent->clipmask
            if (s.art == Art::Folgt) {
                const LaufPlan& al = *a.allein;
                // rc603 fix603: Takte zwischen den Denkbildern des gemeinsamen
                // Takts (ein Vorlauf ab einer Zeit ausserhalb des 50-ms-Rasters)
                // gelten wie gerechnet - der Stand ist danach ihrer, nicht der
                // von vorher.
                while (s.k < al.takte.size() && al.takte[s.k].t < t - 0.5) {
                    s.z = al.zustaende[s.k];
                    s.zT = al.takte[s.k].t;
                    s.hatZustand = true;
                    ++s.k;
                }
                if (s.k < al.takte.size()) {
                    // rc605 (Ende): ein anderer schiebt sie (NAVNEW_PushBlocker) - dann
                    // weicht sie vom Plan ohne die anderen ab, auch in einer Luecke des
                    // Plans (Vorlauf: sie denkt im Spiel trotzdem jedes Bild).
                    // rc605 (Ende): ebenso, wenn sie andere gescheiterte Kanten saehe.
                    const bool geschoben = (jk2Takt && !istNull(jk2Stand[f].schub)) || fehlAnders();
                    if (!geschoben && std::fabs(al.takte[s.k].t - t) > 0.5) { tutWas = true; continue; }   // Luecke im Plan (Vorlauf)
                    if (!geschoben && frei(al.takte[s.k])) {
                        s.z = al.zustaende[s.k];
                        s.zT = t;
                        s.hatZustand = true;
                        ++s.k;
                        fehlNachtragen(f, al, t);   // rc605 (Ende): AddFailedEdge dieses Bilds
                        tutWas = true;
                        continue;
                    }
                    abweichen(s, t);
                } else {
                    // Der Plan ist zu Ende. In Ruhe ohne Ziel aendert sich nichts
                    // mehr; steht sie mit Ziel fest (nie), nur, wenn jemand die
                    // Huelle ihres letzten Denkbilds beruehrt.
                    if (al.takte.empty() || al.ruheMs >= 0.0 || (!al.nie && al.ankunftMs >= 0.0)) {
                        s.art = Art::Fertig;
                        continue;
                    }
                    if (frei(al.takte.back()) && !fehlAnders()) { continue; }
                    abweichen(s, t);
                }
            }
            if (s.art == Art::Rechnet) {
                LaufRechner& r = *s.rechner;
                if (r.fertig) {
                    s.art = Art::Fertig;
                    if (s.bau) {
                        s.bau->ruheMs = r.plan.ruheMs;
                    }
                    continue;
                }
                if (r.t > t + 0.5) { tutWas = true; continue; }
                const std::size_t vor = r.plan.takte.size();
                r.schritt();
                for (std::size_t i = vor; i < r.plan.takte.size(); ++i) {
                    s.bau->takte.push_back(r.plan.takte[i]);
                    s.bau->zustaende.push_back(r.plan.zustaende[i]);
                }
                for (; s.rDazu < r.plan.jk2Dazu.size(); ++s.rDazu) { s.bau->jk2Dazu.push_back(r.plan.jk2Dazu[s.rDazu]); }
                if (r.plan.ankunftMs >= 0.0 && s.bau->ankunftMs < 0.0) {
                    s.bau->ankunftMs = r.plan.ankunftMs;
                    if (r.plan.zielAnfangsErreicht) { s.bau->zielAnfangsErreicht = true; }
                }
                if (!r.plan.zustaende.empty()) {
                    s.z = r.plan.zustaende.back();
                    s.zT = r.plan.takte.back().t;
                    s.hatZustand = true;
                }
                if (r.fertig) {
                    s.bau->ruheMs = r.plan.ruheMs;
                    s.art = Art::Fertig;
                }
                tutWas = true;
            }
        }
        bool offen = false;
        for (const Stand& s : st) {
            if (s.naechster < s.abs.size() || s.art == Art::Folgt || s.art == Art::Rechnet) { offen = true; }
        }
        // rc605 (Ende, Jedi Outcast): ein Schub laeuft oder steht noch aus.
        if (jk2Takt) {
            for (std::size_t f = 0; f < st.size(); ++f) {
                if (st[f].schubRechner || (!istNull(jk2Stand[f].schub) && schiebbar(f, t + kNavDenkMs))) { offen = true; }
            }
        }
        if (!offen) { break; }
        // Nur noch fest stehende Figuren mit Ziel (nie) und keiner bewegt sich:
        // dann aendert sich nichts mehr.
        ruhig = tutWas ? 0 : ruhig + 1;
        bool kommt = false;
        for (const Stand& s : st) { kommt = kommt || s.naechster < s.abs.size(); }
        if (!kommt && ruhig > 2) { break; }
    }
    for (std::size_t f = 0; f < st.size(); ++f) { schubFertig(f); }   // rc605 (Ende)
    for (Stand& s : st) { abschliessen(s); }
    return aus;
}

}  // namespace bhed
