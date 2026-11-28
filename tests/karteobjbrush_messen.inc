// karteobjbrush_messen.inc - OBJBRUSH2 (21.11.2026): "karteobjbrush messen <datei> [Optionen]" misst die Umwandlung einer Datei von
// aussen, wie "Convert model to brushes" (ein Modell aus dem Spiel, ueber --basis) bzw. "Import geometry as brushes" (.obj, .fbx, .glb,
// .gltf) sie rechnen. Kein Test haengt an der Datei.
//   --basis <ordner>   Spielordner (base) mit den .pk3 fuer Modellpfade wie models/map_objects/.../x.md3
//   --skala <s>        Massstab (Vorgabe 1)
//   --art auto|pinsel|clip   wie "Alle Teile als" (Vorgabe auto)
//   --raster <n>       Strahlen je Richtung und Achse (Vorgabe 400, 42 Richtungen)
//   --teile            je Teil eine Zeile
//   --alt              das Verfahren bis rc613 (ZerlegOptionen::volumen aus: offene Teile je Flaeche ein Prisma)
//   --t1               OBJBRUSH2 Teil 1: Zellen ohne Deckel fuer ebene Oeffnungen (ZerlegOptionen::deckel aus)
//   --naeherung <d>    OBJBRUSH3 T2b: "Simplify curved surfaces" mit hoechstens d Einheiten Abweichung (ZerlegOptionen::naeherung)
//   --abweichung       OBJBRUSH3 T2b: Abstand der sichtbaren Seiten (nicht caulk, nicht in einem anderen Brush) zum Netz und des Netzes
//                      zu ihnen, Proben im Abstand 0,25 (hoechstens 160 je Kante eines Dreiecks)
//   --kollision <datei>  die Spielkollision (kollisionAusKarte, CM_BoxTrace) von aussen: 2000 Spuren als Punkt und als Figur, die
//                      Entfernungen in die Datei; --gegen <datei> vergleicht mit einer frueheren Messung (spaeter = Loch, frueher)
//   --map <datei>      die Karte mit den Brushes, einem strukturellen caulk-Raum darum und info_player_start (fuer q3map2)
//   --raum <rand>      OBJBRUSH3: Abstand des caulk-Raums zum Netz (Vorgabe 64; groesser fuer Kameras, die das ganze Modell sehen)
//   --roh <datei>      OBJBRUSH6: das Ergebnis jedes Teils Bit fuer Bit (Zaehler, je Brush jede Seite: Punkte und st als %a, Shader) - fuer
//                      den Beleg, dass ein schnellerer Weg genau dasselbe rechnet (die .map rundet auf 10 Stellen)
//   --wieder           OBJBRUSH7: dieselbe Messung an der geschriebenen und wieder gelesenen .map (so sieht q3map2 die Brushes; WIEDER_*)
//   --bild             OBJBRUSH7: BILDSTRAHLEN (und mit --wieder WIEDER_BILDSTRAHLEN) ohne die Abweichung (--abweichung kostet viel mehr)
//   --editorgrund      OBJBRUSH7: welche Seiten der Editor ohne Wicklung laesst (dann fehlen sie in der .map), warum, und ob der Brush sie
//                      braucht (EDITORGRUND; mit O7_GRUND=1 je Seite eine Zeile GRUND)
// Gemessen: Brushes, Innenbrushes (kein Strahl von aussen trifft sie zuerst), duenne (schmalste Breite unter 1) und winzige (Volumen
// unter 1) Brushes, die Netzflaeche ohne Brush dahinter (Loch) bzw. mit Brush davor (vergraben), Strahlen von aussen: trifft das
// Netz, aber den Brush erst spaeter (Loch der Kollision) bzw. den Brush deutlich vorher (Brush ragt heraus); Netzflaeche, die kein
// Strahl von aussen sieht (Innenflaechen der Datei), doppelte Dreiecke, Zeit.
namespace mess {

struct P {
    double x = 0, y = 0, z = 0;
};
P operator+(P a, P b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
P operator-(P a, P b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
P operator*(P a, double s) { return {a.x * s, a.y * s, a.z * s}; }
double dot(P a, P b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
P cross(P a, P b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double len(P a) { return std::sqrt(dot(a, a)); }
P norm(P a) {
    const double l = len(a);
    return l > 1e-300 ? a * (1.0 / l) : P{};
}
P vonI(const ImportPunkt& p) { return {p.x, p.y, p.z}; }

struct Koerper {
    const ImportPinsel* quelle = nullptr;
    std::vector<P> n;
    std::vector<double> d;
    std::vector<std::vector<P>> fl;
    P mn{1e30, 1e30, 1e30}, mx{-1e30, -1e30, -1e30};
    double volumen = 0, breite = 0;
    bool offen = false;   // die Seiten schliessen den Brush nicht (eine Ecke im Unendlichen): ungueltig
};

std::vector<P> klippen(const std::vector<P>& w, P n, double d) {   // die Seite hinter n.x = d behalten
    std::vector<P> r;
    for (std::size_t i = 0; i < w.size(); ++i) {
        const P a = w[i], b = w[(i + 1) % w.size()];
        const double da = dot(n, a) - d, db = dot(n, b) - d;
        if (da <= 1e-6) { r.push_back(a); }
        if ((da > 1e-6 && db < -1e-6) || (da < -1e-6 && db > 1e-6)) { r.push_back(a + (b - a) * (da / (da - db))); }
    }
    return r;
}

Koerper koerperAus(const ImportPinsel& b) {
    Koerper k;
    k.quelle = &b;
    for (const ImportSeite& s : b.seiten) {
        const P a = vonI(s.p[0]), p1 = vonI(s.p[1]), p2 = vonI(s.p[2]);
        const P n = norm(cross(p2 - a, p1 - a));
        k.n.push_back(n);
        k.d.push_back(dot(n, a));
    }
    std::vector<P> ecken;
    for (std::size_t i = 0; i < k.n.size(); ++i) {
        const P n = k.n[i];
        const P hilf = std::fabs(n.z) < 0.9 ? P{0, 0, 1} : P{1, 0, 0};
        const P u = norm(cross(n, hilf)) * 1e5, v = norm(cross(n, u)) * 1e5;
        const P o = n * k.d[i];
        std::vector<P> w = {o - u - v, o + u - v, o + u + v, o - u + v};
        for (std::size_t j = 0; j < k.n.size() && w.size() >= 3; ++j) {
            if (j != i) { w = klippen(w, k.n[j], k.d[j]); }
        }
        if (w.size() < 3) { w.clear(); }
        for (const P& q : w) {
            k.offen = k.offen || std::fabs(q.x) > 5e4 || std::fabs(q.y) > 5e4 || std::fabs(q.z) > 5e4;
            ecken.push_back(q);
            k.mn = {std::min(k.mn.x, q.x), std::min(k.mn.y, q.y), std::min(k.mn.z, q.z)};
            k.mx = {std::max(k.mx.x, q.x), std::max(k.mx.y, q.y), std::max(k.mx.z, q.z)};
        }
        k.fl.push_back(std::move(w));
    }
    if (ecken.empty()) { return k; }
    P c{};
    for (const P& q : ecken) { c = c + q; }
    c = c * (1.0 / static_cast<double>(ecken.size()));
    k.breite = 1e30;
    for (std::size_t i = 0; i < k.n.size(); ++i) {
        P s{};
        for (std::size_t j = 1; j + 1 < k.fl[i].size(); ++j) { s = s + cross(k.fl[i][j] - k.fl[i][0], k.fl[i][j + 1] - k.fl[i][0]); }
        k.volumen += 0.5 * len(s) * (k.d[i] - dot(k.n[i], c)) / 3.0;
        if (k.fl[i].empty()) { continue; }
        double lo = 1e30, hi = -1e30;
        for (const P& q : ecken) {
            lo = std::min(lo, dot(k.n[i], q));
            hi = std::max(hi, dot(k.n[i], q));
        }
        k.breite = std::min(k.breite, hi - lo);
    }
    return k;
}

bool drin(const Koerper& k, P q) {
    for (std::size_t i = 0; i < k.n.size(); ++i) {
        if (dot(k.n[i], q) - k.d[i] > -1e-3) { return false; }
    }
    return true;
}

// Strahl o + t r gegen den Brush: t beim Eintritt (1e30: verfehlt)
double strahlKoerper(const Koerper& k, P o, P r) {
    double ein = -1e30, aus = 1e30;
    for (std::size_t i = 0; i < k.n.size(); ++i) {
        const double nen = dot(k.n[i], r), ab = dot(k.n[i], o) - k.d[i];
        if (std::fabs(nen) < 1e-12) {
            if (ab > 0) { return 1e30; }
            continue;
        }
        const double t = -ab / nen;
        if (nen < 0) {
            ein = std::max(ein, t);
        } else {
            aus = std::min(aus, t);
        }
        if (ein > aus) { return 1e30; }
    }
    return aus >= 0 && ein > -1e29 ? ein : 1e30;
}

double strahlDreieck(const std::array<P, 3>& d, P o, P r) {   // Moeller-Trumbore, beidseitig
    const P e1 = d[1] - d[0], e2 = d[2] - d[0];
    const P h = cross(r, e2);
    const double a = dot(e1, h);
    if (std::fabs(a) < 1e-12) { return 1e30; }
    const double f = 1.0 / a;
    const P s = o - d[0];
    const double u = f * dot(s, h);
    if (u < -1e-9 || u > 1 + 1e-9) { return 1e30; }
    const P q = cross(s, e1);
    const double v = f * dot(r, q);
    if (v < -1e-9 || u + v > 1 + 1e-9) { return 1e30; }
    const double t = f * dot(e2, q);
    return t > 0 ? t : 1e30;
}

std::vector<P> richtungen() {   // Ikosaeder: 12 Ecken + 30 Kantenmitten
    const double g = (1 + std::sqrt(5.0)) / 2;
    std::vector<P> e = {{-1, g, 0}, {1, g, 0}, {-1, -g, 0}, {1, -g, 0}, {0, -1, g}, {0, 1, g}, {0, -1, -g}, {0, 1, -g}, {g, 0, -1}, {g, 0, 1}, {-g, 0, -1}, {-g, 0, 1}};
    std::vector<P> r;
    for (const P& p : e) { r.push_back(norm(p)); }
    const double kante = len(e[0] - e[1]);
    for (std::size_t i = 0; i < e.size(); ++i) {
        for (std::size_t j = i + 1; j < e.size(); ++j) {
            if (std::fabs(len(e[i] - e[j]) - kante) < 1e-6) { r.push_back(norm(e[i] + e[j])); }
        }
    }
    return r;
}

struct Ergebnis {
    std::size_t teile = 0, geschlossen = 0, dreiecke = 0, pinsel = 0, seiten = 0, innen = 0, duenn = 0, winzig = 0, doppelt = 0, offen = 0;
    std::size_t strahlNetz = 0, strahlLoch = 0, strahlAussen = 0, strahlDaneben = 0, strahlRueck = 0;
    double flaeche = 0, loch = 0, vergraben = 0, netzInnen = 0, ms = 0, caulk = 0, stFalsch = 0, ohneSeite = 0;
    std::size_t artPinsel = 0, artClip = 0;
    std::vector<char> netzVorn;   // OBJBRUSH4: je Dreieck, ob ein Strahl von aussen es zuerst und von vorn trifft
    // OBJBRUSH4: Strahlen wie im Bild - erste Vorderseite des Netzes gegen erste gezeichnete Brush-Seite (Vorderseite): beide getroffen
    // und mehr als 0,5 auseinander (Brush spaeter bzw. frueher), nur das Netz (man saehe durch die Brushes), nur Brushes (eine Flaeche,
    // die das Modell nicht hat)
    std::size_t bildStrahlen = 0, bildBeide = 0, bildSpaeter = 0, bildFrueher = 0, bildNurNetz = 0, bildNurPinsel = 0;
    double bildGroesste = 0;
    P bildWo{}, bildRichtung{};
    double bildSpaeterMax = 0, bildFrueherMax = 0;
    std::size_t bildFrueherHinter = 0, bildNurPinselHinter = 0;   // die gezeichnete Seite liegt hinter einer festen Flaeche (caulk davor)
    std::array<P, 8> bildBeispiel{};   // je Art Punkt und Richtung: spaeter, frueher, nur Netz, nur Brushes
    std::array<std::size_t, 4> bildDreieck{};   // je Art das getroffene Dreieck des Netzes
};

// Punkt q im konvexen Vieleck w (Normale n)?
bool imVieleck(const std::vector<P>& w, P n, P q) {
    for (std::size_t i = 0; i < w.size(); ++i) {
        if (dot(cross(w[(i + 1) % w.size()] - w[i], q - w[i]), n) < -1e-6) { return false; }
    }
    return w.size() >= 3;
}

// st affin aus drei Punkten mit st (auf derselben Ebene) an q
std::array<double, 2> stAus(const std::array<P, 3>& p, const std::array<std::array<double, 2>, 3>& st, P q) {
    const P e0 = p[1] - p[0], e1 = p[2] - p[0], e2 = q - p[0];
    const double d00 = dot(e0, e0), d01 = dot(e0, e1), d11 = dot(e1, e1), d20 = dot(e2, e0), d21 = dot(e2, e1);
    const double den = d00 * d11 - d01 * d01;
    if (std::fabs(den) < 1e-18) { return st[0]; }
    const double v = (d11 * d20 - d01 * d21) / den, w = (d00 * d21 - d01 * d20) / den, u = 1 - v - w;
    return {u * st[0][0] + v * st[1][0] + w * st[2][0], u * st[0][1] + v * st[1][1] + w * st[2][1]};
}

using NetzUv = std::vector<std::array<std::array<double, 2>, 3>>;

Ergebnis auswerten(const std::vector<std::array<P, 3>>& netz, const std::vector<ImportPinsel>& pinsel, int raster, const NetzUv* uv = nullptr) {
    Ergebnis e;
    std::vector<Koerper> k;
    k.reserve(pinsel.size());
    P mn{1e30, 1e30, 1e30}, mx{-1e30, -1e30, -1e30};
    const auto dazu = [&](P q) {
        mn = {std::min(mn.x, q.x), std::min(mn.y, q.y), std::min(mn.z, q.z)};
        mx = {std::max(mx.x, q.x), std::max(mx.y, q.y), std::max(mx.z, q.z)};
    };
    for (const ImportPinsel& b : pinsel) {
        k.push_back(koerperAus(b));
        e.seiten += b.seiten.size();
        if (k.back().offen) {   // nicht in den Kasten, nicht in die Strahlen
            ++e.offen;
            k.back().fl.clear();
            k.back().mn = {1e30, 1e30, 1e30};
            k.back().mx = {-1e30, -1e30, -1e30};
            continue;
        }
        if (k.back().breite < 1.0) { ++e.duenn; }
        if (k.back().volumen < 1.0) { ++e.winzig; }
        if (k.back().mn.x < 1e29) {
            dazu(k.back().mn);
            dazu(k.back().mx);
        }
    }
    for (const auto& d : netz) {
        for (const P& q : d) { dazu(q); }
    }
    e.pinsel = pinsel.size();
    e.dreiecke = netz.size();
    if (mn.x > mx.x) { return e; }
    // doppelte Dreiecke (dieselben drei Lagen, egal welcher Umlauf)
    {
        std::map<std::array<long long, 9>, int> gesehen;
        for (const auto& d : netz) {
            std::array<std::array<long long, 3>, 3> s{};
            for (std::size_t i = 0; i < 3; ++i) { s[i] = {std::llround(d[i].x * 100), std::llround(d[i].y * 100), std::llround(d[i].z * 100)}; }
            std::sort(s.begin(), s.end());
            std::array<long long, 9> key{};
            for (std::size_t i = 0; i < 9; ++i) { key[i] = s[i / 3][i % 3]; }
            if (++gesehen[key] == 2) { ++e.doppelt; }
        }
    }
    // Loch und vergraben: je Dreieck vier Proben knapp hinter bzw. vor der Flaeche (3D-Raster der Brushes)
    const P ausd = mx - mn;
    const double zelle = std::max({ausd.x, ausd.y, ausd.z, 1.0}) / 64.0;
    const int gx = static_cast<int>(ausd.x / zelle) + 1, gy = static_cast<int>(ausd.y / zelle) + 1, gz = static_cast<int>(ausd.z / zelle) + 1;
    std::vector<std::vector<std::uint32_t>> raum(static_cast<std::size_t>(gx) * static_cast<std::size_t>(gy) * static_cast<std::size_t>(gz));
    const auto zi = [&](double v, double lo, int g) { return std::clamp(static_cast<int>((v - lo) / zelle), 0, g - 1); };
    for (std::size_t i = 0; i < k.size(); ++i) {
        if (k[i].mn.x > 1e29) { continue; }
        // ein wenig weiter als der Kasten: ein Punkt auf der Seite eines Brushs, genau auf einer Grenze des Rasters, findet ihn auch
        for (int x = zi(k[i].mn.x - 0.2, mn.x, gx); x <= zi(k[i].mx.x + 0.2, mn.x, gx); ++x) {
            for (int y = zi(k[i].mn.y - 0.2, mn.y, gy); y <= zi(k[i].mx.y + 0.2, mn.y, gy); ++y) {
                for (int z = zi(k[i].mn.z - 0.2, mn.z, gz); z <= zi(k[i].mx.z + 0.2, mn.z, gz); ++z) {
                    raum[(static_cast<std::size_t>(z) * static_cast<std::size_t>(gy) + static_cast<std::size_t>(y)) * static_cast<std::size_t>(gx) + static_cast<std::size_t>(x)].push_back(static_cast<std::uint32_t>(i));
                }
            }
        }
    }
    const auto fest = [&](P q) {
        const std::size_t c = (static_cast<std::size_t>(zi(q.z, mn.z, gz)) * static_cast<std::size_t>(gy) + static_cast<std::size_t>(zi(q.y, mn.y, gy))) * static_cast<std::size_t>(gx) +
                              static_cast<std::size_t>(zi(q.x, mn.x, gx));
        for (const std::uint32_t i : raum[c]) {
            if (drin(k[i], q)) { return true; }
        }
        return false;
    };
    // die Seite eines Brushs, die q auf der Flaeche (Normale n) zeigt: Shader und st
    const auto seiteAn = [&](P q, P n, const ImportSeite** seite, std::array<P, 3>& pp) {
        const std::size_t c = (static_cast<std::size_t>(zi(q.z, mn.z, gz)) * static_cast<std::size_t>(gy) + static_cast<std::size_t>(zi(q.y, mn.y, gy))) * static_cast<std::size_t>(gx) +
                              static_cast<std::size_t>(zi(q.x, mn.x, gx));
        for (const std::uint32_t i : raum[c]) {
            for (std::size_t j = 0; j < k[i].n.size(); ++j) {
                if (dot(k[i].n[j], n) < 0.99 || std::fabs(dot(k[i].n[j], q) - k[i].d[j]) > 0.05 || !imVieleck(k[i].fl[j], k[i].n[j], q)) { continue; }
                *seite = &k[i].quelle->seiten[j];
                for (std::size_t m = 0; m < 3; ++m) { pp[m] = vonI((*seite)->p[m]); }
                return true;
            }
        }
        return false;
    };
    for (std::size_t di = 0; di < netz.size(); ++di) {
        const auto& d = netz[di];
        const P nn = cross(d[1] - d[0], d[2] - d[0]);
        const double a = 0.5 * len(nn);
        if (a < 1e-9) { continue; }
        const P n = norm(nn);
        e.flaeche += a;
        const double w[4][3] = {{1.0 / 3, 1.0 / 3, 1.0 / 3}, {4.0 / 6, 1.0 / 6, 1.0 / 6}, {1.0 / 6, 4.0 / 6, 1.0 / 6}, {1.0 / 6, 1.0 / 6, 4.0 / 6}};
        for (const auto& b : w) {
            const P q = d[0] * b[0] + d[1] * b[1] + d[2] * b[2];
            const bool vorn = fest(q + n * 0.1), hinten = fest(q - n * 0.1);
            if (vorn) {
                e.vergraben += a / 4;
            } else if (!hinten) {
                e.loch += a / 4;
            } else {
                const ImportSeite* seite = nullptr;
                std::array<P, 3> pp{};
                if (!seiteAn(q, n, &seite, pp)) {
                    e.ohneSeite += a / 4;
                    static int gezeigt = 0;   // die ersten Stellen nennen (O2_ZEIGEN gesetzt)
                    if (std::getenv("O2_ZEIGEN") != nullptr && gezeigt++ < 3) {
                        std::printf("  ohne Seite bei %.2f %.2f %.2f, Normale %.2f %.2f %.2f\n", q.x, q.y, q.z, n.x, n.y, n.z);
                        for (const Koerper& kk : k) {
                            if (!drin(kk, q - n * 0.1)) { continue; }
                            for (std::size_t j = 0; j < kk.n.size(); ++j) {
                                std::printf("    Ebene %.3f %.3f %.3f | %.3f, Ecken %zu, Abstand %.4f, drin %d\n", kk.n[j].x, kk.n[j].y, kk.n[j].z, kk.d[j], kk.fl[j].size(),
                                            dot(kk.n[j], q) - kk.d[j], imVieleck(kk.fl[j], kk.n[j], q) ? 1 : 0);
                            }
                        }
                    }
                } else if (seite->shader.find("caulk") != std::string::npos) {
                    e.caulk += a / 4;
                } else if (uv != nullptr && seite->uvGesetzt && (*uv)[di][0][0] < 1e29) {
                    const auto& u = (*uv)[di];
                    const std::array<double, 2> soll = stAus(d, u, q);
                    const std::array<std::array<double, 2>, 3> stSeite = {std::array<double, 2>{seite->st[0].x, seite->st[0].y}, std::array<double, 2>{seite->st[1].x, seite->st[1].y},
                                                                          std::array<double, 2>{seite->st[2].x, seite->st[2].y}};
                    const std::array<double, 2> ist = stAus(pp, stSeite, q);
                    const double ds = ist[0] - soll[0] - std::round(ist[0] - soll[0]), dt = ist[1] - soll[1] - std::round(ist[1] - soll[1]);
                    if (std::max(std::fabs(ds), std::fabs(dt)) > 0.01) { e.stFalsch += a / 4; }
                }
            }
        }
    }
    // Strahlen von aussen: je Richtung ein Raster, Brushes und Dreiecke in 2D-Faecher
    const P mitte = (mn + mx) * 0.5;
    const double rad = std::max(0.5 * len(ausd), 1.0);
    const double schritt = 2 * rad / raster;
    const int fach = 8;   // Strahlen je Fach und Achse
    const int nf = (raster + fach - 1) / fach;
    std::vector<char> pinselGesehen(k.size(), 0), netzGesehen(netz.size(), 0);
    e.netzVorn.assign(netz.size(), 0);
    for (const P& r : richtungen()) {
        const P hilf = std::fabs(r.z) < 0.9 ? P{0, 0, 1} : P{1, 0, 0};
        const P u = norm(cross(r, hilf)), v = norm(cross(r, u));
        std::vector<std::vector<std::uint32_t>> fk(static_cast<std::size_t>(nf * nf)), fd(static_cast<std::size_t>(nf * nf));
        const auto einordnen = [&](std::vector<std::vector<std::uint32_t>>& f, std::uint32_t id, const std::vector<P>& pkt) {
            double u0 = 1e30, u1 = -1e30, v0 = 1e30, v1 = -1e30;
            for (const P& q : pkt) {
                const double a = dot(q - mitte, u) + rad, b = dot(q - mitte, v) + rad;
                u0 = std::min(u0, a);
                u1 = std::max(u1, a);
                v0 = std::min(v0, b);
                v1 = std::max(v1, b);
            }
            const auto fi = [&](double x) { return std::clamp(static_cast<int>(x / (schritt * fach)), 0, nf - 1); };
            for (int y = fi(v0); y <= fi(v1); ++y) {
                for (int x = fi(u0); x <= fi(u1); ++x) { f[static_cast<std::size_t>(y * nf + x)].push_back(id); }
            }
        };
        for (std::size_t i = 0; i < k.size(); ++i) {
            std::vector<P> pkt;
            for (const auto& f : k[i].fl) { pkt.insert(pkt.end(), f.begin(), f.end()); }
            if (!pkt.empty()) { einordnen(fk, static_cast<std::uint32_t>(i), pkt); }
        }
        for (std::size_t i = 0; i < netz.size(); ++i) { einordnen(fd, static_cast<std::uint32_t>(i), {netz[i][0], netz[i][1], netz[i][2]}); }
        for (int y = 0; y < raster; ++y) {
            for (int x = 0; x < raster; ++x) {
                const double a = (x + 0.5) * schritt, b = (y + 0.5) * schritt;
                const P o = mitte - r * (2 * rad) + u * (a - rad) + v * (b - rad);
                const std::size_t f = static_cast<std::size_t>((y / fach) * nf + x / fach);
                double tk = 1e30, tn = 1e30;
                std::uint32_t bk = 0, bn = 0;
                for (const std::uint32_t i : fk[f]) {
                    const double t = strahlKoerper(k[i], o, r);
                    if (t < tk) {
                        tk = t;
                        bk = i;
                    }
                }
                for (const std::uint32_t i : fd[f]) {
                    const double t = strahlDreieck(netz[i], o, r);
                    if (t < tn) {
                        tn = t;
                        bn = i;
                    }
                }
                if (tk < 1e29) { pinselGesehen[bk] = 1; }
                {
                    double tnv = 1e30, tbv = 1e30;
                    std::size_t bnv = 0;
                    for (const std::uint32_t i : fd[f]) {
                        if (dot(cross(netz[i][1] - netz[i][0], netz[i][2] - netz[i][0]), r) >= 0) { continue; }
                        const double tt = strahlDreieck(netz[i], o, r);
                        if (tt < tnv) {
                            tnv = tt;
                            bnv = i;
                        }
                    }
                    for (const std::uint32_t i : fk[f]) {
                        const Koerper& kk = k[i];
                        for (std::size_t sx = 0; sx < kk.fl.size(); ++sx) {
                            const double nen = dot(kk.n[sx], r);
                            if (nen >= -1e-9 || kk.fl[sx].size() < 3) { continue; }
                            const std::string& sh = kk.quelle->seiten[sx].shader;
                            if (sh.find("caulk") != std::string::npos || sh.find("system/clip") != std::string::npos) { continue; }
                            const double t = (kk.d[sx] - dot(kk.n[sx], o)) / nen;
                            if (t <= 0 || t >= tbv) { continue; }
                            if (imVieleck(kk.fl[sx], kk.n[sx], o + r * t)) { tbv = t; }
                        }
                    }
                    if (tnv < 1e29 || tbv < 1e29) { ++e.bildStrahlen; }
                    if (tnv < 1e29 && tbv < 1e29) {
                        ++e.bildBeide;
                        if (tbv > tnv + 0.5) {
                            ++e.bildSpaeter;
                            if (tbv - tnv > e.bildSpaeterMax) {
                                e.bildSpaeterMax = tbv - tnv;
                                e.bildBeispiel[0] = o + r * tnv;
                                e.bildDreieck[0] = bnv;
                                e.bildBeispiel[1] = r;
                            }
                        }
                        if (tbv < tnv - 0.5 && tk < tbv - 0.01) { ++e.bildFrueherHinter; }
                        if (tbv < tnv - 0.5 && tk >= tbv - 0.01) {
                            ++e.bildFrueher;
                            if (tnv - tbv > e.bildFrueherMax) {
                                e.bildFrueherMax = tnv - tbv;
                                e.bildBeispiel[2] = o + r * tbv;
                                e.bildBeispiel[3] = r;
                            }
                        }
                        if (std::fabs(tbv - tnv) > e.bildGroesste) {
                            e.bildGroesste = std::fabs(tbv - tnv);
                            e.bildWo = o + r * tnv;
                            e.bildRichtung = r;
                        }
                    } else if (tnv < 1e29) {
                        if (e.bildNurNetz++ == 0) {
                            e.bildBeispiel[4] = o + r * tnv;
                            e.bildDreieck[2] = bnv;
                            e.bildBeispiel[5] = r;
                        }
                    } else if (tbv < 1e29 && tk < tbv - 0.01) {
                        ++e.bildNurPinselHinter;
                    } else if (tbv < 1e29) {
                        if (e.bildNurPinsel++ == 0) {
                            e.bildBeispiel[6] = o + r * tbv;
                            e.bildBeispiel[7] = r;
                        }
                    }
                }
                // Loch und heraus nur, wo der Strahl die Vorderseite des Netzes trifft (ein offenes Modell sieht man von hinten hinein)
                const bool vorderseite = tn < 1e29 && dot(cross(netz[bn][1] - netz[bn][0], netz[bn][2] - netz[bn][0]), r) < 0;
                if (tn < 1e29 && !vorderseite) {
                    netzGesehen[bn] = 1;
                    ++e.strahlRueck;
                } else if (tn < 1e29) {
                    netzGesehen[bn] = 1;
                    e.netzVorn[bn] = 1;
                    ++e.strahlNetz;
                    if (tk > tn + 0.5) {
                        ++e.strahlLoch;
                    } else if (tk < tn - 0.5) {
                        ++e.strahlAussen;
                    }
                } else if (tk < 1e29) {
                    ++e.strahlDaneben;
                }
            }
        }
    }
    for (std::size_t i = 0; i < k.size(); ++i) { e.innen += pinselGesehen[i] == 0 && !k[i].offen ? 1 : 0; }
    for (std::size_t i = 0; i < netz.size(); ++i) {
        if (netzGesehen[i] == 0) { e.netzInnen += 0.5 * len(cross(netz[i][1] - netz[i][0], netz[i][2] - netz[i][0])); }
    }
    return e;
}

// Ein Quader als Brush (caulk, strukturell)
ImportPinsel quader(P a, P b) {
    ImportPinsel q;
    const auto seite = [&](P p0, P p1, P p2) {
        ImportSeite s;
        s.p = {ImportPunkt{p0.x, p0.y, p0.z}, ImportPunkt{p1.x, p1.y, p1.z}, ImportPunkt{p2.x, p2.y, p2.z}};
        s.shader = "textures/system/caulk";
        q.seiten.push_back(s);
    };
    seite({b.x, a.y, a.z}, {b.x, a.y, b.z}, {b.x, b.y, a.z});
    seite({a.x, a.y, a.z}, {a.x, b.y, a.z}, {a.x, a.y, b.z});
    seite({a.x, b.y, a.z}, {b.x, b.y, a.z}, {a.x, b.y, b.z});
    seite({a.x, a.y, a.z}, {a.x, a.y, b.z}, {b.x, a.y, a.z});
    seite({a.x, a.y, b.z}, {a.x, b.y, b.z}, {b.x, a.y, b.z});
    seite({a.x, a.y, a.z}, {b.x, a.y, a.z}, {a.x, b.y, a.z});
    return q;
}

// Die Spielkollision der Karte von aussen: Spuren von einer Kugel um das Netz zu Zielen in seinem Kasten und darueber hinaus, als
// Punkt und als Figur (-15 -15 -24 .. 15 15 40); je Spur die Entfernung bis zum ersten Treffer
// netzLoch/netzFrueh: Punktspuren, die das Netz auf einer Vorderseite treffen, die Kollision aber mehr als 1 spaeter bzw. frueher
std::vector<float> kollisionsProbe(const Karte& k, P mn, P mx, int zahl, const std::vector<std::array<P, 3>>& netz, std::size_t& netzSpuren,
                                   std::size_t& netzLoch, std::size_t& netzFrueh) {
    netzSpuren = netzLoch = netzFrueh = 0;
    bhed::KollisionsKarte koll;
    (void)kollisionAusKarte(k, [](const std::string&) { return std::vector<std::string>{}; }, true, koll);
    std::vector<float> r;
    std::mt19937 zufall(4711);
    std::uniform_real_distribution<double> g(0.0, 1.0);
    const P mitte = (mn + mx) * 0.5;
    const double rad = 0.5 * len(mx - mn) + 80.0;
    for (int i = 0; i < zahl; ++i) {
        const double z = 2 * g(zufall) - 1, phi = 2 * 3.14159265358979323846 * g(zufall), q = std::sqrt(std::max(0.0, 1 - z * z));
        const P a = mitte + P{q * std::cos(phi), q * std::sin(phi), z} * rad;
        const P b{mn.x + (mx.x - mn.x) * g(zufall), mn.y + (mx.y - mn.y) * g(zufall), mn.z + (mx.z - mn.z) * g(zufall)};
        const P e = a + (b - a) * 2.0;
        const float start[3] = {static_cast<float>(a.x), static_cast<float>(a.y), static_cast<float>(a.z)};
        const float ende[3] = {static_cast<float>(e.x), static_cast<float>(e.y), static_cast<float>(e.z)};
        const float pmi[3] = {0, 0, 0}, fmi[3] = {-15, -15, -24}, fma[3] = {15, 15, 40};
        const bhed::KollisionsSpur sp = kollisionsSpur(koll, start, pmi, pmi, ende, bhed::kNavMaskPlayerSolid);
        const bhed::KollisionsSpur sf = kollisionsSpur(koll, start, fmi, fma, ende, bhed::kNavMaskPlayerSolid);
        r.push_back(sp.fraction * static_cast<float>(len(e - a)));
        r.push_back(sf.fraction * static_cast<float>(len(e - a)));
        // der erste Treffer auf dem Netz (die Punktspur gegen das Netz)
        const P dir = norm(e - a);
        double tn = 1e30;
        std::size_t bn = 0;
        for (std::size_t j = 0; j < netz.size(); ++j) {
            const double t = strahlDreieck(netz[j], a, dir);
            if (t < tn) {
                tn = t;
                bn = j;
            }
        }
        if (tn > len(e - a) || dot(cross(netz[bn][1] - netz[bn][0], netz[bn][2] - netz[bn][0]), dir) >= 0) { continue; }
        ++netzSpuren;
        const double tk = static_cast<double>(sp.fraction) * len(e - a);
        if (tk > tn + 1.0) { ++netzLoch; }
        if (tk < tn - 1.0) { ++netzFrueh; }
    }
    return r;
}

// OBJBRUSH3 T2b: der naechste Punkt eines Dreiecks (Ericson 5.1.5) und ein Raster von Dreiecken fuer Abstandsfragen
P naechsterPunkt(P p, P a, P b, P c) {
    const P ab = b - a, ac = c - a, ap = p - a;
    const double d1 = dot(ab, ap), d2 = dot(ac, ap);
    if (d1 <= 0 && d2 <= 0) { return a; }
    const P bp = p - b;
    const double d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0 && d4 <= d3) { return b; }
    const double vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) { return a + ab * (d1 / (d1 - d3)); }
    const P cp = p - c;
    const double d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0 && d5 <= d6) { return c; }
    const double vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) { return a + ac * (d2 / (d2 - d6)); }
    const double va = d3 * d6 - d5 * d4;
    if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) { return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6))); }
    const double den = 1.0 / (va + vb + vc);
    return a + ab * (vb * den) + ac * (vc * den);
}
struct Raster {
    std::vector<std::array<P, 3>> tri;
    P mn{};
    double zelle = 8;
    int nx = 1, ny = 1, nz = 1;
    std::vector<std::vector<std::uint32_t>> zellen;
    void bauen(std::vector<std::array<P, 3>> t) {
        tri = std::move(t);
        P mx{-1e300, -1e300, -1e300};
        mn = {1e300, 1e300, 1e300};
        for (const auto& d : tri) {
            for (const P& q : d) {
                mn = {std::min(mn.x, q.x), std::min(mn.y, q.y), std::min(mn.z, q.z)};
                mx = {std::max(mx.x, q.x), std::max(mx.y, q.y), std::max(mx.z, q.z)};
            }
        }
        if (tri.empty()) { return; }
        zelle = std::max(4.0, std::max({mx.x - mn.x, mx.y - mn.y, mx.z - mn.z}) / 96.0);
        nx = static_cast<int>((mx.x - mn.x) / zelle) + 1;
        ny = static_cast<int>((mx.y - mn.y) / zelle) + 1;
        nz = static_cast<int>((mx.z - mn.z) / zelle) + 1;
        zellen.assign(static_cast<std::size_t>(nx) * static_cast<std::size_t>(ny) * static_cast<std::size_t>(nz), {});
        for (std::size_t i = 0; i < tri.size(); ++i) {
            P a{1e300, 1e300, 1e300}, b{-1e300, -1e300, -1e300};
            for (const P& q : tri[i]) {
                a = {std::min(a.x, q.x), std::min(a.y, q.y), std::min(a.z, q.z)};
                b = {std::max(b.x, q.x), std::max(b.y, q.y), std::max(b.z, q.z)};
            }
            besuchen(a, b, [&](std::size_t k) { zellen[k].push_back(static_cast<std::uint32_t>(i)); });
        }
    }
    template <class F>
    void besuchen(P a, P b, F f) const {
        const auto ix = [&](double v, double m, int n) { return std::clamp(static_cast<int>(std::floor((v - m) / zelle)), 0, n - 1); };
        const int x0 = ix(a.x, mn.x, nx), x1 = ix(b.x, mn.x, nx), y0 = ix(a.y, mn.y, ny), y1 = ix(b.y, mn.y, ny), z0 = ix(a.z, mn.z, nz), z1 = ix(b.z, mn.z, nz);
        for (int z = z0; z <= z1; ++z) {
            for (int y = y0; y <= y1; ++y) {
                for (int x = x0; x <= x1; ++x) { f((static_cast<std::size_t>(z) * static_cast<std::size_t>(ny) + static_cast<std::size_t>(y)) * static_cast<std::size_t>(nx) + static_cast<std::size_t>(x)); }
            }
        }
    }
    // kleinster Abstand von p zu einem Dreieck; sucht mit wachsendem Radius bis r
    double abstand(P p, double r) const {
        if (tri.empty()) { return r; }
        for (double such = zelle; ; such *= 2) {
            double best = 1e300;
            besuchen(p - P{such, such, such}, p + P{such, such, such}, [&](std::size_t k) {
                for (const std::uint32_t i : zellen[k]) { best = std::min(best, len(naechsterPunkt(p, tri[i][0], tri[i][1], tri[i][2]) - p)); }
            });
            if (best <= such || such >= r) { return std::min(best, r); }
        }
    }
};
struct Abweichung {
    double seiteMax = 0, seiteMittel = 0, netzMax = 0, netzMittel = 0;
    std::size_t seiteProben = 0, netzProben = 0, netzFern = 0;
    std::size_t seiteVerdeckt = 0;   // OBJBRUSH4: Proben im Inneren eines anderen Brushs
    double flaecheSichtbar = 0, flaecheVerdeckt = 0;   // OBJBRUSH4: gezeichnete Seiten, sichtbar bzw. Seite an Seite mit einem anderen Brush
    double seiteMaxBreit = 0;   // OBJBRUSH4: Seiten -> Netz ohne sichtbare Stuecke schmaler als 0,05
    std::size_t seiteUeber = 0;   // OBJBRUSH4: Proben sichtbarer Seiten weiter als 0,1 vom Netz
    double netzVornMax = 0;   // OBJBRUSH4: Netz -> Seiten nur ueber von aussen von vorn gesehene Dreiecke
    P netzVornWo{};
    std::size_t netzVornProben = 0, netzVornUeber = 0;
    // OBJBRUSH4: je sichtbarer Seite die groesste Abweichung und wo (--wo)
    struct Stelle {
        std::size_t brush = 0, seite = 0;
        double ab = 0;
        P q{};
        std::string stuecke;     // die sichtbaren Stuecke der Seite
    };
    std::vector<Stelle> stellen;
};
// Proben auf einem Dreieck im Abstand h (hoechstens 160 je Kante)
template <class F>
void probenAuf(P a, P b, P c, double h, F f) {
    const double kante = std::max({len(b - a), len(c - b), len(a - c)});
    const int n = std::clamp(static_cast<int>(std::ceil(kante / h)), 1, 160);
    for (int i = 0; i <= n; ++i) {
        for (int j = 0; i + j <= n; ++j) {
            const double wb = static_cast<double>(i) / n, wc = static_cast<double>(j) / n;
            f(a * (1 - wb - wc) + b * wb + c * wc);
        }
    }
}
Abweichung abweichung(const std::vector<std::array<P, 3>>& netz, const std::vector<ImportPinsel>& pinsel, double h, const std::vector<char>* vorn = nullptr) {
    Abweichung r;
    std::vector<Koerper> k;
    for (const ImportPinsel& b : pinsel) { k.push_back(koerperAus(b)); }
    // OBJBRUSH4: der sichtbare Teil jeder gezeichneten Seite - ohne die Stuecke, an denen eine Seite eines anderen Brushs anliegt (gleiche
    // Ebene bis 0,01, entgegen gerichtet: Seite an Seite, von aussen nicht zu sehen). Genau als Vielecke (konvexe Differenz), nicht als Probe
    // knapp davor - die Zellen stossen oft unter flachem Winkel aneinander, eine Probe 0,05 davor lag dann neben dem Nachbarn.
    const auto flaecheVon = [](const std::vector<P>& w) {
        P s{};
        for (std::size_t j = 1; j + 1 < w.size(); ++j) { s = s + cross(w[j] - w[0], w[j + 1] - w[0]); }
        return 0.5 * len(s);
    };
    std::vector<std::vector<std::vector<std::vector<P>>>> stuecke(k.size());   // je Brush, je Seite die sichtbaren Stuecke
    for (std::size_t i = 0; i < k.size(); ++i) {
        stuecke[i].resize(k[i].fl.size());
        for (std::size_t s = 0; s < k[i].fl.size(); ++s) {
            const std::string& sh = pinsel[i].seiten[s].shader;
            if (k[i].fl[s].size() < 3 || sh.find("caulk") != std::string::npos || sh.find("system/clip") != std::string::npos) { continue; }
            const P n = k[i].n[s];
            std::vector<std::vector<P>> teile = {k[i].fl[s]};
            const double vorher = flaecheVon(k[i].fl[s]);
            for (std::size_t j = 0; j < k.size() && !teile.empty(); ++j) {
                if (j == i || k[j].mn.x > k[i].mx.x + 0.02 || k[j].mn.y > k[i].mx.y + 0.02 || k[j].mn.z > k[i].mx.z + 0.02 || k[j].mx.x < k[i].mn.x - 0.02 ||
                    k[j].mx.y < k[i].mn.y - 0.02 || k[j].mx.z < k[i].mn.z - 0.02) {
                    continue;
                }
                for (std::size_t e = 0; e < k[j].fl.size(); ++e) {
                    if (k[j].fl[e].size() < 3 || dot(k[j].n[e], n) > -0.99999 || std::fabs(k[j].d[e] + k[i].d[s]) > 0.01) { continue; }
                    const std::vector<P>& g = k[j].fl[e];
                    P c{};
                    for (const P& q : g) { c = c + q; }
                    c = c * (1.0 / static_cast<double>(g.size()));
                    std::vector<std::vector<P>> neu;
                    for (const std::vector<P>& t : teile) {
                        std::vector<P> rest = t;   // das Stueck innerhalb der bisherigen Kanten von g
                        for (std::size_t m = 0; m < g.size() && rest.size() >= 3; ++m) {
                            const P a = g[m], b = g[(m + 1) % g.size()];
                            P kn = norm(cross(b - a, n));
                            if (dot(kn, c - a) > 0) { kn = kn * -1.0; }   // nach aussen
                            const std::vector<P> aussen = klippen(rest, kn * -1.0, -dot(kn, a));
                            if (aussen.size() >= 3 && flaecheVon(aussen) > 1e-6) { neu.push_back(aussen); }
                            rest = klippen(rest, kn, dot(kn, a));
                        }
                    }
                    teile = std::move(neu);
                }
            }
            double nachher = 0;
            for (const std::vector<P>& t : teile) { nachher += flaecheVon(t); }
            r.flaecheVerdeckt += vorher - nachher;
            r.flaecheSichtbar += nachher;
            stuecke[i][s] = std::move(teile);
        }
    }
    std::vector<std::array<P, 3>> seiten;   // die sichtbaren Stuecke als Faecher
    for (std::size_t i = 0; i < k.size(); ++i) {
        for (std::size_t s = 0; s < stuecke[i].size(); ++s) {
            for (const std::vector<P>& w : stuecke[i][s]) {
                for (std::size_t j = 1; j + 1 < w.size(); ++j) { seiten.push_back({w[0], w[j], w[j + 1]}); }
            }
        }
    }
    Raster rn, rs;
    rn.bauen(netz);
    rs.bauen(seiten);
    const auto inAnderem = [&](P q, std::size_t ausser) {
        for (std::size_t i = 0; i < k.size(); ++i) {
            if (i == ausser || q.x < k[i].mn.x || q.y < k[i].mn.y || q.z < k[i].mn.z || q.x > k[i].mx.x || q.y > k[i].mx.y || q.z > k[i].mx.z) { continue; }
            bool drin = true;
            for (std::size_t e = 0; e < k[i].n.size() && drin; ++e) { drin = dot(k[i].n[e], q) - k[i].d[e] < -0.01; }
            if (drin) { return true; }
        }
        return false;
    };
    double summe = 0;
    for (std::size_t i = 0; i < k.size(); ++i) {
        for (std::size_t s = 0; s < stuecke[i].size(); ++s) {
            Abweichung::Stelle st{i, s, -1, {}, {}};
            for (const std::vector<P>& w : stuecke[i][s]) {
              // die Breite des Stuecks: ueber alle Kanten die kleinste groesste Entfernung einer Ecke von der Kante
              double breite = 1e30;
              for (std::size_t m = 0; m < w.size(); ++m) {
                  const P a0 = w[m], a1 = w[(m + 1) % w.size()];
                  const double l = len(a1 - a0);
                  if (l < 1e-9) { continue; }
                  double weit = 0;
                  for (const P& q : w) { weit = std::max(weit, len(cross(a1 - a0, q - a0)) / l); }
                  breite = std::min(breite, weit);
              }
              const bool splitter = breite < 0.05;
              for (std::size_t j = 1; j + 1 < w.size(); ++j) {
                probenAuf(w[0], w[j], w[j + 1], h, [&](P q) {
                    if (inAnderem(q, i)) {
                        ++r.seiteVerdeckt;
                        return;
                    }
                    const double a = rn.abstand(q, 1e6);
                    r.seiteMax = std::max(r.seiteMax, a);
                    if (!splitter) { r.seiteMaxBreit = std::max(r.seiteMaxBreit, a); }
                    r.seiteUeber += a > 0.1 ? 1 : 0;
                    summe += a;
                    ++r.seiteProben;
                    if (a > st.ab) {
                        st.ab = a;
                        st.q = q;
                    }
                });
              }
            }
            if (st.ab > 0.05) {
                for (const std::vector<P>& w : stuecke[i][s]) {
                    char t[96];
                    std::snprintf(t, sizeof(t), " [Flaeche %.4f:", flaecheVon(w));
                    st.stuecke += t;
                    for (const P& q : w) {
                        std::snprintf(t, sizeof(t), " (%.3f %.3f %.3f %.2f)", q.x, q.y, q.z, rn.abstand(q, 1e6));
                        st.stuecke += t;
                    }
                    st.stuecke += "]";
                }
                r.stellen.push_back(st);
            }
        }
    }
    std::sort(r.stellen.begin(), r.stellen.end(), [](const Abweichung::Stelle& x, const Abweichung::Stelle& y) { return x.ab > y.ab; });
    r.seiteMittel = r.seiteProben > 0 ? summe / static_cast<double>(r.seiteProben) : 0.0;
    summe = 0;
    for (const auto& d : netz) {
        probenAuf(d[0], d[1], d[2], h, [&](P q) {
            const double a = rs.abstand(q, 64.0);
            if (a >= 64.0) {
                ++r.netzFern;
                return;
            }
            r.netzMax = std::max(r.netzMax, a);
            summe += a;
            ++r.netzProben;
        });
    }
    r.netzMittel = r.netzProben > 0 ? summe / static_cast<double>(r.netzProben) : 0.0;
    // OBJBRUSH4: dasselbe nur ueber die Dreiecke, die man von aussen von vorn sieht (Innenflaechen und Rueckseiten zaehlen nicht)
    if (vorn != nullptr && vorn->size() == netz.size()) {
        for (std::size_t di = 0; di < netz.size(); ++di) {
            if ((*vorn)[di] == 0) { continue; }
            const auto& d = netz[di];
            probenAuf(d[0], d[1], d[2], h, [&](P q) {
                const double a = rs.abstand(q, 64.0);
                if (a > r.netzVornMax) {
                    r.netzVornMax = a;
                    r.netzVornWo = q;
                }
                if (a > 0.1) { ++r.netzVornUeber; }
                ++r.netzVornProben;
            });
        }
    }
    return r;
}

