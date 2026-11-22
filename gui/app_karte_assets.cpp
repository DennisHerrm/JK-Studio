// app_karte_assets.cpp - Karten-Editor, Stufe 9 Punkt 11: Asset-Browser (eigene Funktion,
// nicht in NetRadiant-Custom).
//
// View > Map tools > Asset browser: Modelle, Prefabs und Klaenge (karte::assetsSammeln) mit
// Vorschau - der erste Shader eines MD3 als Bild (texturBild wie der Texturbrowser), der
// Grundriss eines Prefabs, die Wellenform eines Klangs -, Suche, Ziehen auf eine 2D-Ansicht oder
// die Kamera (oder Doppelklick: vor die Kamera): ein Modell wird misc_model, ein Klang
// target_speaker mit "noise", ein Prefab wird importiert (Map_ImportFile) und an den Ort
// geschoben. "Save selection as prefab" schreibt die Auswahl (Map_SaveSelected) nach
// <Import-Ordner>/prefabs.
#include "karteneditor.h"

#include "app_internal.h"
#include "karte_tempo6.h"
#include "platform.h"
#include "textumbruch.h"

#include "bhed/karte/assets.h"
#include "bhed/karte/bearbeitung.h"
#include "bhed/karte/karte.h"
#include "bhed/karte/rueckgaengig.h"
#include "bhed/sound.h"

#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <fstream>
#include <future>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace bhed::gui::karteneditor {

