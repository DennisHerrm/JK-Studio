// kartemodellrueck.cpp - Karten-Editor Stufe 8a Punkt 3: misc_model aus der
// Geometrie einer .bsp zurueckgewinnen (bhed/karte/modellrueck.h).
//
// Ohne Argumente (ctest karte_modellrueck): die Lage-Rechnung - Schluessel ->
// Matrix -> Zerlegung -> Schluessel fuer Gier, Nicken, Rollen, gleiche und
// ungleiche, negative Skalierung (Spiegelung wie "-500 500 500"); die Auswahl der
// Kandidaten; der Dump-Leser; BSPRUECK (rc615) falsche Treffer aus kleinen Netzen
// und aus Modellen, die nur ein Netz mit dem echten teilen (falscheTreffer, eine
// kleine RBSP im Speicher).
//
// Messung (Notizen): kartemodellrueck <karte.bsp> <modelle.bhmd> [<quelle.map>]
// zaehlt die Treffer und vergleicht sie mit den misc_model der Quelle: Lage-,
// Dreh- und Skalierungsfehler (aus M = A * A_quelle^-1), Fehlzuordnungen; dazu
// fuer jeden Treffer das Pruefkriterium (deckungPruefen, "Deckung: ... verletzt").
#include "bhed/karte/modellrueck.h"
#include "bhed/karte/bspoeffnen.h"
#include "bhed/karte/pinsel.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <set>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <cctype>
#include <cstddef>

using namespace bhed::karte;

namespace {

int g_fehler = 0;
int g_pruefungen = 0;
void pruefe(bool ok, const std::string& was) {
    ++g_pruefungen;
    if (!ok) {
        ++g_fehler;
        std::printf("FEHL  %s\n", was.c_str());
    }
}

std::string lies(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string klein(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    std::replace(s.begin(), s.end(), '\\', '/');
    return s;
}

// Abweichung zweier Lagen: Ort, Drehwinkel von M = A*B^-1 (Grad), Skalierung (Singulaerwerte von M)
struct Abweichung {
    double ort = 0;
    double winkel = 0;
    double skala = 0;
};
Abweichung abweichung(const ModellLage& a, const ModellLage& b) {
    double A[3][3];
    double B[3][3];
    lageMatrix(a, A);
    lageMatrix(b, B);
    // B^-1
    const double d = B[0][0] * (B[1][1] * B[2][2] - B[1][2] * B[2][1]) - B[0][1] * (B[1][0] * B[2][2] - B[1][2] * B[2][0]) +
                     B[0][2] * (B[1][0] * B[2][1] - B[1][1] * B[2][0]);
    double I[3][3];
    I[0][0] = (B[1][1] * B[2][2] - B[1][2] * B[2][1]) / d;
    I[0][1] = (B[0][2] * B[2][1] - B[0][1] * B[2][2]) / d;
    I[0][2] = (B[0][1] * B[1][2] - B[0][2] * B[1][1]) / d;
    I[1][0] = (B[1][2] * B[2][0] - B[1][0] * B[2][2]) / d;
    I[1][1] = (B[0][0] * B[2][2] - B[0][2] * B[2][0]) / d;
    I[1][2] = (B[0][2] * B[1][0] - B[0][0] * B[1][2]) / d;
    I[2][0] = (B[1][0] * B[2][1] - B[1][1] * B[2][0]) / d;
    I[2][1] = (B[0][1] * B[2][0] - B[0][0] * B[2][1]) / d;
    I[2][2] = (B[0][0] * B[1][1] - B[0][1] * B[1][0]) / d;
    double M[3][3];
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) { M[r][c] = A[r][0] * I[0][c] + A[r][1] * I[1][c] + A[r][2] * I[2][c]; }
    }
    Abweichung w;
    for (int k = 0; k < 3; ++k) { w.ort = std::max(w.ort, std::fabs(a.origin[k] - b.origin[k])); }
    // Skalierung: Spaltenlaengen von M, Drehung: Spur der normierten M
    double tr = 0;
    for (int c = 0; c < 3; ++c) {
        const double l = std::sqrt(M[0][c] * M[0][c] + M[1][c] * M[1][c] + M[2][c] * M[2][c]);
        w.skala = std::max(w.skala, std::fabs(l - 1.0));
        tr += M[c][c] / std::max(l, 1e-12);
    }
    w.winkel = std::acos(std::clamp((tr - 1.0) / 2.0, -1.0, 1.0)) * 57.29577951308232;
    return w;
}

std::vector<std::vector<std::pair<std::string, std::string>>> mapEntitaeten(const std::string& t) {
    std::vector<std::vector<std::pair<std::string, std::string>>> out;
    int tiefe = 0;
    std::vector<std::pair<std::string, std::string>> cur;
    std::istringstream in(t);
    std::string z;
    while (std::getline(in, z)) {
        if (!z.empty() && z.back() == '\r') { z.pop_back(); }
        std::size_t a = z.find_first_not_of(" \t");
        if (a == std::string::npos) { continue; }
        z = z.substr(a);
        if (z == "{") {
            if (++tiefe == 1) { cur.clear(); }
        } else if (z == "}") {
            if (--tiefe == 0) { out.push_back(cur); }
        } else if (tiefe == 1 && z[0] == '"') {
            const std::size_t e1 = z.find('"', 1);
            const std::size_t a2 = z.find('"', e1 + 1);
            const std::size_t e2 = z.rfind('"');
            if (e1 != std::string::npos && a2 != std::string::npos && e2 > a2) { cur.emplace_back(z.substr(1, e1 - 1), z.substr(a2 + 1, e2 - a2 - 1)); }
        }
    }
    return out;
}

std::string wert(const std::vector<std::pair<std::string, std::string>>& e, const char* k) {
    for (const auto& [a, b] : e) {
        if (klein(a) == k) { return b; }
    }
    return {};
}

std::string ohneEndung(const std::string& s) {
    const std::size_t p = s.rfind('.');
    const std::size_t q = s.rfind('/');
    if (p == std::string::npos || (q != std::string::npos && p < q)) { return s; }
    return s.substr(0, p);
}

// BSPRUECK (rc615, Testermeldung "huge huge random models from the library"): das Pruefkriterium fuer jeden zurueckgewonnenen
// misc_model, so wie der Editor ihn schreibt (trefferSchluessel, gerundet) und q3map2 ihn einbackt (model.cpp ModelGetTransform:
// origin + R(angles) * S(modelscale) * p; ein Netz mit _remap auf nodraw setzt q3map2 nicht, surface.cpp "don't emit nodraw
// surfaces"):
//   1. erster Durchgang: jede Ecke der Flaechen der .bsp, die er ersetzt, liegt auf einer Ecke eines sichtbaren Netzes (Lage,
//      Groesse, Ausrichtung, nichts davon fehlt);
//   2. jede Ecke jedes sichtbaren Netzes liegt auf einer Ecke der .bsp - das Modell zeigt nichts, was die .bsp nicht hat (im
//      zweiten Durchgang, forcemeta, wie dort mindestens 90 % der Ecken);
//   3. das ganze Modell, auch die versteckten Netze (der Editor zeichnet sie), liegt in den Grenzen der gezeichneten Geometrie der
//      .bsp (aller Zeichenecken - Modell 0 hat nur die Grenzen der Pinsel, eingebackene Modelle reichen darueber hinaus, auf
//      jeditemple_garden die Tempel mit modelscale_vec -500 500 500 um 39000 Einheiten): Groesse plausibel;
//   4. BSPRUECK Teil 2: kein zweiter misc_model desselben Modells mit denselben Ecken (alle Netze, auch versteckte, deckungsgleich -
//      dieselbe Lage oder eine Symmetrie des Modells): je echtem Modell genau einer, kein Netz doppelt (mp/ffa3 cache.md3, mp/duel4
//      vjun/window.md3: der erste Durchgang fand ein Netz, der zweite, forcemeta, die uebrigen - zwei misc_model an einer Stelle);
//   5. BSPRUECK Teil 2: kein nicht erkanntes Dreieck (wird ein duenner Pinsel) ist ein Dreieck eines sichtbaren Netzes eines Treffers -
//      sonst stuende es zweimal da (crystal_blue auf mp/ffa4: 5 Vierecke mit gedrehter Eckenfolge blieben nicht erkannt);
//   6. BSPRUECK Teil 3: ein Treffer in einem Untermodell (*N, Brush-Entity) traegt "target" = deren targetname - nur so backt q3map2
//      ihn wieder in sie ein (model.cpp AddTriangleModels: target == targetname der Brush-Entity, origin minus deren origin); die
//      Kriterien 1 bis 3 rechnen den Ursprung der Brush-Entity wie q3map2 heraus.
// Toleranz: 0,25 Einheiten und 2e-4 je Einheit Ausdehnung der Flaechen (die Schluessel sind auf 0,01 / 0,01 Grad / 1e-4 gerundet).
struct DeckungsBefund {
    int geprueft = 0;
    int verletzt = 0;
    int doppelt = 0;       // Paare (Kriterium 4)
    int netzDoppelt = 0;   // nicht erkannte Dreiecke auf einem sichtbaren Netz (Kriterium 5)
    std::vector<std::string> texte;
};