// OBJBRUSH5: kommt jeder Brush in der Karte an, und behaelt q3map2 seine Seiten? Je Brush wie importEinfuegen ein Pinsel (fehlt im Editor:
// weniger als 4 Seiten oder entartet; Seiten ohne Wicklung), dazu die genauen Seiten mit den Kanten unter 0,1 verschweisst wie q3map2
// (brush.cpp CreateBrushWindings :387 FixWindingAccu, DEGENERATE_EPSILON 0,1 :159) - unter 4 Seiten meldet q3map2 "ignoring malformed
// structural brush: sides < 4" (facebsp.cpp :364). Ebenenpunkte weiter als 65536 vom Ursprung: der Editor rechnet bis
// kMaxWeltKoordinate, q3map2 liest sie (float) ungenau.
struct Einfuegen {
    std::size_t erzeugt = 0, editor = 0, unter4 = 0, entartet = 0, leereSeiten = 0, mitLeeren = 0, q3unter4 = 0, q3weg = 0, fern = 0;
    std::size_t q3duenn = 0;   // strukturell und duenner als ON_EPSILON 0,1 (bricht den Baum von q3map2)
    std::vector<std::size_t> fehlt, q3fehlt;
};

std::size_t q3Verschweisst(std::vector<P> w) {   // FixWindingAccu: die Punkte, die bleiben
    while (w.size() > 1) {
        bool fertig = true;
        for (std::size_t j = 0, i = w.size() - 1; j < w.size(); i = j++) {
            if (len(w[i] - w[j]) < 0.1) {
                w[i] = (w[i] + w[j]) * 0.5;
                w.erase(w.begin() + static_cast<std::ptrdiff_t>(j));
                fertig = false;
                break;
            }
        }
        if (fertig) { break; }
    }
    return w.size();
}

