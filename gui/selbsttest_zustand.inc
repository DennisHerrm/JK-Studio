// selbsttest_zustand.inc - ZUSTAND Teil 2 (18.11.): Zustaende des Model-Tabs, die ein Modell dem naechsten hinterlaesst. Funde aus dem
// Lesen fuer die Codepruefung seit rc613 (docs/intern/NOTIZEN_zustand_1811.md, K3 bis K6), je Punkt erst rot im laufenden Programm, dann gruen
// (BHED_EDITORTEST=modellblock, BHED_MODELL_NUR=zustand; BHED_ZUSTAND=<k4,k4b,k3,k5,k5m,k6> nur diese Punkte, Vorgabe alle)
//
//   k4   Painting, ein Reiter: ein Strich ueber zwei Bilder, den Reiter schliessen (der letzte Reiter wird leer, seine Leinwaende sind
//        geloescht), das Modell wieder laden, derselbe Strich - er malt in die Leinwaende des geladenen Modells (beide Bilder bemalt).
//        Rot: bildUnter (app_modelltab_malen.cpp) merkte sich das Bild je Flaeche "je Strich" ueber die Strichnummer; die zaehlt je
//        Reiter ab 0, der Merker gilt fuer alle - der zweite Strich Nr. 1 bekam die geloeschte Leinwand des ersten Modells.
//   k4b  Painting, zwei Reiter: ein Strich im ersten, vom zweiten Reiter aus den ersten schliessen, dasselbe Modell in den verbliebenen
//        laden - dessen erster Strich hat dieselbe Nummer und malt in die Bilder des dort geladenen Modells. (Zwei verschiedene
//        Modelle mit demselben Strich pruefen nichts: der Merker gilt je Flaechennummer, die waere nur zufaellig in beiden gleich.)
//   k3   Eigenes Skelett (CW-MODELL) und Reiter (AP11): Neues Skelett, in einen anderen Reiter und zurueck, Strg+Z - die Anzeige zeigt
//        wieder die GLA der Datei. Rot: modellCwSkelettAbgleich hielt die GLA "davor" in einem Zustand fuer alle Reiter; nach dem
//        Wechsel nahm er das eigene Skelett als "davor", und Strg+Z stellte es statt der GLA wieder her.
//   k5   Bolts: die Knochenwahl der Gruppe (eine Nummer) nach dem Laden eines Modells mit weniger Knochen - sie nennt einen Knochen
//        dieses Modells, ein angelegter Bolt haengt an einem Knochen, den es hat. Massstab ist die Knochenzahl des Dokuments (sie
//        steht in der .glm); der Blaster hat in der Anzeige kein Skelett (0 Knochen), im Dokument einen Knochen.
//   k5m  (Teil 3) Bolts: nennt die .glm weniger Knochen, als das Skelett der Anzeige hat, melden "Add bolt" und "Apply" die Absage
//        der Bibliothek (CwBoltKnochenFehlt). Rot: "Add bolt" tat still nichts, "Apply" meldete "Name vergeben".
//   k6   Knochendarstellung (TEST1411 H) mit eigenem Skelett: ein Knochen wird aus der Achse seines Elternknochens verschoben - der
//        Kasten des Elternknochens endet nicht mehr an ihm; Strg+Z stellt die Kette wieder her. Rot: der Merker der Kette galt
//        fuer Name, Skelettname und Knochenzahl, die Grundstellung stand nicht im Schluessel.
// Eingebunden in selbsttest.cpp (nach den Gruppen von TEST1411, deren Strich und Flaechenpunkte er benutzt).
namespace zustand {

ModellTab& mtab() { return g_app->mtab; }

void melde(const std::string& z) { diag::detail("Knopftest: ZUSTAND " + z); }

bool abschnitt(const char* name) {
    const char* e = std::getenv("BHED_ZUSTAND");
    if (e == nullptr || *e == '\0') { return true; }
    const std::string liste = std::string(",") + e + ",";
    return liste.find(std::string(",") + name + ",") != std::string::npos;
}

const char* const kAlora = "models/players/alora/model.glm";
const char* const kKyle = "models/players/kyle/model.glm";
const char* const kBlaster = "models/weapons2/blaster_r/blaster_w.glm";

bool mitName(const std::vector<std::string>& v, const char* teilName) {
    for (const std::string& x : v) {
        if (klein(x).find(teilName) != std::string::npos) { return true; }
    }
    return false;
}

// Bereich Painting wie T1411 O: eine Ansicht von vorn, roter Pinsel, der Strich darf das Bild wechseln
void malenBereit(std::vector<Schritt>& s, const std::string& was) {
    s.push_back(tu("ZUSTAND " + was + ": wie 3ds Max, Bereich Painting, Pinsel", [] {
        modellBedienungSetzen(0);
        ModellTab& t = mtab();
        t.bereich = ModellBereich::Painting;
        t.auswahl.clear();
        t.malen.nurZiel = false;
        t.malen.werkzeug = 0;
        t.malen.radiusPx = 18.0F;
        t.malen.pinsel.farbe = {1.0F, 0.0F, 0.0F, 1.0F};
    }));
    s.push_back(pause(0.4));
    s.push_back(tu("ZUSTAND " + was + ": eine Ansicht von vorn", [] {
        mtab().vierAnsichten = false;
        mtab().aktiv = 3;
        mtab().ansichten[3].art = AnsichtArt::Vorne;
        modellAnsichtEinpassenAktiv();
        g_app->modelDirty = true;
    }));
    s.push_back(pause(0.6));
}

// Offene Fragen ("ungespeicherte Aenderungen") mit Ja beantworten, bis `fertig` gilt
Schritt fragenMitJa(const std::string& was, std::function<bool()> fertig) {
    return Schritt{"ZUSTAND " + was, [fertig = std::move(fertig)](int b) {
                       if (g_app->frageOffen) {
                           const std::function<void()> ja = g_app->frageJa;
                           g_app->frageOffen = false;
                           g_app->frageJa = nullptr;
                           g_app->frageNein = nullptr;
                           if (ja) { ja(); }
                       }
                       return (fertig() && !g_app->frageOffen) || b > 300;
                   }};
}

// Alle Reiter bis auf einen leeren schliessen (ohne Rueckfrage: verwerfen) - der Zustand nach dem Start
void allesZu(std::vector<Schritt>& s, const std::string& was) {
    s.push_back(tu("ZUSTAND " + was + ": alle Reiter schliessen", [] {
        for (int i = modellReiterZahl() - 1; i >= 0; --i) { modellReiterSchliessen(i); }
    }));
    s.push_back(fragenMitJa(was + ": verwerfen", [] { return modellReiterZahl() == 1 && g_app->model.empty(); }));
    s.push_back(pause(0.4));
}

struct MalStand {
    std::vector<std::string> erster, zweiter;
    long long nummerErster = -1, nummerZweiter = -1;
    int bilderZweiter = 0;
    int reiterNachSchliessen = -1;
    bool leerNachSchliessen = false;
};

// --- k4: ein Reiter, Schliessen zwischen zwei Strichen ----------------------------------------------------------------------------
void k4Schritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<MalStand>();
    allesZu(s, "k4");
    for (Schritt& x : mb1::laden(kAlora)) { add(std::move(x)); }
    malenBereit(s, "k4");
    add(t1411::oStrich("k4 erster Strich vom Rumpf zum Gesicht", "torso", "head_face"));
    add(pause(0.3));
    add(tu("ZUSTAND k4: nach dem ersten Strich", [st] {
        st->erster = t1411::oBemalt();
        st->nummerErster = mtab().malen.strichNummer;
        melde("k4 erster Strich: Nr. " + std::to_string(st->nummerErster) + ", bemalt " + t1411::oListe(st->erster));
        modellReiterSchliessen(modellReiterAktiv());
    }));
    add(fragenMitJa("k4: den Reiter schliessen, verwerfen", [] { return g_app->model.empty(); }));
    add(pause(0.5));
    add(tu("ZUSTAND k4: nach dem Schliessen", [st] {
        st->reiterNachSchliessen = modellReiterZahl();
        st->leerNachSchliessen = g_app->model.empty() && mtab().malen.strichNummer == 0;
        melde("k4 nach dem Schliessen: " + std::to_string(st->reiterNachSchliessen) + " Reiter, Modell " + (g_app->model.empty() ? "keins" : g_app->modelPath) +
              ", Strich Nr. " + std::to_string(mtab().malen.strichNummer));
    }));
    for (Schritt& x : mb1::laden(kAlora)) { add(std::move(x)); }
    malenBereit(s, "k4 (wieder geladen)");
    add(t1411::oStrich("k4 zweiter Strich vom Rumpf zum Gesicht", "torso", "head_face"));
    add(pause(0.3));
    add(tu("ZUSTAND k4: nach dem zweiten Strich", [st] {
        st->zweiter = t1411::oBemalt();
        st->nummerZweiter = mtab().malen.strichNummer;
        st->bilderZweiter = mtab().malen.strichBilder;
        melde("k4 zweiter Strich: Nr. " + std::to_string(st->nummerZweiter) + ", bemalt " + t1411::oListe(st->zweiter) + ", Bilder im Strich " +
              std::to_string(st->bilderZweiter));
    }));
    add(pruefe("ZUSTAND k4: der erste Strich malt in Rumpf und Gesicht, der letzte Reiter wird beim Schliessen leer (Strichnummer wieder 0)", [st] {
        return st->erster.size() >= 2U && mitName(st->erster, "torso") && mitName(st->erster, "face") && st->reiterNachSchliessen == 1 && st->leerNachSchliessen;
    }));
    add(pruefe("ZUSTAND k4: nach Schliessen und neuem Laden malt derselbe Strich (wieder Nr. 1) in die Bilder des geladenen Modells - Rumpf und Gesicht", [st] {
        return st->nummerZweiter == st->nummerErster && st->zweiter.size() == st->erster.size() && mitName(st->zweiter, "torso") && mitName(st->zweiter, "face") &&
               st->bilderZweiter == static_cast<int>(st->zweiter.size());
    }));
    add(tu("ZUSTAND k4: zurueck", [] {
        mtab().ansichten[3].art = AnsichtArt::Perspektive;
        mtab().bereich = ModellBereich::Ansehen;
    }));
    allesZu(s, "k4 Ende");
}

