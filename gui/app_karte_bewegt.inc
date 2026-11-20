// app_karte_bewegt.inc - TESTER1811 Punkt 3: was sich im Spiel von selbst bewegt, bewegt sich in der Echtzeit-Ansicht der Kamera
// (eigene Funktion, nicht in NetRadiant-Custom). Eingebunden in app_karte_cam.cpp (braucht Szene3, punkt3, kanteDazu).
//
// Die Bewegung rechnet der Kern der Mission-Vorschau (bhed/mover.h ueber bhed/karte/bewegung.h): func_bobbing (TR_SINE),
// func_rotating mit START_ON, func_pendulum, func_train ohne targetname - Tueren, Knoepfe und alles, was erst ein Ausloeser
// startet, bleibt in Ruhe. Zeit wie im Spiel: level.time ab 0 beim Einschalten.
//
// Die Pinsel (und das model2) jeder bewegten Entity stehen in einer eigenen Szene statt in der Geometrie und werden je Bild mit
// ihrer Lage gezeichnet. Das Licht bleibt das der Ruhelage: im Spiel traegt das Teil seine Lightmap mit, und sein Schatten in der
// Lightmap der Welt bleibt, wo q3map2 ihn gerechnet hat (die Schattengeometrie des Echtzeit-Lichts kommt weiter aus der Karte).
//
// Bearbeiten bleibt ungestoert: eine gewaehlte Entity (sie selbst, einer ihrer Pinsel oder eine ihrer Flaechen) steht in der
// Lage des Editors; Auswahl, Griffe, Masse und Fang rechnen immer mit der Karte, nie mit der bewegten Lage; gespeichert wird die
// Karte.
namespace {

struct BewegtTeil {
    const karte::Entitaet* entitaet = nullptr;
    std::size_t simTeil = 0;          // Index in Bewegt::sim.teile
    std::size_t ersterStapel = 0;     // seine Stapel in Bewegt::szene
    std::size_t stapelZahl = 0;
    bool bewegtJetzt = false;         // steht dieses Bild an der bewegten Lage (nicht gewaehlt)
    karte::Matrix4 lage;              // die Lage dieses Bilds relativ zur Lage im Editor
    karte::Matrix4 clip;              // Sicht mal Lage im laufenden Durchgang (Hauptbild, Spiegel, Himmelsportal)
    float kasten[6]{0, 0, 0, 0, 0, 0}; // mins, maxs seiner Ecken am Platz der Karte (Zustand3::lichtKasten)
};

struct Bewegt {
    bool aktiv = false;
    bool moeglich = false;            // die Karte hat Klassen, die sich von selbst bewegen koennen (je geoStand)
    std::size_t geoStand = static_cast<std::size_t>(-1);
    std::size_t signatur = 0;
    bool mitKanten = false;
    karte::KartenBewegung sim;
    std::vector<BewegtTeil> teile;
    Szene3 szene;
    std::uint64_t schluessel = 0;     // der Satz bewegter Entities (0: keiner) - Teil des Schluessels der Geometrie
    std::chrono::steady_clock::time_point start;
    double bahnEndeMs = 600000.0;     // so weit sind Bahnen (func_train) vorausgerechnet; wird bei Bedarf verdoppelt
};
Bewegt g_bewegt;
double g_bewegtZeitFest = -1.0;       // Selbsttest: feste level.time in ms (< 0: die Uhr)

double bewegungZeit() {
    if (g_bewegtZeitFest >= 0.0) { return g_bewegtZeitFest; }
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - g_bewegt.start).count();
}

// Die Schluessel der Entities, die die Bewegung bestimmen: Brush-Entities und path_corner (aendert sich auch beim Tippen im
// Entity-Inspektor, ehe ein Rueckgaengig-Schritt entsteht)
std::size_t bewegungSignatur() {
    std::size_t h = 1469598103934665603ULL;
    const auto dazu = [&h](const std::string& s) {
        for (const unsigned char c : s) { h = (h ^ c) * 1099511628211ULL; }
        h = (h ^ 0xFF) * 1099511628211ULL;
    };
    for (const auto& en : e().karte.entitaeten()) {
        if (en->kinder().empty() && en->klassenname() != "path_corner") { continue; }
        if (en == e().karte.welt()) { continue; }
        for (const auto& [s, w] : en->schluessel()) {
            dazu(s);
            dazu(w);
        }
        h = (h ^ (en->sichtbar() ? 1U : 2U)) * 1099511628211ULL;
    }
    return h;
}