DeckungsBefund deckungPruefen(const std::string& bspDaten, const std::vector<ModellDatei>& modelle, const std::vector<ModellTreffer>& treffer,
                              const std::vector<RueckErgebnisDreieck>* unerkannt = nullptr) {
    DeckungsBefund b;
    BspDatei bsp;
    if (!bspLesen(bspDaten, bsp) || bsp.ident != "RBSP" || bsp.lumps.size() < 18) {
        b.verletzt = 1;
        b.texte.emplace_back(".bsp nicht lesbar");
        return b;
    }
    const auto& L = bsp.lumps;
    double welt[6] = {1e30, 1e30, 1e30, -1e30, -1e30, -1e30};
    std::vector<std::array<double, 3>> xyz;
    for (std::size_t i = 0; i + 80 <= L[10].size(); i += 80) {
        float p[3];
        std::memcpy(p, L[10].data() + i, 12);
        xyz.push_back({p[0], p[1], p[2]});
        for (int k = 0; k < 3; ++k) {
            welt[k] = std::min(welt[k], static_cast<double>(p[k]));
            welt[3 + k] = std::max(welt[3 + k], static_cast<double>(p[k]));
        }
    }
    std::vector<int> idx;
    for (std::size_t i = 0; i + 4 <= L[11].size(); i += 4) {
        int v = 0;
        std::memcpy(&v, L[11].data() + i, 4);
        idx.push_back(v);
    }
    struct Fl {
        int fv, fi, ni;
    };
    std::vector<Fl> fl;
    for (std::size_t i = 0; i + 148 <= L[13].size(); i += 148) {
        int v[7];
        std::memcpy(v, L[13].data() + i, 28);
        fl.push_back({v[3], v[5], v[6]});
    }
    const auto ents = mapEntitaeten(bspEntitaetenText(bsp));
    std::map<std::string, const ModellDatei*> nachPfad;
    for (const ModellDatei& m : modelle) { nachPfad[klein(m.pfad)] = &m; }
    // Punkte in einem Raster von 1 Einheit: naechster Punkt (die Toleranz bleibt unter 1)
    struct Raster {
        struct Streu {
            std::size_t operator()(const std::array<long long, 3>& c) const {
                return static_cast<std::size_t>((static_cast<unsigned long long>(c[0]) * 73856093ULL) ^ (static_cast<unsigned long long>(c[1]) * 19349663ULL) ^
                                                (static_cast<unsigned long long>(c[2]) * 83492791ULL));
            }
        };
        std::unordered_map<std::array<long long, 3>, std::vector<std::array<double, 3>>, Streu> zellen;
        void dazu(const std::array<double, 3>& p) {
            zellen[{static_cast<long long>(std::floor(p[0])), static_cast<long long>(std::floor(p[1])), static_cast<long long>(std::floor(p[2]))}].push_back(p);
        }
        [[nodiscard]] double abstand(const std::array<double, 3>& p) const {
            double best = 1e30;
            if (!(std::fabs(p[0]) < 1e12 && std::fabs(p[1]) < 1e12 && std::fabs(p[2]) < 1e12)) { return best; }
            const long long cx = static_cast<long long>(std::floor(p[0]));
            const long long cy = static_cast<long long>(std::floor(p[1]));
            const long long cz = static_cast<long long>(std::floor(p[2]));
            for (long long dx = -1; dx <= 1; ++dx) {
                for (long long dy = -1; dy <= 1; ++dy) {
                    for (long long dz = -1; dz <= 1; ++dz) {
                        const auto it = zellen.find({cx + dx, cy + dy, cz + dz});
                        if (it == zellen.end()) { continue; }
                        for (const auto& q : it->second) {
                            best = std::min(best, std::sqrt((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2])));
                        }
                    }
                }
            }
            return best;
        }
    };
    Raster alleEcken;
    for (const auto& p : xyz) { alleEcken.dazu(p); }
    std::vector<std::vector<std::array<double, 3>>> punkteJe(treffer.size());   // Kriterium 4: alle Ecken jedes Treffers
    std::vector<std::string> schluesselJe(treffer.size());
    struct SichtEcke {
        std::size_t treffer;
        const ModellNetz* netz;
        std::uint32_t ecke;
        std::array<double, 3> p;
    };
    std::vector<SichtEcke> sichtEcken;   // Kriterium 5
    for (const ModellTreffer& t : treffer) {
        const std::size_t ti = static_cast<std::size_t>(&t - treffer.data());
        ++b.geprueft;
        const auto it = nachPfad.find(klein(t.pfad));
        if (it == nachPfad.end()) {
            ++b.verletzt;
            b.texte.push_back(t.pfad + ": Modell nicht im Dump");
            continue;
        }
        const ModellDatei& m = *it->second;
        const auto kv = trefferSchluessel(t);
        ModellLage l = lageAusSchluesseln(kv);
        std::string zielFehlt;   // Kriterium 6
        if (t.bspModell > 0) {   // InsertModel: origin minus Ursprung der Brush-Entity
            bool da = false;
            for (const auto& e : ents) {
                if (wert(e, "model") != "*" + std::to_string(t.bspModell)) { continue; }
                da = true;
                double po[3] = {0, 0, 0};
                (void)std::sscanf(wert(e, "origin").c_str(), "%lf %lf %lf", &po[0], &po[1], &po[2]);
                for (int k = 0; k < 3; ++k) { l.origin[k] -= po[k]; }
                const std::string ziel = wert(e, "targetname");
                if (ziel.empty() || wert(kv, "target") != ziel) { zielFehlt = "target \"" + wert(kv, "target") + "\" statt \"" + ziel + "\""; }
                break;
            }
            if (!da) { zielFehlt = "keine Entitaet mit model *" + std::to_string(t.bspModell); }
        }
        std::set<std::string> versteckt;
        for (const auto& [k, v] : kv) {
            if (klein(k).compare(0, 6, "_remap") != 0) { continue; }
            const std::size_t s = v.find(';');
            if (s != std::string::npos && klein(v.substr(s + 1)) == "textures/system/nodraw") { versteckt.insert(klein(ohneEndung(v.substr(0, s)))); }
        }
        double M[3][3];
        lageMatrix(l, M);
        std::vector<std::array<double, 3>> bspListe;
        double lo[3] = {1e30, 1e30, 1e30};
        double hi[3] = {-1e30, -1e30, -1e30};
        for (const int f : t.flaechen) {
            if (f < 0 || f >= static_cast<int>(fl.size())) { continue; }
            const Fl& x = fl[static_cast<std::size_t>(f)];
            for (int i = 0; i < x.ni && x.fi + i < static_cast<int>(idx.size()); ++i) {
                const int v = x.fv + idx[static_cast<std::size_t>(x.fi + i)];
                if (v < 0 || v >= static_cast<int>(xyz.size())) { continue; }
                const auto& p = xyz[static_cast<std::size_t>(v)];
                bspListe.push_back(p);
                for (int k = 0; k < 3; ++k) {
                    lo[k] = std::min(lo[k], p[static_cast<std::size_t>(k)]);
                    hi[k] = std::max(hi[k], p[static_cast<std::size_t>(k)]);
                }
            }
        }
        const double ausdehnung = std::sqrt((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[1] - lo[1]) * (hi[1] - lo[1]) + (hi[2] - lo[2]) * (hi[2] - lo[2]));
        const double tol = std::min(0.9, 0.25 + 2e-4 * ausdehnung);
        Raster modellEcken;
        int sichtbar = 0;
        int daneben = 0;
        double groessterAbstand = 0;
        double mlo[3] = {1e30, 1e30, 1e30};
        double mhi[3] = {-1e30, -1e30, -1e30};
        for (const ModellNetz& n : m.netze) {
            const bool sicht = versteckt.count(klein(ohneEndung(n.shader))) == 0;
            for (const auto& p : n.punkte) {
                std::array<double, 3> q{};
                for (int r = 0; r < 3; ++r) { q[static_cast<std::size_t>(r)] = l.origin[r] + M[r][0] * p[0] + M[r][1] * p[1] + M[r][2] * p[2]; }
                for (int k = 0; k < 3; ++k) {
                    mlo[k] = std::min(mlo[k], q[static_cast<std::size_t>(k)]);
                    mhi[k] = std::max(mhi[k], q[static_cast<std::size_t>(k)]);
                }
                punkteJe[ti].push_back(q);
                if (!sicht) { continue; }
                sichtEcken.push_back({ti, &n, static_cast<std::uint32_t>(&p - n.punkte.data()), q});
                ++sichtbar;
                modellEcken.dazu(q);
                const double d = alleEcken.abstand(q);
                groessterAbstand = std::max(groessterAbstand, std::min(d, 1e9));
                daneben += d > tol ? 1 : 0;
            }
        }
        int fehlend = 0;
        if (!t.forceMeta) {
            for (const auto& p : bspListe) { fehlend += modellEcken.abstand(p) > tol ? 1 : 0; }
        }
        double draussen = 0;
        for (int k = 0; k < 3; ++k) { draussen = std::max({draussen, welt[k] - mlo[k], mhi[k] - welt[3 + k]}); }
        const bool deckt = t.forceMeta ? (sichtbar > 0 && static_cast<double>(daneben) <= 0.1 * static_cast<double>(sichtbar)) : (sichtbar > 0 && daneben == 0);
        std::string s;
        for (const auto& [k, v] : kv) {
            if (k == "classname" || klein(k).compare(0, 6, "_remap") == 0) { continue; }
            s += k + " " + v + "  ";
        }
        schluesselJe[ti] = s;
        if (deckt && fehlend == 0 && draussen <= 1.0 && zielFehlt.empty()) { continue; }
        ++b.verletzt;
        char z[512];
        std::snprintf(z, sizeof(z), "(%s, %d/%d Netze%s): %d Ecken der ersetzten Flaechen fehlen, %d von %d sichtbaren Ecken nicht in der .bsp (groesster Abstand %.3g, tol %.3g), %.1f Einheiten ausserhalb der Geometrie der .bsp%s%s",
                      t.forceMeta ? "Durchgang 2" : "Durchgang 1", t.netzeGefunden, t.netzeGesamt, t.bspModell > 0 ? (", *" + std::to_string(t.bspModell)).c_str() : "", fehlend,
                      daneben, sichtbar, groessterAbstand, tol, std::max(0.0, draussen), zielFehlt.empty() ? "" : ", ", zielFehlt.c_str());
        b.texte.push_back(s + z);
    }
    // Kriterium 4: zwei Treffer desselben Modells, deren Ecken sich gegenseitig decken
    for (std::size_t i = 0; i < treffer.size(); ++i) {
        if (punkteJe[i].empty()) { continue; }
        Raster ri;
        double lo[3] = {1e30, 1e30, 1e30};
        double hi[3] = {-1e30, -1e30, -1e30};
        for (const auto& q : punkteJe[i]) {
            ri.dazu(q);
            for (int k = 0; k < 3; ++k) {
                lo[k] = std::min(lo[k], q[static_cast<std::size_t>(k)]);
                hi[k] = std::max(hi[k], q[static_cast<std::size_t>(k)]);
            }
        }
        const double tol = std::min(0.9, 0.25 + 2e-4 * std::sqrt((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[1] - lo[1]) * (hi[1] - lo[1]) + (hi[2] - lo[2]) * (hi[2] - lo[2])));
        for (std::size_t j = i + 1; j < treffer.size(); ++j) {
            if (punkteJe[j].empty() || klein(treffer[j].pfad) != klein(treffer[i].pfad) || punkteJe[j].size() != punkteJe[i].size()) { continue; }
            bool gleich = true;
            for (const auto& q : punkteJe[j]) {
                if (ri.abstand(q) > tol) {
                    gleich = false;
                    break;
                }
            }
            if (!gleich) { continue; }
            ++b.doppelt;
            b.texte.push_back("DOPPELT " + treffer[i].pfad + ": [" + schluesselJe[i] + (treffer[i].forceMeta ? "Durchgang 2" : "Durchgang 1") + "] und [" + schluesselJe[j] +
                              (treffer[j].forceMeta ? "Durchgang 2" : "Durchgang 1") + "]");
        }
    }
    // Kriterium 5: ein nicht erkanntes Dreieck, dessen drei Ecken Ecken eines Dreiecks eines sichtbaren Netzes sind
    if (unerkannt != nullptr) {
        std::map<std::array<long long, 3>, std::vector<std::size_t>> zellen;
        for (std::size_t i = 0; i < sichtEcken.size(); ++i) {
            const auto& q = sichtEcken[i].p;
            zellen[{static_cast<long long>(std::floor(q[0])), static_cast<long long>(std::floor(q[1])), static_cast<long long>(std::floor(q[2]))}].push_back(i);
        }
        const auto nahe = [&](const double* p) {
            std::vector<std::size_t> out;
            for (long long dx = -1; dx <= 1; ++dx) {
                for (long long dy = -1; dy <= 1; ++dy) {
                    for (long long dz = -1; dz <= 1; ++dz) {
                        const auto it = zellen.find({static_cast<long long>(std::floor(p[0])) + dx, static_cast<long long>(std::floor(p[1])) + dy,
                                                     static_cast<long long>(std::floor(p[2])) + dz});
                        if (it == zellen.end()) { continue; }
                        for (const std::size_t i : it->second) {
                            const auto& q = sichtEcken[i].p;
                            if ((q[0] - p[0]) * (q[0] - p[0]) + (q[1] - p[1]) * (q[1] - p[1]) + (q[2] - p[2]) * (q[2] - p[2]) <= 0.25 * 0.25) { out.push_back(i); }
                        }
                    }
                }
            }
            return out;
        };
        std::map<std::string, int> jeModell;
        for (const RueckErgebnisDreieck& d : *unerkannt) {
            const std::vector<std::size_t> a = nahe(d.p[0]);
            const std::vector<std::size_t> bb = nahe(d.p[1]);
            const std::vector<std::size_t> c = nahe(d.p[2]);
            bool drauf = false;
            for (const std::size_t ia : a) {
                for (const std::size_t ib : bb) {
                    for (const std::size_t ic : c) {
                        const SichtEcke& ea = sichtEcken[ia];
                        const SichtEcke& eb = sichtEcken[ib];
                        const SichtEcke& ec = sichtEcken[ic];
                        if (drauf || ea.treffer != eb.treffer || ea.treffer != ec.treffer || ea.netz != eb.netz || ea.netz != ec.netz) { continue; }
                        std::array<std::uint32_t, 3> s3{ea.ecke, eb.ecke, ec.ecke};
                        std::sort(s3.begin(), s3.end());
                        for (auto t3 : ea.netz->dreiecke) {
                            std::sort(t3.begin(), t3.end());
                            drauf = drauf || t3 == s3;
                        }
                        if (drauf) { ++jeModell[treffer[ea.treffer].pfad]; }
                    }
                }
            }
            b.netzDoppelt += drauf ? 1 : 0;
        }
        for (const auto& [modell, n] : jeModell) { b.texte.push_back("NETZDOPPELT " + modell + ": " + std::to_string(n) + " nicht erkannte Dreiecke auf seinen sichtbaren Netzen"); }
    }
    return b;
}