Einfuegen einfuegenPruefen(const std::vector<ImportPinsel>& alle) {
    Einfuegen r;
    Karte k;
    (void)karteLesen("{\n\"classname\" \"worldspawn\"\n}\n", k);
    k.anmelden();
    for (std::size_t n = 0; n < alle.size(); ++n) {
        const ImportPinsel& ip = alle[n];
        ++r.erzeugt;
        auto p = std::make_shared<Pinsel>();
        for (const ImportSeite& s : ip.seiten) {
            for (const ImportPunkt& q : s.p) { r.fern += std::fabs(q.x) > 65536 || std::fabs(q.y) > 65536 || std::fabs(q.z) > 65536 ? 1 : 0; }
            (void)p->ebeneHinzufuegen(Vektor3d(s.p[0].x, s.p[0].y, s.p[0].z), Vektor3d(s.p[1].x, s.p[1].y, s.p[1].z), Vektor3d(s.p[2].x, s.p[2].y, s.p[2].z),
                                      s.shader, TexturProjektion(), k.kontext);
        }
        bool weg = false;
        if (p->anzahl() < 4) {
            ++r.unter4;
            weg = true;
        } else if (p->entartet(k.kontext)) {
            ++r.entartet;
            weg = true;
        } else {
            std::size_t leer = 0;
            for (const auto& f : p->flaechen()) { leer += f->traegtBei() ? 0 : 1; }
            r.leereSeiten += leer;
            r.mitLeeren += leer > 0 ? 1 : 0;
            ++r.editor;
        }
        if (weg) { r.fehlt.push_back(n); }
        const Koerper kp = koerperAus(ip);
        std::size_t q3 = 0;
        for (const auto& w : kp.fl) {
            const std::size_t bleibt = w.size() >= 3 ? q3Verschweisst(w) : 0;
            q3 += bleibt >= 3 ? 1 : 0;
            r.q3weg += w.size() >= 3 && bleibt < 3 ? 1 : 0;
        }
        r.q3duenn += !ip.detail && q3 >= 4 && kp.breite < 0.1 ? 1 : 0;
        if (q3 < 4 && !ip.detail) {   // q3map2 prueft nur strukturelle (facebsp.cpp :356)
            ++r.q3unter4;
            r.q3fehlt.push_back(n);
        }
    }
    return r;
}