namespace {

using i18n::Str;

Editor& e() { return editor(); }

struct AssetZustand {
    bool offen = false;
    int art = 0;
    char suche[128] = {};
    char prefabName[64] = "prefab";
    std::vector<karte::Asset> liste;
    const void* spiel = nullptr;   // fuer welches Spiel gesammelt
    bool neu = true;
    // rc609 KEMD: Sammeln im eigenen Faden (mit den Movie-Duels-Daten hielt es das Programm an); die alte Liste
    // bleibt, bis die neue fertig ist. Der Faden haelt das Spiel (sein Dateisystem) selbst fest.
    std::future<std::vector<karte::Asset>> sammler;
    std::shared_ptr<std::atomic<int>> schritt;
    std::map<std::string, std::string> shader;
    std::map<std::string, std::array<float, 64>> wellen;
    std::map<std::string, karte::PrefabUmriss> umrisse;
    std::map<std::size_t, ImVec2> zellen;   // Mitte jeder sichtbaren Zelle (Index in liste), fuer den Selbsttest
    bool posSetzen = false;
    ImVec2 pos;
    // TEMPO6: die Treffer bleiben, bis sich Liste, Art oder Suche aendern (bis dahin filterte jedes Bild alle Eintraege)
    std::size_t listeStand = 0;
    std::vector<std::size_t> treffer;
    std::size_t trefferListe = static_cast<std::size_t>(-1);
    int trefferArt = -1;
    std::string trefferSuche;
    // TEMPO6: Vorschauen, die der Arbeitsfaden gerade liest (Schluessel: Art und Pfad); Stand der Prefabs (ein gespeichertes Prefab
    // macht Ergebnisse von davor ungueltig)
    std::set<std::string> unterwegs;
    std::size_t vorschauStand = 0;
};
AssetZustand& g_a = *new AssetZustand;

// TEMPO6: die Vorschau eines Eintrags - der erste Shader eines MD3, die Wellenform eines Klangs, der Grundriss eines Prefabs. Dieselbe
// Rechnung im Hauptfaden (BHED_TEMPO6_VORHER=v, wie bis TEMPO6) und im Arbeitsfaden.
struct VorschauAuftrag {
    karte::AssetArt art = karte::AssetArt::Modell;
    std::string pfad;
    std::string name;
    std::shared_ptr<Spielkontext> spiel;   // das Spiel beim Anfordern (lesen() wie bisher: die Karte, sonst das des Programms)
    std::size_t stand = 0;
};
struct VorschauErgebnis {
    karte::AssetArt art = karte::AssetArt::Modell;
    std::string pfad;
    std::string shader;
    std::array<float, 64> welle{};
    karte::PrefabUmriss umriss;
    std::size_t stand = 0;
};

VorschauErgebnis vorschauRechnen(const VorschauAuftrag& a) {
    VorschauErgebnis r;
    r.art = a.art;
    r.pfad = a.pfad;
    r.stand = a.stand;
    const auto lesenAus = [&a](const std::string& spielPfad) {
        std::string b;
        if (a.spiel) { (void)a.spiel->fs.dateiLesen(spielPfad, b); }
        return b;
    };
    if (a.art == karte::AssetArt::Modell) {
        r.shader = a.name.size() > 4 && a.name.substr(a.name.size() - 4) == ".md3" ? karte::md3ErsterShader(lesenAus(a.pfad)) : std::string();
    } else if (a.art == karte::AssetArt::Klang) {
        const std::string b = lesenAus(a.pfad);
        const sound::Sound so = sound::decode(reinterpret_cast<const unsigned char*>(b.data()), b.size());
        r.welle = karte::wellenform(so);
    } else {
        std::string t;
        {
            std::ifstream f(std::filesystem::path(std::u8string(a.pfad.begin(), a.pfad.end())), std::ios::binary);
            t.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        r.umriss = karte::prefabUmriss(t);
    }
    return r;
}

// Ein Arbeitsfaden fuer die Vorschauen (wie das Bildlager der Texturen): Auftraege der Reihe nach, fertige holt der Hauptfaden je Bild ab.
// Er endet mit den Faeden des Bildlagers (texturBilderAnhalten, vor dem Ende von wWinMain).
class VorschauFaden {
public:
    void anfordern(VorschauAuftrag a) {
        {
            std::lock_guard<std::mutex> l(m_sperre);
            if (m_ende) { return; }
            m_auftraege.push_back(std::move(a));
            ++m_offen;
        }
        if (!m_faden.joinable()) { m_faden = std::thread([this] { arbeiten(); }); }
        m_cv.notify_one();
    }
    std::vector<VorschauErgebnis> abholen() {
        std::vector<VorschauErgebnis> v;
        std::lock_guard<std::mutex> l(m_sperre);
        v.swap(m_ergebnisse);
        m_offen -= std::min(m_offen, v.size());
        return v;
    }
    [[nodiscard]] bool laeuft() const {
        std::lock_guard<std::mutex> l(m_sperre);
        return m_offen > 0;
    }
    void anhalten() {
        {
            std::lock_guard<std::mutex> l(m_sperre);
            m_ende = true;
            m_auftraege.clear();
        }
        m_cv.notify_all();
        if (m_faden.joinable()) { m_faden.join(); }
    }

private:
    void arbeiten() {
        for (;;) {
            VorschauAuftrag a;
            {
                std::unique_lock<std::mutex> l(m_sperre);
                m_cv.wait(l, [this] { return m_ende || !m_auftraege.empty(); });
                if (m_ende) { return; }
                a = std::move(m_auftraege.front());
                m_auftraege.pop_front();
            }
            VorschauErgebnis r = vorschauRechnen(a);
            a.spiel.reset();
            std::lock_guard<std::mutex> l(m_sperre);
            m_ergebnisse.push_back(std::move(r));
        }
    }
    mutable std::mutex m_sperre;
    std::condition_variable m_cv;
    std::deque<VorschauAuftrag> m_auftraege;
    std::vector<VorschauErgebnis> m_ergebnisse;
    std::size_t m_offen = 0;
    bool m_ende = false;
    std::thread m_faden;
};
VorschauFaden& vorschauFaden() {
    static VorschauFaden* const f = new VorschauFaden;   // ohne Abbau bei den statischen Variablen (endet in texturBilderAnhalten)
    return *f;
}

std::string vorschauSchluessel(karte::AssetArt art, const std::string& pfad) { return std::to_string(static_cast<int>(art)) + pfad; }

void vorschauEintragen(VorschauErgebnis&& r) {
    if (r.art == karte::AssetArt::Modell) {
        g_a.shader.emplace(r.pfad, std::move(r.shader));
    } else if (r.art == karte::AssetArt::Klang) {
        g_a.wellen.emplace(r.pfad, r.welle);
    } else {
        g_a.umrisse.emplace(r.pfad, std::move(r.umriss));
    }
}

// Je Bild: fertige Vorschauen uebernehmen (ein Prefab, das inzwischen neu gespeichert wurde, wird neu gelesen)
void vorschauenAbholen() {
    for (VorschauErgebnis& r : vorschauFaden().abholen()) {
        g_a.unterwegs.erase(vorschauSchluessel(r.art, r.pfad));
        if (r.stand != g_a.vorschauStand) { continue; }
        vorschauEintragen(std::move(r));
    }
}

// Die Vorschau eines sichtbaren Eintrags anfordern: im Arbeitsfaden, mit BHED_TEMPO6_VORHER=v gleich hier (wie bis TEMPO6)
void vorschauAnfordern(const karte::Asset& a) {
    Editor& ed = e();
    VorschauAuftrag auf;
    auf.art = a.art;
    auf.pfad = a.pfad;
    auf.name = a.name;
    if (a.art != karte::AssetArt::Prefab) { auf.spiel = ed.karteSpiel ? ed.karteSpiel : ed.spiel; }
    auf.stand = g_a.vorschauStand;
    if (tempo6::vorher('v')) {
        ++tempo6::zahlen().assetVorschauHaupt;
        vorschauEintragen(vorschauRechnen(auf));
        return;
    }
    if (!g_a.unterwegs.insert(vorschauSchluessel(a.art, a.pfad)).second) { return; }
    ++tempo6::zahlen().assetVorschauFaden;
    vorschauFaden().anfordern(std::move(auf));
}

// Die Treffer der Suche (karte::assetsFiltern), gemerkt bis sich Liste, Art oder Suche aendern
const std::vector<std::size_t>& trefferJetzt() {
    if (tempo6::vorher('f') || g_a.trefferListe != g_a.listeStand || g_a.trefferArt != g_a.art || g_a.trefferSuche != g_a.suche) {
        g_a.treffer = karte::assetsFiltern(g_a.liste, static_cast<karte::AssetArt>(g_a.art), g_a.suche);
        g_a.trefferListe = g_a.listeStand;
        g_a.trefferArt = g_a.art;
        g_a.trefferSuche = g_a.suche;
        ++tempo6::zahlen().assetFilterLaeufe;
    } else {
        ++tempo6::zahlen().assetFilterGemerkt;
        static const bool probe = [] {
            const char* p = std::getenv("BHED_TEMPO5_PROBE");
            return p != nullptr && p[0] == '1';
        }();
        if (probe) {   // Selbsttest: die gemerkten Treffer gegen einen neuen Filterlauf
            ++tempo6::zahlen().assetFilterProbe;
            if (karte::assetsFiltern(g_a.liste, static_cast<karte::AssetArt>(g_a.art), g_a.suche) != g_a.treffer) { ++tempo6::zahlen().assetFilterAbweichungen; }
        }
    }
    return g_a.treffer;
}

std::string prefabOrdner() { return platform::settingsDirectory() + "\\import\\prefabs"; }

const void* aktuellesSpiel() { return e().karteSpiel ? e().karteSpiel.get() : e().spiel.get(); }

bool sammeltNoch() { return g_a.sammler.valid() && g_a.sammler.wait_for(std::chrono::seconds(0)) != std::future_status::ready; }

// Eine fertige Sammlung uebernehmen; eine neue anstossen, wenn die Liste veraltet ist (neues Spiel, "Refresh").
// Waehrend ein Faden laeuft, startet kein zweiter - danach entscheidet dieselbe Pruefung erneut.
void sammeln() {
    if (g_a.sammler.valid()) {
        if (sammeltNoch()) { return; }
        g_a.liste = g_a.sammler.get();
        ++g_a.listeStand;
        g_a.zellen.clear();
    }
    if (!g_a.neu && g_a.spiel == aktuellesSpiel()) { return; }
    Editor& ed = e();
    std::shared_ptr<Spielkontext> sp = ed.karteSpiel ? ed.karteSpiel : ed.spiel;
    std::error_code ec;
    const std::string imp = platform::settingsDirectory() + "\\import";
    const std::string importOrdner = std::filesystem::is_directory(std::filesystem::path(imp), ec) ? imp : std::string();
    g_a.spiel = sp.get();
    g_a.neu = false;
    g_a.schritt = std::make_shared<std::atomic<int>>(0);
    g_a.sammler = std::async(std::launch::async, [sp, importOrdner, schritt = g_a.schritt] {
        return karte::assetsSammeln(sp ? &sp->fs : nullptr, importOrdner, schritt.get());
    });
}

void vorschau(ImDrawList* dl, const karte::Asset& a, ImVec2 o, float s) {
    const ImU32 rand = IM_COL32(90, 90, 90, 255);
    dl->AddRect(o, ImVec2(o.x + s, o.y + s), rand);
    // TEMPO6: was noch nicht da ist, liest der Arbeitsfaden; bis dahin der Rahmen (ein Modell zeigt "MD3" wie solange sein Bild laedt)
    if (a.art == karte::AssetArt::Modell) {
        auto it = g_a.shader.find(a.pfad);
        if (it == g_a.shader.end()) {
            vorschauAnfordern(a);
            it = g_a.shader.find(a.pfad);
        }
        if (void* bild = it == g_a.shader.end() || it->second.empty() ? nullptr : texturBild(it->second)) {
            dl->AddImage(reinterpret_cast<ImTextureID>(bild), ImVec2(o.x + 2, o.y + 2), ImVec2(o.x + s - 2, o.y + s - 2));
        } else {
            dl->AddText(ImVec2(o.x + 6, o.y + s * 0.4F), IM_COL32(200, 200, 200, 255), "MD3");
        }
    } else if (a.art == karte::AssetArt::Klang) {
        auto it = g_a.wellen.find(a.pfad);
        if (it == g_a.wellen.end()) {
            vorschauAnfordern(a);
            it = g_a.wellen.find(a.pfad);
            if (it == g_a.wellen.end()) { return; }
        }
        const float mitte = o.y + s * 0.5F;
        for (int i = 0; i < 64; ++i) {
            const float x = o.x + 2 + (s - 4) * static_cast<float>(i) / 64.0F;
            const float h = it->second[static_cast<std::size_t>(i)] * (s * 0.45F);
            dl->AddLine(ImVec2(x, mitte - h), ImVec2(x, mitte + h), IM_COL32(110, 200, 255, 255));
        }
    } else {
        auto it = g_a.umrisse.find(a.pfad);
        if (it == g_a.umrisse.end()) {
            vorschauAnfordern(a);
            it = g_a.umrisse.find(a.pfad);
            if (it == g_a.umrisse.end()) { return; }
        }
        const karte::PrefabUmriss& u = it->second;
        const float w = std::max(1.0F, std::max(u.x1 - u.x0, u.y1 - u.y0));
        const float k = (s - 8) / w;
        for (const auto& q : u.kaesten) {   // von oben, y nach oben
            dl->AddRect(ImVec2(o.x + 4 + (q[0] - u.x0) * k, o.y + s - 4 - (q[3] - u.y0) * k), ImVec2(o.x + 4 + (q[2] - u.x0) * k, o.y + s - 4 - (q[1] - u.y0) * k),
                        IM_COL32(230, 200, 120, 255));
        }
    }
}

}  // namespace

bool assetBrowserOffen() { return g_a.offen; }
void assetBrowserUmschalten() {
    g_a.offen = !g_a.offen;
    g_a.neu = true;
}

bool assetAbgelegt(std::size_t index, ImVec2 punkt) {
    Editor& ed = e();
    if (index >= g_a.liste.size()) { return false; }
    const karte::Asset a = g_a.liste[index];
    // rc609 M0: ein Modell mit Klasse und Kollision des Browsers, Unterkante auf dem Boden (app_karte_modellsetzen.cpp)
    if (a.art == karte::AssetArt::Modell) { return modellEinsetzen(a.pfad, punkt); }
    const karte::Vektor3f ort = ablageOrt(punkt);
    char o[96];
    std::snprintf(o, sizeof(o), "%g %g %g", static_cast<double>(ort[0]), static_cast<double>(ort[1]), static_cast<double>(ort[2]));
    if (a.art == karte::AssetArt::Prefab) {
        if (!karteImportierenAus(a.pfad)) { return false; }
        karte::Kasten b;
        if (auswahlGrenzen(b)) {
            const karte::Vektor3f boden(b.origin[0], b.origin[1], b.origin[2] - b.extents[2]);
            ed.bearbeitung.verschiebeAuswahl(ort - boden);
        }
    } else {
        karte::Befehl undo(ed.karte.undo, "entityCreate -class target_speaker");
        ed.karte.auswahl.leeren();
        auto ent = ed.karte.neueEntitaet("target_speaker", false);
        ent->setzen("origin", o);
        ent->setzen("noise", a.pfad);
        ed.karte.entitaetEinfuegen(ent);
        ed.karte.auswahl.waehlen(ent);
    }
    ++ed.sichtStand;
    auswahlGeaendert();
    char t[600];
    std::snprintf(t, sizeof(t), trK(Str::KeAbAbgelegt), a.pfad.c_str(), static_cast<double>(ort[0]), static_cast<double>(ort[1]), static_cast<double>(ort[2]));
    ausgabe(t);
    return true;
}

std::vector<karte::Asset> assetListe(int art) {
    sammeln();
    if (g_a.sammler.valid()) {   // Selbsttest: auf die fertige Liste warten
        g_a.sammler.wait();
        sammeln();
    }
    std::vector<karte::Asset> r;
    for (const std::size_t i : karte::assetsFiltern(g_a.liste, static_cast<karte::AssetArt>(art), g_a.suche)) { r.push_back(g_a.liste[i]); }
    return r;
}

bool assetSammelnLaeuft() { return sammeltNoch(); }

// TEMPO6: liest der Arbeitsfaden noch Vorschauen? (haelt die Hauptschleife wach wie ladende Bilder, kameraBrauchtBilder)
bool assetVorschauLaeuft() { return vorschauFaden().laeuft(); }
void assetVorschauAnhalten() { vorschauFaden().anhalten(); }

// TEMPO6 (Selbsttest): was der Browser zeigt - die Treffer und je sichtbarer Zelle Pfad und Vorschau (Shader, Wellenform, Grundriss;
// eine fehlende Vorschau zaehlt als solche) - als Pruefsumme
std::uint64_t assetAnzeigeSumme(std::size_t& treffer, std::size_t& zellen) {
    std::uint64_t h = 1469598103934665603ULL;
    const auto dazu = [&h](std::uint64_t x) { h = (h ^ x) * 1099511628211ULL; };
    const auto text = [&dazu](const std::string& s) {
        for (const char c : s) { dazu(static_cast<unsigned char>(c)); }
        dazu(0x100U);
    };
    const auto zahl = [&dazu](float f) {
        std::uint32_t u = 0;
        std::memcpy(&u, &f, sizeof(u));
        dazu(u);
    };
    treffer = g_a.treffer.size();
    zellen = g_a.zellen.size();
    for (const std::size_t i : g_a.treffer) { dazu(i); }
    for (const auto& [i, mitte] : g_a.zellen) {
        if (i >= g_a.liste.size()) { continue; }
        const karte::Asset& a = g_a.liste[i];
        dazu(i);
        zahl(mitte.x);
        zahl(mitte.y);
        text(a.pfad);
        if (a.art == karte::AssetArt::Modell) {
            const auto it = g_a.shader.find(a.pfad);
            if (it == g_a.shader.end()) {
                dazu(0x1FFU);
            } else {
                text(it->second);
            }
        } else if (a.art == karte::AssetArt::Klang) {
            const auto it = g_a.wellen.find(a.pfad);
            if (it == g_a.wellen.end()) {
                dazu(0x2FFU);
            } else {
                for (const float w : it->second) { zahl(w); }
            }
        } else {
            const auto it = g_a.umrisse.find(a.pfad);
            if (it == g_a.umrisse.end()) {
                dazu(0x3FFU);
            } else {
                for (const float w : {it->second.x0, it->second.y0, it->second.x1, it->second.y1}) { zahl(w); }
                for (const auto& q : it->second.kaesten) {
                    for (const float w : q) { zahl(w); }
                }
            }
        }
    }
    return h;
}

const std::vector<karte::Asset>& assetListeAlle() { return g_a.liste; }

void assetSucheSetzen(const std::string& suche, int art) {
    std::snprintf(g_a.suche, sizeof(g_a.suche), "%s", suche.c_str());
    g_a.art = art;
}

bool assetZelleMitte(std::size_t index, ImVec2& aus) {
    const auto it = g_a.zellen.find(index);
    if (it == g_a.zellen.end()) { return false; }
    aus = it->second;
    return true;
}

void assetBrowserNach(ImVec2 ort) {
    g_a.posSetzen = true;
    g_a.pos = ort;
}

std::size_t assetIndex(const std::string& pfad) {
    for (std::size_t i = 0; i < g_a.liste.size(); ++i) {
        if (g_a.liste[i].pfad == pfad) { return i; }
    }
    return static_cast<std::size_t>(-1);
}

bool prefabSpeichern(const std::string& name) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(prefabOrdner()), ec);
    std::string n;
    for (const char c : name) { n += (std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '-') ? c : '_'; }
    if (n.empty()) { n = "prefab"; }
    const std::string pfad = prefabOrdner() + "\\" + n + ".map";
    if (!auswahlSpeichernUnter(pfad)) { return false; }
    g_a.neu = true;
    g_a.umrisse.erase(pfad);
    ++g_a.vorschauStand;   // TEMPO6: was der Arbeitsfaden davor gelesen hat, gilt nicht mehr
    char t[600];
    std::snprintf(t, sizeof(t), trK(Str::KeAbGespeichert), pfad.c_str());
    ausgabe(t);
    return true;
}