void selbstPruefung() {
    const auto rund = [](std::vector<std::pair<std::string, std::string>> kv) {
        const ModellLage l = lageAusSchluesseln(kv);
        double m[3][3];
        lageMatrix(l, m);
        const ModellLage z = lageAusMatrix(m, l.origin);
        return std::make_pair(abweichung(l, z), lageSchluessel(z));
    };
    const auto text = [](const std::vector<std::pair<std::string, std::string>>& kv) {
        std::string s;
        for (const auto& [k, v] : kv) { s += k + "=" + v + " "; }
        return s;
    };
    {
        const auto [w, kv] = rund({{"origin", "10 20 30"}, {"angle", "45"}, {"modelscale", "1.5"}});
        pruefe(w.ort < 1e-9 && w.winkel < 1e-6 && w.skala < 1e-9 && text(kv) == "origin=10 20 30 angle=45 modelscale=1.5 ", "angle 45, modelscale 1.5: " + text(kv));
    }
    {
        const auto [w, kv] = rund({{"origin", "0 0 0"}, {"angles", "30 120 -15"}, {"modelscale_vec", "2 3 0.5"}});
        pruefe(w.winkel < 1e-6 && w.skala < 1e-9 && text(kv) == "origin=0 0 0 angles=30 120 -15 modelscale_vec=2 3 0.5 ", "angles 30 120 -15, modelscale_vec 2 3 0.5: " + text(kv));
    }
    {
        const auto [w, kv] = rund({{"origin", "-45297.8 1902.76 216.41"}, {"modelscale_vec", "-500 500 500"}});
        pruefe(w.winkel < 1e-6 && w.skala < 1e-9 && text(kv) == "origin=-45297.8 1902.76 216.41 modelscale_vec=-500 500 500 ",
               "Spiegelung -500 500 500 bleibt: " + text(kv));
    }
    {
        // -75 -75 75 mit angle -90 ist dieselbe Abbildung wie angle 90, modelscale 75
        const ModellLage a = lageAusSchluesseln({{"origin", "1 2 3"}, {"angle", "-90"}, {"modelscale_vec", "-75 -75 75"}});
        const ModellLage b = lageAusSchluesseln({{"origin", "1 2 3"}, {"angle", "90"}, {"modelscale", "75"}});
        const Abweichung w = abweichung(a, b);
        pruefe(w.winkel < 1e-6 && w.skala < 1e-9, "angle -90 mit -75 -75 75 = angle 90 mit modelscale 75 (dieselbe Matrix)");
    }
    {
        // Nicken 90: Gier und Rollen fallen zusammen - die Matrix bleibt dieselbe
        const auto [w, kv] = rund({{"origin", "0 0 0"}, {"angles", "90 30 0"}});
        pruefe(w.winkel < 1e-4, "angles 90 30 0 (senkrecht): dieselbe Matrix (" + text(kv) + ")");
    }
    {
        const std::vector<std::string> v = modellKandidaten(
            {"models/map_objects/a/b.md3", "models/map_objects/a/c.OBJ", "models/map_objects/x/y.md3", "models/map_objects/a/t.tga", "models/players/k/model.glm"},
            {"models/map_objects/a/b_skin", "textures/system/caulk"});
        pruefe(v.size() == 2 && v[0] == "models/map_objects/a/b.md3" && v[1] == "models/map_objects/a/c.OBJ", "Kandidaten: md3/obj aus den Ordnern der Shader");
    }
    {
        std::vector<ModellDatei> m;
        std::string d = std::string("BHMD") + std::string("\x01\0\0\0\x01\0\0\0", 8);
        const std::string name = "models/a.md3";
        const auto u32 = [&d](std::uint32_t x) { d.append(reinterpret_cast<const char*>(&x), 4); };
        u32(static_cast<std::uint32_t>(name.size()));
        d += name;
        u32(0);
        u32(1);
        u32(1);
        u32(3);
        d += "a/b";
        u32(3);
        u32(1);
        const float p[9] = {0, 0, 0, 1, 0, 0, 0, 1, 0};
        d.append(reinterpret_cast<const char*>(p), sizeof(p));
        u32(0);
        u32(1);
        u32(2);
        pruefe(modellDumpLesen(d, m) && m.size() == 1 && m[0].geladen && m[0].netze.size() == 1 && m[0].netze[0].shader == "a/b" &&
                   m[0].netze[0].punkte[1][0] == 1.0F && m[0].netze[0].dreiecke[0][2] == 2,
               "Dump: ein Modell, ein Netz mit drei Ecken");
        pruefe(!modellDumpLesen(d.substr(0, d.size() - 2), m), "Dump abgeschnitten: abgelehnt");
        // Stufe 8b Punkt 8: der Index
        pruefe(modellDumpLesen(d, m) && m.size() == 1, "Dump erneut gelesen (fuer den Index)");
        const ModellIndexEintrag ie = modellIndexEintrag(m[0], "pak0.pk3|123|456");
        std::vector<ModellIndexEintrag> idx{ie};
        ModellDatei andere;
        andere.pfad = "models/x/y.md3";
        andere.geladen = true;
        ModellNetz an;
        an.shader = "models/x/Haut.tga";
        an.punkte = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 1, 0}};
        an.dreiecke = {{0, 1, 2}, {1, 3, 2}};
        andere.netze.push_back(an);
        idx.push_back(modellIndexEintrag(andere, "x"));
        ModellDatei kaputt;
        kaputt.pfad = "models/z/kaputt.md3";
        idx.push_back(modellIndexEintrag(kaputt, "z"));
        std::vector<ModellIndexEintrag> zurueck;
        pruefe(modellIndexLesen(modellIndexSchreiben(idx), zurueck) && zurueck.size() == 3 && zurueck[0].schluessel == "pak0.pk3|123|456" &&
                   zurueck[0].netze.size() == 1 && zurueck[0].netze[0].punkte == 3 && zurueck[0].netze[0].signatur == ie.netze[0].signatur &&
                   zurueck[1].netze[0].shader == "models/x/haut" && !zurueck[2].geladen,
               "Index: schreiben und lesen gibt dieselben Eintraege (Shader klein, ohne Endung)");
        pruefe(!modellIndexLesen("BHMI\t1\nM\tmodels/a.md3\tk\t1\t2\nN\t3\t0\ta\n", zurueck), "Index abgeschnitten: abgelehnt");
        BspSuchmerkmale b;
        b.shader = {"textures/system/caulk"};
        std::vector<std::string> alle{"models/a.md3", "models/x/y.md3", "models/z/kaputt.md3"};
        pruefe(modellKandidatenMitIndex(alle, b, idx).empty(), "Index: weder Signatur noch Shader - kein Kandidat");
        b.suppen = {{3, ie.netze[0].signatur}};
        auto k1 = modellKandidatenMitIndex(alle, b, idx);
        pruefe(k1.size() == 1 && k1[0] == "models/a.md3", "Index: gleiche Eckenzahl und Dreiecksmenge wie eine Dreiecksflaeche - Kandidat (Durchgang 1)");
        b.suppen.clear();
        b.shader = {"models/x/haut", "textures/system/caulk"};
        auto k2 = modellKandidatenMitIndex(alle, b, idx);
        pruefe(k2.size() == 1 && k2[0] == "models/x/y.md3", "Index: Shader eines Netzes in der .bsp - Kandidat (Durchgang 2, forcemeta), Ordner x zusaetzlich nach der Ordnerregel");
    }
    {
        // Zwei Dreiecke eines Quadrats (q3map2-Reihenfolge: im Uhrzeigersinn von vorn, vorn = +z)
        // -> ein Vieleck mit 4 Ecken -> ein Pinsel mit 6 Seiten, vorn die Flaeche auf z = 8
        RueckErgebnisDreieck a;
        RueckErgebnisDreieck b;
        const double q[4][3] = {{0, 0, 8}, {64, 0, 8}, {64, 64, 8}, {0, 64, 8}};
        const int ia[3] = {0, 2, 1};
        const int ib[3] = {0, 3, 2};
        for (int k = 0; k < 3; ++k) {
            for (int c = 0; c < 3; ++c) {
                a.p[k][c] = q[ia[k]][c];
                b.p[k][c] = q[ib[k]][c];
            }
            a.st[k][0] = q[ia[k]][0] / 64.0;
            a.st[k][1] = q[ia[k]][1] / 64.0;
            b.st[k][0] = q[ib[k]][0] / 64.0;
            b.st[k][1] = q[ib[k]][1] / 64.0;
        }
        a.shader = b.shader = "textures/test/x";
        a.flaeche = b.flaeche = 7;
        const std::vector<ModellVieleck> v = unerkannteVielecke({a, b});
        pruefe(v.size() == 1 && v[0].punkte.size() == 4 && std::fabs(v[0].normale[2] - 1.0) < 1e-9 && std::fabs(v[0].stS[0] - 1.0 / 64.0) < 1e-9 &&
                   std::fabs(v[0].stS[3]) < 1e-9,
               "zwei Dreiecke eines Quadrats: ein Vieleck mit 4 Ecken, Normale +z, s = x / 64");
        Kontext kx;
        kx.format = PinselFormat::Quake3BP;
        const std::shared_ptr<Pinsel> p = v.empty() ? nullptr : vieleckPinsel(v[0], 2.0, "textures/system/nodraw", kx);
        int tragen = 0;
        double zmin = 1e9;
        double zmax = -1e9;
        if (p) {
            (void)p->entartet(kx);   // baut die Wicklungen (bRep)
            for (std::size_t i = 0; i < p->anzahl(); ++i) {
                tragen += (*p)[i].traegtBei() ? 1 : 0;
                for (std::size_t k = 0; k < (*p)[i].wicklung().numpoints; ++k) {
                    zmin = std::min(zmin, (*p)[i].wicklung()[k].vertex.z());
                    zmax = std::max(zmax, (*p)[i].wicklung()[k].vertex.z());
                }
            }
        }
        pruefe(p != nullptr && p->anzahl() == 6 && tragen == 6 && std::fabs(zmax - 8.0) < 1e-6 && std::fabs(zmin - 6.0) < 1e-6 && p->istDetail() &&
                   (*p)[0].shader() == "textures/test/x" && (*p)[1].shader() == "textures/system/nodraw",
               "Vieleck-Pinsel: 6 Seiten mit Flaeche, z 6..8, vorn der Shader, sonst nodraw, detail");
        // OBJBRUSH: die Texturkoordinaten, die der Editor an den Ecken der Vorderseite zeichnet, sind die der Zeichenecken der .bsp
        // (s = x / 64, t = y / 64) - in jedem Kartenformat. Bild 256 x 128 (nicht quadratisch, nicht das Ersatzbild 64 x 64).
        struct Bild256 final : TexturGroessen {
            [[nodiscard]] std::pair<std::size_t, std::size_t> groesse(const std::string&) const override { return {256, 128}; }
        };
        static const Bild256 bild;
        const char* namen[3] = {"axiale Projektion", "Brush Primitives", "Valve 220"};
        const PinselFormat formate[3] = {PinselFormat::Quake3, PinselFormat::Quake3BP, PinselFormat::Quake3Valve220};
        for (int f = 0; f < 3 && !v.empty(); ++f) {
            Kontext kf;
            kf.format = formate[f];
            kf.texturen = &bild;
            const std::shared_ptr<Pinsel> pf = vieleckPinsel(v[0], 2.0, "textures/system/nodraw", kf);
            double groesster = -1.0;
            if (pf) {
                (void)pf->entartet(kf);
                for (std::size_t i = 0; i < pf->anzahl(); ++i) {
                    if ((*pf)[i].shader() != "textures/test/x") { continue; }
                    (*pf)[i].texturkoordinatenSetzen(kf);
                    const Wicklung& w = (*pf)[i].wicklung();
                    for (std::size_t n = 0; n < w.numpoints; ++n) {
                        const double fs = static_cast<double>(w[n].texcoord[0]) - w[n].vertex.x() / 64.0;
                        const double ft = static_cast<double>(w[n].texcoord[1]) - w[n].vertex.y() / 64.0;
                        groesster = std::max(groesster, std::max(std::fabs(fs - std::round(fs)), std::fabs(ft - std::round(ft))));
                    }
                }
            }
            std::printf("      Vieleck-Pinsel %s: groesster Fehler der st an den Ecken %.5f\n", namen[f], groesster);
            pruefe(groesster >= 0.0 && groesster < 1e-4, std::string("Vieleck-Pinsel, ") + namen[f] + ": die Texturkoordinaten der Vorderseite sind die der .bsp");
        }
    }
}