// --- k4b: zwei Reiter - der Merker aus dem einen gilt im anderen, dessen erster Strich dieselbe Nummer hat --------------------------
void k4bSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<MalStand>();
    allesZu(s, "k4b");
    for (Schritt& x : mb1::laden(kAlora)) { add(std::move(x)); }
    malenBereit(s, "k4b alora");
    add(t1411::oStrich("k4b alora vom Rumpf zum Gesicht", "torso", "head_face"));
    add(pause(0.3));
    add(tu("ZUSTAND k4b: alora nach dem Strich, kyle in einem neuen Reiter", [st] {
        st->erster = t1411::oBemalt();
        st->nummerErster = mtab().malen.strichNummer;
        melde("k4b erster Strich (alora, Reiter 1): Nr. " + std::to_string(st->nummerErster) + ", bemalt " + t1411::oListe(st->erster));
        modellInNeuemReiterAusArchiv(kKyle);
    }));
    add(warteBis("ZUSTAND k4b: kyle ist im zweiten Reiter geladen", [] { return modellReiterZahl() == 2 && g_app->modelPath == kKyle; }, 600));
    add(pause(0.6));
    add(tu("ZUSTAND k4b: vom zweiten Reiter aus den ersten (alora, bemalt) schliessen", [] { modellReiterSchliessen(0); }));
    add(fragenMitJa("k4b: den ersten Reiter schliessen, verwerfen", [] { return modellReiterZahl() == 1; }));
    add(pause(0.5));
    add(tu("ZUSTAND k4b: nach dem Schliessen", [st] {
        st->reiterNachSchliessen = modellReiterZahl();
        st->leerNachSchliessen = g_app->modelPath == kKyle && mtab().malen.strichNummer == 0;
        melde("k4b nach dem Schliessen: " + std::to_string(st->reiterNachSchliessen) + " Reiter, Modell " + g_app->modelPath + ", Strich Nr. " +
              std::to_string(mtab().malen.strichNummer));
    }));
    for (Schritt& x : mb1::laden(kAlora)) { add(std::move(x)); }
    malenBereit(s, "k4b (alora im verbliebenen Reiter)");
    add(t1411::oStrich("k4b zweiter Strich vom Rumpf zum Gesicht", "torso", "head_face"));
    add(pause(0.3));
    add(tu("ZUSTAND k4b: nach dem zweiten Strich", [st] {
        st->zweiter = t1411::oBemalt();
        st->nummerZweiter = mtab().malen.strichNummer;
        st->bilderZweiter = mtab().malen.strichBilder;
        melde("k4b zweiter Strich (alora, verbliebener Reiter): Nr. " + std::to_string(st->nummerZweiter) + ", bemalt " + t1411::oListe(st->zweiter) +
              ", Bilder im Strich " + std::to_string(st->bilderZweiter));
    }));
    add(pruefe("ZUSTAND k4b: die Probe gilt - Strich in alora, kyle im zweiten Reiter, der erste geschlossen; im verbliebenen gab es noch keinen Strich", [st] {
        return st->erster.size() >= 2U && mitName(st->erster, "torso") && mitName(st->erster, "face") && st->reiterNachSchliessen == 1 && st->leerNachSchliessen;
    }));
    add(pruefe("ZUSTAND k4b: der erste Strich im verbliebenen Reiter (dieselbe Nummer) malt in die Bilder des dort geladenen Modells - Rumpf und Gesicht", [st] {
        return st->nummerZweiter == st->nummerErster && st->zweiter.size() == st->erster.size() && mitName(st->zweiter, "torso") && mitName(st->zweiter, "face") &&
               st->bilderZweiter == static_cast<int>(st->zweiter.size());
    }));
    add(tu("ZUSTAND k4b: zurueck", [] {
        mtab().ansichten[3].art = AnsichtArt::Perspektive;
        mtab().bereich = ModellBereich::Ansehen;
    }));
    allesZu(s, "k4b Ende");
}