void assetAblageZiel() {
    ImGuiWindow* w = ImGui::GetCurrentWindow();
    if (w == nullptr || !ImGui::GetDragDropPayload()) { return; }
    if (ImGui::BeginDragDropTargetCustom(w->Rect(), w->ID)) {
        if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload("JKS_ASSET")) {
            std::size_t i = 0;
            std::memcpy(&i, p->Data, sizeof(i));
            (void)assetAbgelegt(i, ImGui::GetIO().MousePos);
        }
        ImGui::EndDragDropTarget();
    }
}

void assetBrowserZeichnen() {
    modellLiveWacheKarte();   // rc609 M0: auch bei geschlossenem Browser
    vorschauenAbholen();      // TEMPO6: auch bei geschlossenem Browser (sonst haelt der offene Rest die Hauptschleife wach)
    if (!g_a.offen) { return; }
    sammeln();
    const std::string titel = std::string(trK(Str::KeAbMenue)) + "###assetbrowser";
    ImGui::SetNextWindowSize(ImVec2(560, 480), ImGuiCond_FirstUseEver);
    if (g_a.posSetzen) {
        ImGui::SetNextWindowPos(g_a.pos);
        g_a.posSetzen = false;
    }
    bool offen = true;
    if (ui::fensterBegin(titel.c_str(), &offen)) {
        const Str arten[3] = {Str::KeAbModelle, Str::KeAbPrefabs, Str::KeAbKlaenge};
        for (int i = 0; i < 3; ++i) {
            if (i > 0) { ImGui::SameLine(); }
            if (ImGui::RadioButton((std::string(trK(arten[i])) + "##abart" + std::to_string(i)).c_str(), g_a.art == i)) { g_a.art = i; }
        }
        ImGui::SameLine();
        if (ImGui::Button((std::string(trK(Str::KeAbNeu)) + "##abneu").c_str())) { g_a.neu = true; }
        ImGui::SetNextItemWidth(260);
        ImGui::InputText((std::string(trK(Str::KeAbSuche)) + "##absuche").c_str(), g_a.suche, sizeof(g_a.suche));
        const std::vector<std::size_t>& treffer = trefferJetzt();   // TEMPO6: gemerkt, bis sich Liste, Art oder Suche aendern
        ImGui::SameLine();
        ImGui::Text(trK(Str::KeAbAnzahl), static_cast<int>(treffer.size()));
        if (sammeltNoch()) {   // rc609 KEMD: Fortschritt des Sammelns, das Fenster bleibt bedienbar
            const int fertig = g_a.schritt ? g_a.schritt->load() : 0;
            char t[32];
            std::snprintf(t, sizeof(t), "%d / %d", fertig, karte::kAssetSchritte);
            ImGui::ProgressBar(static_cast<float>(fertig) / static_cast<float>(karte::kAssetSchritte), ImVec2(260, 0), t);
            ImGui::SameLine();
            ImGui::TextUnformatted(trK(Str::KeAbSammelt));
        }
        if (g_a.art == 0) { modellSetzOptionen(); }   // rc609 M0: Klasse und Kollision
        if (g_a.art == 1) {
            ImGui::SetNextItemWidth(160);
            ImGui::InputText("##abprefabname", g_a.prefabName, sizeof(g_a.prefabName));
            ImGui::SameLine();
            if (ImGui::Button((std::string(trK(Str::KeAbPrefabSpeichern)) + "##abprefab").c_str())) { (void)prefabSpeichern(g_a.prefabName); }
        }
        g_a.zellen.clear();
        if (ImGui::BeginChild("##abraster", ImVec2(0, 0), ImGuiChildFlags_Borders)) {
            const float zelle = 96.0F, rand = 8.0F;
            const int spalten = std::max(1, static_cast<int>((ImGui::GetContentRegionAvail().x + rand) / (zelle + rand)));
            ImGuiListClipper clip;
            const int zeilen = (static_cast<int>(treffer.size()) + spalten - 1) / spalten;
            clip.Begin(zeilen, zelle + 22.0F);
            while (clip.Step()) {
                for (int z = clip.DisplayStart; z < clip.DisplayEnd; ++z) {
                    for (int sp = 0; sp < spalten; ++sp) {
                        const std::size_t k = static_cast<std::size_t>(z * spalten + sp);
                        if (k >= treffer.size()) { break; }
                        if (sp > 0) { ImGui::SameLine(0, rand); }
                        const karte::Asset& a = g_a.liste[treffer[k]];
                        ImGui::BeginGroup();
                        const ImVec2 o = ImGui::GetCursorScreenPos();
                        ImGui::InvisibleButton(("##ab" + a.pfad).c_str(), ImVec2(zelle, zelle));
                        g_a.zellen[treffer[k]] = ImVec2(o.x + zelle * 0.5F, o.y + zelle * 0.5F);
                        if (ImGui::IsItemHovered()) { ImGui::SetTooltip("%s", a.pfad.c_str()); }
                        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) { (void)assetAbgelegt(treffer[k], ImVec2(-1, -1)); }
                        if (ImGui::BeginDragDropSource()) {
                            const std::size_t i = treffer[k];
                            ImGui::SetDragDropPayload("JKS_ASSET", &i, sizeof(i));
                            ImGui::TextUnformatted(a.name.c_str());
                            ImGui::EndDragDropSource();
                        }
                        vorschau(ImGui::GetWindowDrawList(), a, o, zelle);
                        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + zelle);
                        cjkTextUnformatted(a.name.c_str());
                        ImGui::PopTextWrapPos();
                        ImGui::EndGroup();
                    }
                }
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
    if (!offen) { g_a.offen = false; }
}

}  // namespace bhed::gui::karteneditor