// Ist die Entity gewaehlt - sie selbst, einer ihrer Pinsel oder Patches, oder eine Flaeche eines ihrer Pinsel?
bool bewegtGewaehlt(const karte::Entitaet& en) {
    const karte::Karte& k = e().karte;
    if (k.auswahl.gewaehlt(&en)) { return true; }
    for (const auto& p : en.kinder()) {
        if (k.auswahl.gewaehlt(&en, p.get())) { return true; }
    }
    for (const auto& fw : k.auswahl.flaechen()) {
        const auto pinsel = fw.pinsel.lock();
        if (!pinsel) { continue; }
        for (const auto& p : en.kinder()) {
            if (p.get() == pinsel.get()) { return true; }
        }
    }
    return false;
}

// Die Pinsel, Patches und das model2 einer Entity als eigene Stapel ans Ende der Szene (wie szeneBauen fuer die Geometrie)
void bewegtTeilBauen(Bewegt& b, BewegtTeil& bt, bool mitKanten) {
    karte::KameraSzenenOptionen o;
    o.teil = karte::KameraTeil::Geometrie;
    o.kanten = mitKanten;
    const karte::Entitaet* ziel = bt.entitaet;
    o.entitaetWahl = [ziel](const karte::Entitaet& x) { return &x == ziel; };
    karte::KameraSzene roh = karte::kameraSzeneBauen(e().karte, o);
    Szene3& s = b.szene;
    bt.ersterStapel = s.stapel.size();
    const std::size_t ersteEcke = s.dreieckDaten.size();
    for (karte::KameraStapel& st : roh.stapel) {
        Stapel3 z;
        z.art = st.art;
        z.shader = st.shader;
        z.farbe = st.farbe;
        z.objekte = st.objekte;
        z.transforms = st.transforms;
        z.nebelZwang = st.nebelZwang;
        z.welt = false;   // ECHTGLOW: eine Entity, die das Spiel zur Laufzeit zeichnet
        z.dreiecke.erstes = s.dreieckDaten.size();
        for (const karte::KameraPunkt& p : st.dreiecke) { s.dreieckDaten.push_back(punkt3(p, false)); }
        z.dreiecke.anzahl = s.dreieckDaten.size() - z.dreiecke.erstes;
        const auto bereich = [&s](const std::vector<karte::KameraKante>& v, Bereich& r) {
            r.erstes = s.linienDaten.size();
            for (const karte::KameraKante& k : v) { kanteDazu(k, false, s.linienDaten); }
            r.anzahl = s.linienDaten.size() - r.erstes;
        };
        bereich(st.kanten, z.kanten);
        bereich(st.kantenGewaehlt, z.kantenGewaehlt);
        bereich(st.linien, z.linien);
        s.stapel.push_back(std::move(z));
    }
    bt.stapelZahl = s.stapel.size() - bt.ersterStapel;
    for (std::size_t i = ersteEcke; i < s.dreieckDaten.size(); ++i) {
        for (int c = 0; c < 3; ++c) {
            const float v = s.dreieckDaten[i].pos[c];
            bt.kasten[c] = i == ersteEcke ? v : std::min(bt.kasten[c], v);
            bt.kasten[c + 3] = i == ersteEcke ? v : std::max(bt.kasten[c + 3], v);
        }
    }
}