// --- k3: eigenes Skelett, Reiterwechsel, Strg+Z -----------------------------------------------------------------------------------
struct SkelettStand {
    std::string glaDatei;
    std::size_t knochenDatei = 0;
    std::string glaEigen;
    std::size_t knochenEigen = 0;
    std::string glaZurueck;
    std::size_t knochenZurueck = 0;
    std::string glaEnde;
    std::size_t knochenEnde = 0;
    bool neu = false;
    bool zurueckgenommen = false;
};

void k3Schritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<SkelettStand>();
    allesZu(s, "k3");
    for (Schritt& x : mb1::laden(kBlaster)) { add(std::move(x)); }
    add(tu("ZUSTAND k3: Bereich Animation, die GLA der Datei", [st] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        st->glaDatei = g_app->anim.skeletonName;
        st->knochenDatei = g_app->anim.bones.size();
    }));
    add(pause(0.6));
    add(tu("ZUSTAND k3: Neues Skelett cw_zustand", [st] {
        std::snprintf(modellCw().skelettName, sizeof modellCw().skelettName, "cw_zustand");
        st->neu = modellSkelettNeu() && modellCwEigenesSkelett();
    }));
    add(pause(0.4));
    add(tu("ZUSTAND k3: die Anzeige mit dem eigenen Skelett, kyle in einem neuen Reiter", [st] {
        st->glaEigen = g_app->anim.skeletonName;
        st->knochenEigen = g_app->anim.bones.size();
        modellInNeuemReiterAusArchiv(kKyle);
    }));
    add(warteBis("ZUSTAND k3: kyle ist im zweiten Reiter geladen", [] { return modellReiterZahl() == 2 && g_app->modelPath == kKyle; }, 600));
    add(pause(0.6));
    add(tu("ZUSTAND k3: zurueck zum ersten Reiter", [] { modellReiterWechseln(0); }));
    add(warteBis("ZUSTAND k3: der Blaster ist wieder aktiv", [] { return g_app->modelPath == kBlaster; }, 300));
    add(pause(0.5));
    add(tu("ZUSTAND k3: nach dem Wechsel zurueck, dann Strg+Z bis vor Neues Skelett", [st] {
        st->glaZurueck = g_app->anim.skeletonName;
        st->knochenZurueck = g_app->anim.bones.size();
        // Neues Skelett ist ein Schritt; mehr als drei waeren ein anderer Fehler
        for (int i = 0; i < 3 && modellCwEigenesSkelett(); ++i) { st->zurueckgenommen = mtab().dok.rueckgaengig(); }
    }));
    add(pause(0.5));
    add(tu("ZUSTAND k3: die Anzeige nach Strg+Z", [st] {
        st->glaEnde = g_app->anim.skeletonName;
        st->knochenEnde = g_app->anim.bones.size();
        melde("k3 GLA der Datei " + st->glaDatei + " (" + std::to_string(st->knochenDatei) + " Knochen), eigenes Skelett " + st->glaEigen + " (" +
              std::to_string(st->knochenEigen) + "), nach dem Wechsel zurueck " + st->glaZurueck + " (" + std::to_string(st->knochenZurueck) +
              "), nach Strg+Z " + st->glaEnde + " (" + std::to_string(st->knochenEnde) + "), eigenes Skelett im Dokument " +
              (modellCwEigenesSkelett() ? "ja" : "nein"));
    }));
    add(pruefe("ZUSTAND k3: Neues Skelett steht in der Anzeige und bleibt dort nach dem Wechsel in einen anderen Reiter und zurueck", [st] {
        return st->neu && st->glaEigen == "models/players/cw_zustand/cw_zustand" && st->knochenEigen == 1U && st->glaZurueck == st->glaEigen &&
               st->knochenZurueck == 1U && st->glaDatei != st->glaEigen;
    }));
    add(pruefe("ZUSTAND k3: Strg+Z nach dem Reiterwechsel stellt die GLA der Datei wieder in die Anzeige (Name und Knochenzahl wie geladen)", [st] {
        return st->zurueckgenommen && !modellCwEigenesSkelett() && st->glaEnde == st->glaDatei && st->knochenEnde == st->knochenDatei;
    }));
    add(tu("ZUSTAND k3: zurueck", [] { mtab().bereich = ModellBereich::Ansehen; }));
    allesZu(s, "k3 Ende");
}