// OBJBRUSH7: die Seiten eines Brushs, wie die .map sie schreibt - nur die mit Wicklung im Editor (kartenformat.cpp pinselSchreiben,
// BrushTokenExporter); fehlt dem Editor der Brush (unter 4 Seiten, entartet), bleibt die Liste leer.
ImportPinsel geschrieben(const ImportPinsel& ip, const Kontext& kx) {
    ImportPinsel r;
    r.detail = ip.detail;
    auto p = std::make_shared<Pinsel>();
    for (const ImportSeite& s : ip.seiten) {
        (void)p->ebeneHinzufuegen(Vektor3d(s.p[0].x, s.p[0].y, s.p[0].z), Vektor3d(s.p[1].x, s.p[1].y, s.p[1].z), Vektor3d(s.p[2].x, s.p[2].y, s.p[2].z),
                                  s.shader, TexturProjektion(), kx);
    }
    if (p->anzahl() < 4 || p->entartet(kx)) { return r; }
    for (const auto& f : p->flaechen()) {
        if (!f->traegtBei()) { continue; }
        ImportSeite s;
        for (std::size_t m = 0; m < 3; ++m) { s.p[m] = {f->ebenenPunkte()[m].x(), f->ebenenPunkte()[m].y(), f->ebenenPunkte()[m].z()}; }
        s.shader = f->shader();
        r.seiten.push_back(std::move(s));
    }
    return r;
}