// Je Bild vor der Szene: die Simulation zur Karte halten und die Lage jedes bewegten Teils fuer dieses Bild rechnen.
// Zurueck: der Schluessel des Satzes bewegter Entities (0: keine - die Geometrie enthaelt dann alles wie ohne diese Funktion).
std::uint64_t bewegungPflegen(std::size_t geoStand, bool mitKanten, bool aktiv) {
    Editor& ed = e();
    Bewegt& b = g_bewegt;
    if (!aktiv) {
        if (b.aktiv) {   // ausgeschaltet: alles zurueck (die Puffer der Szene bleiben fuer das naechste Mal)
            b.aktiv = false;
            b.moeglich = false;
            b.geoStand = static_cast<std::size_t>(-1);
            b.signatur = 0;
            b.sim = karte::KartenBewegung{};
            b.teile.clear();
            b.szene.stapel.clear();
            b.szene.dreieckDaten.clear();
            b.szene.linienDaten.clear();
            b.szene.dreieckAnzahl = 0;
            b.szene.linienPunkte = 0;
            b.schluessel = 0;
            b.bahnEndeMs = 600000.0;
        }
        ed.echtLicht.bewegteTeile = 0;
        ed.echtLicht.bewegungMoeglich = 0;
        return 0;
    }
    if (!b.aktiv) {
        b.aktiv = true;
        b.start = std::chrono::steady_clock::now();   // level.time 0 beim Einschalten
        b.geoStand = static_cast<std::size_t>(-1);
    }
    bool neu = b.mitKanten != mitKanten;
    if (b.geoStand != geoStand) {
        b.moeglich = karte::kartenBewegungMoeglich(ed.karte);
        neu = true;
    }
    const std::size_t sig = b.moeglich ? bewegungSignatur() : 0;
    neu = neu || sig != b.signatur;
    const double t = bewegungZeit();
    if (b.moeglich && !neu && b.sim.bahnen() && t > b.sim.endeMs - 2000.0) {
        b.bahnEndeMs *= 2.0;   // ein Zug faehrt weiter: die Bahnen laenger vorausrechnen
        neu = true;
    }
    if (neu) {
        b.geoStand = geoStand;
        b.signatur = sig;
        b.mitKanten = mitKanten;
        b.teile.clear();
        b.szene.stapel.clear();
        b.szene.dreieckDaten.clear();
        b.szene.linienDaten.clear();
        b.szene.mitKanten = mitKanten;
        b.schluessel = 0;
        if (b.moeglich) {
            const karte::Kontext& kx = ed.karte.kontext;
            karte::kartenBewegungBauen(ed.karte, [&kx](const std::string& sh) { return kx.modelle != nullptr && kx.modelle->ursprungsShader(sh); },
                                       b.bahnEndeMs, b.sim);
            std::uint64_t h = 1469598103934665603ULL;
            for (std::size_t i = 0; i < b.sim.teile.size(); ++i) {
                const karte::KartenBewegung::Teil& st = b.sim.teile[i];
                if (!st.bewegt || st.entitaet == nullptr || !st.entitaet->sichtbar()) { continue; }
                BewegtTeil bt;
                bt.entitaet = st.entitaet;
                bt.simTeil = i;
                bewegtTeilBauen(b, bt, mitKanten);
                if (bt.stapelZahl == 0) { continue; }
                b.teile.push_back(bt);
                h = (h ^ static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(st.entitaet))) * 1099511628211ULL;
            }
            if (!b.teile.empty()) { b.schluessel = h | 1ULL; }
        } else {
            b.sim = karte::KartenBewegung{};
        }
        b.szene.dreieckAnzahl = b.szene.dreieckDaten.size() / 3;
        b.szene.linienPunkte = b.szene.linienDaten.size();
        b.szene.gpuAktuell = false;
    }
    std::size_t n = 0;
    for (BewegtTeil& bt : b.teile) {
        bt.bewegtJetzt = !bewegtGewaehlt(*bt.entitaet);
        bt.lage = bt.bewegtJetzt ? b.sim.lage(b.sim.teile[bt.simTeil], t) : karte::kEinheitsMatrix;
        n += bt.bewegtJetzt ? 1U : 0U;
    }
    ed.echtLicht.bewegteTeile = n;
    ed.echtLicht.bewegungMoeglich = b.teile.size();
    ed.echtLicht.bewegungMs = t;
    return b.schluessel;
}

// Gehoert die Entity zu den bewegten (dann steht sie nicht in der Geometrie)?
bool bewegtIst(const karte::Entitaet& en) {
    for (const BewegtTeil& bt : g_bewegt.teile) {
        if (bt.entitaet == &en) { return true; }
    }
    return false;
}

}  // namespace

// Selbsttest: die Zeit der Bewegung festhalten (ms, level.time ab 0); < 0: wieder die Uhr
void bewegungZeitFest(double ms) { g_bewegtZeitFest = ms; }