// --- k5: die Knochenwahl der Bolt-Gruppe ueberlebt das Laden eines Modells mit weniger Knochen -------------------------------------
struct BoltStand {
    int wahlKyle = -1;
    std::size_t knochenKyle = 0;
    int wahlNachLaden = -2;
    std::size_t knochenBlaster = 0;
    int knochenZahlDok = 0;
    bool angelegt = false;
    int boltKnochen = -2;
    std::string meldung;
};

void k5Schritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<BoltStand>();
    allesZu(s, "k5");
    for (Schritt& x : mb1::laden(kKyle)) { add(std::move(x)); }
    add(tu("ZUSTAND k5: kyle - in der Gruppe Bolts den letzten Knochen waehlen (wie die Klappliste)", [st] {
        modellBedienungSetzen(0);
        st->knochenKyle = g_app->anim.bones.size();
        st->wahlKyle = static_cast<int>(st->knochenKyle) - 1;
        modellCw().boltKnochen = st->wahlKyle;
    }));
    add(pause(0.4));
    for (Schritt& x : mb1::laden(kBlaster)) { add(std::move(x)); }
    add(pause(0.4));
    add(tu("ZUSTAND k5: der Blaster - Bolt *zustand1 anlegen, ohne die Klappliste anzufassen", [st] {
        ModellCw& c = modellCw();
        st->knochenBlaster = g_app->anim.bones.size();
        st->knochenZahlDok = mtab().dok.inhalt().knochenZahl;
        st->wahlNachLaden = c.boltKnochen;
        std::snprintf(c.boltName, sizeof c.boltName, "*zustand1");
        c.boltOrt[0] = c.boltOrt[1] = c.boltOrt[2] = 0.0F;
        c.boltWinkel[0] = c.boltWinkel[1] = c.boltWinkel[2] = 0.0F;
        st->angelegt = modellBoltAnlegen();
        st->meldung = mtab().meldung;
        const modell::Inhalt& in = mtab().dok.inhalt();
        const int t = in.teilIndex("*zustand1");
        st->boltKnochen = t >= 0 ? modell::boltKnochen(in.teile[static_cast<std::size_t>(t)]) : -2;
        melde("k5 kyle " + std::to_string(st->knochenKyle) + " Knochen, Wahl " + std::to_string(st->wahlKyle) + "; Blaster " +
              std::to_string(st->knochenBlaster) + " Knochen (Dokument " + std::to_string(st->knochenZahlDok) + "), Wahl nach dem Laden " +
              std::to_string(st->wahlNachLaden) + ", angelegt " + std::to_string(st->angelegt ? 1 : 0) + ", Knochen des Bolts " +
              std::to_string(st->boltKnochen) + ", Meldung '" + st->meldung.substr(0, 160) + "'");
        if (st->angelegt) { (void)mtab().dok.rueckgaengig(); }
    }));
    // Massstab ist die Knochenzahl des Dokuments (sie steht in der .glm): der Blaster hat in der Anzeige kein Skelett (0 Knochen).
    add(pruefe("ZUSTAND k5: die Probe gilt - kyle hat mehr Knochen als der Blaster (Knochenzahl des Dokuments)", [st] {
        return st->knochenZahlDok > 0 && st->knochenKyle > static_cast<std::size_t>(st->knochenZahlDok) && st->knochenBlaster < st->knochenKyle;
    }));
    add(pruefe("ZUSTAND k5: nach dem Laden eines Modells mit weniger Knochen nennt die Knochenwahl der Bolts einen Knochen dieses Modells", [st] {
        return st->wahlNachLaden >= 0 && st->wahlNachLaden < st->knochenZahlDok;
    }));
    add(pruefe("ZUSTAND k5: ein angelegter Bolt haengt an einem Knochen, den das Modell hat", [st] {
        return st->angelegt && st->boltKnochen >= 0 && st->boltKnochen < st->knochenZahlDok;
    }));
    allesZu(s, "k5 Ende");
}