// OBJBRUSH7: wie weit liegen die Ecken von b ausserhalb von a (groesste Ueberschreitung einer Ebene von a); offen: 1e30
double ragtUeber(const Koerper& b, const Koerper& a) {
    if (b.offen) { return 1e30; }
    double m = 0;
    for (const auto& w : b.fl) {
        for (const P& q : w) {
            for (std::size_t j = 0; j < a.n.size(); ++j) { m = std::max(m, dot(a.n[j], q) - a.d[j]); }
        }
    }
    return m;
}

// OBJBRUSH7: warum bekommt eine Seite im Editor keine Wicklung (dann fehlt sie in der .map), und braucht der Brush sie? Gruende wie
// Pinsel::wicklungenBauen/bRepBauen (NRC brush.h buildWindings/buildBRep): 0 Ebene ungueltig (plane3_valid), 1 eine andere Seite hat
// fast dieselbe Normale (plane_unique: plane3_inside, Normale bis 0,001 gleich - die mit dem groesseren Abstand faellt weg, auch als
// Schnittebene), 2 die Schnitte lassen weniger als drei Punkte (windingForClipPlane), 3 die Aufraeumschritte (Kanten unter 1/256,
// Flaechen mit zwei Punkten), 4 der ganze Pinsel ohne Wicklungen (weniger als 4 beitragende Seiten). Noetig: ohne genau diese Seite
// waere der Brush um mehr als 0,01 groesser.
struct EditorGrund {
    std::size_t pinsel = 0, mitLeeren = 0, leer = 0;
    std::array<std::size_t, 5> grund{}, noetig{};
    std::size_t groesser[4] = {0, 0, 0, 0};   // geschriebener Brush groesser als gerechnet: > 0,01, > 0,1, > 0,5, > 4
    double groesste = 0;
};