// --- BSPRUECK (rc615): falsche Treffer aus kleinen Netzen und aus Modellen, die nur ein Netz mit dem echten teilen -----------
//
// Eine kleine RBSP im Speicher: je Flaeche eine Dreiecksflaeche (MST_TRIANGLE_SOUP) mit Shader, Ecken (xyz, st) und Dreiecken in
// der Reihenfolge, in der InsertModel sie setzt (Ecke = origin + R(angles) * S(modelscale) * Modellpunkt), Modell 0 mit allen
// Flaechen und den Grenzen der Welt.
struct TestFlaeche {
    std::string shader;
    std::vector<std::array<float, 3>> p;
    std::vector<std::array<float, 2>> st;
    std::vector<std::uint32_t> idx;
};

// weltFlaechen: so viele Flaechen gehoeren zu Modell 0, die uebrigen zu Modell 1 (*1); mehrEntitaeten: weitere Entitaeten (Text)
std::string testBsp(const std::vector<TestFlaeche>& flaechen, const float welt[6], std::size_t weltFlaechen = static_cast<std::size_t>(-1),
                    const std::string& mehrEntitaeten = std::string()) {
    std::vector<std::string> L(18);
    L[0] = std::string("{\n\"classname\" \"worldspawn\"\n}\n") + mehrEntitaeten + '\0';
    std::vector<std::string> namen;
    const auto u32 = [](std::string& s, std::uint32_t x) { s.append(reinterpret_cast<const char*>(&x), 4); };
    const auto f32 = [](std::string& s, float x) { s.append(reinterpret_cast<const char*>(&x), 4); };
    int ersteEcke = 0;
    int ersterIndex = 0;
    for (const TestFlaeche& f : flaechen) {
        int sh = static_cast<int>(std::find(namen.begin(), namen.end(), f.shader) - namen.begin());
        if (sh == static_cast<int>(namen.size())) { namen.push_back(f.shader); }
        for (std::size_t i = 0; i < f.p.size(); ++i) {   // drawVert_t (RBSP): xyz, st, lightmap[4][2], normal, color[4][4] = 80 Byte
            for (const float x : f.p[i]) { f32(L[10], x); }
            f32(L[10], i < f.st.size() ? f.st[i][0] : 0.0F);
            f32(L[10], i < f.st.size() ? f.st[i][1] : 0.0F);
            L[10].append(60, '\0');
        }
        for (const std::uint32_t x : f.idx) { u32(L[11], x); }
        std::string s;   // dsurface_t (RBSP), 148 Byte
        u32(s, static_cast<std::uint32_t>(sh));
        u32(s, 0xFFFFFFFFU);   // fogNum -1
        u32(s, 3);             // MST_TRIANGLE_SOUP
        u32(s, static_cast<std::uint32_t>(ersteEcke));
        u32(s, static_cast<std::uint32_t>(f.p.size()));
        u32(s, static_cast<std::uint32_t>(ersterIndex));
        u32(s, static_cast<std::uint32_t>(f.idx.size()));
        s.append(148 - s.size(), '\0');
        L[13] += s;
        ersteEcke += static_cast<int>(f.p.size());
        ersterIndex += static_cast<int>(f.idx.size());
    }
    for (const std::string& n : namen) {
        std::string s = n;
        s.resize(64, '\0');
        u32(s, 0);
        u32(s, 1);
        L[1] += s;
    }
    const std::size_t n0 = std::min(weltFlaechen, flaechen.size());
    for (int k = 0; k < 6; ++k) { f32(L[7], welt[k]); }
    u32(L[7], 0);
    u32(L[7], static_cast<std::uint32_t>(n0));
    u32(L[7], 0);
    u32(L[7], 0);
    if (n0 < flaechen.size()) {   // Modell 1
        for (int k = 0; k < 6; ++k) { f32(L[7], welt[k]); }
        u32(L[7], static_cast<std::uint32_t>(n0));
        u32(L[7], static_cast<std::uint32_t>(flaechen.size() - n0));
        u32(L[7], 0);
        u32(L[7], 0);
    }
    std::string d = "RBSP";
    u32(d, 1);
    std::size_t ofs = 8 + 18 * 8;
    for (const std::string& l : L) {
        u32(d, static_cast<std::uint32_t>(ofs));
        u32(d, static_cast<std::uint32_t>(l.size()));
        ofs += (l.size() + 3) & ~static_cast<std::size_t>(3);
    }
    for (const std::string& l : L) {
        d += l;
        d.append(((l.size() + 3) & ~static_cast<std::size_t>(3)) - l.size(), '\0');
    }
    return d;
}