// --- k5m (Teil 3): die Absage wird gemeldet -----------------------------------------------------------------------------------------
// Hat die GLA der Anzeige mehr Knochen, als die .glm nennt (falsche GLA zum Modell), laesst die Klappliste einen Knochen jenseits
// der Zahl waehlen. Die Bibliothek weist ihn ab (K5); "Add bolt" und "Apply" sagen es, statt still nichts zu tun oder "Name
// vergeben" zu melden. Das fremde Skelett steht nur innerhalb des einen Schritts in der Anzeige - kein Bild wird damit gezeichnet.
struct MeldeStand {
    int knochenZahlDok = 0;
    std::size_t teileVorher = 0, teileNachher = 0;
    bool angelegt = true;
    std::string meldung, soll;
    bool gueltigAngelegt = false, gesetzt = true;
    int knochenNachSetzen = -2;
    std::string meldungSetzen;
};

std::string text(Str s, auto... a) {
    char b[600];
    std::snprintf(b, sizeof b, tr(s), a...);
    return b;
}

void k5mSchritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<MeldeStand>();
    allesZu(s, "k5m");
    for (Schritt& x : mb1::laden(kBlaster)) { add(std::move(x)); }
    add(pause(0.4));
    add(tu("ZUSTAND k5m: Skelett der Anzeige mit fuenf Knochen, die .glm nennt weniger - Add bolt und Apply am letzten", [st] {
        modellBedienungSetzen(0);
        ModellCw& c = modellCw();
        GlaAnimation fremd;
        fremd.name = "zustand_fremd";
        for (int i = 0; i < 5; ++i) {
            GlaBone b;
            b.name = "zk" + std::to_string(i);
            b.parent = i - 1;
            fremd.bones.push_back(b);
        }
        std::swap(g_app->anim, fremd);
        st->knochenZahlDok = mtab().dok.inhalt().knochenZahl;
        st->teileVorher = mtab().dok.inhalt().teile.size();
        st->soll = text(Str::CwBoltKnochenFehlt, "*zustand2", "zk4", st->knochenZahlDok);
        std::snprintf(c.boltName, sizeof c.boltName, "*zustand2");
        c.boltOrt[0] = c.boltOrt[1] = c.boltOrt[2] = 0.0F;
        c.boltWinkel[0] = c.boltWinkel[1] = c.boltWinkel[2] = 0.0F;
        c.boltKnochen = 4;
        mtab().meldung.clear();
        st->angelegt = modellBoltAnlegen();
        st->meldung = mtab().meldung;
        st->teileNachher = mtab().dok.inhalt().teile.size();
        // Apply: erst ein gueltiger Bolt (Knochen 0, er ist danach gewaehlt), dann den Knochen jenseits der Zahl uebernehmen
        c.boltKnochen = 0;
        st->gueltigAngelegt = modellBoltAnlegen();
        c.boltKnochen = 4;
        mtab().meldung.clear();
        st->gesetzt = modellBoltUebernehmen();
        st->meldungSetzen = mtab().meldung;
        const modell::Inhalt& in = mtab().dok.inhalt();
        const int t = in.teilIndex("*zustand2");
        st->knochenNachSetzen = t >= 0 ? modell::boltKnochen(in.teile[static_cast<std::size_t>(t)]) : -2;
        if (st->gueltigAngelegt) { (void)mtab().dok.rueckgaengig(); }
        c.boltKnochen = 0;
        c.boltGewaehlt = -1;
        std::swap(g_app->anim, fremd);
        melde("k5m Dokument " + std::to_string(st->knochenZahlDok) + " Knochen, Anzeige 5; Add bolt an Knochen 4: angelegt " +
              std::to_string(st->angelegt ? 1 : 0) + ", Teile " + std::to_string(st->teileVorher) + " -> " + std::to_string(st->teileNachher) +
              ", Meldung '" + st->meldung.substr(0, 160) + "'; Apply: gesetzt " + std::to_string(st->gesetzt ? 1 : 0) + ", Knochen danach " +
              std::to_string(st->knochenNachSetzen) + ", Meldung '" + st->meldungSetzen.substr(0, 160) + "'; Soll '" + st->soll + "'");
    }));
    add(pruefe("ZUSTAND k5m: die Probe gilt - die .glm nennt mindestens einen Knochen und weniger, als das Skelett der Anzeige hat", [st] {
        return st->knochenZahlDok > 0 && st->knochenZahlDok < 5;
    }));
    add(pruefe("ZUSTAND k5m: Add bolt an einem Knochen, den das Modell nicht hat, legt nichts an und meldet es", [st] {
        return !st->angelegt && st->teileNachher == st->teileVorher && st->meldung == st->soll;
    }));
    add(pruefe("ZUSTAND k5m: Apply mit einem solchen Knochen laesst den Bolt an seinem Knochen und meldet es (nicht den Namen)", [st] {
        return st->gueltigAngelegt && !st->gesetzt && st->knochenNachSetzen == 0 && st->meldungSetzen == st->soll;
    }));
    allesZu(s, "k5m Ende");
}