EditorGrund editorGrund(const std::vector<ImportPinsel>& alle, bool zeigen) {
    EditorGrund r;
    const Kontext kx;
    for (std::size_t n = 0; n < alle.size(); ++n) {
        const ImportPinsel& ip = alle[n];
        auto p = std::make_shared<Pinsel>();
        for (const ImportSeite& s : ip.seiten) {
            (void)p->ebeneHinzufuegen(Vektor3d(s.p[0].x, s.p[0].y, s.p[0].z), Vektor3d(s.p[1].x, s.p[1].y, s.p[1].z), Vektor3d(s.p[2].x, s.p[2].y, s.p[2].z),
                                      s.shader, TexturProjektion(), kx);
        }
        if (p->anzahl() < 4 || p->entartet(kx)) { continue; }
        ++r.pinsel;
        const auto& fl = p->flaechen();
        bool alleLeer = true;
        std::size_t leer = 0;
        for (const auto& f : fl) {
            alleLeer = alleLeer && !f->traegtBei();
            leer += f->traegtBei() ? 0 : 1;
        }
        if (leer == 0) { continue; }
        ++r.mitLeeren;
        r.leer += leer;
        const Koerper ko = koerperAus(ip);
        const double ragt = ragtUeber(koerperAus(geschrieben(ip, kx)), ko);
        const double schwellen[4] = {0.01, 0.1, 0.5, 4.0};
        for (int s = 0; s < 4; ++s) { r.groesser[s] += ragt > schwellen[s] ? 1 : 0; }
        r.groesste = std::max(r.groesste, ragt);
        for (std::size_t i = 0; i < fl.size(); ++i) {
            const Flaeche& f = *fl[i];
            if (f.traegtBei()) { continue; }
            int g = 3;
            if (alleLeer) {
                g = 4;
            } else if (!ebeneGueltig(f.ebene())) {
                g = 0;
            } else {
                bool einzig = true;
                for (std::size_t j = 0; j < fl.size(); ++j) {
                    if (j != i && !ebeneInnen(f.ebene(), fl[j]->ebene(), i < j)) { einzig = false; }
                }
                if (!einzig) {
                    g = 1;
                } else {
                    Wicklung w;
                    p->wicklungFuerEbene(w, f.ebene());
                    g = w.numpoints < 3 ? 2 : 3;
                }
            }
            ++r.grund[static_cast<std::size_t>(g)];
            // ohne genau diese Seite
            ImportPinsel ohne;
            for (std::size_t j = 0; j < fl.size(); ++j) {
                if (j == i) { continue; }
                ImportSeite s;
                for (std::size_t m = 0; m < 3; ++m) { s.p[m] = {fl[j]->ebenenPunkte()[m].x(), fl[j]->ebenenPunkte()[m].y(), fl[j]->ebenenPunkte()[m].z()}; }
                ohne.seiten.push_back(std::move(s));
            }
            const double ri = ragtUeber(koerperAus(ohne), ko);
            r.noetig[static_cast<std::size_t>(g)] += ri > 0.01 ? 1 : 0;
            if (zeigen && ri > 0.01) {
                std::printf("GRUND Brush %zu Seite %zu (%s): Grund %d, ohne sie %.4g groesser | Normale %.7f %.7f %.7f Abstand %.5f\n", n, i, f.shader().c_str(), g,
                            ri, f.ebene().normal().x(), f.ebene().normal().y(), f.ebene().normal().z(), f.ebene().dist());
            }
        }
        if (zeigen && ragt > 0.01) { std::printf("GRUND Brush %zu: geschrieben %.4g groesser als gerechnet\n", n, ragt); }
    }
    return r;
}

// OBJBRUSH7: die Brushes, wie q3map2 sie liest - eingefuegt wie Insert, die .map geschrieben (karteSchreiben) und wieder gelesen
// (karteLesen), je Pinsel die Seiten der Datei
std::vector<ImportPinsel> wiederGelesen(const std::vector<TeilErgebnis>& erg) {
    Karte kw;
    (void)karteLesen("{\n\"classname\" \"worldspawn\"\n}\n", kw);
    kw.anmelden();
    (void)importEinfuegen(kw, erg, "", {}, -1, nullptr);
    Karte k2;
    (void)karteLesen(karteSchreiben(kw), k2);
    std::vector<ImportPinsel> wl;
    if (const auto welt = k2.welt()) {
        for (const auto& kind : welt->kinder()) {
            if (kind->art() != Primitiv::Art::Pinsel) { continue; }
            const auto pinsel = std::static_pointer_cast<Pinsel>(kind);
            ImportPinsel ip;
            ip.detail = pinsel->istDetail();
            for (const auto& f : pinsel->flaechen()) {
                ImportSeite s;
                for (std::size_t m = 0; m < 3; ++m) { s.p[m] = {f->ebenenPunkte()[m].x(), f->ebenenPunkte()[m].y(), f->ebenenPunkte()[m].z()}; }
                s.shader = f->shader();
                ip.seiten.push_back(std::move(s));
            }
            wl.push_back(std::move(ip));
        }
    }
    return wl;
}