ModellNetz testNetz(const std::string& shader, std::vector<std::array<float, 3>> p, std::vector<std::array<std::uint32_t, 3>> dr) {
    ModellNetz n;
    n.shader = shader;
    for (const auto& x : p) { n.st.push_back({x[0] / 64.0F, x[1] / 64.0F + x[2] / 128.0F}); }
    n.punkte = std::move(p);
    n.dreiecke = std::move(dr);
    return n;
}
ModellNetz quader(const std::string& shader, float hx, float hy, float hz) {
    return testNetz(shader, {{-hx, -hy, -hz}, {hx, -hy, -hz}, {hx, hy, -hz}, {-hx, hy, -hz}, {-hx, -hy, hz}, {hx, -hy, hz}, {hx, hy, hz}, {-hx, hy, hz}},
                    {{0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7}, {0, 1, 5}, {0, 5, 4}, {1, 2, 6}, {1, 6, 5}, {2, 3, 7}, {2, 7, 6}, {3, 0, 4}, {3, 4, 7}});
}
// Die Flaeche, die q3map2 aus dem Netz n an der Lage l macht (shader: wie in der .bsp, etwa nach _remap)
TestFlaeche eingebacken(const ModellNetz& n, const ModellLage& l, const std::string& shader) {
    double M[3][3];
    lageMatrix(l, M);
    TestFlaeche f;
    f.shader = shader;
    for (std::size_t i = 0; i < n.punkte.size(); ++i) {
        const auto& p = n.punkte[i];
        f.p.push_back({static_cast<float>(l.origin[0] + M[0][0] * p[0] + M[0][1] * p[1] + M[0][2] * p[2]),
                       static_cast<float>(l.origin[1] + M[1][0] * p[0] + M[1][1] * p[1] + M[1][2] * p[2]),
                       static_cast<float>(l.origin[2] + M[2][0] * p[0] + M[2][1] * p[1] + M[2][2] * p[2])});
        f.st.push_back(n.st[i]);
    }
    for (const auto& d : n.dreiecke) {
        for (const std::uint32_t x : d) { f.idx.push_back(x); }
    }
    return f;
}