// --- k6: die Kette der Knochendarstellung folgt einem verschobenen Knochen des eigenen Skeletts -----------------------------------
struct KettenStand {
    bool skelett = false, body = false, barrel = false, verschoben = false, zurueck = false;
    int folgeVorher = -9, folgeVerschoben = -9, folgeZurueck = -9;
    std::size_t knochen = 0;
};

void k6Schritte(std::vector<Schritt>& s) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto st = std::make_shared<KettenStand>();
    allesZu(s, "k6");
    for (Schritt& x : mb1::laden(kBlaster)) { add(std::move(x)); }
    add(tu("ZUSTAND k6: Bereich Animation, Neues Skelett cw_kette, body bei (0 0 10), barrel bei (20 0 10) - in der X-Achse von body", [st] {
        modellBedienungSetzen(0);
        mtab().bereich = ModellBereich::Animation;
        ModellCw& c = modellCw();
        std::snprintf(c.skelettName, sizeof c.skelettName, "cw_kette");
        st->skelett = modellSkelettNeu();
        std::snprintf(c.knochenName, sizeof c.knochenName, "body");
        c.knochenEltern = 0;
        c.knochenOrt[0] = 0.0F;
        c.knochenOrt[1] = 0.0F;
        c.knochenOrt[2] = 10.0F;
        st->body = modellKnochenAnlegen();
        std::snprintf(c.knochenName, sizeof c.knochenName, "barrel");
        c.knochenEltern = 1;
        c.knochenOrt[0] = 20.0F;
        st->barrel = modellKnochenAnlegen();
    }));
    add(pause(0.5));
    add(tu("ZUSTAND k6: die Kette vorher; barrel nach (0 0 40) - senkrecht zur Achse von body", [st] {
        st->knochen = g_app->anim.bones.size();
        st->folgeVorher = modellKdKetteFolge(1);
        ModellCw& c = modellCw();
        c.knochenGewaehlt = 2;
        std::snprintf(c.knochenName, sizeof c.knochenName, "barrel");
        c.knochenEltern = 1;
        c.knochenOrt[0] = 0.0F;
        c.knochenOrt[1] = 0.0F;
        c.knochenOrt[2] = 40.0F;
        st->verschoben = modellKnochenUebernehmen();
    }));
    add(pause(0.5));
    add(tu("ZUSTAND k6: die Kette nach dem Verschieben; Strg+Z", [st] {
        st->folgeVerschoben = modellKdKetteFolge(1);
        st->zurueck = mtab().dok.rueckgaengig();
    }));
    add(pause(0.5));
    add(tu("ZUSTAND k6: die Kette nach Strg+Z", [st] {
        st->folgeZurueck = modellKdKetteFolge(1);
        melde("k6 " + std::to_string(st->knochen) + " Knochen, Folgegelenk von body: vorher " + std::to_string(st->folgeVorher) + ", barrel verschoben " +
              std::to_string(st->folgeVerschoben) + ", nach Strg+Z " + std::to_string(st->folgeZurueck));
    }));
    add(pruefe("ZUSTAND k6: die Probe gilt - eigenes Skelett mit model_root, body, barrel; barrel ist das Folgegelenk von body", [st] {
        return st->skelett && st->body && st->barrel && st->knochen == 3U && st->folgeVorher == 2;
    }));
    add(pruefe("ZUSTAND k6: nach dem Verschieben von barrel aus der Achse endet der Kasten von body nicht mehr an barrel", [st] {
        return st->verschoben && st->folgeVerschoben != 2;
    }));
    add(pruefe("ZUSTAND k6: Strg+Z stellt die Kette wieder her", [st] { return st->zurueck && st->folgeZurueck == 2; }));
    add(tu("ZUSTAND k6: zurueck", [] { mtab().bereich = ModellBereich::Ansehen; }));
    allesZu(s, "k6 Ende");
}