int messen(int argc, char** argv) {
    std::string datei = argv[2], basis, kollDatei, gegenDatei, mapDatei, rohDatei;
    bool wieder = false, grundAn = false, bild = false;   // OBJBRUSH7
    double skala = 1.0;
    double raumRand = 64.0;
    double naeherung = 0.0;
    bool abweichungAn = false;
    std::size_t wo = 0;   // OBJBRUSH4: die so vielen Seiten mit der groessten Abweichung nennen
    int raster = 400;
    bool jeTeil = false, alt = false, ohneDeckel = false;
    TeilArt wahl = TeilArt::Auto;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--basis" && i + 1 < argc) {
            basis = argv[++i];
        } else if (a == "--skala" && i + 1 < argc) {
            skala = std::atof(argv[++i]);
        } else if (a == "--raster" && i + 1 < argc) {
            raster = std::max(16, std::atoi(argv[++i]));
        } else if (a == "--art" && i + 1 < argc) {
            const std::string w = argv[++i];
            wahl = w == "pinsel" ? TeilArt::Pinsel : w == "clip" ? TeilArt::ModellClip : TeilArt::Auto;
        } else if (a == "--teile") {
            jeTeil = true;
        } else if (a == "--alt") {
            alt = true;
        } else if (a == "--t1") {
            ohneDeckel = true;
        } else if (a == "--kollision" && i + 1 < argc) {
            kollDatei = argv[++i];
        } else if (a == "--gegen" && i + 1 < argc) {
            gegenDatei = argv[++i];
        } else if (a == "--map" && i + 1 < argc) {
            mapDatei = argv[++i];
        } else if (a == "--naeherung" && i + 1 < argc) {
            naeherung = std::max(0.0, std::atof(argv[++i]));
        } else if (a == "--abweichung") {
            abweichungAn = true;
        } else if (a == "--wo" && i + 1 < argc) {
            abweichungAn = true;
            wo = static_cast<std::size_t>(std::max(0, std::atoi(argv[++i])));
        } else if (a == "--raum" && i + 1 < argc) {
            raumRand = std::max(16.0, std::atof(argv[++i]));
        } else if (a == "--roh" && i + 1 < argc) {
            rohDatei = argv[++i];
        } else if (a == "--wieder") {
            wieder = true;
        } else if (a == "--editorgrund") {
            grundAn = true;
        } else if (a == "--bild") {
            bild = true;
        }
    }
    ImportNetz netz;
    std::string fehler;
    const std::string x = datei.size() > 4 ? datei.substr(datei.find_last_of('.') + 1) : "";
    std::string xk = x;
    for (char& c : xk) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    if (xk == "obj" || xk == "fbx" || xk == "glb" || xk == "gltf") {
        // wie geoImportLaden: von der Platte, Umlauf erkennen
        NetzOptionen no;
        no.skala = skala;
        if (!netzLesenDatei(datei, no, netz, &fehler)) {
            std::printf("nicht lesbar: %s\n", fehler.c_str());
            return 1;
        }
        if (umlaufRichtung(netz) < 0) { umlaufUmdrehen(netz); }
    } else {
        // wie modellZuBrushesOeffnen: das Modell wie q3map2 (misc_model am Ursprung), je Koerper ein Teil
        Dateisystem fs;
        if (!basis.empty()) { fs.ordnerHinzufuegen(basis, "ja"); }
        const ModellDateiLeser leser = [&fs](const std::string& p, std::string& b) { return fs.dateiLesen(p, b); };
        Modell m;
        if (!modellWieQ3map2(datei, leser, m, &fehler)) {
            std::printf("nicht lesbar: %s\n", fehler.c_str());
            return 1;
        }
        netz = nachKoerpern(netzVonModell(m, nullptr, nullptr));
        for (ImportTeil& t : netz.teile) {
            for (ImportPunkt& p : t.punkte) { p = {p.x * skala, p.y * skala, p.z * skala}; }
        }
    }
    ZerlegOptionen opt;
    opt.umgebung = importUmgebung(netz);
    opt.shaderVorsatz = "textures/import/";
    opt.volumen = !alt;
    opt.deckel = !ohneDeckel;
    opt.naeherung = naeherung;
    std::vector<ImportPinsel> alle;
    std::vector<std::array<P, 3>> dreiecke;
    NetzUv uvs;
    Ergebnis summe;
    const auto t0 = Uhr::now();
    std::vector<TeilErgebnis> erg;
    for (const ImportTeil& t : netz.teile) { erg.push_back(teilUmwandeln(t, wahl, opt)); }
    summe.ms = msSeit(t0);
    if (!rohDatei.empty()) {
        // OBJBRUSH6: alles, was teilUmwandeln liefert, ohne Rundung
        if (FILE* f = std::fopen(rohDatei.c_str(), "wb")) {
            for (std::size_t i = 0; i < erg.size(); ++i) {
                const TeilErgebnis& r = erg[i];
                const TeilErgebnis::Zellen& z = r.zellen;
                std::fprintf(f, "TEIL %zu art %d geschlossen %d detail %d dreiecke %zu ebenen %zu brushes %zu | fest %zu ausgelaufen %zu inAnderen %zu verworfen %zu "
                                "splitter %zu prismen %d raender %zu ebenKonvex %zu deckel %zu deckelNicht %d naeherung %zu unbaubar %zu verdickt %zu q3detail %zu\n",
                             i, static_cast<int>(r.art), r.geschlossen ? 1 : 0, r.detail ? 1 : 0, r.dreiecke, r.ebenen, r.pinsel.size(), z.fest, z.ausgelaufen, z.inAnderen,
                             z.verworfen, z.splitter, z.prismenGewaehlt ? 1 : 0, z.raender, z.ebenKonvex, z.deckel, z.deckelNicht, z.naeherungDreiecke, z.unbaubar,
                             z.verdickt, z.q3detail);
                for (const ImportPinsel& p : r.pinsel) {
                    std::fprintf(f, "B %d %zu\n", p.detail ? 1 : 0, p.seiten.size());
                    for (const ImportSeite& s : p.seiten) {
                        std::fprintf(f, " %s %d", s.shader.c_str(), s.uvGesetzt ? 1 : 0);
                        for (const ImportPunkt& q : s.p) { std::fprintf(f, " %a %a %a", q.x, q.y, q.z); }
                        if (s.uvGesetzt) {
                            for (const ImportPunkt& q : s.st) { std::fprintf(f, " %a %a %a", q.x, q.y, q.z); }
                        }
                        std::fprintf(f, "\n");
                    }
                }
            }
            std::fclose(f);
        }
    }
    for (std::size_t i = 0; i < netz.teile.size(); ++i) {
        const ImportTeil& t = netz.teile[i];
        const TeilErgebnis& r = erg[i];
        std::vector<std::array<P, 3>> nt;
        NetzUv nu;
        const bool stPruefen = t.hatUv && r.art == TeilArt::Pinsel;   // Modell+Clip: keine Abbildung
        for (const auto& d : t.dreiecke) {
            if (d[0] >= t.punkte.size() || d[1] >= t.punkte.size() || d[2] >= t.punkte.size()) { continue; }
            nt.push_back({vonI(t.punkte[d[0]]), vonI(t.punkte[d[1]]), vonI(t.punkte[d[2]])});
            std::array<std::array<double, 2>, 3> u{};
            for (std::size_t m = 0; m < 3; ++m) { u[m] = d[m] < t.uv.size() ? t.uv[d[m]] : std::array<double, 2>{0, 0}; }
            if (!stPruefen) { u[0][0] = 1e30; }
            nu.push_back(u);
        }
        ++summe.teile;
        summe.geschlossen += r.geschlossen ? 1 : 0;
        (r.art == TeilArt::Pinsel ? summe.artPinsel : summe.artClip) += 1;
        if (jeTeil) {
            const Ergebnis e = auswerten(nt, r.pinsel, std::max(64, raster / 4), &nu);
            std::printf("  Teil %zu %s: Dreiecke %zu, Ebenen %zu, geschlossen %d, %s, Brushes %zu, innen %zu, duenn %zu, winzig %zu, Loch %.1f %%, vergraben %.1f %% | "
                        "Zellen fest %zu, ausgelaufen %zu, in anderen %zu, verworfen %zu, Splitter %zu%s | Raender %zu, eben+konvex %zu, Deckel %zu, nicht %d\n",
                        i, t.name.c_str(), r.dreiecke, r.ebenen, r.geschlossen ? 1 : 0, r.art == TeilArt::Pinsel ? "Brushes" : "Modell+Clip", e.pinsel, e.innen, e.duenn,
                        e.winzig, e.flaeche > 0 ? 100 * e.loch / e.flaeche : 0.0, e.flaeche > 0 ? 100 * e.vergraben / e.flaeche : 0.0, r.zellen.fest, r.zellen.ausgelaufen,
                        r.zellen.inAnderen, r.zellen.verworfen, r.zellen.splitter, r.zellen.prismenGewaehlt ? ", Prismen gewaehlt" : "", r.zellen.raender,
                        r.zellen.ebenKonvex, r.zellen.deckel, r.zellen.deckelNicht);
        }
        alle.insert(alle.end(), r.pinsel.begin(), r.pinsel.end());
        dreiecke.insert(dreiecke.end(), nt.begin(), nt.end());
        uvs.insert(uvs.end(), nu.begin(), nu.end());
    }
    const auto t1 = Uhr::now();
    Ergebnis e = auswerten(dreiecke, alle, raster, &uvs);
    const double msMess = msSeit(t1);
    const std::string name = datei.substr(datei.find_last_of("/\\") + 1);
    std::printf("MESSUNG %s | Teile %zu (geschlossen %zu, Brushes %zu, Modell+Clip %zu) | Dreiecke %zu (doppelt %zu) | Brushes %zu, Seiten %zu, offen %zu | innen %zu (%.1f %%) | "
                "duenn %zu | winzig %zu | Loch %.2f %% | vergraben %.2f %% | caulk %.2f %% | st falsch %.2f %% | ohne Seite %.2f %% | Netz innen %.1f %% | Strahlen auf die Vorderseite %zu: Loch %.2f %%, heraus %.2f %%, daneben %zu, Rueckseite %zu | %.0f ms (Messung %.0f ms)\n",
                name.c_str(), summe.teile, summe.geschlossen, summe.artPinsel, summe.artClip, e.dreiecke, e.doppelt, e.pinsel, e.seiten, e.offen, e.innen,
                e.pinsel > 0 ? 100.0 * static_cast<double>(e.innen) / static_cast<double>(e.pinsel) : 0.0, e.duenn, e.winzig, e.flaeche > 0 ? 100 * e.loch / e.flaeche : 0.0,
                e.flaeche > 0 ? 100 * e.vergraben / e.flaeche : 0.0, e.flaeche > 0 ? 100 * e.caulk / e.flaeche : 0.0, e.flaeche > 0 ? 100 * e.stFalsch / e.flaeche : 0.0,
                e.flaeche > 0 ? 100 * e.ohneSeite / e.flaeche : 0.0, e.flaeche > 0 ? 100 * e.netzInnen / e.flaeche : 0.0, e.strahlNetz,
                e.strahlNetz > 0 ? 100.0 * static_cast<double>(e.strahlLoch) / static_cast<double>(e.strahlNetz) : 0.0,
                e.strahlNetz > 0 ? 100.0 * static_cast<double>(e.strahlAussen) / static_cast<double>(e.strahlNetz) : 0.0, e.strahlDaneben, e.strahlRueck, summe.ms, msMess);
    {
        const Einfuegen ein = einfuegenPruefen(alle);
        std::size_t unbaubar = 0, q3detail = 0, verdickt = 0, geteilt = 0;
        for (const TeilErgebnis& t : erg) {
            unbaubar += t.zellen.unbaubar;
            q3detail += t.zellen.q3detail;
            verdickt += t.zellen.verdickt;
            geteilt += t.zellen.geteilt;   // OBJBRUSH7
        }
        std::printf("EINFUEGEN %s | erzeugt %zu, in der Karte %zu (fehlen: unter 4 Seiten %zu, entartet %zu) | Seiten ohne Wicklung im Editor %zu in %zu Brushes | "
                    "q3map2: strukturell unter 4 Seiten %zu, strukturell duenner als 0,1 %zu, Seiten verschweisst %zu | Ebenenpunkte weiter als 65536: %zu | Import: weggelassen %zu, detail fuer q3map2 %zu, verdickt %zu",
                    name.c_str(), ein.erzeugt, ein.editor, ein.unter4, ein.entartet, ein.leereSeiten, ein.mitLeeren, ein.q3unter4, ein.q3duenn, ein.q3weg, ein.fern, unbaubar, q3detail, verdickt);
        if (geteilt > 0) { std::printf(", geteilt %zu", geteilt); }   // OBJBRUSH7: nur dann - sonst bleibt die Zeile wie vorher
        std::printf("\n");
        const auto nennen = [&](const char* was, const std::vector<std::size_t>& liste) {
            for (std::size_t n = 0; n < wo && n < liste.size(); ++n) {
                std::size_t teil = 0, rest = liste[n];
                while (teil < erg.size() && rest >= erg[teil].pinsel.size()) {
                    rest -= erg[teil].pinsel.size();
                    ++teil;
                }
                const Koerper kp = koerperAus(alle[liste[n]]);
                std::size_t mitFl = 0;
                double kleinste = 1e30;
                for (std::size_t i = 0; i < kp.fl.size(); ++i) {
                    if (kp.fl[i].size() < 3) { continue; }
                    ++mitFl;
                    P s{};
                    for (std::size_t j = 1; j + 1 < kp.fl[i].size(); ++j) { s = s + cross(kp.fl[i][j] - kp.fl[i][0], kp.fl[i][j + 1] - kp.fl[i][0]); }
                    kleinste = std::min(kleinste, 0.5 * len(s));
                }
                std::printf("%s Brush %zu (Teil %zu, %zu.) | Seiten %zu, mit Flaeche %zu, kleinste %.5f | Volumen %.4f, Breite %.4f | %.2f %.2f %.2f - %.2f %.2f %.2f\n", was,
                            liste[n], teil, rest, kp.n.size(), mitFl, kleinste, kp.volumen, kp.breite, kp.mn.x, kp.mn.y, kp.mn.z, kp.mx.x, kp.mx.y, kp.mx.z);
                if (std::getenv("O5_SEITEN") != nullptr) {
                    for (std::size_t i = 0; i < kp.n.size(); ++i) {
                        std::printf("   Seite %zu: n %.7f %.7f %.7f d %.5f | Punkte %zu | %s\n", i, kp.n[i].x, kp.n[i].y, kp.n[i].z, kp.d[i], kp.fl[i].size(),
                                    alle[liste[n]].seiten[i].shader.c_str());
                    }
                }
            }
        };
        nennen("FEHLT", ein.fehlt);
        nennen("Q3UNTER4", ein.q3fehlt);
    }
    if (bild && !abweichungAn) {   // OBJBRUSH7: nur die Strahlen (auswerten), ohne die Abweichung
        std::printf("BILDSTRAHLEN %s | %zu Strahlen sehen etwas, beide %zu: Brush spaeter %zu, frueher %zu (mehr als 0,5; groesste %.3f) | nur Netz %zu, "
                    "nur Brushes %zu | hinter einem Brush (durch caulk): frueher %zu, nur Brushes %zu\n",
                    name.c_str(), e.bildStrahlen, e.bildBeide, e.bildSpaeter, e.bildFrueher, e.bildGroesste, e.bildNurNetz, e.bildNurPinsel,
                    e.bildFrueherHinter, e.bildNurPinselHinter);
    }
    if (abweichungAn) {
        const Abweichung a = abweichung(dreiecke, alle, 0.25, &e.netzVorn);
        std::printf("ABWEICHUNG %s | Naeherung %.2f | Seiten -> Netz: groesste %.3f, Mittel %.4f, Proben %zu | Netz -> Seiten: groesste %.3f, Mittel %.4f, "
                    "Proben %zu, ohne Seite naeher als 64: %zu | Proben in einem anderen Brush %zu | Flaeche sichtbar %.1f, Seite an Seite %.1f\n",
                    name.c_str(), naeherung, a.seiteMax, a.seiteMittel, a.seiteProben, a.netzMax, a.netzMittel, a.netzProben, a.netzFern, a.seiteVerdeckt,
                    a.flaecheSichtbar, a.flaecheVerdeckt);
        // OBJBRUSH4: wo - Brush, sein Teil, die Seite (Shader, Ecken), die Probe, die sichtbaren Stuecke der Seite
        std::size_t ueber = 0;   // Seiten mit einer Probe weiter als 0,5 vom Netz
        for (const Abweichung::Stelle& st : a.stellen) { ueber += st.ab > 0.5 ? 1 : 0; }
        std::printf("BILDSTRAHLEN %s | %zu Strahlen sehen etwas, beide %zu: Brush spaeter %zu, frueher %zu (mehr als 0,5; groesste %.3f bei %.3f %.3f %.3f aus %.3f %.3f %.3f) | "
                    "nur Netz %zu, nur Brushes %zu | hinter einem Brush (durch caulk): frueher %zu, nur Brushes %zu\n",
                    name.c_str(), e.bildStrahlen, e.bildBeide, e.bildSpaeter, e.bildFrueher, e.bildGroesste, e.bildWo.x, e.bildWo.y, e.bildWo.z, e.bildRichtung.x,
                    e.bildRichtung.y, e.bildRichtung.z, e.bildNurNetz, e.bildNurPinsel, e.bildFrueherHinter, e.bildNurPinselHinter);
        {
            const char* art[4] = {"spaeter", "frueher", "nur Netz", "nur Brushes"};
            for (int xa = 0; xa < 4; ++xa) {
                const P& q = e.bildBeispiel[static_cast<std::size_t>(2 * xa)];
                const P& rr = e.bildBeispiel[static_cast<std::size_t>(2 * xa + 1)];
                std::size_t teil = 0, rest = e.bildDreieck[static_cast<std::size_t>(xa)];
                while (teil < netz.teile.size() && rest >= netz.teile[teil].dreiecke.size()) {
                    rest -= netz.teile[teil].dreiecke.size();
                    ++teil;
                }
                if (len(rr) > 0 && (xa == 0 || xa == 2)) { std::printf("BILDBEISPIEL   Dreieck %zu (Teil %zu, dort %zu)", e.bildDreieck[static_cast<std::size_t>(xa)], teil, rest); }
                if (len(rr) > 0) { std::printf("BILDBEISPIEL %s %s | Punkt %.3f %.3f %.3f | Richtung %.3f %.3f %.3f\n", name.c_str(), art[xa], q.x, q.y, q.z, rr.x, rr.y, rr.z); }
            }
        }
        std::printf("ABWEICHUNG_SICHTBAR %s | Seiten -> Netz ohne Stuecke schmaler als 0,05: groesste %.3f | Proben weiter als 0,1: %zu von %zu\n",
                    name.c_str(), a.seiteMaxBreit, a.seiteUeber, a.seiteProben);
        std::printf("ABWEICHUNG_VORN %s | Netz (von aussen von vorn gesehen) -> Seiten: groesste %.3f bei %.3f %.3f %.3f, Proben %zu, davon ueber 0,1: %zu\n",
                    name.c_str(), a.netzVornMax, a.netzVornWo.x, a.netzVornWo.y, a.netzVornWo.z, a.netzVornProben, a.netzVornUeber);
        std::printf("ABWEICHUNG_SEITEN %s | ueber 0,5: %zu Seiten\n", name.c_str(), ueber);
        for (std::size_t n = 0; n < wo && n < a.stellen.size(); ++n) {
            const Abweichung::Stelle& st = a.stellen[n];
            std::size_t teil = 0, rest = st.brush;
            while (teil < erg.size() && rest >= erg[teil].pinsel.size()) {
                rest -= erg[teil].pinsel.size();
                ++teil;
            }
            const ImportPinsel& b = alle[st.brush];
            const ImportSeite& s = b.seiten[st.seite];
            const TeilErgebnis* r = teil < erg.size() ? &erg[teil] : nullptr;
            std::printf("WO %.3f | Brush %zu (Teil %zu %s, geschlossen %d, Prismen %d, Deckel %zu, Seiten %zu) Seite %zu %s | Probe %.3f %.3f %.3f | "
                        "Seite %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f\n",
                        st.ab, st.brush, teil, teil < netz.teile.size() ? netz.teile[teil].name.c_str() : "?", r != nullptr && r->geschlossen ? 1 : 0,
                        r != nullptr && r->zellen.prismenGewaehlt ? 1 : 0, r != nullptr ? r->zellen.deckel : 0, b.seiten.size(), st.seite, s.shader.c_str(), st.q.x, st.q.y,
                        st.q.z, s.p[0].x, s.p[0].y, s.p[0].z, s.p[1].x, s.p[1].y, s.p[1].z, s.p[2].x, s.p[2].y, s.p[2].z);
            std::printf("WO   Stuecke:%s\n", st.stuecke.c_str());
        }
    }
    if (grundAn) {
        const EditorGrund g = editorGrund(alle, std::getenv("O7_GRUND") != nullptr);
        std::printf("EDITORGRUND %s | Brushes im Editor %zu, mit Seiten ohne Wicklung %zu, Seiten ohne Wicklung %zu: ungueltig %zu (noetig %zu), fast gleiche "
                    "Normale %zu (%zu), Schnitt leer %zu (%zu), Aufraeumen %zu (%zu), Pinsel leer %zu (%zu) | geschrieben groesser als gerechnet: ueber 0,01 %zu, "
                    "0,1 %zu, 0,5 %zu, 4 %zu, groesste %.4g\n",
                    name.c_str(), g.pinsel, g.mitLeeren, g.leer, g.grund[0], g.noetig[0], g.grund[1], g.noetig[1], g.grund[2], g.noetig[2], g.grund[3], g.noetig[3],
                    g.grund[4], g.noetig[4], g.groesser[0], g.groesser[1], g.groesser[2], g.groesser[3], g.groesste);
    }
    if (wieder) {
        // OBJBRUSH7: dieselbe Messung an der geschriebenen und wieder gelesenen .map (so sieht q3map2 die Brushes): Einfuegen wie Insert,
        // karteSchreiben, karteLesen, je Pinsel die Seiten der Datei
        const std::vector<ImportPinsel> wl = wiederGelesen(erg);
        std::size_t offen = 0;
        for (const ImportPinsel& ip : wl) { offen += koerperAus(ip).offen ? 1 : 0; }
        Ergebnis ew = auswerten(dreiecke, wl, raster);
        std::printf("WIEDER_MESSUNG %s | Brushes %zu (berechnet %zu), offen (bis an den Weltrand) %zu | Loch %.2f %% | Strahlen auf die Vorderseite %zu: Loch %.2f %%, "
                    "heraus %.2f %%\n",
                    name.c_str(), wl.size(), alle.size(), offen, ew.flaeche > 0 ? 100 * ew.loch / ew.flaeche : 0.0, ew.strahlNetz,
                    ew.strahlNetz > 0 ? 100.0 * static_cast<double>(ew.strahlLoch) / static_cast<double>(ew.strahlNetz) : 0.0,
                    ew.strahlNetz > 0 ? 100.0 * static_cast<double>(ew.strahlAussen) / static_cast<double>(ew.strahlNetz) : 0.0);
        if (abweichungAn || bild) {
            std::printf("WIEDER_BILDSTRAHLEN %s | %zu Strahlen sehen etwas, beide %zu: Brush spaeter %zu, frueher %zu (mehr als 0,5; groesste %.3f) | nur Netz %zu, "
                        "nur Brushes %zu | hinter einem Brush (durch caulk): frueher %zu, nur Brushes %zu\n",
                        name.c_str(), ew.bildStrahlen, ew.bildBeide, ew.bildSpaeter, ew.bildFrueher, ew.bildGroesste, ew.bildNurNetz, ew.bildNurPinsel,
                        ew.bildFrueherHinter, ew.bildNurPinselHinter);
        }
        if (abweichungAn) {
            const Abweichung aw = abweichung(dreiecke, wl, 0.25, &ew.netzVorn);
            std::size_t ueber = 0;
            for (const Abweichung::Stelle& st : aw.stellen) { ueber += st.ab > 0.5 ? 1 : 0; }
            std::printf("WIEDER_ABWEICHUNG_SICHTBAR %s | Seiten -> Netz ohne Stuecke schmaler als 0,05: groesste %.3f | Proben weiter als 0,1: %zu von %zu | "
                        "Seiten ueber 0,5: %zu\n",
                        name.c_str(), aw.seiteMaxBreit, aw.seiteUeber, aw.seiteProben, ueber);
        }
    }
    if (kollDatei.empty() && mapDatei.empty()) { return 0; }
    // die Brushes in eine Karte wie Insert (ohne misc_model), dann die Spielkollision und die .map
    Karte k;
    (void)karteLesen("{\n\"classname\" \"worldspawn\"\n}\n", k);
    k.anmelden();
    (void)importEinfuegen(k, erg, "", {}, -1, nullptr);
    P nmn{1e30, 1e30, 1e30}, nmx{-1e30, -1e30, -1e30};
    for (const auto& d : dreiecke) {
        for (const P& q : d) {
            nmn = {std::min(nmn.x, q.x), std::min(nmn.y, q.y), std::min(nmn.z, q.z)};
            nmx = {std::max(nmx.x, q.x), std::max(nmx.y, q.y), std::max(nmx.z, q.z)};
        }
    }
    if (!kollDatei.empty() && nmn.x <= nmx.x) {
        std::size_t netzSpuren = 0, netzLoch = 0, netzFrueh = 0;
        const std::vector<float> neu = kollisionsProbe(k, nmn, nmx, 2000, dreiecke, netzSpuren, netzLoch, netzFrueh);
        if (FILE* f = std::fopen(kollDatei.c_str(), "wb")) {
            (void)std::fwrite(neu.data(), sizeof(float), neu.size(), f);
            std::fclose(f);
        }
        std::size_t treffer[2] = {0, 0};
        for (std::size_t i = 0; i < neu.size(); ++i) { treffer[i % 2] += neu[i] < 1e6F && neu[i] < static_cast<float>(4 * len(nmx - nmn) + 400) ? 1 : 0; }
        std::printf("KOLLISION %s | Spuren %zu | Treffer Punkt %zu, Figur %zu | gegen das Netz (Vorderseite) %zu: Loch %zu, frueher %zu", name.c_str(),
                    neu.size() / 2, treffer[0], treffer[1], netzSpuren, netzLoch, netzFrueh);
        if (!gegenDatei.empty()) {
            std::vector<float> vorher(neu.size(), 0.0F);
            if (FILE* f = std::fopen(gegenDatei.c_str(), "rb")) {
                vorher.resize(std::fread(vorher.data(), sizeof(float), vorher.size(), f));
                std::fclose(f);
            }
            std::size_t spaeter[2] = {0, 0}, frueher[2] = {0, 0};
            for (std::size_t i = 0; i < std::min(vorher.size(), neu.size()); ++i) {
                if (neu[i] > vorher[i] + 1.0F) { ++spaeter[i % 2]; }
                if (neu[i] < vorher[i] - 1.0F) { ++frueher[i % 2]; }
            }
            std::printf(" | gegen vorher: spaeter Punkt %zu, Figur %zu; frueher Punkt %zu, Figur %zu", spaeter[0], spaeter[1], frueher[0], frueher[1]);
        }
        std::printf("\n");
    }
    if (!mapDatei.empty() && nmn.x <= nmx.x) {
        // ein strukturelles caulk-Zimmer 64 Einheiten um das Netz (q3map2 braucht strukturelle Brushes und eine Entitaet im Freien)
        const P a = nmn - P{raumRand, raumRand, raumRand}, b = nmx + P{raumRand, raumRand, raumRand};
        TeilErgebnis raum;
        raum.pinsel = {quader(a - P{16, 16, 16}, P{b.x + 16, b.y + 16, a.z}), quader(P{a.x - 16, a.y - 16, b.z}, b + P{16, 16, 16}),
                       quader(P{a.x - 16, a.y - 16, a.z}, P{a.x, b.y + 16, b.z}), quader(P{b.x, a.y - 16, a.z}, P{b.x + 16, b.y + 16, b.z}),
                       quader(P{a.x, a.y - 16, a.z}, P{b.x, a.y, b.z}), quader(P{a.x, b.y, a.z}, P{b.x, b.y + 16, b.z})};
        (void)importEinfuegen(k, {raum}, "", {}, -1, nullptr);
        auto ent = k.neueEntitaet("info_player_start", false);
        char o[96];
        std::snprintf(o, sizeof(o), "%.0f %.0f %.0f", a.x + 32, a.y + 32, a.z + 32);
        ent->setzen("origin", o);
        k.entitaetEinfuegen(ent);
        const std::string text = karteSchreiben(k);
        if (FILE* f = std::fopen(mapDatei.c_str(), "wb")) {
            (void)std::fwrite(text.data(), 1, text.size(), f);
            std::fclose(f);
        }
        std::printf("MAP %s geschrieben (%zu Bytes)\n", mapDatei.c_str(), text.size());
    }
    return 0;
}

}  // namespace mess