void falscheTreffer() {
    const auto lage = [](double x, double y, double z, double gier, double skala) {
        ModellLage l;
        l.origin[0] = x;
        l.origin[1] = y;
        l.origin[2] = z;
        l.winkel[1] = gier;
        l.skala[0] = l.skala[1] = l.skala[2] = skala;
        return l;
    };
    const auto modell = [](const std::string& pfad, std::vector<ModellNetz> netze) {
        ModellDatei m;
        m.pfad = pfad;
        m.geladen = true;
        m.netze = std::move(netze);
        return m;
    };
    const ModellNetz pyramide = testNetz("models/test/kiste_deckel", {{-10, -10, 0}, {10, -10, 0}, {10, 10, 0}, {-10, 10, 0}, {0, 0, 14}},
                                         {{0, 2, 1}, {0, 3, 2}, {0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}});
    const ModellNetz oktaeder = testNetz("models/test/ysal", {{6, 0, 0}, {-6, 0, 0}, {0, 4, 0}, {0, -4, 0}, {0, 0, 9}, {0, 0, -9}},
                                         {{0, 2, 4}, {2, 1, 4}, {1, 3, 4}, {3, 0, 4}, {2, 0, 5}, {1, 2, 5}, {3, 1, 5}, {0, 3, 5}});
    // Ein Dreieck und ein Viereck (die Netze, aus denen ein Modell bisher irgendwohin kam: beam_statue, raven_cockpit)
    const ModellNetz kristall = testNetz("textures/test/kristall", {{0, 0, 0}, {5, 3, 1}, {2, 6, 8}}, {{0, 1, 2}});
    const ModellNetz schirm = testNetz("models/test/cockpit_schirm", {{20, -3, 4}, {20, 3, 4}, {22, 3, 9}, {22, -3, 9}}, {{0, 1, 2}, {0, 2, 3}});
    const ModellNetz schildNetz = testNetz("models/test/schild", {{-16, 0, -8}, {16, 0, -8}, {16, 0, 8}, {-16, 0, 8}}, {{0, 1, 2}, {0, 2, 3}});
    std::vector<ModellDatei> modelle;
    modelle.push_back(modell("models/test/cockpit.md3", {quader("models/test/cockpit_innen", 30, 60, 20), schirm}));
    modelle.push_back(modell("models/test/flagge.md3", {oktaeder, quader("models/test/stange", 2, 2, 60)}));   // vor ysal.md3
    modelle.push_back(modell("models/test/kiste.md3", {quader("models/test/kiste", 16, 24, 8), pyramide}));
    modelle.push_back(modell("models/test/schild.md3", {schildNetz}));
    modelle.push_back(modell("models/test/statue.md3", {quader("models/test/statue", 40, 40, 100), kristall, kristall}));
    modelle.push_back(modell("models/test/ysal.md3", {oktaeder}));
    // Die .bsp: kiste (echt, angle 45, modelscale 1.5), ysal (echt, angle 30 - flagge.md3 teilt nur ihr Netz), schild (echt, ganz
    // flach, angle 90, modelscale 2), dazu ein einzelnes Dreieck (Boden) und ein Viereck (Himmel), die zu keinem Modell gehoeren
    std::vector<TestFlaeche> fl;
    const ModellLage kisteLage = lage(100, 200, 50, 45, 1.5);
    fl.push_back(eingebacken(modelle[2].netze[0], kisteLage, "models/test/kiste"));
    fl.push_back(eingebacken(pyramide, kisteLage, "models/test/kiste_deckel"));
    fl.push_back(eingebacken(oktaeder, lage(-300, 50, 20, 30, 1), "models/test/ysal"));
    fl.push_back(eingebacken(schildNetz, lage(0, -400, 64, 90, 2), "models/test/schild"));
    fl.push_back({"textures/test/boden", {{500, 0, 0}, {800, 0, 0}, {500, 400, 30}}, {{0, 0}, {1, 0}, {0, 1}}, {0, 1, 2}});
    fl.push_back({"textures/test/himmel", {{-256, -128, 900}, {256, -128, 900}, {256, 128, 900}, {-256, 128, 900}}, {{0, 0}, {8, 0}, {8, 4}, {0, 4}}, {0, 1, 2, 0, 2, 3}});
    const float welt[6] = {-1024, -1024, -256, 1024, 1024, 1024};
    const std::string bsp = testBsp(fl, welt);
    const RueckErgebnis e = modelleZurueckgewinnen(bsp, modelle, RueckOptionen{});
    std::map<std::string, std::string> schluessel;
    std::string alle;
    for (const ModellTreffer& t : e.treffer) {
        std::string s;
        for (const auto& [k, v] : trefferSchluessel(t)) {
            if (k != "classname" && k != "model") { s += k + "=" + v + " "; }
        }
        schluessel[t.pfad] = s;
        alle += t.pfad + " " + s + "(" + std::to_string(t.netzeGefunden) + "/" + std::to_string(t.netzeGesamt) + " Netze); ";
    }
    std::printf("      BSPRUECK: %zu Treffer: %s\n", e.treffer.size(), alle.c_str());
    pruefe(schluessel["models/test/kiste.md3"] == "origin=100 200 50 angle=45 modelscale=1.5 ", "BSPRUECK: echter Treffer kiste.md3 genau (angle 45, modelscale 1.5)");
    pruefe(schluessel.count("models/test/statue.md3") == 0, "BSPRUECK: statue.md3 nicht aus einem einzelnen Dreieck (eins von drei Netzen) - ein Dreieck passt affin auf jedes");
    pruefe(schluessel.count("models/test/cockpit.md3") == 0, "BSPRUECK: cockpit.md3 nicht aus einem Viereck (die Skalierung senkrecht dazu waere erfunden)");
    pruefe(schluessel.count("models/test/flagge.md3") == 0 && schluessel["models/test/ysal.md3"] == "origin=-300 50 20 angle=30 ",
           "BSPRUECK: das Ysalamiri ist ysal.md3, nicht flagge.md3 (deren Stange steht nicht in der .bsp)");
    pruefe(schluessel["models/test/schild.md3"] == "origin=0 -400 64 angle=90 modelscale=2 ", "BSPRUECK: echtes flaches Modell schild.md3 bleibt (alle Netze, Shader wie in der .bsp)");
    pruefe(e.treffer.size() == 3, "BSPRUECK: genau die drei echten Treffer");
    const DeckungsBefund d = deckungPruefen(bsp, modelle, e.treffer, &e.unerkannteDreiecke);
    for (const std::string& t : d.texte) { std::printf("      VERLETZT %s\n", t.c_str()); }
    pruefe(d.geprueft == static_cast<int>(e.treffer.size()) && d.verletzt == 0 && d.doppelt == 0 && d.netzDoppelt == 0,
           "BSPRUECK: jeder Treffer deckt seine Flaechen, zeigt nichts, was die .bsp nicht hat, bleibt in ihren Grenzen, keiner doppelt");
    // Ein Netz mit einem Shader, den q3map2 nicht setzt (surfaceparm nodraw), darf fehlen: kiste mit einer Kollisionshuelle
    std::vector<ModellDatei> mitHuelle = modelle;
    mitHuelle[2].netze.push_back(quader("models/test/kiste_huelle", 18, 26, 10));
    RueckOptionen o;
    pruefe(modelleZurueckgewinnen(bsp, mitHuelle, o).treffer.size() == 2, "BSPRUECK: kiste mit einem Netz, das nicht in der .bsp steht (Shader ohne nodraw) - kein Treffer");
    o.nichtGesetzt.insert("models/test/kiste_huelle");
    const RueckErgebnis e2 = modelleZurueckgewinnen(bsp, mitHuelle, o);
    bool kiste = false;
    for (const ModellTreffer& t : e2.treffer) { kiste = kiste || t.pfad == "models/test/kiste.md3"; }
    pruefe(kiste && e2.treffer.size() == 3, "BSPRUECK: dieselbe kiste, die Huelle mit nodraw-Shader (nichtGesetzt) - Treffer");
}