std::vector<Schritt> schritte(const char* nur) {
    std::vector<Schritt> s;
    const std::string n = nur != nullptr ? nur : "";
    if (n != "zustand") { return s; }
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto skala = std::make_shared<float>(1.0F);
    auto teiler = std::make_shared<float>(0.0F);
    auto bedienung = std::make_shared<int>(0);
    add(tu("ZUSTAND: Fenster, Skript fuer den Test", [=] {
        *skala = g_app->uiScale;
        (void)platform::hauptfensterGroesse(3840, 2160);
        g_app->uiScale = 1.5F;
        openScriptFromMemory("//Generated by BehavEd\nwait ( 1000.000 );\n", "zustand.txt");
    }));
    add(pause(0.8));
    add(tu("ZUSTAND: Aufteilung wie neue Einstellungen", [=] {
        *teiler = g_app->settings.splitModel;
        *bedienung = g_app->settings.modellBedienung;
        g_app->leftMode = 2;
        if (g_app->gamePaths.empty()) { rescanGamePaths(); }
        g_app->settings.splitModel = Settings{}.splitModel;
        g_app->settings.modellFeldBreite = 0.0F;
        g_app->settings.modellAnzeigeUmzugGesehen = true;
        g_app->mtab.vierAnsichten = false;
    }));
    add(pause(0.6));
    if (abschnitt("k4")) { k4Schritte(s); }
    if (abschnitt("k4b")) { k4bSchritte(s); }
    if (abschnitt("k3")) { k3Schritte(s); }
    if (abschnitt("k5")) { k5Schritte(s); }
    if (abschnitt("k5m")) { k5mSchritte(s); }
    if (abschnitt("k6")) { k6Schritte(s); }
    add(tu("ZUSTAND: zurueck", [=] {
        modellBedienungSetzen(*bedienung);
        g_app->settings.splitModel = *teiler;
        g_app->mtab.bereich = ModellBereich::Ansehen;
        g_app->uiScale = *skala;
        g_app->leftMode = 1;
        g_app->doc.markSaved();
    }));
    add(pause(0.3));
    return s;
}

}  // namespace zustand