// BSPRUECK Teil 2: ein Modell, ein misc_model. Das Glas von fenster.md3 steht als Dreiecksflaeche in der .bsp, wie InsertModel sie
// setzt (erster Durchgang), der Rahmen ist mit einem anderen Dreieck seines Shaders zu einer Flaeche verschmolzen (zweiter Durchgang,
// forcemeta) - bis rc615 zwei misc_model an derselben Stelle: einer mit dem Glas und dem Rahmen auf nodraw, einer mit spawnflags 4
// und beiden Netzen, im neuen Bau das Glas doppelt (mp/duel4, mp/ffa1, vjun3: vjun/window.md3; mp/ffa3 cache.md3).
void einModellEinTreffer() {
    const ModellNetz glas = testNetz("models/test/fenster_glas", {{-10, -10, 0}, {10, -10, 0}, {10, 10, 0}, {-10, 10, 0}, {0, 0, 14}},
                                     {{0, 2, 1}, {0, 3, 2}, {0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}});
    ModellNetz rahmen = quader("models/test/fenster_rahmen", 12, 12, 12);
    for (auto& p : rahmen.punkte) { p[2] += 30.0F; }
    ModellDatei fenster;
    fenster.pfad = "models/test/fenster.md3";
    fenster.geladen = true;
    fenster.netze = {rahmen, glas};
    ModellLage l;
    l.origin[0] = 40;
    l.origin[1] = -60;
    l.origin[2] = 16;
    l.winkel[1] = 30;
    std::vector<TestFlaeche> fl;
    fl.push_back(eingebacken(glas, l, "models/test/fenster_glas"));
    TestFlaeche verschmolzen = eingebacken(rahmen, l, "models/test/fenster_rahmen");
    for (const auto& p : std::vector<std::array<float, 3>>{{300, 300, 0}, {340, 300, 0}, {300, 340, 8}}) {
        verschmolzen.p.push_back(p);
        verschmolzen.st.push_back({p[0] / 64.0F, p[1] / 64.0F});
    }
    for (const std::uint32_t x : {8U, 9U, 10U}) { verschmolzen.idx.push_back(x); }
    fl.push_back(verschmolzen);
    const float welt[6] = {-512, -512, -256, 512, 512, 512};
    const std::string bsp = testBsp(fl, welt);
    const std::vector<ModellDatei> modelle{fenster};
    const RueckErgebnis e = modelleZurueckgewinnen(bsp, modelle, RueckOptionen{});
    std::string alle;
    for (const ModellTreffer& t : e.treffer) {
        alle += "[";
        for (const auto& [k, v] : trefferSchluessel(t)) {
            if (k != "classname" && k != "model") { alle += k + "=" + v + " "; }
        }
        alle += "(" + std::to_string(t.netzeGefunden) + "/" + std::to_string(t.netzeGesamt) + " Netze)] ";
    }
    std::printf("      BSPRUECK Teil 2: %zu Treffer: %s\n", e.treffer.size(), alle.c_str());
    pruefe(e.treffer.size() == 1 && alle == "[origin=40 -60 16 angle=30 spawnflags=4 (2/2 Netze)] ",
           "BSPRUECK Teil 2: Glas im ersten, Rahmen im zweiten Durchgang - ein misc_model mit beiden Netzen (spawnflags 4, kein _remap)");
    const DeckungsBefund d = deckungPruefen(bsp, modelle, e.treffer, &e.unerkannteDreiecke);
    for (const std::string& t : d.texte) { std::printf("      %s\n", t.c_str()); }
    pruefe(d.verletzt == 0 && d.doppelt == 0 && d.netzDoppelt == 0, "BSPRUECK Teil 2: kein misc_model doppelt, jeder deckt die .bsp");

    // Gedrehte Eckenfolge (crystal_blue auf mp/ffa4): das Viereck von kristall2.md3 steht mit denselben Ecken und Dreiecken in der
    // .bsp, die Ecken aber in anderer Reihenfolge - die Signatur des ersten Durchgangs passt nicht. Die Spitze (Pyramide) bestimmt die
    // Lage; teilt das Viereck ihren Shader, laesst es sich nicht verstecken: bis rc615 stand es als misc_model-Netz und als nicht
    // erkannte Flaeche (duenner Pinsel) zweimal da.
    const ModellNetz spitze = testNetz("models/test/kristall2", {{-6, -6, 0}, {6, -6, 0}, {6, 6, 0}, {-6, 6, 0}, {0, 0, 20}},
                                       {{0, 2, 1}, {0, 3, 2}, {0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}});
    const ModellNetz platte = testNetz("models/test/kristall2", {{10, -4, 0}, {18, -4, 2}, {18, 4, 2}, {10, 4, 0}}, {{0, 1, 2}, {0, 2, 3}});
    ModellDatei kristall;
    kristall.pfad = "models/test/kristall2.md3";
    kristall.geladen = true;
    kristall.netze = {spitze, platte};
    ModellLage lk;
    lk.origin[0] = -120;
    lk.origin[1] = 80;
    lk.origin[2] = 40;
    lk.winkel[1] = 60;
    std::vector<TestFlaeche> fk;
    fk.push_back(eingebacken(spitze, lk, "models/test/kristall2"));
    const TestFlaeche p0 = eingebacken(platte, lk, "models/test/kristall2");
    TestFlaeche gedreht;   // Ecke v der Flaeche = Ecke P[v] des Netzes, P = 1 2 0 3
    gedreht.shader = p0.shader;
    const std::uint32_t P[4] = {1, 2, 0, 3};
    const std::uint32_t Q[4] = {2, 0, 1, 3};   // Ecke des Netzes -> Ecke der Flaeche
    for (const std::uint32_t v : P) {
        gedreht.p.push_back(p0.p[v]);
        gedreht.st.push_back(p0.st[v]);
    }
    for (const std::uint32_t x : p0.idx) { gedreht.idx.push_back(Q[x]); }
    fk.push_back(gedreht);
    const std::string bspK = testBsp(fk, welt);
    const std::vector<ModellDatei> modelleK{kristall};
    const RueckErgebnis ek = modelleZurueckgewinnen(bspK, modelleK, RueckOptionen{});
    const DeckungsBefund dk = deckungPruefen(bspK, modelleK, ek.treffer, &ek.unerkannteDreiecke);
    for (const std::string& t : dk.texte) { std::printf("      %s\n", t.c_str()); }
    std::printf("      BSPRUECK Teil 2 (gedrehte Ecken): %zu Treffer, %d/%d Netze, %zu Flaechen, %zu nicht erkannte Dreiecke\n", ek.treffer.size(),
                ek.treffer.empty() ? 0 : ek.treffer[0].netzeGefunden, ek.treffer.empty() ? 0 : ek.treffer[0].netzeGesamt, ek.treffer.empty() ? 0U : ek.treffer[0].flaechen.size(),
                ek.unerkannteDreiecke.size());
    pruefe(ek.treffer.size() == 1 && ek.treffer[0].flaechen.size() == 2 && ek.treffer[0].netzeGefunden == 2 && ek.unerkannteDreiecke.empty() && dk.netzDoppelt == 0 &&
               dk.verletzt == 0,
           "BSPRUECK Teil 2: das Viereck mit gedrehter Eckenfolge gehoert zum misc_model, nicht als nicht erkannte Flaeche ein zweites Mal");
}

// BSPRUECK Teil 3: misc_model in einer Brush-Entity. q3map2 backt einen misc_model mit "target" in die Brush-Entity mit diesem
// targetname ein, mit origin minus deren origin (model.cpp AddTriangleModels); in der .bsp stehen seine Dreiecke in deren Untermodell,
// in deren Koordinaten. Zurueck gehoert also der origin der Brush-Entity dazu und "target" - der erste Durchgang tat es, der zweite
// (forcemeta) bis rc615 nicht: der misc_model stand um den origin der Tuer versetzt in der Welt, ohne target, und der neue Bau haette
// ihn in die Welt statt in die Tuer gebacken.
void untermodell() {
    const ModellNetz kasten = quader("models/test/tuergriff", 6, 10, 14);
    const ModellNetz platte = testNetz("models/test/tuerschild", {{-8, -4, 0}, {8, -4, 0}, {8, 4, 0}, {-8, 4, 0}, {0, 0, 6}},
                                       {{0, 2, 1}, {0, 3, 2}, {0, 1, 4}, {1, 2, 4}, {2, 3, 4}, {3, 0, 4}});
    ModellDatei griff;   // zweiter Durchgang: mit einem Dreieck seines Shaders zu einer Flaeche verschmolzen
    griff.pfad = "models/test/tuergriff.md3";
    griff.geladen = true;
    griff.netze = {kasten};
    ModellDatei schild;   // erster Durchgang: als Dreiecksflaeche, wie InsertModel sie setzt
    schild.pfad = "models/test/tuerschild.md3";
    schild.geladen = true;
    schild.netze = {platte};
    // die Tuer: origin 300 -40 64, targetname tuer1; die Modelle stehen in der Karte bei 310 -40 80 (angle 90) und 300 -20 100
    const double tuer[3] = {300, -40, 64};
    ModellLage lg;
    lg.origin[0] = 310 - tuer[0];
    lg.origin[1] = -40 - tuer[1];
    lg.origin[2] = 80 - tuer[2];
    lg.winkel[1] = 90;
    ModellLage ls;
    ls.origin[0] = 300 - tuer[0];
    ls.origin[1] = -20 - tuer[1];
    ls.origin[2] = 100 - tuer[2];
    std::vector<TestFlaeche> fl;
    fl.push_back({"textures/test/boden", {{-256, -256, 0}, {256, -256, 0}, {256, 256, 0}, {-256, 256, 0}}, {{0, 0}, {4, 0}, {4, 4}, {0, 4}}, {0, 2, 1, 0, 3, 2}});
    TestFlaeche verschmolzen = eingebacken(kasten, lg, "models/test/tuergriff");
    for (const auto& q : std::vector<std::array<float, 3>>{{40, 40, 0}, {60, 40, 0}, {40, 60, 4}}) {
        verschmolzen.p.push_back(q);
        verschmolzen.st.push_back({q[0] / 64.0F, q[1] / 64.0F});
    }
    for (const std::uint32_t x : {8U, 9U, 10U}) { verschmolzen.idx.push_back(x); }
    fl.push_back(verschmolzen);
    fl.push_back(eingebacken(platte, ls, "models/test/tuerschild"));
    const float welt[6] = {-512, -512, -256, 512, 512, 512};
    const std::string bsp = testBsp(fl, welt, 1, "{\n\"classname\" \"func_door\"\n\"model\" \"*1\"\n\"origin\" \"300 -40 64\"\n\"targetname\" \"tuer1\"\n}\n");
    const std::vector<ModellDatei> modelle{griff, schild};
    const RueckErgebnis e = modelleZurueckgewinnen(bsp, modelle, RueckOptionen{});
    std::map<std::string, std::string> schluessel;
    std::string alle;
    for (const ModellTreffer& t : e.treffer) {
        std::string s;
        for (const auto& [k, v] : trefferSchluessel(t)) {
            if (k != "classname" && k != "model") { s += k + "=" + v + " "; }
        }
        schluessel[t.pfad] = s;
        alle += t.pfad + " " + s + "*" + std::to_string(t.bspModell) + "; ";
    }
    std::printf("      BSPRUECK Teil 3: %zu Treffer: %s\n", e.treffer.size(), alle.c_str());
    pruefe(schluessel["models/test/tuerschild.md3"] == "origin=300 -20 100 target=tuer1 ", "BSPRUECK Teil 3: erster Durchgang in der Tuer - origin in der Karte, target tuer1");
    pruefe(schluessel["models/test/tuergriff.md3"] == "origin=310 -40 80 angle=90 target=tuer1 spawnflags=4 ",
           "BSPRUECK Teil 3: zweiter Durchgang (forcemeta) in der Tuer - origin in der Karte (mit dem origin der Tuer), target tuer1");
    const DeckungsBefund d = deckungPruefen(bsp, modelle, e.treffer, &e.unerkannteDreiecke);
    for (const std::string& t : d.texte) { std::printf("      VERLETZT %s\n", t.c_str()); }
    pruefe(d.verletzt == 0 && d.doppelt == 0 && d.netzDoppelt == 0, "BSPRUECK Teil 3: beide decken ihre Flaechen dort, wo die Tuer sie zeigt");
}

}  // namespace

int main(int argc, char** argv) {
    // Stufe 8b Punkt 8: kartemodellrueck --alle <karte.bsp> <alle.bhmd> [<quelle.map>] - der
    // Dump enthaelt ALLE Modelle des Spiels; daraus der Index, die Kandidaten wie im Editor
    // (Ordnerregel + Index) und nur mit ihnen die Suche.
    const bool alleModelle = argc >= 2 && std::strcmp(argv[1], "--alle") == 0;
    if (alleModelle) {
        --argc;
        ++argv;
    }
    if (argc < 3) {
        selbstPruefung();
        falscheTreffer();
        einModellEinTreffer();
        untermodell();
        std::printf("kartemodellrueck: %d Pruefungen, %d Fehlschlaege\n", g_pruefungen, g_fehler);
        return g_fehler == 0 ? 0 : 1;
    }
    std::vector<ModellDatei> modelle;
    if (!modellDumpLesen(lies(argv[2]), modelle)) {
        std::printf("Dump nicht lesbar: %s\n", argv[2]);
        return 2;
    }
    const std::string bsp = lies(argv[1]);
    if (alleModelle) {
        using Uhr = std::chrono::steady_clock;
        const auto t0 = Uhr::now();
        std::vector<ModellIndexEintrag> index;
        for (const ModellDatei& m : modelle) { index.push_back(modellIndexEintrag(m, "-")); }
        const std::string text = modellIndexSchreiben(index);
        const auto t1 = Uhr::now();
        std::vector<ModellIndexEintrag> gelesen;
        const bool ok = modellIndexLesen(text, gelesen);
        const auto t2 = Uhr::now();
        const BspSuchmerkmale mk = bspSuchmerkmale(bsp);
        std::vector<std::string> pfade;
        for (const ModellDatei& m : modelle) { pfade.push_back(m.pfad); }
        const std::vector<std::string> ordner = modellKandidaten(pfade, mk.shader);
        const std::vector<std::string> kand = modellKandidatenMitIndex(pfade, mk, gelesen);
        const auto t3 = Uhr::now();
        std::set<std::string> k(kand.begin(), kand.end());
        std::vector<ModellDatei> auswahl;
        std::size_t geladen = 0;
        for (const ModellDatei& m : modelle) {
            geladen += m.geladen ? 1U : 0U;
            if (k.count(m.pfad) != 0) { auswahl.push_back(m); }
        }
        const auto ms = [](Uhr::duration d) { return std::chrono::duration<double, std::milli>(d).count(); };
        std::printf("Alle Modelle: %zu (geladen %zu), Index %zu Byte, bauen %.1f ms, lesen %.1f ms (%s), Kandidaten Ordnerregel %zu, mit Index %zu (%.1f ms)\n",
                    modelle.size(), geladen, text.size(), ms(t1 - t0), ms(t2 - t1), ok ? "ok" : "FEHLER", ordner.size(), kand.size(), ms(t3 - t2));
        modelle = std::move(auswahl);
    }
    const auto suchStart = std::chrono::steady_clock::now();
    RueckOptionen o;
    const RueckErgebnis e = modelleZurueckgewinnen(bsp, modelle, o);
    std::printf("Modelle im Dump: %zu, Dreiecksflaechen: %zu, Treffer: %zu, nicht erkannte Flaechen: %zu, Suche %.2f s\n", modelle.size(), e.dreiecksflaechen,
                e.treffer.size(), e.unerkannt.size(), std::chrono::duration<double>(std::chrono::steady_clock::now() - suchStart).count());
    double maxRest = 0;
    for (const ModellTreffer& t : e.treffer) { maxRest = std::max(maxRest, t.maxFehler); }
    std::printf("groesster Eckenfehler eines Treffers: %.5f\n", maxRest);
    {
        const DeckungsBefund d = deckungPruefen(bsp, modelle, e.treffer, &e.unerkannteDreiecke);
        std::printf("Deckung: %d Treffer geprueft, %d verletzt, %d doppelt, %d nicht erkannte Dreiecke doppelt\n", d.geprueft, d.verletzt, d.doppelt, d.netzDoppelt);
        for (const std::string& t : d.texte) {
            std::printf(t.compare(0, 7, "DOPPELT") == 0 || t.compare(0, 11, "NETZDOPPELT") == 0 ? "  %s\n" : "  VERLETZT %s\n", t.c_str());
        }
    }
    {
        std::map<std::string, int> jeShader;
        for (const auto& d : e.unerkannteDreiecke) { ++jeShader[d.shader]; }
        std::vector<std::pair<int, std::string>> v;
        for (const auto& [k, n] : jeShader) { v.emplace_back(n, k); }
        std::sort(v.rbegin(), v.rend());
        std::printf("nicht erkannte Dreiecke: %zu, als Vielecke: %zu\n", e.unerkannteDreiecke.size(), unerkannteVielecke(e.unerkannteDreiecke).size());
        for (std::size_t i = 0; i < v.size() && i < 15; ++i) { std::printf("  %6d %s\n", v[i].first, v[i].second.c_str()); }
    }
    if (argc < 4) {
        for (const ModellTreffer& t : e.treffer) {
            std::string s;
            for (const auto& [k, v] : trefferSchluessel(t)) { s += "\"" + k + "\" \"" + v + "\" "; }
            std::printf("  %s (%d/%d Netze, Rest %.4f)%s\n", s.c_str(), t.netzeGefunden, t.netzeGesamt, t.maxFehler,
                        t.bspModell > 0 ? (" *" + std::to_string(t.bspModell)).c_str() : "");
        }
        return 0;
    }
    // Vergleich mit der Quelle
    const auto ents = mapEntitaeten(lies(argv[3]));
    std::vector<std::vector<std::pair<std::string, std::string>>> quelle;
    for (const auto& en : ents) {
        if (klein(wert(en, "classname")) == "misc_model") { quelle.push_back(en); }
    }
    std::vector<bool> belegt(quelle.size(), false);
    int richtig = 0;
    int falsch = 0;
    Abweichung maxW;
    std::map<std::string, int> jeModell;
    std::map<std::string, int> jeModellGefunden;
    for (const auto& q : quelle) { ++jeModell[klein(wert(q, "model"))]; }
    for (const ModellTreffer& t : e.treffer) {
        // die naechste Quell-Entitaet mit gleichem Modell
        int best = -1;
        double bestD = 1e30;
        int bestAnders = -1;
        double bestAndersD = 1e30;
        for (std::size_t i = 0; i < quelle.size(); ++i) {
            if (belegt[i]) { continue; }
            const ModellLage l = lageAusSchluesseln(quelle[i]);
            double dd = 0;
            for (int k = 0; k < 3; ++k) { dd = std::max(dd, std::fabs(l.origin[k] - t.lage.origin[k])); }
            if (klein(wert(quelle[i], "model")) == klein(t.pfad)) {
                if (dd < bestD) {
                    bestD = dd;
                    best = static_cast<int>(i);
                }
            } else if (dd < bestAndersD) {
                bestAndersD = dd;
                bestAnders = static_cast<int>(i);
            }
        }
        if (best >= 0 && bestD < 1.0) {
            belegt[static_cast<std::size_t>(best)] = true;
            ++richtig;
            ++jeModellGefunden[klein(t.pfad)];
            const Abweichung w = abweichung(t.lage, lageAusSchluesseln(quelle[static_cast<std::size_t>(best)]));
            maxW.ort = std::max(maxW.ort, w.ort);
            maxW.winkel = std::max(maxW.winkel, w.winkel);
            maxW.skala = std::max(maxW.skala, w.skala);
        } else {
            ++falsch;
            std::printf("  Fehlzuordnung: %s bei %.1f %.1f %.1f (naechste Quelle anderes Modell: %s, %.2f)\n", t.pfad.c_str(), t.lage.origin[0], t.lage.origin[1],
                        t.lage.origin[2], bestAnders >= 0 ? wert(quelle[static_cast<std::size_t>(bestAnders)], "model").c_str() : "-", bestAndersD);
        }
    }
    std::printf("erkannt %d von %zu misc_model, Fehlzuordnungen %d\n", richtig, quelle.size(), falsch);
    std::printf("groesste Abweichung gegen die Quelle: Ort %.4f, Winkel %.5f Grad, Skalierung %.6f (relativ)\n", maxW.ort, maxW.winkel, maxW.skala);
    for (const auto& [m, n] : jeModell) { std::printf("  %-70s %d von %d\n", m.c_str(), jeModellGefunden[m], n); }
    for (std::size_t i = 0; i < quelle.size(); ++i) {
        if (!belegt[i]) {
            std::printf("  nicht erkannt: %s origin %s spawnflags %s\n", wert(quelle[i], "model").c_str(), wert(quelle[i], "origin").c_str(),
                        wert(quelle[i], "spawnflags").c_str());
        }
    }
    return 0;
}
