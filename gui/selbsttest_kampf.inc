// selbsttest_kampf.inc - KAMPF Stufe 1 (19.11.2026): Kaempfe in Zwischensequenzen wie im Spiel (BHED_EDITORTEST=kampf)
//
// Eingebunden an genau dieser Stelle von gui/selbsttest.cpp.
//
// Gemeldet (shank, 19.11.): "die Cutscenes stimmen nicht, wenn es fight scenes gibt, zum Beispiel bei der Mission anakin vs
// obi wan. Laufen die nur entlang statt zu kaempfen."
//
// Die Beispielszene ist md_afif/cutscene2_sith auf md_afif_sith (Movie Duels, nur gelesen): obi2 und ani2 sind Kino-NPCs
// (spawnflags 32), bekommen SET_WATCHTARGET aufeinander, einen Navgoal und SET_FIRE_WEAPON "true" - im Spiel drueckt
// NPC_BSCinematic daraufhin die Angriffstaste, PM_WeaponLightsaber waehlt die Zuege (bhed/kampf.h).
//
//   1. Beide Figuren fuehren in den ersten drei Sekunden Angriffe aus (Zuege aus dem Kampfplan am Oberkoerper).
//   2. Wo sich die Klingen beruehren, klirrt es (Klirren zwischen den beiden); der kleinste Klingenabstand steht im Protokoll.
//   3. Weg und Abstand wie im Skript: der Ort jeder Figur ist der ihres Wegs, mit und ohne Kampf derselbe; die Abstandskurve
//      steht im Protokoll.
//   4. Gleiche Saat gibt denselben Kampf, "Andere Variante" einen anderen; zurueck auf der alten Saat wieder den ersten.
//   5. Der Zustand zu einer Zeit haengt nicht davon ab, was vorher abgefragt wurde (Sprung auf der Zeitleiste).
//   6. Eine Szene ohne SET_FIRE_WEAPON mit Schwert hat keinen Kampfplan (md_afif/cutscene4_sith).
//   7. Keine Stelle der Engine-Scheibe erreicht, die die Umgebung als unerreichbar beantwortet.
//   8. Unter dem Regelwerk OpenJK kaempfen beide ebenfalls (mit der Zugwahl von OpenJK).
//  10. Stufe 2: Nach einem Klirren spielt der Treffende den Abpraller oder die Ablenkung (die Entscheidung des Servers und
//      PM_SaberBlocking, beide aus der Quelle geschnitten). Rot: BHED_KAMPF_KONTAKT=0 (der Stand von Stufe 1).
//   9. Nachtrag 2: Der Knopf "Andere Variante" nimmt der Leiste der Zeitleiste nichts weg - alles, was dort ohne Kampf zu
//      sehen ist, ist es mit Kampf auch, bei 2538 und bei 1920 Breite (Fotos kampf_leiste_<breite>_<mit|ohne>). Rot war der
//      Textknopf: er schob "Insert camera ..." bei 2538 Breite aus dem Fenster.
//
// Rot: derselbe Lauf mit BHED_KAMPF=0 (der Kampf ist aus, die Figuren laufen wie vor KAMPF) - Punkt 1 und 2 schlagen fehl.
// Fotos (BHED_FOTOS): kampf_<ms> alle 100 ms der ersten vier Sekunden, Fenster 2560 x 1440 bei Oberflaeche 1,5, durch die Kamera
// der Szene.
namespace kampftest {

struct Stand {
    bool daten = true;         // Karte und Skript von Movie Duels gefunden
    std::string grund;
    int obi = -1;
    int ani = -1;
    std::string folge[2];      // Zuege der ersten Saat (obi, ani)
    std::string folgeNeu[2];
    int saatVorher = 0;
    int regelVorher = 0;
    float skala = 1.0F;
    float klingenNah = 1.0e9F;   // kleinster Abstand der gezeichneten Klingen von obi2 und ani2 (Fotobilder)
    double klingenNahMs = -1.0;
    int klirren = 0;             // Klirren obi2-ani2 ueber die Saaten 0 bis 5
    int abpraller = 0;           // Stufe 2: davon mit Abpraller oder Ablenkung des Treffenden danach
    // Punkt 9: was in der Leiste der Zeitleiste zu sehen ist - [0] Fenster 2560 bei Oberflaeche 1,5 (Foto 2538 breit),
    // [1] Fenster 1942 bei 1,0 (Foto 1920 breit); mit Kampf (cutscene2_sith) und ohne (cutscene4_sith)
    std::set<std::string> leisteMit[2];
    std::set<std::string> leisteOhne[2];
    // nur fuer die Fotos der ersten vier Sekunden (BHED_KAMPF_FOTO_SAAT, BHED_KAMPF_FOTO_SKALA)
    int fotoSaat = 0;
    float fotoSkala = 1.5F;
};

// Punkt 9: die Elemente in der Leiste der Zeitleiste (dieselbe Zeile und dasselbe Fenster wie der Tempo-Waehler "##tempo"),
// von denen mindestens eine Icon-Breite im sichtbaren Bereich liegt. Die ganze Zeile steht im Protokoll.
std::set<std::string> leisteSichtbar(const char* wann) {
    std::set<std::string> da;
    const Element* tempo = finde("##tempo", "", 0, false);
    if (tempo == nullptr) {
        diag::detail(std::string("Knopftest: KAMPF 9 Leiste ") + wann + ": der Tempo-Waehler ist nicht da");
        return da;
    }
    const std::string fenster = tempo->innen;
    const float mitte = tempo->rect.GetCenter().y;
    const float h = tempo->rect.GetHeight();
    std::string zeile;
    for (const Element& e : g_elemente) {
        if (e.label.empty() || e.innen != fenster || std::fabs(e.rect.GetCenter().y - mitte) > h * 0.5F) { continue; }
        const float brauch = std::min(e.rect.GetWidth(), h);
        const bool sicht = e.clip.GetWidth() > 0.0F && e.rect.Min.x >= e.clip.Min.x - 1.0F &&
                           e.rect.Min.x + brauch <= e.clip.Max.x + 1.0F;
        if (sicht) { da.insert(e.label); }
        zeile += "\"" + e.label + "\"" + (sicht ? " " : "(nicht zu sehen) ");
    }
    diag::detail(std::string("Knopftest: KAMPF 9 Leiste ") + wann + ": " + zeile);
    return da;
}

// Kleinster Abstand zweier Strecken (Abtastung in 16 Schritten je Strecke - fuer eine Messzeile genau genug).
float streckenAbstand(const float a0[3], const float a1[3], const float b0[3], const float b1[3]) {
    float best = 1.0e9F;
    for (int i = 0; i <= 16; ++i) {
        for (int j = 0; j <= 16; ++j) {
            float d = 0.0F;
            for (int k = 0; k < 3; ++k) {
                const float p = a0[k] + (a1[k] - a0[k]) * static_cast<float>(i) / 16.0F;
                const float q = b0[k] + (b1[k] - b0[k]) * static_cast<float>(j) / 16.0F;
                d += (p - q) * (p - q);
            }
            best = std::min(best, d);
        }
    }
    return std::sqrt(best);
}

int figur(const char* name) {
    for (std::size_t i = 0; i < g_app->scene.actors.size(); ++i) {
        std::string n = g_app->scene.actors[i].name;
        for (char& c : n) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        if (n == name) { return static_cast<int>(i); }
    }
    return -1;
}
// Die Zuege einer Figur als Text: Zeit:Animation je Stueck.
std::string folgeVon(int i) {
    std::string t;
    if (i < 0) { return t; }
    const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
    if (!a.kampf) { return t; }
    for (const KampfStueck& s : a.kampf->torso) {
        t += std::to_string(static_cast<int>(s.abMs)) + ":" + s.anim + ";";
    }
    return t;
}
bool skriptOeffnen(const std::string& name) {
    std::string data;
    std::string gefunden;
    for (const char* ext : {".txt", ".icarus", ".ibi", ".IBI"}) {
        if (readFromArchives("scripts/" + name + ext, data)) {
            gefunden = ext;
            break;
        }
    }
    if (gefunden.empty()) { return false; }
    while (g_app->tabs.size() > 1) { reiterSchliessen(static_cast<int>(g_app->tabs.size()) - 1); }
    g_app->doc = Document{Script{}};
    g_app->path.clear();
    g_app->shownName.clear();
    g_app->skriptPfad.clear();
    openScriptFromMemory(data, name + gefunden);
    g_app->camTrackValid = false;
    g_app->throughCamera = true;
    g_app->playing = false;
    g_app->playMs = 0.0;
    g_app->audioUpTo = -1.0;
    g_app->mapDirty = true;
    return true;
}

}  // namespace kampftest

namespace kampftest {
// --- KAMPF a (21.11.2026): Machtkraefte aus dem Skript -------------------------------------------------------------
// md_dd/end_sith auf md_dd_sith (Movie Duels): emperor2 bekommt SET_FORCE_LIGHTNING_LEVEL 3 und SET_FORCE_LIGHTNING "true"
// und toetet damit vader5 (SET_SOLID true, Klinge an). Im Spiel loest WP_CheckForcedPowers im naechsten ClientThink
// ForceLightning aus: Animation, Klang, s.loopSound, der Blitz in cgame an beiden Haenden (keine Waffe, Stufe 3), und
// ForceShootLightning trifft, wer im Kegel vor ihm steht (bhed/kampf.h, aus der Quelle geschnitten).
//  11. emperor2 fuehrt den Blitz (KampfPlan::blitz), mit beiden Haenden.
//  12. Die Vorschau zeichnet ihn: force/lightningwide an den Haenden, nur solange er laeuft.
//  13. Die Klaenge: ForceLightning auf CHAN_BODY (lightning3.mp3 in Movie Duels) und die Schleife.
//  14a. vader5 steht vor ihm, gehoert aber zu seinem Team - wie im Spiel trifft ihn der Blitz nicht.
//  14b. md_tfu/end_jedi (md_tfu_jedi): wer vor einem Werfer steht und zu einem anderen Team gehoert, wird getroffen.
//  14c. Die Huelle des Schocks wird an der getroffenen Figur gezeichnet (Fotos machtziel_<nn>).
//  15. Nichts Unerreichbares.
//  16. Unter OpenJK ebenso (lightning.wav, Schleife lightning2.wav).
// Rot: derselbe Lauf mit BHED_KAMPF_MACHT=0 (die Kraefte aus dem Skript sind aus - der Stand vor KAMPF a).
// Fotos (BHED_FOTOS): macht_<nn> ab 300 ms vor dem Blitz alle 100 ms, durch die Kamera der Szene.
// BHED_KAMPF_NUR_MACHT=1: nur diese Punkte (Rot/Gruen und Bildfolge).
struct MachtStand {
    int kaiser = -1;
    int vader = -1;
    double blitzAb = -1.0;
    double blitzBis = -1.0;
    int blitzBilder = 0;
    bool beideHaende = false;
    int regelVorher = 0;
    double schockAb = -1.0;   // md_tfu/end_jedi: der erste Schock (Fotos)
    int huellenVorher = 0;
};
double blitzZeit(const Actor& a, double& bis, int& bilder, bool& beide) {
    double ab = -1.0;
    bis = -1.0;
    bilder = 0;
    beide = false;
    if (!a.kampf) { return ab; }
    for (std::size_t i = 0; i < a.kampf->blitz.size(); ++i) {
        if (a.kampf->blitz[i] == 0) { continue; }
        const double t = a.kampf->abMs + static_cast<double>(i) * kKampfDenkMs;
        if (ab < 0.0) { ab = t; }
        bis = t;
        ++bilder;
        beide = beide || a.kampf->blitz[i] == 3;
    }
    return ab;
}
// Das Denkbild nach dem ersten SET_FORCE_LIGHTNING "true" der Szene (auch ohne Kraefte, BHED_KAMPF_MACHT=0 - fuer dieselben
// Fotozeiten vorher und nachher).
double ersterBlitzBefehl() {
    double t = -1.0;
    for (const Actor& a : g_app->scene.actors) {
        for (const ActorStep& st : a.steps) {
            if (st.kind == ActorStep::Kind::Macht && st.text == "FP_LIGHTNING" && st.value > 0.5F && (t < 0.0 || st.startMs < t)) {
                t = st.startMs;
            }
        }
    }
    return t < 0.0 ? 0.0 : (std::floor(t / kKampfDenkMs) + 1.0) * kKampfDenkMs;
}
void machtSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<MachtStand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    add(tu("KAMPF a: Karte md_dd_sith", [z] {
        z->daten = true;
        g_app->uiScale = z->fotoSkala;
        if (!loadMapFromArchive("maps/md_dd_sith.bsp")) {
            z->daten = false;
            z->grund = "maps/md_dd_sith.bsp (Movie Duels) nicht in den Spielordnern";
        }
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a: Karte bereit", [z] { return !z->daten || g_app->mapBereit; }, 2400));
    add(tu("KAMPF a: md_dd/end_sith oeffnen", [z] {
        if (!z->daten) { return; }
        if (!skriptOeffnen("md_dd/end_sith")) {
            z->daten = false;
            z->grund = "scripts/md_dd/end_sith (Movie Duels) nicht in den Spielordnern";
        }
    }));
    add(warteBis("KAMPF a: Szene aufgebaut", [z] { return !z->daten || g_app->camTrackValid; }, 2400));
    add({"KAMPF a: vorlaufen", [z](int b) {
             if (!z->daten) { return true; }
             if (b >= 12) {
                 g_app->playing = false;
                 g_app->playMs = 0.0;
                 g_app->mapDirty = true;
                 return true;
             }
             g_app->playing = false;
             g_app->playMs = b * 1000.0;
             g_app->mapDirty = true;
             return false;
         }});
    add(warteBis("KAMPF a: Szene steht", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 1200));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 11: emperor2 fuehrt den Blitz aus dem Skript (SET_FORCE_LIGHTNING), mit beiden Haenden", fehlt, [m] {
        m->kaiser = figur("emperor2");
        m->vader = figur("vader5");
        if (m->kaiser < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->kaiser)];
        m->blitzAb = blitzZeit(a, m->blitzBis, m->blitzBilder, m->beideHaende);
        std::string befehle;
        for (const ActorStep& st : a.steps) {
            if (st.kind == ActorStep::Kind::Macht || st.kind == ActorStep::Kind::MachtStufe) {
                befehle += st.text + (st.kind == ActorStep::Kind::MachtStufe ? "_LEVEL " : " ") + std::to_string(static_cast<int>(st.value)) +
                           "@" + std::to_string(static_cast<int>(st.startMs)) + " ";
            }
        }
        std::string torso;
        if (a.kampf) {
            for (const KampfStueck& k : a.kampf->torso) {
                if (!k.anim.empty()) { torso += std::to_string(static_cast<int>(k.abMs)) + ":" + k.anim + " "; }
            }
        }
        diag::detail("Knopftest: KAMPF 11 emperor2: Befehle " + befehle + "| Blitz " + std::to_string(static_cast<int>(m->blitzAb)) +
                     " bis " + std::to_string(static_cast<int>(m->blitzBis)) + " ms, " + std::to_string(m->blitzBilder) +
                     " Denkbilder, beide Haende " + (m->beideHaende ? "ja" : "nein") + " | Oberkoerper " + torso);
        return m->blitzBilder >= 10 && m->beideHaende;
    }));
    add(pruefeMitDaten("KAMPF 12: die Vorschau zeichnet den Blitz an den Haenden (force/lightningwide), nur solange er laeuft", fehlt, [m] {
        if (m->kaiser < 0 || m->blitzAb < 0.0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->kaiser)];
        const double mitte = std::floor((m->blitzAb + m->blitzBis) / 2.0 / 8.0) * 8.0;
        const ActorState st = a.at(mitte);
        int nahe = 0;
        int alle = 0;
        for (const EffectInstance& e : machtEffekteBei(mitte)) {
            ++alle;
            const float dx = e.origin[0] - st.pos[0];
            const float dy = e.origin[1] - st.pos[1];
            if (std::sqrt(dx * dx + dy * dy) < 60.0F && e.achseGesetzt) { ++nahe; }
        }
        const std::size_t vorher = m->blitzAb > 1000.0 ? machtEffekteBei(m->blitzAb - 1000.0).size() : 0U;
        const std::size_t nachher = machtEffekteBei(m->blitzBis + 1500.0).size();
        diag::detail("Knopftest: KAMPF 12 bei " + std::to_string(static_cast<int>(mitte)) + " ms: " + std::to_string(alle) +
                     " Effekte, davon " + std::to_string(nahe) + " an den Haenden (unter 60 Einheiten); 1 s davor " +
                     std::to_string(vorher) + ", 1,5 s danach " + std::to_string(nachher));
        return nahe >= 2 && vorher == 0U && nachher == 0U;
    }));
    add(pruefeMitDaten("KAMPF 13: ForceLightning spielt seinen Klang auf CHAN_BODY und haelt die Schleife s.loopSound", fehlt, [m] {
        if (m->kaiser < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->kaiser)];
        if (!a.kampf) { return false; }
        std::string klaenge;
        bool koerper = false;
        for (const KampfPlan::MachtKlang& k : a.kampf->machtKlaenge) {
            klaenge += k.klang.datei + "@" + std::to_string(static_cast<int>(k.ms)) + "/" + std::to_string(k.klang.kanal) + " ";
            koerper = koerper || (k.klang.kanal == static_cast<int>(sound::Kanal::Body) && k.klang.datei.find("lightning") != std::string::npos);
        }
        const std::string schleife = machtSchleifeBei(a, (m->blitzAb + m->blitzBis) / 2.0);
        diag::detail("Knopftest: KAMPF 13 emperor2: Klaenge " + klaenge + "| Schleife mitten im Blitz: " + schleife);
        return koerper && !schleife.empty();
    }));
    add(pruefeMitDaten("KAMPF 14a: vader5 steht vor emperor2, gehoert aber zu seinem Team (TEAM_ENEMY) - der Blitz trifft ihn nicht, "
                       "wie im Spiel (ForceLightningDamage: nur ein anderes Team oder ein Feind)", fehlt, [m] {
        if (m->vader < 0 || m->kaiser < 0) { return false; }
        const Actor& v = g_app->scene.actors[static_cast<std::size_t>(m->vader)];
        const Actor& k = g_app->scene.actors[static_cast<std::size_t>(m->kaiser)];
        const int nummer = 1 + m->vader;
        int gesehen = 0;
        std::string teams;
        if (k.machtQuelle) {
            for (const KampfTaktEingabe& e : k.machtQuelle->eingaben) {
                for (const KampfZiel& z : e.ziele) {
                    if (z.nummer != nummer) { continue; }
                    ++gesehen;
                    if (teams.empty()) {
                        teams = "vader5 " + z.team + " (Abstand " +
                                std::to_string(static_cast<int>(std::hypot(z.ort[0] - e.ort[0], z.ort[1] - e.ort[1]))) + ", Sicht " +
                                (z.sichtHand ? "ja" : "nein") + ", Spur " + std::to_string(z.spurHand) + "), emperor2 " + e.team;
                    }
                }
            }
        }
        diag::detail("Knopftest: KAMPF 14a: vader5 in " + std::to_string(gesehen) + " Denkbildern als Ziel gefragt: " + teams +
                     " | Schock " + std::to_string(v.machtSchock.size()) + ", Folgen " + (v.machtFolge ? "ja" : "nein"));
        return gesehen >= 10 && v.machtSchock.empty() && !v.machtFolge;
    }));
    add(pruefeMitDaten("KAMPF 15: keine Stelle der Engine-Scheibe erreicht, die als unerreichbar beantwortet ist (Kraefte)", fehlt, [m] {
        if (m->kaiser < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->kaiser)];
        if (a.kampf && !a.kampf->unerwartet.empty()) {
            diag::detail("Knopftest: KAMPF 15 emperor2: unerwartet " + a.kampf->unerwartet.front());
            return false;
        }
        return true;
    }));
    // Fotos fuer die Bildfolge (vorher = BHED_KAMPF_MACHT=0): ab 300 ms vor dem Blitz, alle 100 ms
    for (int i = 0; i < 24; ++i) {
        add(tu("KAMPF a: Zeit fuer Foto " + std::to_string(i), [z, m, i] {
            if (!z->daten) { return; }
            const double ab = ersterBlitzBefehl();
            g_app->throughCamera = true;
            g_app->playing = false;
            g_app->playMs = std::max(0.0, ab - 300.0) + i * 100.0;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF a: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char name[32];
        std::snprintf(name, sizeof(name), "macht_%02d", i);
        add(foto(name));
    }
    add(tu("KAMPF a: Regelwerk OpenJK", [z, m] {
        if (!z->daten) { return; }
        m->regelVorher = g_app->settings.regelwerk;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a: Szene unter OpenJK", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 16: unter OpenJK ebenso - der Blitz, lightning.wav auf CHAN_BODY, die Schleife lightning2.wav", fehlt, [m] {
        m->kaiser = figur("emperor2");
        if (m->kaiser < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->kaiser)];
        double bis = 0.0;
        int bilder = 0;
        bool beide = false;
        const double ab = blitzZeit(a, bis, bilder, beide);
        bool klang = false;
        if (a.kampf) {
            for (const KampfPlan::MachtKlang& k : a.kampf->machtKlaenge) { klang = klang || k.klang.datei == "sound/weapons/force/lightning.wav"; }
        }
        const std::string schleife = machtSchleifeBei(a, (ab + bis) / 2.0);
        diag::detail("Knopftest: KAMPF 16 emperor2 unter OpenJK: Blitz " + std::to_string(static_cast<int>(ab)) + " bis " +
                     std::to_string(static_cast<int>(bis)) + " ms, " + std::to_string(bilder) + " Denkbilder, Klang " +
                     (klang ? "da" : "fehlt") + ", Schleife " + schleife +
                     (a.kampf && !a.kampf->unerwartet.empty() ? ", unerwartet " + a.kampf->unerwartet.front() : std::string()));
        return bilder >= 10 && beide && klang && schleife == "sound/weapons/force/lightning2.wav" && a.kampf && a.kampf->unerwartet.empty() &&
               !regelwerkMovieDuels();
    }));
    add(tu("KAMPF a: zurueck zum Regelwerk davor", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = m->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    // --- 14b: md_tfu/end_jedi auf md_tfu_jedi - pal3 und sta4 setzen beide den Blitz, kot2 wird TEAM_PLAYER ---
    add(tu("KAMPF a: Karte md_tfu_jedi", [z] {
        if (!z->daten) { return; }
        if (!loadMapFromArchive("maps/md_tfu_jedi.bsp")) {
            z->daten = false;
            z->grund = "maps/md_tfu_jedi.bsp (Movie Duels) nicht in den Spielordnern";
        }
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a: Karte bereit", [z] { return !z->daten || g_app->mapBereit; }, 2400));
    add(tu("KAMPF a: md_tfu/end_jedi oeffnen", [z] {
        if (!z->daten) { return; }
        if (!skriptOeffnen("md_tfu/end_jedi")) {
            z->daten = false;
            z->grund = "scripts/md_tfu/end_jedi (Movie Duels) nicht in den Spielordnern";
        }
    }));
    add(warteBis("KAMPF a: Szene aufgebaut", [z] { return !z->daten || g_app->camTrackValid; }, 2400));
    add({"KAMPF a: vorlaufen", [z](int b) {
             if (!z->daten) { return true; }
             if (b >= 12) {
                 g_app->playing = false;
                 g_app->playMs = 0.0;
                 g_app->mapDirty = true;
                 return true;
             }
             g_app->playing = false;
             g_app->playMs = b * 2000.0;
             g_app->mapDirty = true;
             return false;
         }});
    add(warteBis("KAMPF a: Szene steht", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 1200));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 14b: md_tfu/end_jedi - wer vor einem Werfer steht und zu einem anderen Team gehoert, wird getroffen "
                       "(Schock PW_SHOCKED oder eine Animation aus ForceLightningDamage)", fehlt, [m] {
        std::string text;
        int getroffen = 0;
        m->schockAb = -1.0;
        for (const Actor& a : g_app->scene.actors) {
            double ab = 0.0;
            double bis = 0.0;
            int bilder = 0;
            bool beide = false;
            if (blitzZeit(a, bis, bilder, beide) >= 0.0) {
                ab = blitzZeit(a, bis, bilder, beide);
                text += a.name + " Blitz " + std::to_string(static_cast<int>(ab)) + "-" + std::to_string(static_cast<int>(bis)) + " (" +
                        std::to_string(bilder) + "); ";
            }
            if (!a.machtSchock.empty() || a.machtFolge) {
                ++getroffen;
                const ActorState st = a.at(a.machtSchock.empty() ? 0.0 : a.machtSchock.front().first + 300.0);
                char ort[96];
                std::snprintf(ort, sizeof(ort), " (bei %.0f %.0f %.0f, sichtbar %s)", st.pos[0], st.pos[1], st.pos[2], st.visible ? "ja" : "nein");
                text += a.name + ort + " getroffen:";
                for (const auto& [s0, s1] : a.machtSchock) {
                    text += " Schock " + std::to_string(static_cast<int>(s0)) + "-" + std::to_string(static_cast<int>(s1));
                    if (m->schockAb < 0.0) { m->schockAb = s0; }
                }
                if (a.machtFolge) {
                    for (const KampfStueck& k : a.machtFolge->torso) {
                        if (!k.anim.empty()) { text += " " + std::to_string(static_cast<int>(k.abMs)) + ":" + k.anim; }
                    }
                }
                text += "; ";
            }
            if (a.kampf && !a.kampf->unerwartet.empty()) { text += a.name + " unerwartet " + a.kampf->unerwartet.front() + "; "; }
        }
        if (g_app->camTrackValid && m->schockAb >= 0.0) {
            const CameraState cs = g_app->camTrack.at(m->schockAb + 300.0);
            char k[160];
            std::snprintf(k, sizeof(k), "Kamera %s bei %.0f %.0f %.0f, Winkel %.0f %.0f; ", cs.enabled ? "an" : "aus", cs.pos[0], cs.pos[1], cs.pos[2],
                          cs.angles[0], cs.angles[1]);
            text += k;
        }
        for (const Actor& a : g_app->scene.actors) {
            if (!a.kampf || a.kampf->blitz.empty()) { continue; }
            const ActorState st = a.at(m->schockAb >= 0.0 ? m->schockAb + 300.0 : 0.0);
            char k[120];
            std::snprintf(k, sizeof(k), "%s bei %.0f %.0f %.0f Gier %.0f; ", a.name.c_str(), st.pos[0], st.pos[1], st.pos[2], st.angles[1]);
            text += k;
        }
        diag::detail("Knopftest: KAMPF 14b: " + (text.empty() ? std::string("kein Blitz") : text));
        return getroffen >= 1;
    }));
    add(tu("KAMPF a: Huellen zaehlen", [m] { m->huellenVorher = machtHuellenGezeichnet(); }));
    for (int i = 0; i < 16; ++i) {
        add(tu("KAMPF a: Zeit fuer Foto (Schock) " + std::to_string(i), [z, m, i] {
            if (!z->daten) { return; }
            const double ab = ersterBlitzBefehl();
            g_app->throughCamera = true;
            g_app->playing = false;
            g_app->playMs = std::max(0.0, ab - 200.0) + i * 100.0;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF a: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char name[32];
        std::snprintf(name, sizeof(name), "machtziel_%02d", i);
        add(foto(name));
    }
    // Dazu Fotos mit der freien Kamera vor kot2 (die Kamera der Szene sieht pal3 und sta4, kot2 steht ausserhalb):
    // 130 Einheiten von kot2 in Richtung pal3, 30 seitlich, in Augenhoehe, Blick auf kot2.
    for (int i = 0; i < 12; ++i) {
        add(tu("KAMPF a: freie Kamera auf kot2, Foto " + std::to_string(i), [z, i] {
            if (!z->daten) { return; }
            const double t = ersterBlitzBefehl() + i * 100.0;
            const int k = figur("kot2");
            const int p = figur("pal3");
            g_app->playing = false;
            g_app->playMs = t;
            if (k >= 0 && p >= 0) {
                const ActorState sk = g_app->scene.actors[static_cast<std::size_t>(k)].at(t);
                const ActorState sp = g_app->scene.actors[static_cast<std::size_t>(p)].at(t);
                float dx = sp.pos[0] - sk.pos[0];
                float dy = sp.pos[1] - sk.pos[1];
                const float l = std::max(std::sqrt(dx * dx + dy * dy), 1.0F);
                dx /= l;
                dy /= l;
                g_app->cam.pos[0] = sk.pos[0] + dx * 130.0F - dy * 30.0F;
                g_app->cam.pos[1] = sk.pos[1] + dy * 130.0F + dx * 30.0F;
                g_app->cam.pos[2] = sk.pos[2] + 30.0F;
                g_app->cam.angles[0] = 5.0F;
                g_app->cam.angles[1] = std::atan2(sk.pos[1] - g_app->cam.pos[1], sk.pos[0] - g_app->cam.pos[0]) * 180.0F / 3.14159265F;
                g_app->cam.angles[2] = 0.0F;
            }
            g_app->throughCamera = false;
            g_app->cameraSelected = false;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF a: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char name[32];
        std::snprintf(name, sizeof(name), "machtschock_%02d", i);
        add(foto(name));
    }
    add(tu("KAMPF a: zurueck zur Kamera der Szene", [z] {
        g_app->throughCamera = true;
        g_app->mapDirty = true;
    }));
    add(pruefeMitDaten("KAMPF 14c: die Huelle des Schocks (gfx/misc/electric bzw. fullbodyelectric2) wird an der getroffenen Figur gezeichnet",
                       fehlt, [m] {
        const int n = machtHuellenGezeichnet() - m->huellenVorher;
        diag::detail("Knopftest: KAMPF 14c: in den 16 Bildern ab dem ersten Blitz " + std::to_string(n) + " mal die Huelle gezeichnet");
        return n >= 1;
    }));
}
// --- KAMPF a3 (21.11.2026): der Stoss -----------------------------------------------------------------------------------
//  17. md_tfu/cin1_jedi: vad4 stoesst mit SET_FORCE_PUSH_FAKE - im Denkbild des Befehls BOTH_FORCEPUSH, das Bild
//      ps.powerups[PW_FORCE_PUSH] (Q3_Interface.cpp:10210-10228 MD: ForceThrow_JKA fake).
//  18. G_Sound push.wav am Ort des Werfers.
//  19. fake: wer im Kegel steht, widersteht (WP_ResistForcePush) - niemand wird geworfen.
//  20. md_gd/cin3_jedi: dooku4 stoesst mit SET_FORCE_PUSH true (WP_CheckForcedPowers -> ForceThrow_JKA, echt).
//  20b. wen er wirft, der verlaesst den Skriptweg (G_Throw, ein Weg wie beim Rueckstoss).
//  21. nichts Unerreichbares beim Stoss.
//  22. unter OpenJK ebenso (ForceThrow, push.wav).
// Rot: BHED_KAMPF_MACHT=0. Fotos: stoss_<nn> (md_tfu/cin1_jedi, Kamera der Szene) und stosswurf_<nn> (md_gd/cin3_jedi).
// BHED_KAMPF_NUR_STOSS=1: nur diese Punkte.
struct StossStand {
    int werfer = -1;
    double befehl = -1.0;     // Denkbild des ersten Befehls (auch ohne Kraefte - dieselben Fotozeiten vorher und nachher)
    double stossAb = -1.0;    // erstes Bild des Stosses im Plan
    int stoesse = 0;
    int regelVorher = 0;
    std::string geworfen;     // md_gd: wer geworfen wurde
    // KAMPF a3b: der Bildvergleich mit und ohne Brechung im selben Lauf
    int msaaVorher = 0;
    int brechKopien = 0;
    int brechAufrufe = 0;
    std::vector<std::uint8_t> bildMit;
    int bildW = 0;
    int bildH = 0;
    std::vector<int> rechteck;
};
// Das Denkbild des ersten Stossbefehls der Figur `name` (SET_FORCE_PUSH_FAKE: dasselbe, SET_FORCE_PUSH: das naechste).
double ersterStossBefehl(const std::string& name) {
    const int i = figur(name.c_str());
    if (i < 0) { return 0.0; }
    double t = -1.0;
    for (const ActorStep& st : g_app->scene.actors[static_cast<std::size_t>(i)].steps) {
        if (st.kind != ActorStep::Kind::Macht || (st.text != "PUSH_FAKE" && !(st.text == "FP_PUSH" && st.value > 0.5F))) { continue; }
        const double d = (std::floor(st.startMs / kKampfDenkMs) + (st.text == "PUSH_FAKE" ? 0.0 : 1.0)) * kKampfDenkMs;
        if (t < 0.0 || d < t) { t = d; }
    }
    return t < 0.0 ? 0.0 : t;
}
void stossLesen(StossStand& m, const std::string& name) {
    m.werfer = figur(name.c_str());
    m.befehl = ersterStossBefehl(name);
    m.stossAb = -1.0;
    m.stoesse = 0;
    if (m.werfer < 0) { return; }
    const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m.werfer)];
    if (!a.kampf) { return; }
    m.stoesse = static_cast<int>(a.kampf->stossBild.size());
    if (!a.kampf->stossBild.empty()) { m.stossAb = a.kampf->stossBild.front().first; }
}
std::string stossTorso(const Actor& a) {
    std::string t;
    if (!a.kampf) { return t; }
    for (const KampfStueck& k : a.kampf->torso) { t += std::to_string(static_cast<int>(k.abMs)) + ":" + (k.anim.empty() ? "-" : k.anim) + " "; }
    return t;
}
// Ein Szenenwechsel: Karte laden, Skript oeffnen, einmal durchlaufen (die Schwerkraft und die Wege der Ziele).
// KAMPF b1b: mit `text` eine eigene Zwischensequenz (BehavEd-Text) statt des Skripts aus den Spieldaten.
void stossSzene(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const std::string& karte, const std::string& skript,
                const char* text = nullptr) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    add(tu("KAMPF a3: Karte " + karte, [z, karte] {
        if (!z->daten) { return; }
        if (!loadMapFromArchive("maps/" + karte + ".bsp")) {
            z->daten = false;
            z->grund = "maps/" + karte + ".bsp (Movie Duels) nicht in den Spielordnern";
        }
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a3: Karte bereit", [z] { return !z->daten || g_app->mapBereit; }, 2400));
    add(tu("KAMPF a3: " + skript + " oeffnen", [z, skript, text] {
        if (!z->daten) { return; }
        if (text != nullptr) {
            while (g_app->tabs.size() > 1) { reiterSchliessen(static_cast<int>(g_app->tabs.size()) - 1); }
            g_app->doc = Document{Script{}};
            g_app->path.clear();
            g_app->shownName.clear();
            g_app->skriptPfad.clear();
            openScriptFromMemory(text, "scripts/" + skript + ".txt");
            g_app->camTrackValid = false;
            g_app->throughCamera = true;
            g_app->playing = false;
            g_app->playMs = 0.0;
            g_app->audioUpTo = -1.0;
            g_app->mapDirty = true;
            return;
        }
        if (!skriptOeffnen(skript)) {
            z->daten = false;
            z->grund = "scripts/" + skript + " (Movie Duels) nicht in den Spielordnern";
        }
    }));
    add(warteBis("KAMPF a3: Szene aufgebaut", [z] { return !z->daten || g_app->camTrackValid; }, 2400));
    add({"KAMPF a3: vorlaufen", [z](int b) {
             if (!z->daten) { return true; }
             if (b >= 8) {
                 g_app->playing = false;
                 g_app->playMs = 0.0;
                 g_app->mapDirty = true;
                 return true;
             }
             g_app->playing = false;
             g_app->playMs = b * 1000.0;
             g_app->mapDirty = true;
             return false;
         }});
    add(warteBis("KAMPF a3: Szene steht", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 1200));
    add(pause(0.5));
}
void stossFotos(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const std::string& werfer, const char* praefix, double vorMs,
                double schrittMs, int zahl) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    for (int i = 0; i < zahl; ++i) {
        add(tu("KAMPF a3: Zeit fuer Foto " + std::to_string(i), [z, werfer, vorMs, schrittMs, i] {
            if (!z->daten) { return; }
            g_app->throughCamera = true;
            g_app->playing = false;
            g_app->playMs = std::max(0.0, ersterStossBefehl(werfer) - vorMs) + i * schrittMs;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF a3: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char name[32];
        std::snprintf(name, sizeof(name), "%s_%02d", praefix, i);
        add(foto(name));
    }
}
void stossSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<StossStand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    add(tu("KAMPF a3: Daten", [z] {
        z->daten = true;
        g_app->uiScale = z->fotoSkala;
    }));
    stossSzene(s, z, "md_tfu_jedi", "md_tfu/cin1_jedi");
    add(pruefeMitDaten("KAMPF 17: vad4 stoesst mit SET_FORCE_PUSH_FAKE - im Denkbild des Befehls BOTH_FORCEPUSH und das Bild des Stosses",
                       fehlt, [m] {
        stossLesen(*m, "vad4");
        if (m->werfer < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        bool anim = false;
        if (a.kampf) {
            for (const KampfStueck& k : a.kampf->torso) { anim = anim || (k.anim == "BOTH_FORCEPUSH" && std::fabs(k.abMs - m->befehl) < 1.0); }
        }
        std::string bilder;
        if (a.kampf) {
            for (const auto& [ab, bis] : a.kampf->stossBild) { bilder += std::to_string(static_cast<int>(ab)) + "-" + std::to_string(static_cast<int>(bis)) + " "; }
        }
        diag::detail("Knopftest: KAMPF 17 vad4: Befehl im Denkbild " + std::to_string(static_cast<int>(m->befehl)) + ", Stoesse " +
                     std::to_string(m->stoesse) + " (" + bilder + ") | Oberkoerper " + stossTorso(a));
        return m->stoesse >= 1 && std::fabs(m->stossAb - m->befehl) < 1.0 && anim;
    }));
    add(pruefeMitDaten("KAMPF 18: ForceThrow_JKA spielt push.mp3 als G_Sound am Ort des Werfers", fehlt, [m] {
        if (m->werfer < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        std::string klaenge;
        bool da = false;
        if (a.kampf) {
            for (const KampfPlan::MachtKlang& k : a.kampf->machtKlaenge) {
                klaenge += std::to_string(static_cast<int>(k.ms)) + ":" + k.klang.datei + "@" + std::to_string(k.klang.kanal) + " ";
                da = da || (k.klang.datei == "sound/weapons/force/push.mp3" && k.klang.kanal == 0 && std::fabs(k.ms - m->befehl) < 1.0);
            }
        }
        diag::detail("Knopftest: KAMPF 18 vad4: Klaenge " + klaenge);
        return da;
    }));
    add(pruefeMitDaten("KAMPF 19: fake - wer im Kegel steht, widersteht (WP_ResistForcePush), niemand wird geworfen", fehlt, [m] {
        if (m->werfer < 0) { return false; }
        std::string text;
        bool geworfen = false;
        for (const Actor& b : g_app->scene.actors) {
            geworfen = geworfen || !b.machtWurf.empty();
            if (!b.machtFolge) { continue; }
            text += b.name + ":";
            for (const KampfStueck& k : b.machtFolge->torso) {
                if (!k.anim.empty()) { text += std::to_string(static_cast<int>(k.abMs)) + ":" + k.anim + " "; }
            }
        }
        diag::detail("Knopftest: KAMPF 19: Folgen an den Zielen " + (text.empty() ? std::string("keine") : text) + (geworfen ? " | GEWORFEN" : ""));
        return !geworfen && m->stoesse >= 1;
    }));
    add(pruefeMitDaten("KAMPF 21a: nichts Unerreichbares beim Stoss (md_tfu/cin1_jedi)", fehlt, [m] {
        if (m->werfer < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        if (a.kampf && !a.kampf->unerwartet.empty()) { diag::detail("Knopftest: KAMPF 21a vad4: unerwartet " + a.kampf->unerwartet.front()); }
        return a.kampf && a.kampf->unerwartet.empty();
    }));
    stossFotos(s, z, "vad4", "stoss", 300.0, 50.0, 16);
    // --- KAMPF a3b: das Bild des Stosses unter Movie Duels - die Schlieren (cg_outcastpusheffect "1"), keine Brechung ---
    add(pruefeMitDaten("KAMPF 23: Movie Duels zeichnet am Werfer die Schlieren (CG_ForcePushBlur, cg_outcastpusheffect 1), keine Brechung",
                       fehlt, [m] {
        stossLesen(*m, "vad4");
        if (m->werfer < 0 || m->stossAb < 0.0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        const double bis = a.kampf->stossBild.front().second;
        std::vector<gpu::KlingenQuad> vor;
        std::vector<gpu::KlingenQuad> mitte;
        std::vector<gpu::KlingenQuad> nach;
        machtSchlierenBei(m->stossAb - 100.0, g_app->cam, vor, m->werfer);
        machtSchlierenBei(m->stossAb + 200.0, g_app->cam, mitte, m->werfer);
        machtSchlierenBei(bis + 200.0, g_app->cam, nach, m->werfer);
        std::vector<gpu::BrechungsKugel> brechung;
        machtBrechungenBei(m->stossAb + 200.0, g_app->cam, 1920, 1080, nullptr, brechung);
        bool bild = false;
        for (const gpu::KlingenQuad& q : mitte) { bild = bild || q.tex != nullptr; }
        diag::detail("Knopftest: KAMPF 23 vad4: Schlieren 100 ms vor dem Stoss " + std::to_string(vor.size()) + ", 200 ms danach " +
                     std::to_string(mitte.size()) + (bild ? " (mit Bild)" : " (ohne Bild)") + ", 200 ms nach dem Ende " +
                     std::to_string(nach.size()) + ", Brechungen " + std::to_string(brechung.size()) + " | Bild des Stosses " +
                     std::to_string(static_cast<int>(m->stossAb)) + "-" + std::to_string(static_cast<int>(bis)));
        // 15 Clientbilder in 120 ms, je zwei Sprites an der linken Hand (die rechte nur ohne brennendes Schwert)
        return vor.empty() && nach.empty() && mitte.size() >= 30U && mitte.size() % 30U == 0U && bild && brechung.empty();
    }));
    stossFotos(s, z, "vad4", "stossschliere", 100.0, 40.0, 16);
    // --- unter OpenJK ebenso ---
    add(tu("KAMPF a3: Regelwerk OpenJK", [z, m] {
        if (!z->daten) { return; }
        m->regelVorher = g_app->settings.regelwerk;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a3: Szene unter OpenJK", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 22: unter OpenJK ebenso - ForceThrow fake, BOTH_FORCEPUSH, push.wav", fehlt, [m] {
        stossLesen(*m, "vad4");
        if (m->werfer < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        bool klang = false;
        if (a.kampf) {
            for (const KampfPlan::MachtKlang& k : a.kampf->machtKlaenge) { klang = klang || k.klang.datei == "sound/weapons/force/push.wav"; }
        }
        diag::detail("Knopftest: KAMPF 22 vad4 unter OpenJK: Stoesse " + std::to_string(m->stoesse) + " ab " +
                     std::to_string(static_cast<int>(m->stossAb)) + ", Klang " + (klang ? "ja" : "nein") + " | Oberkoerper " + stossTorso(a) +
                     (a.kampf && !a.kampf->unerwartet.empty() ? " | unerwartet " + a.kampf->unerwartet.front() : std::string()));
        return m->stoesse >= 1 && std::fabs(m->stossAb - m->befehl) < 1.0 && klang && a.kampf->unerwartet.empty() && !regelwerkMovieDuels();
    }));
    add(pruefeMitDaten("KAMPF 24: unter OpenJK die Brechung (CG_ForcePushRefraction, cg_renderToTextureFX 1) - testboom.md3, 500 ms",
                       fehlt, [m] {
        stossLesen(*m, "vad4");
        if (m->werfer < 0 || m->stossAb < 0.0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        const double bis = a.kampf->stossBild.front().second;
        const double t0 = std::ceil(m->stossAb / 8.0) * 8.0;   // das erste Clientbild mit dem Stoss
        std::vector<gpu::BrechungsKugel> vor;
        machtBrechungenBei(m->stossAb - 50.0, g_app->cam, 1920, 1080, nullptr, vor);
        std::vector<gpu::BrechungsKugel> mitte;
        machtBrechungenBei(t0 + 100.0, g_app->cam, 1920, 1080, nullptr, mitte);
        std::vector<gpu::BrechungsKugel> spaet;
        machtBrechungenBei(t0 + 700.0, g_app->cam, 1920, 1080, nullptr, spaet);
        std::vector<gpu::BrechungsKugel> nach;
        machtBrechungenBei(bis + 10.0, g_app->cam, 1920, 1080, nullptr, nach);
        std::vector<gpu::KlingenQuad> schlieren;
        machtSchlierenBei(t0 + 100.0, g_app->cam, schlieren, m->werfer);
        const auto text = [](const std::vector<gpu::BrechungsKugel>& k) {
            if (k.empty()) { return std::string("keine"); }
            return "rad " + std::to_string(k.front().rad) + ", Alpha " + std::to_string(static_cast<int>(std::lround(k.front().farbe[3] * 255.0F))) +
                   ", Ecken " + std::to_string(k.front().ecken.size() / 5U) + (k.front().kopieren ? ", Ausschnitt " + std::to_string(k.front().x) + "," +
                   std::to_string(k.front().y) : std::string(", ohne Ausschnitt"));
        };
        diag::detail("Knopftest: KAMPF 24 vad4 unter OpenJK: vorher " + text(vor) + " | nach 100 ms " + text(mitte) + " | nach 700 ms " +
                     text(spaet) + " | nach dem Ende " + text(nach) + " | Schlieren am Werfer " + std::to_string(schlieren.size()));
        // tDif 400: Alpha 400 * 0,488 = 195 (Byte), Skala 1,0 bis 300 ms; nach 700 ms tDif -200: Alpha 10, Skala 0,2
        const bool alpha = !mitte.empty() && std::lround(mitte.front().farbe[3] * 255.0F) == 195 && !spaet.empty() &&
                           std::lround(spaet.front().farbe[3] * 255.0F) == 10;
        return vor.empty() && nach.empty() && mitte.size() == 1U && mitte.front().ecken.size() == 64U * 3U * 5U && alpha &&
               (bis <= t0 + 700.0 || spaet.size() == 1U) && schlieren.empty() && !regelwerkMovieDuels();
    }));
    add(tu("KAMPF a3b: Bild mit Brechung (ohne Mehrfachabtastung)", [z, m] {
        if (!z->daten || m->stossAb < 0.0) { return; }
        m->msaaVorher = g_app->settings.rExtMultisample;
        g_app->settings.rExtMultisample = 0;
        g_app->throughCamera = true;
        g_app->playing = false;
        g_app->playMs = std::ceil(m->stossAb / 8.0) * 8.0 + 60.0;
        g_kampfStossBildAus = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a3b: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
    add(pause(0.3));
    add(tu("KAMPF a3b: noch ein Bild (das erste ohne Mehrfachabtastung legt die Ziele neu an)", [z] {
        if (z->daten) { g_app->mapDirty = true; }
    }));
    add(warteBis("KAMPF a3b: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
    add(pause(0.3));
    add(tu("KAMPF a3b: Bild lesen, dann ohne Brechung", [z, m] {
        if (!z->daten) { return; }
        gpu::brechungZahlen(m->brechKopien, m->brechAufrufe);
        m->rechteck = machtBrechungRechtecke();
        m->bildMit.clear();
        (void)gpu::leseFarbe(m->bildMit, m->bildW, m->bildH);
        g_kampfStossBildAus = true;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a3b: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
    add(pause(0.3));
    add(pruefeMitDaten("KAMPF 24b: die Brechung kopiert einen Ausschnitt und aendert das Bild an der Hand (Direct3D, msaa 1)", fehlt, [m] {
        std::vector<std::uint8_t> ohne;
        int w = 0;
        int h = 0;
        (void)gpu::leseFarbe(ohne, w, h);
        g_kampfStossBildAus = false;
        g_app->settings.rExtMultisample = m->msaaVorher;
        g_app->mapDirty = true;
        // im Rechteck der Kugel (machtBrechungRechtecke) und ausserhalb
        std::size_t innen = 0;
        std::size_t aussen = 0;
        std::size_t flaeche = 0;
        const bool rechteck = m->rechteck.size() >= 4;
        const int x0 = rechteck ? m->rechteck[0] - 2 : 0;
        const int y0 = rechteck ? m->rechteck[1] - 2 : 0;
        const int x1 = rechteck ? m->rechteck[2] + 2 : 0;
        const int y1 = rechteck ? m->rechteck[3] + 2 : 0;
        if (w == m->bildW && h == m->bildH && ohne.size() == m->bildMit.size() && w > 0) {
            for (std::size_t i = 0; i + 3 < ohne.size(); i += 4) {
                const int x = static_cast<int>((i / 4U) % static_cast<std::size_t>(w));
                const int y = static_cast<int>((i / 4U) / static_cast<std::size_t>(w));
                const bool drin = x >= x0 && x < x1 && y >= y0 && y < y1;
                flaeche += drin ? 1U : 0U;
                if (ohne[i] != m->bildMit[i] || ohne[i + 1] != m->bildMit[i + 1] || ohne[i + 2] != m->bildMit[i + 2]) { ++(drin ? innen : aussen); }
            }
        }
        diag::detail("Knopftest: KAMPF 24b: Kopien " + std::to_string(m->brechKopien) + ", Aufrufe " + std::to_string(m->brechAufrufe) +
                     ", Bild " + std::to_string(w) + "x" + std::to_string(h) + ", Rechteck der Kugel " + std::to_string(x0) + "," +
                     std::to_string(y0) + "-" + std::to_string(x1) + "," + std::to_string(y1) + ": Bildpunkte anders als ohne Brechung " +
                     std::to_string(innen) + " von " + std::to_string(flaeche) + " darin, " + std::to_string(aussen) + " ausserhalb");
        return m->brechKopien >= 1 && m->brechAufrufe >= 1 && rechteck && innen * 10U >= flaeche && aussen == 0U;
    }));
    stossFotos(s, z, "vad4", "stossbild", 100.0, 40.0, 16);
    add(tu("KAMPF a3: zurueck zum Regelwerk davor", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = m->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a3: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    // --- der echte Stoss: md_gd/cin3_jedi ---
    stossSzene(s, z, "md_gd_jedi", "md_gd/cin3_jedi");
    add(pruefeMitDaten("KAMPF 20: dooku4 stoesst mit SET_FORCE_PUSH true - im Denkbild nach dem Befehl (WP_CheckForcedPowers)", fehlt, [m] {
        stossLesen(*m, "dooku4");
        if (m->werfer < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        std::string folgen;
        m->geworfen.clear();
        for (const Actor& b : g_app->scene.actors) {
            for (const LaufStoss& ls : b.machtWurf) {
                folgen += b.name + "@" + std::to_string(static_cast<int>(ls.ms)) + "(" + std::to_string(static_cast<int>(ls.tempo[0])) + "," +
                          std::to_string(static_cast<int>(ls.tempo[1])) + "," + std::to_string(static_cast<int>(ls.tempo[2])) + ";" +
                          std::to_string(ls.pmZeit) + ") ";
                if (m->geworfen.empty()) { m->geworfen = b.name; }
            }
            if (b.machtFolge) {
                folgen += b.name + ":";
                for (const KampfStueck& k : b.machtFolge->torso) {
                    if (!k.anim.empty()) { folgen += std::to_string(static_cast<int>(k.abMs)) + ":" + k.anim + " "; }
                }
            }
        }
        diag::detail("Knopftest: KAMPF 20 dooku4: Befehl wirkt im Denkbild " + std::to_string(static_cast<int>(m->befehl)) + ", Stoesse " +
                     std::to_string(m->stoesse) + " ab " + std::to_string(static_cast<int>(m->stossAb)) + " | Ziele " +
                     (folgen.empty() ? std::string("keine") : folgen) + " | Oberkoerper " + stossTorso(a) +
                     (a.kampf && !a.kampf->unerwartet.empty() ? " | unerwartet " + a.kampf->unerwartet.front() : std::string()));
        return m->stoesse == 1 && std::fabs(m->stossAb - m->befehl) < 1.0;
    }));
    add(pruefeMitDaten("KAMPF 20b: wen der Stoss wirft, der verlaesst den Skriptweg (G_Throw, ein Weg wie beim Rueckstoss)", fehlt, [m] {
        if (m->geworfen.empty()) {
            diag::detail("Knopftest: KAMPF 20b: niemand geworfen");
            return false;
        }
        const int i = figur(m->geworfen.c_str());
        if (i < 0) { return false; }
        const Actor& b = g_app->scene.actors[static_cast<std::size_t>(i)];
        const double t = b.machtWurf.front().ms;
        const ActorState vor = b.at(t);
        const ActorState nach = b.at(t + 1000.0);
        const float dx = nach.pos[0] - vor.pos[0];
        const float dy = nach.pos[1] - vor.pos[1];
        const float weg = std::sqrt(dx * dx + dy * dy);
        // der Weg kommt aus dem Wurf (stossWege, wie der Rueckstoss aus G_Damage) - nicht nur der Skriptweg
        bool ausWurf = false;
        if (g_app->stossWege) {
            std::string kl = m->geworfen;
            for (char& c : kl) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
            const auto it = g_app->stossWege->find(kl);
            if (it != g_app->stossWege->end()) {
                for (const ActorStep& st : b.steps) {
                    for (const std::shared_ptr<const LaufPlan>& p : it->second) {
                        ausWurf = ausWurf || (st.kind == ActorStep::Kind::WalkTo && p && st.lauf == p);
                    }
                }
            }
        }
        diag::detail("Knopftest: KAMPF 20b: " + m->geworfen + " bei " + std::to_string(static_cast<int>(t)) + " ms, nach 1 s " +
                     std::to_string(static_cast<int>(weg)) + " Einheiten weiter, Weg aus dem Wurf " + (ausWurf ? "ja" : "nein") +
                     " | Schwert aus ab " + std::to_string(static_cast<int>(b.machtSchwertAusMs)));   // KAMPF a4: SaberDeactivate am Ziel
        return weg > 8.0F && ausWurf;
    }));
    add(pruefeMitDaten("KAMPF 21b: nichts Unerreichbares beim echten Stoss (md_gd/cin3_jedi)", fehlt, [m] {
        if (m->werfer < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        if (a.kampf && !a.kampf->unerwartet.empty()) { diag::detail("Knopftest: KAMPF 21b dooku4: unerwartet " + a.kampf->unerwartet.front()); }
        return a.kampf && a.kampf->unerwartet.empty();
    }));
    add(pruefeMitDaten("KAMPF 25: wen der Stoss trifft, der zeigt 600 ms die Schlieren am Koerper (forcePushTime, CG_ForcePushBodyBlur)",
                       fehlt, [m] {
        if (m->geworfen.empty()) { return false; }
        const int i = figur(m->geworfen.c_str());
        if (i < 0) { return false; }
        const Actor& b = g_app->scene.actors[static_cast<std::size_t>(i)];
        std::string zeiten;
        for (const auto& [ab, bis] : b.machtSchliere) { zeiten += std::to_string(static_cast<int>(ab)) + "-" + std::to_string(static_cast<int>(bis)) + " "; }
        std::vector<gpu::KlingenQuad> mitte;
        std::vector<gpu::KlingenQuad> nach;
        const double ab = b.machtSchliere.empty() ? 0.0 : b.machtSchliere.front().first;
        const double bis = b.machtSchliere.empty() ? 0.0 : b.machtSchliere.front().second;
        if (!b.machtSchliere.empty()) {
            machtSchlierenBei(ab + 200.0, g_app->cam, mitte, i);
            machtSchlierenBei(bis + 200.0, g_app->cam, nach, i);
        }
        diag::detail("Knopftest: KAMPF 25: " + m->geworfen + " forcePushTime " + (zeiten.empty() ? std::string("keine") : zeiten) +
                     "| Schlieren 200 ms danach " + std::to_string(mitte.size()) + ", nach dem Ende " + std::to_string(nach.size()));
        return !b.machtSchliere.empty() && std::fabs((bis - ab) - 600.0) < 1.0 && mitte.size() >= 30U && nach.empty();
    }));
    stossFotos(s, z, "dooku4", "stosswurf", 200.0, 100.0, 16);
}
// --- KAMPF a4: der Griff (SET_FORCE_GRIP) - md_roc/cin2_jedi: dok3 greift obi5 -------------------------------------------
// BHED_KAMPF_NUR_GRIFF=1: nur diese Punkte. Rot: BHED_KAMPF_GRIFF=0 (SET_FORCE_GRIP aus, der Stand vor a4).
// Das Denkbild, in dem SET_FORCE_GRIP "true" der Figur `name` wirkt (das Skript laeuft am Ende von NPC_Think: das naechste).
double ersterGriffBefehl(const std::string& name) {
    const int i = figur(name.c_str());
    if (i < 0) { return 0.0; }
    double t = -1.0;
    for (const ActorStep& st : g_app->scene.actors[static_cast<std::size_t>(i)].steps) {
        if (st.kind != ActorStep::Kind::Macht || st.text != "FP_GRIP" || st.value < 0.5F) { continue; }
        const double d = (std::floor(st.startMs / kKampfDenkMs) + 1.0) * kKampfDenkMs;
        if (t < 0.0 || d < t) { t = d; }
    }
    return t < 0.0 ? 0.0 : t;
}
struct GriffStand {
    int werfer = -1;
    int ziel = -1;
    double befehl = 0.0;
    double ab = -1.0;    // erstes Denkbild mit FP_GRIP aktiv
    double bis = -1.0;   // letztes
    double aus = -1.0;   // Denkbild, in dem SET_FORCE_GRIP false wirkt
    int regelVorher = 0;
};
void griffLesen(GriffStand& m) {
    m.werfer = figur("dok3");
    m.ziel = figur("obi5");
    m.befehl = ersterGriffBefehl("dok3");
    m.ab = -1.0;
    m.bis = -1.0;
    m.aus = -1.0;
    if (m.werfer < 0) { return; }
    const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m.werfer)];
    for (const ActorStep& st : a.steps) {
        if (st.kind == ActorStep::Kind::Macht && st.text == "FP_GRIP" && st.value < 0.5F) {
            m.aus = (std::floor(st.startMs / kKampfDenkMs) + 1.0) * kKampfDenkMs;
        }
    }
    if (!a.kampf) { return; }
    for (std::size_t i = 0; i < a.kampf->griff.size(); ++i) {
        if (a.kampf->griff[i] != 2) { continue; }
        const double t = a.kampf->abMs + static_cast<double>(i) * kKampfDenkMs;
        if (m.ab < 0.0) { m.ab = t; }
        m.bis = t;
    }
}
std::string griffAnims(const KampfPlan* p) {
    std::string t;
    if (p == nullptr) { return "-"; }
    for (const KampfStueck& k : p->torso) {
        t += "T" + std::to_string(static_cast<int>(k.abMs)) + "-" + std::to_string(static_cast<int>(k.bisMs)) + ":" + (k.anim.empty() ? "-" : k.anim) + " ";
    }
    for (const KampfStueck& k : p->beine) {
        t += "B" + std::to_string(static_cast<int>(k.abMs)) + "-" + std::to_string(static_cast<int>(k.bisMs)) + ":" + (k.anim.empty() ? "-" : k.anim) + " ";
    }
    return t;
}
// Wo dok3 und obi5 beim Befehl stehen (fuer das Protokoll: wann die Spur von handLPoint obi5 trifft)
std::string griffLage(const GriffStand& m, double t) {
    if (m.werfer < 0 || m.ziel < 0) { return "-"; }
    const ActorState a = g_app->scene.actors[static_cast<std::size_t>(m.werfer)].at(t);
    const ActorState b = g_app->scene.actors[static_cast<std::size_t>(m.ziel)].at(t);
    const auto ort = [](const ActorState& x) {
        return "(" + std::to_string(static_cast<int>(x.pos[0])) + " " + std::to_string(static_cast<int>(x.pos[1])) + " " +
               std::to_string(static_cast<int>(x.pos[2])) + ")";
    };
    return std::to_string(static_cast<int>(t)) + " ms: dok3 " + ort(a) + " Blick " + std::to_string(static_cast<int>(a.angles[1])) + ", obi5 " +
           ort(b) + (b.moving ? " laeuft" : " steht");
}
// Die ersten Stoesse und Griffe an einer Figur (Actor::machtWurf) fuer das Protokoll
std::string griffStoesse(const Actor& b) {
    std::string t = "Schwert aus ab " + std::to_string(static_cast<int>(b.machtSchwertAusMs)) + ", " + std::to_string(b.machtWurf.size()) + " Stoesse:";
    for (std::size_t i = 0; i < b.machtWurf.size() && i < 4; ++i) {
        const LaufStoss& ls = b.machtWurf[i];
        t += " " + std::to_string(static_cast<int>(ls.ms)) + (ls.setzen ? (ls.gegriffen ? "G" : "L") : "W") + "(" +
             std::to_string(static_cast<int>(ls.tempo[0])) + "," + std::to_string(static_cast<int>(ls.tempo[1])) + "," +
             std::to_string(static_cast<int>(ls.tempo[2])) + ";" + std::to_string(ls.pmZeit) + ")";
    }
    return t;
}
// Was der Plan des Werfers vor dem Griff an der Figur `ziel` meldete (Starts, Wurf, Griff), die ersten Denkbilder
std::string griffFolgenText(const Actor& a, int ziel) {
    std::string t;
    if (!a.kampf) { return t; }
    int n = 0;
    for (const KampfPlan::ZielFolge& zf : a.kampf->zielFolgen) {
        if (zf.folge.nummer != ziel + 1 || n >= 6) { continue; }
        ++n;
        t += std::to_string(static_cast<int>(zf.ms)) + (zf.folge.griff ? "G" : "") + (zf.folge.geworfen ? "W" : "") + (zf.folge.schwertAus ? "S" : "") + ":";
        for (const KampfAnimStart& s : zf.folge.starts) { t += s.anim + " "; }
    }
    return t;
}
void griffFotos(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const char* praefix, double vorMs, double schrittMs, int zahl) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    for (int i = 0; i < zahl; ++i) {
        // Die Kamera der Szene zeigt in dieser Zeit meist ani5 - die freie Kamera steht seitlich der Linie dok3 - obi5 (beim Befehl),
        // 190 Einheiten von der Mitte, 20 ueber den Fuessen, und bleibt fuer alle Fotos stehen.
        add(tu("KAMPF a4: freie Kamera, Foto " + std::to_string(i), [z, vorMs, schrittMs, i] {
            if (!z->daten) { return; }
            const double t0 = ersterGriffBefehl("dok3");
            const int a = figur("dok3");
            const int b = figur("obi5");
            g_app->playing = false;
            g_app->playMs = std::max(0.0, t0 - vorMs) + i * schrittMs;
            if (a >= 0 && b >= 0) {
                const ActorState sa = g_app->scene.actors[static_cast<std::size_t>(a)].at(t0);
                const ActorState sb = g_app->scene.actors[static_cast<std::size_t>(b)].at(t0);
                float dx = sb.pos[0] - sa.pos[0];
                float dy = sb.pos[1] - sa.pos[1];
                const float l = std::max(std::sqrt(dx * dx + dy * dy), 1.0F);
                dx /= l;
                dy /= l;
                const float mx = (sa.pos[0] + sb.pos[0]) * 0.5F;
                const float my = (sa.pos[1] + sb.pos[1]) * 0.5F;
                g_app->cam.pos[0] = mx - dy * 190.0F;
                g_app->cam.pos[1] = my + dx * 190.0F;
                g_app->cam.pos[2] = sa.pos[2] + 20.0F;
                g_app->cam.angles[0] = 0.0F;
                g_app->cam.angles[1] = std::atan2(my - g_app->cam.pos[1], mx - g_app->cam.pos[0]) * 180.0F / 3.14159265F;
                g_app->cam.angles[2] = 0.0F;
            }
            g_app->throughCamera = false;
            g_app->cameraSelected = false;
            g_app->showEntities = false;   // ohne die Symbole der Entities (nur fuer die Fotos)
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF a4: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char name[32];
        std::snprintf(name, sizeof(name), "%s_%02d", praefix, i);
        add(foto(name));
    }
    add(tu("KAMPF a4: zurueck zur Kamera der Szene", [z] {
        g_app->throughCamera = true;
        g_app->showEntities = true;
        g_app->mapDirty = true;
    }));
}
void griffSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<GriffStand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    add(tu("KAMPF a4: Daten", [z] {
        z->daten = true;
        g_app->uiScale = z->fotoSkala;
    }));
    stossSzene(s, z, "md_roc_jedi", "md_roc/cin2_jedi");
    add(pruefeMitDaten("KAMPF 26: dok3 greift obi5 mit SET_FORCE_GRIP (md_roc/cin2_jedi) - ForceGrip, BOTH_FORCEGRIP_HOLD, bis die Kraft endet",
                       fehlt, [m] {
        griffLesen(*m);
        if (m->werfer < 0 || m->ziel < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        bool halten = false;
        if (a.kampf) {
            for (const KampfStueck& k : a.kampf->torso) { halten = halten || (k.anim == "BOTH_FORCEGRIP_HOLD" && std::fabs(k.abMs - m->befehl) < 1.0); }
        }
        diag::detail("Knopftest: KAMPF 26 dok3: Befehl wirkt im Denkbild " + std::to_string(static_cast<int>(m->befehl)) + ", FP_GRIP aktiv " +
                     std::to_string(static_cast<int>(m->ab)) + "-" + std::to_string(static_cast<int>(m->bis)) + " | Oberkoerper " +
                     griffAnims(a.kampf.get()));
        // "false": ab dem Denkbild des Befehls ruft niemand ForceGrip; das letzte Halten setzte forcePowerDuration = level.time + 100
        // (wp_saber.cpp:10539 OJ / :35978 MD), WP_ForcePowersUpdate stoppt die Kraft, sobald sie abgelaufen ist (:14341-14350 OJ) -
        // das letzte Denkbild mit FP_GRIP ist das des Befehls + 50
        diag::detail("Knopftest: KAMPF 26 dok3: SET_FORCE_GRIP false wirkt im Denkbild " + std::to_string(static_cast<int>(m->aus)) + " | " +
                     griffLage(*m, m->befehl));
        return std::fabs(m->ab - m->befehl) < 1.0 && m->aus > 0.0 && std::fabs(m->bis - (m->aus + 50.0)) < 1.0 && halten;
    }));
    add(pruefeMitDaten("KAMPF 27: obi5 wird gewuergt - EF_FORCE_GRIPPED, BOTH_CHOKE3 am ganzen Koerper, das Schwert geht aus (saberoffquick)",
                       fehlt, [m] {
        if (m->werfer < 0 || m->ziel < 0 || m->ab < 0.0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        const Actor& b = g_app->scene.actors[static_cast<std::size_t>(m->ziel)];
        std::string gehalten;
        for (const auto& [x, y] : b.machtGegriffen) { gehalten += std::to_string(static_cast<int>(x)) + "-" + std::to_string(static_cast<int>(y)) + " "; }
        bool torso = false;
        bool beine = false;
        if (b.machtFolge) {
            for (const KampfStueck& k : b.machtFolge->torso) { torso = torso || k.anim == "BOTH_CHOKE3"; }
            for (const KampfStueck& k : b.machtFolge->beine) { beine = beine || k.anim == "BOTH_CHOKE3"; }
        }
        bool klang = false;
        std::string klaenge;
        if (a.kampf) {
            for (const KampfPlan::MachtKlang& k : a.kampf->machtKlaenge) {
                klaenge += std::to_string(static_cast<int>(k.ms)) + ":" + std::to_string(k.klang.figur) + ":" + k.klang.datei + " ";
                klang = klang || k.klang.datei == "sound/weapons/saber/saberoffquick.wav";
            }
        }
        const bool schwertVor = b.at(m->ab - 100.0).saberActive;
        const bool schwertNach = b.at(m->ab + 1000.0).saberActive;
        diag::detail("Knopftest: KAMPF 27 obi5: gehalten " + (gehalten.empty() ? std::string("nie") : gehalten) + "| Folgen " + griffAnims(b.machtFolge.get()) +
                     "| Schwert vorher " + (schwertVor ? "an" : "aus") + ", 1 s danach " + (schwertNach ? "an" : "aus") + " (aus ab " +
                     std::to_string(static_cast<int>(b.machtSchwertAusMs)) + ") | Klaenge " + klaenge);
        return !b.machtGegriffen.empty() && std::fabs(b.machtGegriffen.front().first - m->ab) < 1.0 && torso && beine && schwertVor && !schwertNach &&
               klang;
    }));
    add(pruefeMitDaten("KAMPF 28: obi5 verlaesst den Skriptweg, solange der Griff ihn traegt, und faellt danach (ein Weg wie beim Rueckstoss)",
                       fehlt, [m] {
        if (m->ziel < 0 || m->ab < 0.0) { return false; }
        const Actor& b = g_app->scene.actors[static_cast<std::size_t>(m->ziel)];
        const ActorState vor = b.at(m->ab);
        const ActorState mitte = b.at(m->ab + 1000.0);
        const ActorState los = b.at(m->bis + 50.0);
        const ActorState spaeter = b.at(m->bis + 500.0);
        const auto abstand = [](const ActorState& x, const ActorState& y) {
            const float dx = x.pos[0] - y.pos[0];
            const float dy = x.pos[1] - y.pos[1];
            const float dz = x.pos[2] - y.pos[2];
            return std::sqrt(dx * dx + dy * dy + dz * dz);
        };
        bool ausGriff = false;
        if (g_app->stossWege) {
            const auto it = g_app->stossWege->find("obi5");
            if (it != g_app->stossWege->end()) {
                for (const ActorStep& st : b.steps) {
                    for (const std::shared_ptr<const LaufPlan>& p : it->second) {
                        ausGriff = ausGriff || (st.kind == ActorStep::Kind::WalkTo && p && st.lauf == p);
                    }
                }
            }
        }
        const auto ort = [](const ActorState& x) {
            return "(" + std::to_string(static_cast<int>(x.pos[0])) + " " + std::to_string(static_cast<int>(x.pos[1])) + " " +
                   std::to_string(static_cast<int>(x.pos[2])) + ")";
        };
        diag::detail("Knopftest: KAMPF 28 obi5: beim Griff " + ort(vor) + ", 1 s danach " + ort(mitte) + ", beim Loslassen " + ort(los) +
                     ", 500 ms danach " + ort(spaeter) + " | Weg aus dem Griff " + (ausGriff ? "ja" : "nein") + ", Stoesse " +
                     std::to_string(b.machtWurf.size()));
        return abstand(vor, mitte) > 8.0F && ausGriff && spaeter.pos[2] <= los.pos[2] + 0.5F;
    }));
    add(pruefeMitDaten("KAMPF 29: Movie Duels - force/grip_neck am Hals (cg_outcastpusheffect 1) und rote Schlieren an Hand und Kopf", fehlt, [m] {
        if (m->werfer < 0 || m->ziel < 0 || m->ab < 0.0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        int hals = 0;
        if (a.kampf) {
            for (const KampfPlan::MachtEffekt& e : a.kampf->machtEffekte) {
                hals += (e.effekt.datei == "force/grip_neck" && e.effekt.bolzen == "cervical" && e.effekt.dauer == 3000) ? 1 : 0;
            }
        }
        const double mitte = m->ab + 1000.0;
        int imBild = 0;
        for (const EffectInstance& e : machtEffekteBei(mitte)) { imBild += e.anker ? 1 : 0; }
        int spaet = 0;
        for (const EffectInstance& e : machtEffekteBei(m->bis + 1500.0)) { spaet += e.anker ? 1 : 0; }
        int ende = 0;
        for (const EffectInstance& e : machtEffekteBei(m->bis + 3000.0 + 2500.0)) { ende += e.anker ? 1 : 0; }
        std::vector<gpu::KlingenQuad> hand;
        std::vector<gpu::KlingenQuad> kopf;
        std::vector<gpu::KlingenQuad> nach;
        machtSchlierenBei(mitte, g_app->cam, hand, m->werfer);
        machtSchlierenBei(mitte, g_app->cam, kopf, m->ziel);
        machtSchlierenBei(m->bis + 400.0, g_app->cam, nach, m->ziel);
        diag::detail("Knopftest: KAMPF 29: grip_neck " + std::to_string(hals) + " Aufrufe; im Bild 1 s nach dem Griff " + std::to_string(imBild) +
                     ", 1,5 s nach dem Loslassen " + std::to_string(spaet) + " (Schleife 3000 ms), danach " + std::to_string(ende) +
                     " | rote Schlieren an der Hand " + std::to_string(hand.size()) + ", am Kopf " + std::to_string(kopf.size()) + ", nach dem Loslassen " +
                     std::to_string(nach.size()));
        return hals >= 50 && imBild >= 1 && spaet >= 1 && ende == 0 && hand.size() >= 30U && kopf.size() >= 30U && nach.empty();
    }));
    add(pruefeMitDaten("KAMPF 30: nichts Unerreichbares beim Griff (md_roc/cin2_jedi)", fehlt, [m] {
        if (m->werfer < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        if (a.kampf && !a.kampf->unerwartet.empty()) { diag::detail("Knopftest: KAMPF 30 dok3: unerwartet " + a.kampf->unerwartet.front()); }
        return a.kampf && a.kampf->unerwartet.empty();
    }));
    griffFotos(s, z, "griff", 300.0, 200.0, 18);
    add(tu("KAMPF a4: Regelwerk OpenJK", [z, m] {
        if (!z->daten) { return; }
        m->regelVorher = g_app->settings.regelwerk;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a4: Szene unter OpenJK", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 31: unter OpenJK ebenso - ForceGrip, BOTH_CHOKE3, Schleife grip.mp3, kein grip_neck", fehlt, [m] {
        griffLesen(*m);
        if (m->werfer < 0 || m->ziel < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->werfer)];
        const Actor& b = g_app->scene.actors[static_cast<std::size_t>(m->ziel)];
        bool schleife = false;
        int hals = 0;
        if (a.kampf) {
            for (const auto& [ab, name] : a.kampf->schleife) { schleife = schleife || name == "sound/weapons/force/grip.mp3"; }
            for (const KampfPlan::MachtEffekt& e : a.kampf->machtEffekte) { hals += e.effekt.datei == "force/grip_neck" ? 1 : 0; }
        }
        bool choke = false;
        if (b.machtFolge) {
            for (const KampfStueck& k : b.machtFolge->torso) { choke = choke || k.anim == "BOTH_CHOKE3"; }
        }
        diag::detail("Knopftest: KAMPF 31 unter OpenJK: FP_GRIP aktiv " + std::to_string(static_cast<int>(m->ab)) + "-" +
                     std::to_string(static_cast<int>(m->bis)) + ", Schleife grip.mp3 " + (schleife ? "ja" : "nein") + ", grip_neck " +
                     std::to_string(hals) + " | obi5 " + griffAnims(b.machtFolge.get()) +
                     (a.kampf && !a.kampf->unerwartet.empty() ? " | unerwartet " + a.kampf->unerwartet.front() : std::string()));
        // OpenJK: die Taste ist ab dem Befehl gehalten (griff 1); ForceGrip setzt schon im ersten Denkbild BOTH_FORCEGRIP_HOLD und
        // weaponTime, greift aber erst einige Denkbilder spaeter (die Zeiten stehen im Protokoll) - so rechnet es die geschnittene Quelle
        std::string takte;
        for (double t = m->befehl - 50.0; t <= m->befehl + 600.0 && a.kampf; t += kKampfDenkMs) {
            const double i = (t - a.kampf->abMs) / kKampfDenkMs;
            const auto bi = static_cast<std::size_t>(std::max(i, 0.0));
            takte += bi < a.kampf->griff.size() ? std::to_string(a.kampf->griff[bi]) : std::string("-");
        }
        diag::detail("Knopftest: KAMPF 31 dok3: griff je Denkbild ab " + std::to_string(static_cast<int>(m->befehl - 50.0)) + ": " + takte +
                     " | Oberkoerper " + griffAnims(a.kampf.get()) + " | aus " + std::to_string(static_cast<int>(m->aus)) + " | " +
                     griffLage(*m, m->befehl) + " | " + griffLage(*m, m->ab) + " | obi5 " + griffStoesse(b) + " | Folgen " + griffFolgenText(a, m->ziel));
        const bool ok = m->ab >= m->befehl && m->ab <= m->befehl + 1000.0 && std::fabs(m->bis - (m->aus + 50.0)) < 1.0 && schleife && hals == 0 &&
                        choke && a.kampf->unerwartet.empty() && !regelwerkMovieDuels();
        return ok;
    }));
    griffFotos(s, z, "griffoj", 300.0, 200.0, 18);
    add(tu("KAMPF a4: Regelwerk zurueck", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = m->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a4: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
}
// --- KAMPF a5: die Rage (SET_FORCE_RAGE) - md_wote/cin3: lukepilot3 (md_luke_sith) in der Rage; B27 ---------------------------
// BHED_KAMPF_NUR_A5=1: nur diese Punkte. Rot: BHED_KAMPF_A5=0 (SET_FORCE_RAGE/HEAL/PULL aus, der Stand vor a5); B27 rot:
// BHED_KAMPF_B27_VORHER=1 (die Merker der Vorschau vergleichen die rohen Zeiger).
// Das Denkbild, in dem SET_FORCE_<kraft> "true" der Figur `name` wirkt (WP_CheckForcedPowers im naechsten ClientThink).
double ersterKraftBefehl(const std::string& name, const char* kraft) {
    const int i = figur(name.c_str());
    if (i < 0) { return 0.0; }
    double t = -1.0;
    for (const ActorStep& st : g_app->scene.actors[static_cast<std::size_t>(i)].steps) {
        if (st.kind != ActorStep::Kind::Macht || st.text != kraft || st.value < 0.5F) { continue; }
        const double d = (std::floor(st.startMs / kKampfDenkMs) + 1.0) * kKampfDenkMs;
        if (t < 0.0 || d < t) { t = d; }
    }
    return t < 0.0 ? 0.0 : t;
}
struct WutStand {
    int figur = -1;
    double befehl = 0.0;
    double ab = -1.0;    // erstes Denkbild mit FP_RAGE aktiv
    double bis = -1.0;   // letztes
    int huellenVorher = 0;
    int regelVorher = 0;
    // B27
    std::shared_ptr<const KampfPlan> echt;   // der Plan der Szene (zurueck nach der Probe)
    bool gefuellt = false;
    bool gleicheAdresse = false;
};
void wutLesen(WutStand& m) {
    m.figur = figur("lukepilot3");
    m.befehl = ersterKraftBefehl("lukepilot3", "FP_RAGE");
    m.ab = -1.0;
    m.bis = -1.0;
    if (m.figur < 0) { return; }
    const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m.figur)];
    if (!a.kampf) { return; }
    for (std::size_t i = 0; i < a.kampf->wut.size(); ++i) {
        if ((a.kampf->wut[i] & 1) == 0) { continue; }
        const double t = a.kampf->abMs + static_cast<double>(i) * kKampfDenkMs;
        if (m.ab < 0.0) { m.ab = t; }
        m.bis = t;
    }
}
// Wie viele Effekte `datei` die Vorschau zur Zeit ms zeigt (machtEffekteBei) und wie viele davon an einem Bolzen stehen, der sich findet.
int wutEffekte(const char* datei, double ms, int* angeheftet = nullptr) {
    const efx::Effect* fx = effectByName(datei);
    int n = 0;
    int am = 0;
    for (EffectInstance& e : machtEffekteBei(ms)) {
        if (fx == nullptr || e.effect != fx) { continue; }
        ++n;
        float org[3];
        float fwd[3];
        if (e.anker && e.anker(ms, org, fwd)) { ++am; }
    }
    if (angeheftet != nullptr) { *angeheftet = am; }
    return n;
}
// Fotos durch die Kamera der Szene (sie zeigt in md_wote/cin3 um die Rage lukepilot3), ab vorMs vor dem Befehl alle schrittMs.
void wutFotos(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const std::shared_ptr<WutStand>& m, const char* praefix, double vorMs,
              double schrittMs, int zahl) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    for (int i = 0; i < zahl; ++i) {
        add(tu("KAMPF a5: Zeit fuer Foto " + std::to_string(i), [z, m, vorMs, schrittMs, i] {
            if (!z->daten) { return; }
            g_app->throughCamera = true;
            g_app->playing = false;
            g_app->playMs = std::max(0.0, ersterKraftBefehl("lukepilot3", "FP_RAGE") - vorMs) + i * schrittMs;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF a5: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char name[32];
        std::snprintf(name, sizeof(name), "%s_%02d", praefix, i);
        add(foto(name));
    }
}
void wutSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<WutStand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    add(tu("KAMPF a5: Daten", [z] {
        z->daten = true;
        g_app->uiScale = z->fotoSkala;
    }));
    stossSzene(s, z, "md_wote_sith", "md_wote/cin3");
    add(pruefeMitDaten("KAMPF 32: lukepilot3 (md_wote/cin3) geraet mit SET_FORCE_RAGE in die Rage - ForceRage, rage.mp3, Schleife rageloop.wav, 5000 ms",
                       fehlt, [m] {
                           wutLesen(*m);
                           if (m->figur < 0) { return false; }
                           const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->figur)];
                           bool klang = false;
                           bool schleife = false;
                           if (a.kampf) {
                               for (const KampfPlan::MachtKlang& k : a.kampf->machtKlaenge) {
                                   klang = klang || (k.klang.datei == "sound/weapons/force/rage.mp3" && std::fabs(k.ms - m->befehl) < 1.0);
                               }
                               for (const auto& [ab, name] : a.kampf->schleife) { schleife = schleife || name == "sound/weapons/force/rageloop.wav"; }
                           }
                           diag::detail("Knopftest: KAMPF 32 lukepilot3: Befehl wirkt " + std::to_string(static_cast<int>(m->befehl)) + ", FP_RAGE aktiv " +
                                        std::to_string(static_cast<int>(m->ab)) + "-" + std::to_string(static_cast<int>(m->bis)) + ", rage.mp3 " +
                                        (klang ? "ja" : "nein") + ", Schleife " + (schleife ? "ja" : "nein") + ", Plan " +
                                        (a.kampf ? std::to_string(static_cast<int>(a.kampf->abMs)) + "-" + std::to_string(static_cast<int>(a.kampf->bisMs)) : std::string("keiner")));
                           // die Rage dauert FORCE_RAGE_DURATION * forceSpeedValue[2] = 5000 ms (bis WP_ForcePowersUpdate sie stoppt) - oder bis zum Ende
                           // des Plans
                           const bool dauer = a.kampf && (std::fabs(m->bis - (m->ab + 5000.0)) <= 50.0 || std::fabs(m->bis - a.kampf->bisMs) < 1.0);
                           return m->befehl > 0.0 && std::fabs(m->ab - m->befehl) < 1.0 && dauer && klang && schleife;
                       }));
    add(pruefeMitDaten("KAMPF 33: force/rage2 an der Brust, solange die Rage laeuft (Movie Duels dazu misc/breath am Kopf)", fehlt, [m] {
        if (m->ab < 0.0) { return false; }
        int amVorher = 0;
        int amMitte = 0;
        int amNach = 0;
        const int vorher = wutEffekte("force/rage2", m->ab - 500.0, &amVorher);
        const int mitte = wutEffekte("force/rage2", m->ab + 1500.0, &amMitte);
        const int nach = wutEffekte("force/rage2", m->bis + 3000.0, &amNach);
        const int atem = wutEffekte("misc/breath", m->ab + 100.0);
        diag::detail("Knopftest: KAMPF 33 force/rage2: 500 ms davor " + std::to_string(vorher) + ", 1,5 s danach " + std::to_string(mitte) + " (" +
                     std::to_string(amMitte) + " an der Brust), 3 s nach dem Ende " + std::to_string(nach) + "; misc/breath " + std::to_string(atem));
        return vorher == 0 && mitte > 0 && amMitte == mitte && nach == 0 && (regelwerkMovieDuels() ? atem > 0 : atem == 0);
    }));
    add(tu("KAMPF a5: Huellen zaehlen, 1 s in der Rage", [z, m] {
        if (!z->daten || m->ab < 0.0) { return; }
        m->huellenVorher = machtWutHuellenGezeichnet();
        g_app->throughCamera = true;
        g_app->playing = false;
        g_app->playMs = m->ab + 1000.0;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a5: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
    add(pruefeMitDaten("KAMPF 34: die rote Huelle der Rage wird gezeichnet (cg_players.cpp:4916 OJ, :6941 MD)", fehlt, [m] {
        const int n = machtWutHuellenGezeichnet() - m->huellenVorher;
        diag::detail("Knopftest: KAMPF 34 rote Huelle " + std::to_string(n) + " mal gezeichnet");
        return n > 0;
    }));
    add(pruefeMitDaten("KAMPF 35: nichts Unerreichbares bei der Rage (md_wote/cin3)", fehlt, [m] {
        if (m->figur < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->figur)];
        if (a.kampf && !a.kampf->unerwartet.empty()) { diag::detail("Knopftest: KAMPF 35 lukepilot3: unerwartet " + a.kampf->unerwartet.front()); }
        return a.kampf && a.kampf->unerwartet.empty();
    }));
    // B27: ein neuer Plan an derselben Adresse - der Merker der Vorschau muss die gemerkten Orte verwerfen. Gemerkt wird ein Ort 3 s vor
    // der Rage (dort spielt kein Effekt, das Zeichnen fuellt den Speicher fuer diese Zeit nicht wieder).
    add(tu("KAMPF a5 B27: Plan A im Puffer, Ort an der Brust gemerkt", [z, m] {
        if (!z->daten || m->figur < 0) { return; }
        Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->figur)];
        if (!a.kampf) { return; }
        m->echt = a.kampf;
        alignas(KampfPlan) static unsigned char puffer[sizeof(KampfPlan)];
        a.kampf = std::shared_ptr<const KampfPlan>(new (puffer) KampfPlan(*m->echt), [](const KampfPlan* x) { x->~KampfPlan(); });
        const double t = std::max(m->ab - 3000.0, 100.0);
        (void)machtEffekteBei(t);   // der Merker sieht Plan A
        float org[3];
        m->gefuellt = machtOrtFuerTest(static_cast<std::size_t>(m->figur), t, "thoracic", org) &&
                      machtOrtGemerkt(static_cast<std::size_t>(m->figur), t, "thoracic");
        std::weak_ptr<const KampfPlan> alt = a.kampf;
        a.kampf.reset();   // Plan A freigegeben ...
        m->gleicheAdresse = alt.expired();
        // ... Plan B im selben Speicher (die Vorschau haelt A nur noch als weak_ptr)
        a.kampf = std::shared_ptr<const KampfPlan>(new (puffer) KampfPlan(*m->echt), [](const KampfPlan* x) { x->~KampfPlan(); });
        (void)machtEffekteBei(t + 500.0);
    }));
    add(pruefeMitDaten("KAMPF 36: B27 - ein neuer Plan an der Adresse des alten verwirft die gemerkten Orte (weak_ptr statt roher Zeiger)", fehlt, [m] {
        const double t = std::max(m->ab - 3000.0, 100.0);
        const bool bleibt = m->figur >= 0 && machtOrtGemerkt(static_cast<std::size_t>(m->figur), t, "thoracic");
        diag::detail(std::string("Knopftest: KAMPF 36 B27: Ort mit Plan A gemerkt ") + (m->gefuellt ? "ja" : "nein") + ", Plan B " +
                     (m->gleicheAdresse ? "an derselben Adresse" : "anderswo") + ", nach Plan B noch gemerkt " + (bleibt ? "ja" : "nein"));
        return m->gefuellt && m->gleicheAdresse && !bleibt;
    }));
    add(tu("KAMPF a5 B27: der Plan der Szene zurueck", [z, m] {
        if (!z->daten || m->figur < 0 || !m->echt) { return; }
        g_app->scene.actors[static_cast<std::size_t>(m->figur)].kampf = m->echt;
        m->echt.reset();
        g_app->mapDirty = true;
    }));
    wutFotos(s, z, m, "wut", 300.0, 100.0, 16);
    add(tu("KAMPF a5: Regelwerk OpenJK", [z, m] {
        if (!z->daten) { return; }
        m->regelVorher = g_app->settings.regelwerk;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a5: Szene unter OpenJK", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 37: unter OpenJK ebenso - ForceRage, rage.mp3, rageloop.wav, force/rage2, kein misc/breath", fehlt, [m] {
        wutLesen(*m);
        if (m->figur < 0) { return false; }
        const Actor& a = g_app->scene.actors[static_cast<std::size_t>(m->figur)];
        bool klang = false;
        bool schleife = false;
        int rage2 = 0;
        int atem = 0;
        if (a.kampf) {
            for (const KampfPlan::MachtKlang& k : a.kampf->machtKlaenge) { klang = klang || k.klang.datei == "sound/weapons/force/rage.mp3"; }
            for (const auto& [ab, name] : a.kampf->schleife) { schleife = schleife || name == "sound/weapons/force/rageloop.wav"; }
            for (const KampfPlan::MachtEffekt& e : a.kampf->machtEffekte) {
                rage2 += (e.effekt.datei == "force/rage2" && !e.effekt.stopp) ? 1 : 0;
                atem += e.effekt.datei == "misc/breath.efx" ? 1 : 0;
            }
        }
        diag::detail("Knopftest: KAMPF 37 unter OpenJK: FP_RAGE aktiv " + std::to_string(static_cast<int>(m->ab)) + "-" + std::to_string(static_cast<int>(m->bis)) +
                     ", rage.mp3 " + (klang ? "ja" : "nein") + ", Schleife " + (schleife ? "ja" : "nein") + ", force/rage2 " + std::to_string(rage2) +
                     ", misc/breath " + std::to_string(atem) + (a.kampf && !a.kampf->unerwartet.empty() ? " | unerwartet " + a.kampf->unerwartet.front() : std::string()));
        return std::fabs(m->ab - m->befehl) < 1.0 && klang && schleife && rage2 == 1 && atem == 0 && a.kampf && a.kampf->unerwartet.empty() &&
               !regelwerkMovieDuels();
    }));
    wutFotos(s, z, m, "wutoj", 300.0, 100.0, 16);
    add(tu("KAMPF a5: Regelwerk zurueck", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = m->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF a5: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
}
// --- KAMPF b1 (22.11.2026): Schuesse in Zwischensequenzen wie im Spiel -----------------------------------------------------
// BHED_KAMPF_NUR_B1=1: nur diese Punkte. Rot: BHED_KAMPF_SCHUSS=0 (die Naeherung vor b1: fester Abstand, 2300 je Sekunde, kein Zufall).
// Das Denkbild, in dem SET_FIRE_WEAPON "true" der Figur `name` zuerst wirkt (ICARUS am Ende von NPC_Think, WeaponThink im naechsten).
double ersterFeuerBefehl(const char* name) {
    const int i = figur(name);
    if (i < 0) { return 0.0; }
    double t = -1.0;
    for (const ActorStep& st : g_app->scene.actors[static_cast<std::size_t>(i)].steps) {
        if (st.kind != ActorStep::Kind::Fire || st.value < 0.5F) { continue; }
        const double d = (std::floor(st.startMs / kKampfDenkMs) + 1.0) * kKampfDenkMs;
        if (t < 0.0 || d < t) { t = d; }
    }
    return t < 0.0 ? 0.0 : t;
}
const KampfPlan* schussPlanVon(const char* name) {
    const int i = figur(name);
    if (i < 0) { return nullptr; }
    const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
    return (a.kampf && !a.kampf->abschuesse.empty()) ? a.kampf.get() : nullptr;
}
// Die Abschuesse als Text: Zeit, a fuer Alt-Feuer, und die Geschwindigkeit des ersten Geschosses.
std::string schussText(const KampfPlan* p, std::size_t n = 6) {
    if (p == nullptr) { return "kein Plan"; }
    std::string t;
    for (std::size_t i = 0; i < p->abschuesse.size() && i < n; ++i) {
        const KampfPlan::Abschuss& ab = p->abschuesse[i];
        t += std::to_string(static_cast<int>(ab.ms)) + (ab.alt ? "a" : "");
        if (!ab.geschosse.empty()) {
            const KampfSchuss& k = ab.geschosse.front();
            t += "(" + std::to_string(static_cast<int>(std::sqrt(k.geschw[0] * k.geschw[0] + k.geschw[1] * k.geschw[1] + k.geschw[2] * k.geschw[2]))) +
                 ")";
        }
        t += " ";
    }
    return t + "von " + std::to_string(p->abschuesse.size());
}
// Die Animation, die PM_Weapon beim ersten Schuss auf den Oberkoerper legt (das Stueck "Schuss" des Plans).
std::string schussAnim(const KampfPlan* p) {
    if (p == nullptr) { return ""; }
    for (const KampfStueck& k : p->torso) {
        if (k.zug == "Schuss" && !k.anim.empty()) { return k.anim; }
    }
    return "";
}
// Die Abstaende der Abschuesse (ms): kleinster und groesster.
void schussAbstaende(const KampfPlan* p, double& lo, double& hi) {
    lo = 1.0e9;
    hi = -1.0;
    if (p == nullptr) { return; }
    for (std::size_t i = 1; i < p->abschuesse.size(); ++i) {
        const double d = p->abschuesse[i].ms - p->abschuesse[i - 1].ms;
        lo = std::min(lo, d);
        hi = std::max(hi, d);
    }
}
// Fotos durch die Kamera der Szene, ab nachMs nach dem ersten Schuss der Figur `wer` alle schrittMs.
void schussFotos(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const char* wer, double nachMs, const char* praefix, double schrittMs,
                 int zahl) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    const std::string name = wer;
    for (int i = 0; i < zahl; ++i) {
        add(tu("KAMPF b1: Zeit fuer Foto " + std::to_string(i), [z, name, nachMs, schrittMs, i] {
            if (!z->daten) { return; }
            g_app->throughCamera = true;
            g_app->playing = false;
            g_app->playMs = std::max(0.0, ersterFeuerBefehl(name.c_str()) + nachMs) + i * schrittMs;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF b1: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char fotoName[32];
        std::snprintf(fotoName, sizeof(fotoName), "%s_%02d", praefix, i);
        add(foto(fotoName));
    }
}
struct SchussStand {
    int regelVorher = 0;
};
// burstSpacing von WP_BLASTER ohne Alt-Feuer nach g_spskill (ChangeWeapon: NPC_combat.cpp:1124-1133 MD 1200/1000/800, :922-930 OJ
// 1000/750/500; Stufe 3 wie 2) und die Geschwindigkeit des Geschosses (WP_FireBlasterMissile: BLASTER_VELOCITY 2300 mal
// BLASTER_NPC_VEL_CUT 0,5 unter g_spskill 2, sonst BLASTER_NPC_HARD_VEL_CUT 0,7 - wp_blaster_rifle.cpp:55-64 MD, :49-58 OJ).
int blasterAbstand() {
    const int st = std::clamp(schwierigkeitJetzt(), 0, 3);
    if (regelwerkMovieDuels()) { return st == 0 ? 1200 : st == 1 ? 1000 : 800; }
    return st == 0 ? 1000 : st == 1 ? 750 : 500;
}
int blasterTempo() { return schwierigkeitJetzt() < 2 ? 1150 : 1610; }
// Schuesse unter dem eingestellten Regelwerk in md_dd/cin2b_sith (st_door1 .. st_door5, WP_BLASTER): der Takt von ChangeWeapon
// (burstSpacing nach g_spskill) +-150 ms und das Geschoss aus WP_FireBlaster.
bool schussSturmtruppen(const char* nr, double& loAlle, double& hiAlle, int& zahl, std::string& anim) {
    loAlle = 1.0e9;
    hiAlle = -1.0;
    zahl = 0;
    anim.clear();
    std::string text;
    bool alle = true;
    for (int i = 1; i <= 5; ++i) {
        const std::string name = "st_door" + std::to_string(i);
        const KampfPlan* p = schussPlanVon(name.c_str());
        double lo = 0.0;
        double hi = 0.0;
        schussAbstaende(p, lo, hi);
        if (p != nullptr) {
            zahl += static_cast<int>(p->abschuesse.size());
            if (p->abschuesse.size() > 1) {
                loAlle = std::min(loAlle, lo);
                hiAlle = std::max(hiAlle, hi);
            }
            if (anim.empty()) { anim = schussAnim(p); }
            alle = alle && p->unerwartet.empty() && std::fabs(p->abschuesse.front().ms - ersterFeuerBefehl(name.c_str())) < 1.0;
        } else {
            alle = false;
        }
        text += " | " + name + ": " + schussText(p, 4);
    }
    diag::detail(std::string("Knopftest: KAMPF ") + nr + " Sturmtruppen: " + std::to_string(zahl) + " Schuesse, Abstand " +
                 std::to_string(static_cast<int>(loAlle)) + "-" + std::to_string(static_cast<int>(hiAlle)) + " ms, " + anim + text);
    return alle;
}
// Die Abstaende der Sturmtruppen im Takt von ShootThink (burstSpacing + Q_irand(-150, 150), auf das naechste Denkbild) und jedes
// Geschoss mit der Geschwindigkeit aus WP_FireBlasterMissile.
bool sturmTakt(double lo, double hi, const char* nr) {
    const double soll = blasterAbstand();
    bool tempo = true;
    for (int i = 1; i <= 5; ++i) {
        const KampfPlan* p = schussPlanVon(("st_door" + std::to_string(i)).c_str());
        if (p == nullptr) { continue; }
        for (const KampfPlan::Abschuss& ab : p->abschuesse) {
            for (const KampfSchuss& k : ab.geschosse) {
                const double v = std::sqrt(k.geschw[0] * k.geschw[0] + k.geschw[1] * k.geschw[1] + k.geschw[2] * k.geschw[2]);
                tempo = tempo && std::fabs(v - blasterTempo()) < 1.5;
            }
        }
    }
    diag::detail(std::string("Knopftest: KAMPF ") + nr + " Soll: g_spskill " + std::to_string(schwierigkeitJetzt()) + ", burstSpacing " +
                 std::to_string(static_cast<int>(soll)) + " +-150 ms, Geschoss " + std::to_string(blasterTempo()) + " je Sekunde" +
                 (tempo ? "" : " - ein Geschoss mit anderer Geschwindigkeit"));
    return hi > 0.0 && lo >= soll - 150.0 && hi <= soll + 150.0 + kKampfDenkMs && tempo;
}
KampfFlug flugErwartet(const KampfSchuss& k);   // KAMPF b2a (unten)
KampfFlug flugOhneFiguren(const KampfSchuss& k);   // KAMPF b2b1: die Spur von b2a
// KAMPF b2b1: in md_dd/cin2b_sith trifft st_door1 mit seinen Schuessen st_door2, der vor ihm steht (wie im Spiel). Die Punkte zum Flug bis
// zur Wand (b1 KAMPF 45, b2a KAMPF 49-51) nehmen deshalb den ersten Schuss von st_door1 bis st_door5, der nicht an einer Figur endet - mit
// BHED_KAMPF_B2B=0 ist das wie vorher der erste von st_door1.
struct WandWahl {
    std::string name = "st_door1";
    std::size_t n = 0;
};
WandWahl wandSchuss();
void schussSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<SchussStand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    add(tu("KAMPF b1: Daten", [z] {
        z->daten = true;
        g_app->uiScale = z->fotoSkala;
    }));
    stossSzene(s, z, "md_gb_jedi", "md_gb/cin1_jedi");
    add(pruefeMitDaten("KAMPF 40: bd1-bd3 (md_gb/cin1_jedi, WP_BATTLEDROID, SET_SHOT_SPACING 9000/12000/15000) feuern wie im Spiel - der erste "
                       "Schuss im Denkbild nach dem Befehl, bd1 wieder nach 9000 +-150 ms, je Schuss ein Geschoss aus WP_FireBattleDroid",
                       fehlt, [] {
                           bool ok = true;
                           std::string text;
                           for (const char* n : {"bd1", "bd2", "bd3"}) {
                               const KampfPlan* p = schussPlanVon(n);
                               const double ab = ersterFeuerBefehl(n);
                               ok = ok && p != nullptr && std::fabs(p->abschuesse.front().ms - ab) < 1.0 && p->abschuesse.front().geschosse.size() == 1 &&
                                    p->abschuesse.front().geschosse.front().waffe == "WP_BATTLEDROID";
                               text += std::string(" | ") + n + " (Befehl wirkt " + std::to_string(static_cast<int>(ab)) + "): " + schussText(p) + ", " +
                                       schussAnim(p);
                           }
                           const KampfPlan* p1 = schussPlanVon("bd1");
                           const bool zweiter = p1 != nullptr && p1->abschuesse.size() >= 2 &&
                                                std::fabs(p1->abschuesse[1].ms - p1->abschuesse[0].ms - 9000.0) <= 150.0 + kKampfDenkMs;
                           diag::detail("Knopftest: KAMPF 40 Kampfdroiden:" + text);
                           return ok && zweiter;
                       }));
    add(pruefeMitDaten("KAMPF 41: der Muendungsblitz an der Muendung (Movie Duels: FX_RELATIVE, er folgt ihr) und sein Klang (bd1, "
                       "e5/muzzle_flash)",
                       fehlt, [] {
                           const int i = figur("bd1");
                           const KampfPlan* p = schussPlanVon("bd1");
                           if (i < 0 || p == nullptr) { return false; }
                           const KampfPlan::Abschuss& ab = p->abschuesse.front();
                           const auto it = g_app->weaponMap.find("WP_BATTLEDROID");
                           const efx::Effect* blitz = it == g_app->weaponMap.end() ? nullptr : effectByName(it->second.muzzleEffect);
                           std::string klang;
                           if (blitz != nullptr) {
                               for (const efx::Primitive& pr : blitz->primitives) {
                                   if (pr.type == efx::PrimitiveType::Sound && !pr.sounds.empty()) { klang = pr.sounds.front(); }
                               }
                           }
                           std::vector<EffectInstance> jetzt;
                           (void)schussPlanZeichnen(static_cast<std::size_t>(i), ab.ms + 16.0, jetzt);
                           int blitze = 0;
                           int relativ = 0;
                           for (const EffectInstance& e : jetzt) {
                               if (blitz != nullptr && e.effect == blitz) {
                                   ++blitze;
                                   relativ += (e.anker && e.relativ) ? 1 : 0;
                               }
                           }
                           char t[300];
                           std::snprintf(t, sizeof(t), "Knopftest: KAMPF 41 bd1: Blitz %d (relativ %d), Klang %s", blitze, relativ,
                                         klang.empty() ? "-" : klang.c_str());
                           diag::detail(t);
                           return blitze == 1 && relativ == (regelwerkMovieDuels() ? 1 : 0) && !klang.empty();
                       }));
    add(pruefeMitDaten("KAMPF 42: nichts Unerreichbares bei den Schuessen (md_gb/cin1_jedi)", fehlt, [] {
        std::string u;
        for (const char* n : {"bd1", "bd2", "bd3"}) {
            const int i = figur(n);
            if (i < 0) { continue; }
            const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
            if (a.kampf && !a.kampf->unerwartet.empty()) { u += std::string(" ") + n + ": " + a.kampf->unerwartet.front(); }
        }
        if (!u.empty()) { diag::detail("Knopftest: KAMPF 42 unerwartet" + u); }
        return u.empty();
    }));
    schussFotos(s, z, "bd1", 100.0, "schuss", 40.0, 16);   // die Kamera der Szene beginnt 50 ms nach dem ersten Schuss
    stossSzene(s, z, "md_dd_sith", "md_dd/cin2b_sith");
    add(pruefeMitDaten("KAMPF 43: st_door1-5 (md_dd/cin2b_sith, WP_BLASTER) feuern im Takt von ChangeWeapon (burstSpacing +-150 ms), PM_Weapon "
                       "legt BOTH_ATTACK4 auf den Oberkoerper (Movie Duels, dritte Person)",
                       fehlt, [] {
                           double lo = 0.0;
                           double hi = 0.0;
                           int zahl = 0;
                           std::string anim;
                           const bool alle = schussSturmtruppen("43", lo, hi, zahl, anim);
                           return alle && zahl >= 10 && sturmTakt(lo, hi, "43") && anim == "BOTH_ATTACK4";
                       }));
    add(pruefeMitDaten("KAMPF 45: das Geschoss auf seiner Bahn (BG_EvaluateTrajectory, TR_LINEAR) - st_door1, der erste Schuss, vor dem "
                       "Einschlag",
                       fehlt, [] {
                           const WandWahl w = wandSchuss();
                           const int i = figur(w.name.c_str());
                           const KampfPlan* p = schussPlanVon(w.name.c_str());
                           if (i < 0 || p == nullptr || w.n >= p->abschuesse.size() || p->abschuesse[w.n].geschosse.empty()) { return false; }
                           const KampfPlan::Abschuss& ab = p->abschuesse[w.n];
                           const KampfSchuss& k = ab.geschosse.front();
                           // vor dem Einschlag, hoechstens 100 ms nach dem Abschuss, sonst nach der halben Flugzeit. KAMPF b2a: das Ende des
                           // Flugs aus G_RunMissile und der Flugeffekt aus missileFuncName; jede Kopie (eine je Clientbild) zu ihrer Zeit.
                           // BHED_KAMPF_B2=0: wie b1 (die Spur gegen die gezeichnete Welt, der Effekt ueber den Vorsatz, eine Kopie jetzt).
                           double flugMs = static_cast<double>(k.lebtBis - k.bahnZeit);
                           const efx::Effect* schuss = weaponFxFor(k.waffe).shot;
                           if (kampfB2An()) {
                               const KampfFlug f = flugErwartet(k);
                               if (f.ende != KampfFlugEnde::Fliegt) { flugMs = static_cast<double>(f.endeZeit - kKampfDenkMs - k.bahnZeit); }
                               schuss = schussFlugEffekt(g_app->scene.actors[static_cast<std::size_t>(i)], k);
                           } else {
                               float ende[3];
                               for (int a = 0; a < 3; ++a) { ende[a] = k.ort[a] + k.geschw[a] * static_cast<float>(flugMs / 1000.0); }
                               const TraceTreffer t = traceRay(g_app->geo, k.ort, ende);
                               if (t.hit) { flugMs *= static_cast<double>(t.fraction); }
                           }
                           const double nach = std::min(100.0, 0.5 * flugMs);
                           std::vector<EffectInstance> spaeter;
                           (void)schussPlanZeichnen(static_cast<std::size_t>(i), ab.ms + nach, spaeter);
                           float abweichung = 1.0e9F;
                           for (const EffectInstance& e : spaeter) {
                               if (schuss == nullptr || e.effect != schuss) { continue; }
                               float d = 0.0F;
                               for (int a = 0; a < 3; ++a) {
                                   const float soll = k.ort[a] + k.geschw[a] * static_cast<float>((e.startMs - k.bahnZeit) / 1000.0);
                                   d = std::max(d, std::fabs(e.origin[a] - soll));
                               }
                               abweichung = std::min(abweichung, d);
                           }
                           char t[400];
                           std::snprintf(t, sizeof(t),
                                         "Knopftest: KAMPF 45 %s Abschuss %d: %s, Flug bis zur Welt %.0f ms ab %.1f/%.1f/%.1f, Geschoss nach %.0f ms %.2f "
                                         "Einheiten neben der Bahn",
                                         w.name.c_str(), static_cast<int>(ab.ms), k.waffe.c_str(), flugMs, static_cast<double>(k.ort[0]), static_cast<double>(k.ort[1]),
                                         static_cast<double>(k.ort[2]), nach, static_cast<double>(abweichung));
                           diag::detail(t);
                           return schuss != nullptr && nach >= 25.0 && abweichung < 0.5F;
                       }));
    schussFotos(s, z, "st_door1", -50.0, "schussst", 50.0, 16);
    add(tu("KAMPF b1: Regelwerk OpenJK", [z, m] {
        if (!z->daten) { return; }
        m->regelVorher = g_app->settings.regelwerk;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF b1: Szene unter OpenJK", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 44: unter OpenJK ebenso - st_door1-5 im Takt von ChangeWeapon (OpenJK: 1000/750/500 je g_spskill, die Vorgabe "
                       "ist 0), BOTH_ATTACK3",
                       fehlt, [] {
                           double lo = 0.0;
                           double hi = 0.0;
                           int zahl = 0;
                           std::string anim;
                           const bool alle = schussSturmtruppen("44", lo, hi, zahl, anim);
                           return alle && zahl >= 10 && sturmTakt(lo, hi, "44") && anim == "BOTH_ATTACK3" && !regelwerkMovieDuels();
                       }));
    add(tu("KAMPF b1: Regelwerk zurueck", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = m->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF b1: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
}
// --- KAMPF b2a (22.11.2026): das Geschoss im Flug und der Einschlag in der Wand ---------------------------------------------------------
// BHED_KAMPF_NUR_B2=1: nur diese Punkte. Rot: BHED_KAMPF_B2=0 (wie b1: der Flugeffekt ueber den Vorsatz des Muendungsblitzes - fuer die E5
// keiner -, ein Effekt je Geschoss in voller Laenge, der Einschlag am Durchgang durch die gezeichnete Welt fuer 400 ms).
// Effekte gleichen Namens: effectByName merkt sich je Schreibweise einen Eintrag ("blaster/npcshot" aus dem Vorsatz in b1,
// "blaster/NPCshot" aus FX_Blaster.cpp) - verglichen wird deshalb der Pfad ohne Gross und Klein.
std::string effektPfadKlein(const efx::Effect* e) {
    for (const auto& [pfad, fx] : g_app->effects) {
        if (&fx != e) { continue; }
        std::string k = pfad;
        for (char& c : k) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
        return k;
    }
    return {};
}
// Der Flug des Geschosses g des Abschusses n, unabhaengig vom Schalter BHED_KAMPF_B2 gerechnet (dieselbe Spur wie gui/app_schuss.cpp).
KampfFlug flugErwartet(const KampfSchuss& k) {
    // KAMPF b2b1: wie die Zeichnung (schussFlugRechnen: mit den Figuren, BHED_KAMPF_B2B=0 ohne) - der Schuetze ist die Figur, deren Plan das
    // Geschoss fuehrt
    for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
        const Actor& a = g_app->scene.actors[ai];
        if (!a.kampf) { continue; }
        for (const KampfPlan::Abschuss& ab : a.kampf->abschuesse) {
            for (const KampfSchuss& g : ab.geschosse) {
                if (&g == &k) { return schussFlugRechnen(ai, k); }
            }
        }
    }
    return flugOhneFiguren(k);
}
WandWahl wandSchuss() {
    for (const char* name : {"st_door1", "st_door2", "st_door3", "st_door4", "st_door5"}) {
        const KampfPlan* p = schussPlanVon(name);
        if (p == nullptr) { continue; }
        for (std::size_t n = 0; n < p->abschuesse.size(); ++n) {
            if (p->abschuesse[n].geschosse.empty()) { continue; }
            const KampfFlug f = flugErwartet(p->abschuesse[n].geschosse.front());
            if (f.ende != KampfFlugEnde::Treffer) {
                WandWahl w;
                w.name = name;
                w.n = n;
                return w;
            }
        }
    }
    return {};
}
KampfFlug flugOhneFiguren(const KampfSchuss& k) {
    return kampfGeschossFlug(k, [](int zeit, const float* von, const float* mins, const float* maxs, const float* bis, int, int) {
        const SchussSpur t = geschossSpurOhneFiguren(static_cast<double>(zeit), von, mins, maxs, bis);
        KampfSpur r;
        r.fraction = t.fraction;
        r.startsolid = t.startsolid;
        r.allsolid = t.allsolid;
        for (int q = 0; q < 3; ++q) {
            r.endpos[q] = t.endpos[q];
            r.normale[q] = t.normale[q];
        }
        r.flaechen = t.flaechenFlags;
        r.entity = t.entity == kSchussWelt ? kKampfSpurWelt : t.entity == kSchussKeine ? kKampfSpurKeine : t.entity;
        return r;
    });
}
struct FlugKopien {
    int zahl = 0;          // gezeichnete Kopien des Flugeffekts
    int soll = 0;          // so viele Clientbilder liegen in seiner Lebensdauer (ab dem Abschuss, im Schnappschuss)
    float neben = 0.0F;    // hoechstens so weit neben bzw. vor der Bahn zu ihrer Zeit (ohne das letzte Serverbild vor dem Ende)
    float laengeFehler = 0.0F;   // hoechstens so weit weg von dif / 75 * 0,95 + 0,05 bzw. 1
    int kurz = 0;          // Kopien mit verkuerzter Richtung (kuerzer als 0,9999)
    double leben = 0.0;    // Lebensdauer einer Kopie (effektLaengsteMs)
    std::string pfad;      // der Flugeffekt, wie b2 ihn nimmt
    std::string text;
};
FlugKopien flugKopien(const char* name, std::size_t n, double ms) {
    FlugKopien r;
    const int i = figur(name);
    const KampfPlan* p = schussPlanVon(name);
    if (i < 0 || p == nullptr || n >= p->abschuesse.size() || p->abschuesse[n].geschosse.empty()) { return r; }
    const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
    const KampfSchuss& k = p->abschuesse[n].geschosse.front();
    const efx::Effect* fx = schussFlugEffekt(a, k);
    r.pfad = effektPfadKlein(fx);
    const KampfFlug f = flugErwartet(k);
    if (fx != nullptr) {
        const double leben = effektLaengsteMs(*fx);
        r.leben = leben;
        for (int c = static_cast<int>(std::floor(ms / kKampfClientMs)) * kKampfClientMs; c >= k.bahnZeit && ms - c < leben; c -= kKampfClientMs) {
            r.soll += kampfGeschossBild(f, c).sichtbar ? 1 : 0;
        }
    }
    std::vector<EffectInstance> jetzt;
    (void)schussPlanZeichnen(static_cast<std::size_t>(i), ms, jetzt);
    char t[200];
    for (const EffectInstance& e : jetzt) {
        if (r.pfad.empty() || effektPfadKlein(e.effect) != r.pfad) { continue; }
        ++r.zahl;
        const int c = static_cast<int>(std::lround(e.startMs));
        const int schnapp = c / kKampfDenkMs * kKampfDenkMs;
        const float d = static_cast<float>(c - k.bahnZeit) * 0.001F;
        if (f.ende == KampfFlugEnde::Fliegt || schnapp + kKampfDenkMs < f.endeZeit) {
            for (int q = 0; q < 3; ++q) { r.neben = std::max(r.neben, std::fabs(e.origin[q] - (k.ort[q] + d * k.geschw[q]))); }
        }
        const float laenge = std::sqrt(e.normal[0] * e.normal[0] + e.normal[1] * e.normal[1] + e.normal[2] * e.normal[2]);
        const int dif = c - k.bahnZeit;
        const float soll = dif < 75 ? static_cast<float>(std::max(dif, 0)) / 75.0F * 0.95F + 0.05F : 1.0F;
        r.laengeFehler = std::max(r.laengeFehler, std::fabs(laenge - soll));
        r.kurz += laenge < 0.9999F ? 1 : 0;
        std::snprintf(t, sizeof(t), " %d:%.3f", c, static_cast<double>(laenge));
        r.text += t;
    }
    std::snprintf(t, sizeof(t), "%s, Abschuss %d, bei %.0f ms: %d Kopien (Soll %d) von %s, hoechstens %.3f neben der Bahn, Laenge auf %.5f -", name,
                  static_cast<int>(p->abschuesse[n].ms), ms, r.zahl, r.soll, r.pfad.c_str(), static_cast<double>(r.neben),
                  static_cast<double>(r.laengeFehler));
    r.text = t + r.text;
    return r;
}
// Die Kopien in JEDEM Clientbild von vonMs bis bisMs (eine Kopie lebt nur ihre Lebensdauer - in Movie Duels hat blaster/NPCshot
// "life 10", es steht also ein bis zwei Kopien gleichzeitig): zusammengezaehlt, das Schlechteste je Wert.
FlugKopien kopienUeber(const char* name, double vonMs, double bisMs, std::size_t n = 0) {
    FlugKopien r;
    int bilder = 0;
    bool voll = true;
    for (double c = std::ceil(vonMs / kKampfClientMs) * kKampfClientMs; c <= bisMs; c += kKampfClientMs) {
        const FlugKopien k = flugKopien(name, n, c);
        ++bilder;
        voll = voll && k.zahl == k.soll;
        r.zahl += k.zahl;
        r.soll += k.soll;
        r.kurz += k.kurz;
        r.neben = std::max(r.neben, k.neben);
        r.laengeFehler = std::max(r.laengeFehler, k.laengeFehler);
        r.leben = k.leben;
        r.pfad = k.pfad;
        if (bilder <= 3 || c + kKampfClientMs > bisMs) { r.text += " | " + k.text; }
    }
    char t[160];
    std::snprintf(t, sizeof(t), "%d Clientbilder %.0f-%.0f, %d Kopien (Soll %d)%s, %d verkuerzt, hoechstens %.3f neben der Bahn, Laenge auf %.5f", bilder,
                  vonMs, bisMs, r.zahl, r.soll, voll ? "" : " - nicht in jedem Bild die Soll-Zahl", r.kurz, static_cast<double>(r.neben),
                  static_cast<double>(r.laengeFehler));
    r.text = t + r.text;
    if (!voll) { r.soll = -1; }
    return r;
}
// Der Einschlag des ersten Geschosses der Figur `name`: im Serverbild, in dem die Spur von G_RunMissile trifft (das Bild davor trifft
// nicht), CG_MissileHitWall im ersten Clientbild ab dort an impact_pos entlang pos1, die Brandmarke 5 s spaeter noch da.
bool einschlagWieImSpiel(const char* name, const char* nr, std::size_t n = 0) {
    const int i = figur(name);
    const KampfPlan* p = schussPlanVon(name);
    if (i < 0 || p == nullptr || n >= p->abschuesse.size() || p->abschuesse[n].geschosse.empty()) {
        diag::detail(std::string("Knopftest: KAMPF ") + nr + " " + name + ": kein Plan");
        return false;
    }
    const KampfSchuss& k = p->abschuesse[n].geschosse.front();
    const KampfFlug f = flugErwartet(k);
    const std::string soll = kampfWandEffekt(k.waffe, k.alt, regelwerkMovieDuels());
    std::string wandPfad = "effects/" + soll + ".efx";
    for (char& c : wandPfad) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    // die Spuren der Bilder endeZeit und endeZeit - 50 noch einmal
    bool bildTrifft = false;
    bool davorFrei = true;
    if (f.ende == KampfFlugEnde::Einschlag && f.bahnen.size() == 1) {
        const KampfFlugBahn& b = f.bahnen.front();
        const auto bei = [&](int zeit, float o[3]) {
            const float d = static_cast<float>(zeit - b.bahnZeit) * 0.001F;
            for (int q = 0; q < 3; ++q) { o[q] = b.ort[q] + d * b.geschw[q]; }
        };
        float a0[3];
        float a1[3];
        float a2[3];
        bei(f.endeZeit - 2 * kKampfDenkMs, a0);
        bei(f.endeZeit - kKampfDenkMs, a1);
        bei(f.endeZeit, a2);
        bildTrifft = geschossSpurOhneFiguren(f.endeZeit, a1, k.mins, k.maxs, a2).fraction < 1.0F;
        if (f.endeZeit - kKampfDenkMs > k.bahnZeit) { davorFrei = geschossSpurOhneFiguren(f.endeZeit - kKampfDenkMs, a0, k.mins, k.maxs, a1).fraction == 1.0F; }
    }
    const double t = static_cast<double>(kampfEreignisBild(f.endeZeit));
    const auto einschlagBei = [&](double ms, const EffectInstance** gefunden) {
        std::vector<EffectInstance> v;
        (void)schussPlanZeichnen(static_cast<std::size_t>(i), ms, v);
        static std::vector<EffectInstance> merk;
        merk = v;
        for (const EffectInstance& e : merk) {
            if (effektPfadKlein(e.effect) == wandPfad) {
                *gefunden = &e;
                return true;
            }
        }
        return false;
    };
    const EffectInstance* e = nullptr;
    const bool davor = einschlagBei(t - 1.0, &e);
    EffectInstance jetzt;
    const bool da = einschlagBei(t + 4.0, &e);
    if (da) { jetzt = *e; }
    const bool spaeter = einschlagBei(t + 5000.0, &e);
    float ab = 1.0e9F;
    float nAb = 1.0e9F;
    if (da) {
        ab = 0.0F;
        nAb = 0.0F;
        for (int q = 0; q < 3; ++q) {
            ab = std::max(ab, std::fabs(jetzt.origin[q] - f.endeOrt[q]));
            nAb = std::max(nAb, std::fabs(jetzt.normal[q] - f.normale[q]));
        }
    }
    // die Kopie im letzten Serverbild vor dem Einschlag steht am Einschlag (G_SetOrigin)
    std::vector<EffectInstance> letzte;
    (void)schussPlanZeichnen(static_cast<std::size_t>(i), static_cast<double>(f.endeZeit - kKampfClientMs), letzte);
    const efx::Effect* fx = schussFlugEffekt(g_app->scene.actors[static_cast<std::size_t>(i)], k);
    const std::string fxPfad = effektPfadKlein(fx);
    float amEinschlag = 1.0e9F;
    for (const EffectInstance& x : letzte) {
        if (fxPfad.empty() || effektPfadKlein(x.effect) != fxPfad || x.startMs < f.endeZeit - kKampfDenkMs) { continue; }
        float d = 0.0F;
        for (int q = 0; q < 3; ++q) { d = std::max(d, std::fabs(x.origin[q] - f.endeOrt[q])); }
        amEinschlag = std::min(amEinschlag, d);
    }
    std::string klang;
    if (const efx::Effect* w = effectByName(soll)) {
        for (const efx::Primitive& pr : w->primitives) {
            if (pr.type == efx::PrimitiveType::Sound && !pr.sounds.empty()) { klang = pr.sounds.front() + " (cullrange " + std::to_string(pr.cullRange) + ")"; }
        }
    }
    char text[700];
    std::snprintf(text, sizeof(text),
                  "Knopftest: KAMPF %s %s (%s): Abschuss %d, Einschlag im Serverbild %d (Spur dort %s, davor %s), %s an %.1f/%.1f/%.1f Normale "
                  "%.2f/%.2f/%.2f, cgame ab %.0f: davor %s, da %s (Start %.1f, %.3f neben, Normale %.3f), nach 5 s %s; letzte Kopie %.3f vom "
                  "Einschlag; Klang %s",
                  nr, name, k.waffe.c_str(), k.bahnZeit, f.endeZeit, bildTrifft ? "trifft" : "frei", davorFrei ? "frei" : "trifft", soll.c_str(),
                  static_cast<double>(f.endeOrt[0]), static_cast<double>(f.endeOrt[1]), static_cast<double>(f.endeOrt[2]),
                  static_cast<double>(f.normale[0]), static_cast<double>(f.normale[1]), static_cast<double>(f.normale[2]), t, davor ? "ja" : "nein",
                  da ? "ja" : "nein", da ? jetzt.startMs : -1.0, static_cast<double>(ab), static_cast<double>(nAb), spaeter ? "da" : "fort",
                  static_cast<double>(amEinschlag), klang.empty() ? "-" : klang.c_str());
    diag::detail(text);
    return f.ende == KampfFlugEnde::Einschlag && (f.endeZeit - k.bahnZeit) % kKampfDenkMs == 0 && bildTrifft && davorFrei && !soll.empty() && !davor &&
           da && std::fabs(jetzt.startMs - t) < 0.01 && ab < 0.01F && nAb < 0.001F && spaeter && amEinschlag < 0.01F;
}
// Fotos fuer den Nutzer mit einer freien Kamera (das Geschoss soll gross im Bild sein; die Kamera der Szene sieht die Kampfdroiden in
// md_gb/cin1_jedi nicht). amEinschlag false: seitlich an der Bahn des ersten Geschosses der Figur `wer`, ab nachMs nach dem Abschuss.
// amEinschlag true: vor einem Einschlag, ab nachMs nach seinem Clientbild - gewaehlt wird unter den ersten Schuessen der Figuren
// `wer` + 1..5 der erste, dessen Einschlag auf einer gezeichneten Flaeche liegt (die Kollision der Karte ist nicht ueberall die
// gezeichnete Flaeche: am ersten Einschlag von st_door1 liegt die Kante des Tuerrahmens davor, im Spiel ebenso unsichtbar).
struct FotoWahl {
    bool da = false;
    double ab = 0.0;
    float ziel[3]{};
    float kamera[3]{};
    std::string text;
};
void flugFotos(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const char* wer, bool amEinschlag, double nachMs, const char* praefix,
               double schrittMs, int zahl, const std::shared_ptr<std::size_t>& netzAmZiel = nullptr) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    const std::string name = wer;
    auto w = std::make_shared<FotoWahl>();
    add(tu("KAMPF b2a: Ort der Fotos", [z, name, amEinschlag, w] {
        *w = FotoWahl{};
        if (!z->daten) { return; }
        const std::vector<std::string> wen =
            amEinschlag ? std::vector<std::string>{name + "1", name + "2", name + "3", name + "4", name + "5"} : std::vector<std::string>{name};
        for (const std::string& n : wen) {
            const KampfPlan* p = schussPlanVon(n.c_str());
            if (p == nullptr) { continue; }
            for (std::size_t a = 0; a < p->abschuesse.size() && a < 6 && !w->da; ++a) {
                if (p->abschuesse[a].geschosse.empty()) { continue; }
                const KampfSchuss& k = p->abschuesse[a].geschosse.front();
                float d[3] = {k.geschw[0], k.geschw[1], 0.0F};
                const float l = std::max(std::sqrt(d[0] * d[0] + d[1] * d[1]), 1.0F);
                d[0] /= l;
                d[1] /= l;
                const float seite[3] = {-d[1], d[0], 0.0F};
                if (!amEinschlag) {
                    w->ab = p->abschuesse[a].ms;
                    for (int q = 0; q < 3; ++q) {
                        w->ziel[q] = k.ort[q] + d[q] * 110.0F;
                        w->kamera[q] = w->ziel[q] + seite[q] * 135.0F;
                    }
                    w->kamera[2] += 20.0F;
                    w->da = true;
                    w->text = n + " Abschuss " + std::to_string(static_cast<int>(w->ab));
                    break;
                }
                const KampfFlug f = flugErwartet(k);
                if (f.ende != KampfFlugEnde::Einschlag || f.bahnen.size() != 1) { continue; }
                // die gezeichnete Welt auf dem letzten Stueck der Bahn: trifft sie dort, wo die Kollision traf?
                float von[3];
                float bis[3];
                const float dt = static_cast<float>(f.endeZeit - kKampfDenkMs - k.bahnZeit) * 0.001F;
                for (int q = 0; q < 3; ++q) {
                    von[q] = k.ort[q] + dt * k.geschw[q];
                    bis[q] = f.endeOrt[q] + (f.endeOrt[q] - von[q]) * 0.05F;
                }
                const TraceTreffer t = traceRay(g_app->geo, von, bis);
                float ab = 1.0e9F;
                if (t.hit) {
                    ab = 0.0F;
                    for (int q = 0; q < 3; ++q) { ab = std::max(ab, std::fabs(t.point[q] - f.endeOrt[q])); }
                }
                char zeile[200];
                std::snprintf(zeile, sizeof(zeile), " | %s %d: Einschlag %d, gezeichnete Flaeche %.1f daneben", n.c_str(), static_cast<int>(a),
                              f.endeZeit, static_cast<double>(ab));
                w->text += zeile;
                if (ab > 1.0F) { continue; }
                w->ab = static_cast<double>(kampfEreignisBild(f.endeZeit));
                for (int q = 0; q < 3; ++q) {
                    // vor der Wand, halb von der Seite, aus der das Geschoss kam
                    w->ziel[q] = f.endeOrt[q];
                    w->kamera[q] = f.endeOrt[q] + f.normale[q] * 62.0F - d[q] * 46.0F;
                }
                w->kamera[2] += 12.0F;
                w->da = true;
            }
            if (w->da) { break; }
        }
        diag::detail(std::string("Knopftest: KAMPF b2a Fotos ") + (w->da ? "" : "(keine passende Stelle) ") + w->text);
    }));
    for (int i = 0; i < zahl; ++i) {
        add(tu("KAMPF b2a: Zeit fuer Foto " + std::to_string(i), [z, w, nachMs, schrittMs, i, zahl] {
            if (!z->daten || !w->da) { return; }
            for (int q = 0; q < 3; ++q) { g_app->cam.pos[q] = w->kamera[q]; }
            const float waag = std::hypot(w->ziel[0] - w->kamera[0], w->ziel[1] - w->kamera[1]);
            g_app->cam.angles[0] = std::atan2(w->kamera[2] - w->ziel[2], waag) * 180.0F / 3.14159265F;
            g_app->cam.angles[1] = std::atan2(w->ziel[1] - w->kamera[1], w->ziel[0] - w->kamera[0]) * 180.0F / 3.14159265F;
            g_app->cam.angles[2] = 0.0F;
            g_app->throughCamera = false;
            g_app->cameraSelected = false;
            g_app->showEntities = false;   // ohne die Symbole der Entities (nur fuer die Fotos)
            g_app->playing = false;
            g_app->playMs = std::max(0.0, w->ab + nachMs) + i * schrittMs;
            g_app->mapDirty = true;
            if (i == zahl / 2) {
                int nah = 0;
                std::string namen;
                for (const EffectInstance& e : shotEffectsAt(g_app->playMs)) {
                    float dd = 0.0F;
                    for (int q = 0; q < 3; ++q) { dd = std::max(dd, std::fabs(e.origin[q] - w->ziel[q])); }
                    if (dd >= 200.0F) { continue; }
                    ++nah;
                    namen += " " + effektPfadKlein(e.effect) + "@" + std::to_string(static_cast<int>(e.startMs));
                }
                char t[600];
                std::snprintf(t, sizeof(t), "Knopftest: KAMPF b2a Foto %d bei %.0f ms: Kamera %.1f/%.1f/%.1f, Ziel %.1f/%.1f/%.1f, %d Effekte naeher als 200 (%s)",
                              i, g_app->playMs, static_cast<double>(w->kamera[0]), static_cast<double>(w->kamera[1]), static_cast<double>(w->kamera[2]),
                              static_cast<double>(w->ziel[0]), static_cast<double>(w->ziel[1]), static_cast<double>(w->ziel[2]), nah, namen.c_str());
                diag::detail(t);
            }
        }));
        add(warteBis("KAMPF b2a: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char fotoName[32];
        std::snprintf(fotoName, sizeof(fotoName), "%s_%02d", praefix, i);
        add(foto(fotoName));
        if (i == zahl / 2) {
            add(tu("KAMPF b2a: Netz der Effekte am Ziel", [w, netzAmZiel] {
                std::size_t nah = 0;
                std::set<int> shader;
                const BspMesh& m = g_app->effectMesh;
                for (const BspMesh::Batch& b : m.batches) {
                    for (std::uint32_t k = b.firstIndex; k < b.firstIndex + b.numIndexes && k < m.indexes.size(); ++k) {
                        const BspVertex& v = m.verts[m.indexes[k]];
                        float dd = 0.0F;
                        for (int q = 0; q < 3; ++q) { dd = std::max(dd, std::fabs(v.xyz[q] - w->ziel[q])); }
                        if (dd < 60.0F) {
                            ++nah;
                            shader.insert(b.shader);
                        }
                    }
                }
                if (netzAmZiel) { *netzAmZiel = nah; }
                std::string sh;
                for (const int x : shader) { sh += " " + std::to_string(x); }
                diag::detail("Knopftest: KAMPF b2a Netz bei " + std::to_string(static_cast<int>(g_app->playMs)) + " ms: " +
                             std::to_string(m.verts.size()) + " Ecken, " + std::to_string(nah) + " Indizes am Ziel, Shader" + sh +
                             ", Effekte " + (g_app->showEffects ? "an" : "aus"));
            }));
        }
    }
    add(tu("KAMPF b2a: Symbole wieder an", [] {
        g_app->showEntities = true;
        g_app->throughCamera = true;
        g_app->mapDirty = true;
    }));
}
void flugSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<SchussStand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    add(tu("KAMPF b2a: Daten", [z] {
        z->daten = true;
        g_app->uiScale = z->fotoSkala;
    }));
    stossSzene(s, z, "md_gb_jedi", "md_gb/cin1_jedi");
    add(pruefeMitDaten("KAMPF 48: das Geschoss der E5 fliegt sichtbar (bd1, md_gb/cin1_jedi) - missileFuncName blaster_func, fuer NPCs "
                       "FX_BlasterProjectileThink \"blaster/NPCshot\", in jedem Clientbild neu gespielt, jede Kopie auf der Bahn ihrer Zeit",
                       fehlt, [] {
                           const KampfPlan* p = schussPlanVon("bd1");
                           if (p == nullptr || p->abschuesse.front().geschosse.empty()) { return false; }
                           const KampfFlug f = flugErwartet(p->abschuesse.front().geschosse.front());
                           const double ab = p->abschuesse.front().ms;
                           const double bis = f.ende == KampfFlugEnde::Fliegt ? ab + 400.0 : std::min(ab + 400.0, static_cast<double>(f.endeZeit) + 20.0);
                           const FlugKopien k = kopienUeber("bd1", ab, bis);
                           diag::detail("Knopftest: KAMPF 48 bd1 (Abschuss " + std::to_string(static_cast<int>(ab)) + ", Ende des Flugs " +
                                        std::to_string(f.endeZeit) + "): " + k.text);
                           return k.pfad == "effects/blaster/npcshot.efx" && k.zahl >= 10 && k.zahl == k.soll && k.neben < 0.05F;
                       }));
    flugFotos(s, z, "bd1", false, -16.0, "b2bd", 16.0, 24);
    stossSzene(s, z, "md_dd_sith", "md_dd/cin2b_sith");
    add(pruefeMitDaten("KAMPF 49: in den ersten 75 ms nach trTime ist die Spur kuerzer - forward * (dif / 75 * 0,95 + 0,05), danach volle "
                       "Laenge (st_door1, md_dd/cin2b_sith, WP_BLASTER)",
                       fehlt, [] {
                           const WandWahl w = wandSchuss();
                           const KampfPlan* p = schussPlanVon(w.name.c_str());
                           if (p == nullptr || w.n >= p->abschuesse.size()) { return false; }
                           const double ab = p->abschuesse[w.n].ms;
                           const FlugKopien frueh = kopienUeber(w.name.c_str(), ab, ab + 74.0, w.n);
                           const FlugKopien spaet = kopienUeber(w.name.c_str(), ab + 75.0 + kKampfClientMs + frueh.leben, ab + 200.0, w.n);
                           diag::detail("Knopftest: KAMPF 49 " + w.name + " Abschuss " + std::to_string(static_cast<int>(ab)));
                           diag::detail("Knopftest: KAMPF 49 frueh " + frueh.text);
                           diag::detail("Knopftest: KAMPF 49 spaet " + spaet.text);
                           return frueh.zahl >= 8 && frueh.zahl == frueh.soll && frueh.kurz == frueh.zahl && frueh.laengeFehler < 1.0e-4F && spaet.zahl >= 8 &&
                                  spaet.zahl == spaet.soll && spaet.kurz == 0 && spaet.laengeFehler < 1.0e-4F;
                       }));
    add(pruefeMitDaten("KAMPF 50: der Einschlag im Serverbild des Treffers (G_RunMissile alle 50 ms) - CG_MissileHitWall blaster/wall_impact im "
                       "ersten Clientbild danach an impact_pos entlang pos1, die Brandmarke bleibt (st_door1)",
                       fehlt, [] {
                           const WandWahl w = wandSchuss();
                           return einschlagWieImSpiel(w.name.c_str(), "50", w.n);
                       }));
    auto netz = std::make_shared<std::size_t>(0);
    flugFotos(s, z, "st_door", true, -120.0, "b2st", 16.0, 24, netz);
    add(pruefeMitDaten("KAMPF 52: die Ansicht zeichnet Schuesse auch in einer Szene ohne fx_runner, Schwert- und Machteffekte - das Effektnetz "
                       "hat am Einschlag Ecken (md_dd/cin2b_sith, freie Kamera vor der Wand)",
                       fehlt, [netz] {
                           diag::detail("Knopftest: KAMPF 52 Indizes des Effektnetzes am Einschlag: " + std::to_string(*netz));
                           return *netz > 0;
                       }));
    add(tu("KAMPF b2a: Regelwerk OpenJK", [z, m] {
        if (!z->daten) { return; }
        m->regelVorher = g_app->settings.regelwerk;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF b2a: Szene unter OpenJK", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 51: unter OpenJK ebenso - st_door1 fliegt mit blaster/NPCshot (FX_Blaster.cpp:71-74 OJ), kuerzer in den ersten "
                       "75 ms, der Einschlag im Serverbild des Treffers",
                       fehlt, [] {
                           const WandWahl w = wandSchuss();
                           const KampfPlan* p = schussPlanVon(w.name.c_str());
                           if (p == nullptr || regelwerkMovieDuels() || w.n >= p->abschuesse.size()) { return false; }
                           const double ab = p->abschuesse[w.n].ms;
                           const FlugKopien frueh = kopienUeber(w.name.c_str(), ab, ab + 200.0, w.n);
                           diag::detail("Knopftest: KAMPF 51 " + w.name + " Abschuss " + std::to_string(static_cast<int>(ab)) + ": " + frueh.text);
                           const bool einschlag = einschlagWieImSpiel(w.name.c_str(), "51", w.n);
                           return frueh.pfad == "effects/blaster/npcshot.efx" && frueh.zahl >= 20 && frueh.zahl == frueh.soll && frueh.kurz >= 8 &&
                                  frueh.neben < 0.05F && frueh.laengeFehler < 1.0e-4F && einschlag;
                       }));
    add(tu("KAMPF b2a: Regelwerk zurueck", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = m->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF b2a: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
}

// --- KAMPF b2b1: die Punkte 54-57 -----------------------------------------------------------------------------------------------------
// Rot: BHED_KAMPF_B2B=0 (b2a: die Spur der Kampf-Geschosse ohne Figuren - der Bolzen fliegt durch st_door2 bis zur Wand). Die Erwartung
// rechnet immer mit den Figuren (schussFlugRechnen immer), verglichen wird mit dem, was die Ansicht zeichnet.
struct TrefferWahl {
    bool da = false;
    std::size_t ai = 0;
    std::size_t n = 0;
    KampfFlug f;      // mit den Figuren
    KampfFlug ohne;   // b2a
};
// Der erste Schuss von `wer`, der mit den Figuren an einer Figur endet.
TrefferWahl ersterTreffer(const char* wer) {
    TrefferWahl w;
    const int i = figur(wer);
    const KampfPlan* p = schussPlanVon(wer);
    if (i < 0 || p == nullptr) { return w; }
    for (std::size_t n = 0; n < p->abschuesse.size(); ++n) {
        if (p->abschuesse[n].geschosse.empty()) { continue; }
        const KampfSchuss& k = p->abschuesse[n].geschosse.front();
        w.f = schussFlugRechnen(static_cast<std::size_t>(i), k, true);
        if (w.f.ende != KampfFlugEnde::Treffer || w.f.bahnen.size() != 1) { continue; }
        w.da = true;
        w.ai = static_cast<std::size_t>(i);
        w.n = n;
        w.ohne = flugOhneFiguren(k);
        return w;
    }
    return w;
}
// Endet der erste Schuss von `wer`, der eine Figur trifft, an `ziel` wie im Spiel? Die Spur von G_RunMissile im Serverbild des Treffers
// trifft die Figur (im Bild davor nichts), cgame spielt CG_MissileHitPlayer (blaster/flesh_impact bzw. clone/flesh_impact) im ersten
// Clientbild danach an impact_pos entlang pos1, die letzte Kopie des Flugeffekts steht am Treffer, danach keine Kopie hinter dem Koerper
// und kein Einschlag an der Wand, an der b2a endete.
bool trefferWieImSpiel(const char* werListe, const char* ziel, const char* nr) {
    // werListe: ein Schuetze oder mehrere, durch Komma getrennt - der erste mit einem Schuss an einer Figur
    TrefferWahl w;
    std::string wer;
    std::string uebersicht;
    {
        std::string rest = werListe;
        while (!rest.empty() && !w.da) {
            const std::size_t k = rest.find(',');
            wer = rest.substr(0, k);
            rest = k == std::string::npos ? std::string() : rest.substr(k + 1);
            w = ersterTreffer(wer.c_str());
            if (w.da) { break; }
            const int i = figur(wer.c_str());
            const KampfPlan* p = schussPlanVon(wer.c_str());
            if (i < 0 || p == nullptr) { continue; }
            for (std::size_t n = 0; n < p->abschuesse.size() && n < 8; ++n) {
                if (p->abschuesse[n].geschosse.empty()) { continue; }
                const KampfFlug f = schussFlugRechnen(static_cast<std::size_t>(i), p->abschuesse[n].geschosse.front(), true);
                uebersicht += " " + wer + "@" + std::to_string(static_cast<int>(p->abschuesse[n].ms)) + ":" +
                              (f.ende == KampfFlugEnde::Einschlag ? "Wand" : f.ende == KampfFlugEnde::Treffer ? "Figur" : "anders") +
                              std::to_string(f.endeZeit);
            }
        }
    }
    if (!w.da || (ziel != nullptr && figur(ziel) < 0)) {
        diag::detail(std::string("Knopftest: KAMPF ") + nr + " " + werListe + ": kein Schuss an einer Figur" + (ziel != nullptr ? std::string(" (") + ziel + ")" : "") +
                     " - Fluege:" + uebersicht);
        return false;
    }
    const Actor& a = g_app->scene.actors[w.ai];
    const KampfSchuss& k = a.kampf->abschuesse[w.n].geschosse.front();
    const KampfFlug& f = w.f;
    const KampfFlugBahn& b = f.bahnen.front();
    const auto bei = [&](int zeit, float o[3]) {
        const float d = static_cast<float>(zeit - b.bahnZeit) * 0.001F;
        for (int q = 0; q < 3; ++q) { o[q] = b.ort[q] + d * b.geschw[q]; }
    };
    float a0[3];
    float a1[3];
    float a2[3];
    bei(f.endeZeit - 2 * kKampfDenkMs, a0);
    bei(f.endeZeit - kKampfDenkMs, a1);
    bei(f.endeZeit, a2);
    const int selbst = static_cast<int>(w.ai);
    const SchussSpur dort = geschossSpurMitFiguren(f.endeZeit, a1, k.mins, k.maxs, a2, selbst, true);
    bool davorFrei = true;
    if (f.endeZeit - kKampfDenkMs > k.bahnZeit) {
        davorFrei = geschossSpurMitFiguren(f.endeZeit - kKampfDenkMs, a0, k.mins, k.maxs, a1, selbst, true).fraction == 1.0F;
    }
    const std::string soll = kampfKoerperEffekt(k.waffe, k.alt, regelwerkMovieDuels());
    std::string sollPfad = "effects/" + soll + ".efx";
    std::string wandPfad = "effects/" + kampfWandEffekt(k.waffe, k.alt, regelwerkMovieDuels()) + ".efx";
    for (char& c : sollPfad) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    for (char& c : wandPfad) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    const double t = static_cast<double>(kampfEreignisBild(f.endeZeit));
    const auto gezeichnet = [&](double ms) {
        std::vector<EffectInstance> v;
        (void)schussPlanZeichnen(w.ai, ms, v);
        return v;
    };
    const auto amOrt = [](const EffectInstance& e, const float o[3]) {
        float d = 0.0F;
        for (int q = 0; q < 3; ++q) { d = std::max(d, std::fabs(e.origin[q] - o[q])); }
        return d;
    };
    bool davor = false;
    for (const EffectInstance& e : gezeichnet(t - 1.0)) { davor = davor || (effektPfadKlein(e.effect) == sollPfad && amOrt(e, f.endeOrt) < 1.0F); }
    float ab = 1.0e9F;
    float nAb = 1.0e9F;
    double start = -1.0;
    for (const EffectInstance& e : gezeichnet(t + 4.0)) {
        if (effektPfadKlein(e.effect) != sollPfad || amOrt(e, f.endeOrt) > 1.0F) { continue; }
        ab = amOrt(e, f.endeOrt);
        nAb = 0.0F;
        for (int q = 0; q < 3; ++q) { nAb = std::max(nAb, std::fabs(e.normal[q] - f.normale[q])); }
        start = e.startMs;
    }
    // die letzte Kopie am Treffer (G_SetOrigin), danach keine hinter dem Koerper
    const efx::Effect* fx = schussFlugEffekt(a, k);
    const std::string fxPfad = effektPfadKlein(fx);
    float amTreffer = 1.0e9F;
    for (const EffectInstance& x : gezeichnet(static_cast<double>(f.endeZeit - kKampfClientMs))) {
        if (fxPfad.empty() || effektPfadKlein(x.effect) != fxPfad || x.startMs < f.endeZeit - kKampfDenkMs) { continue; }
        amTreffer = std::min(amTreffer, amOrt(x, f.endeOrt));
    }
    int dahinter = 0;
    const float laenge = std::sqrt(b.geschw[0] * b.geschw[0] + b.geschw[1] * b.geschw[1] + b.geschw[2] * b.geschw[2]);
    for (double c = static_cast<double>(f.endeZeit); c <= static_cast<double>(f.endeZeit) + 300.0; c += kKampfClientMs) {
        for (const EffectInstance& x : gezeichnet(c)) {
            if (fxPfad.empty() || effektPfadKlein(x.effect) != fxPfad || laenge <= 0.0F) { continue; }
            // auf der Bahn dieses Geschosses hinter dem Treffer?
            float v[3];
            float quer = 0.0F;
            float s2 = 0.0F;
            for (int q = 0; q < 3; ++q) { v[q] = x.origin[q] - f.endeOrt[q]; }
            for (int q = 0; q < 3; ++q) { s2 += v[q] * b.geschw[q] / laenge; }
            for (int q = 0; q < 3; ++q) { quer = std::max(quer, std::fabs(v[q] - s2 * b.geschw[q] / laenge)); }
            dahinter += (s2 > 1.0F && quer < 0.05F) ? 1 : 0;
        }
    }
    bool wandDa = false;
    if (w.ohne.ende == KampfFlugEnde::Einschlag) {
        const double tw = static_cast<double>(kampfEreignisBild(w.ohne.endeZeit));
        for (const EffectInstance& e : gezeichnet(tw + 4.0)) { wandDa = wandDa || (effektPfadKlein(e.effect) == wandPfad && amOrt(e, w.ohne.endeOrt) < 0.01F); }
    }
    std::string zielName = "?";
    if (f.getroffen >= kSchussFigur && static_cast<std::size_t>(f.getroffen - kSchussFigur) < g_app->scene.actors.size()) {
        zielName = g_app->scene.actors[static_cast<std::size_t>(f.getroffen - kSchussFigur)].name;
    }
    std::string klang;
    if (const efx::Effect* e = effectByName(soll)) {
        for (const efx::Primitive& pr : e->primitives) {
            if (pr.type == efx::PrimitiveType::Sound && !pr.sounds.empty()) { klang = pr.sounds.front() + " (cullrange " + std::to_string(pr.cullRange) + ")"; }
        }
    }
    // der gezeichnete Flug (aus dem Speicher der Ansicht) gegen die Erwartung
    const KampfFlug* gez = schussFlugVon(w.ai, w.n, 0);
    char gezText[200] = "-";
    if (gez != nullptr) {
        std::snprintf(gezText, sizeof(gezText), "Ende %d an %.3f/%.3f/%.3f Normale %.4f/%.4f/%.4f", gez->endeZeit, static_cast<double>(gez->endeOrt[0]),
                      static_cast<double>(gez->endeOrt[1]), static_cast<double>(gez->endeOrt[2]), static_cast<double>(gez->normale[0]),
                      static_cast<double>(gez->normale[1]), static_cast<double>(gez->normale[2]));
    }
    diag::detail(std::string("Knopftest: KAMPF ") + nr + " gezeichneter Flug: " + gezText);
    char text[900];
    std::snprintf(text, sizeof(text),
                  "Knopftest: KAMPF %s %s (%s) Abschuss %d -> %s im Serverbild %d (Spur dort Entity %d, davor %s), %s an %.1f/%.1f/%.1f Normale "
                  "%.2f/%.2f/%.2f, cgame ab %.0f: davor %s, da %s (Start %.1f, %.3f neben, Normale %.3f), letzte Kopie %.3f vom Treffer, %d Kopien "
                  "dahinter; ohne Figuren (b2a) %s im Serverbild %d, Einschlag dort gezeichnet: %s; Klang %s",
                  nr, wer.c_str(), k.waffe.c_str(), k.bahnZeit, zielName.c_str(), f.endeZeit, dort.entity, davorFrei ? "frei" : "trifft", soll.c_str(),
                  static_cast<double>(f.endeOrt[0]), static_cast<double>(f.endeOrt[1]), static_cast<double>(f.endeOrt[2]), static_cast<double>(f.normale[0]),
                  static_cast<double>(f.normale[1]), static_cast<double>(f.normale[2]), t, davor ? "ja" : "nein", start >= 0.0 ? "ja" : "nein", start,
                  static_cast<double>(ab), static_cast<double>(nAb), static_cast<double>(amTreffer), dahinter,
                  w.ohne.ende == KampfFlugEnde::Einschlag ? "Einschlag" : "anders", w.ohne.endeZeit, wandDa ? "ja" : "nein", klang.empty() ? "-" : klang.c_str());
    diag::detail(text);
    return (ziel == nullptr || zielName == ziel) && dort.entity == f.getroffen && davorFrei && !soll.empty() && !davor && start >= 0.0 && std::fabs(start - t) < 0.01 &&
           ab < 0.01F && nAb < 0.001F && amTreffer < 0.01F && dahinter == 0 && !wandDa;
}
// KAMPF 56: md_dd/cin2b_sith mit einem Zusatz am Anfang des Blocks von st_door2 (vor waitsignal) - der Text der Szene aus dem Spiel,
// geaendert wie ein Nutzer es tut.
std::string mitZusatz(const std::string& text, const std::string& figurName, const std::string& zusatz) {
    const std::size_t a = text.find("\"" + figurName + "\"");
    if (a == std::string::npos) { return {}; }
    const std::size_t k = text.find('{', a);
    if (k == std::string::npos) { return {}; }
    const std::size_t z = text.find('\n', k);
    if (z == std::string::npos) { return {}; }
    return text.substr(0, z + 1) + zusatz + text.substr(z + 1);
}
// Fotos fuer den Nutzer: eine freie Kamera seitlich am Treffer des ersten Schusses von `wer`, der eine Figur trifft (dieselbe Stelle mit
// BHED_KAMPF_B2B=0: dort fliegt der Bolzen durch), ab 150 ms vor dem Clientbild des Treffers alle 16 ms.
void b2bFotos(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const char* praefix, const char* wer) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto w = std::make_shared<FotoWahl>();
    const std::string name = wer;
    add(tu("KAMPF b2b1: Ort der Fotos", [z, w, name] {
        *w = FotoWahl{};
        if (!z->daten) { return; }
        const TrefferWahl t = ersterTreffer(name.c_str());
        if (!t.da) { return; }
        const KampfFlugBahn& b = t.f.bahnen.front();
        float d[3] = {b.geschw[0], b.geschw[1], 0.0F};
        const float l = std::max(std::sqrt(d[0] * d[0] + d[1] * d[1]), 1.0F);
        d[0] /= l;
        d[1] /= l;
        const float seite[3] = {-d[1], d[0], 0.0F};
        w->ab = static_cast<double>(kampfEreignisBild(t.f.endeZeit));
        for (int q = 0; q < 3; ++q) {
            w->ziel[q] = t.f.endeOrt[q] - d[q] * 20.0F;
            w->kamera[q] = t.f.endeOrt[q] + seite[q] * 78.0F - d[q] * 45.0F;
        }
        w->kamera[2] += 14.0F;
        w->da = true;
    }));
    for (int i = 0; i < 25; ++i) {
        add(tu("KAMPF b2b1: Zeit fuer Foto " + std::to_string(i), [z, w, i] {
            if (!z->daten || !w->da) { return; }
            for (int q = 0; q < 3; ++q) { g_app->cam.pos[q] = w->kamera[q]; }
            const float waag = std::hypot(w->ziel[0] - w->kamera[0], w->ziel[1] - w->kamera[1]);
            g_app->cam.angles[0] = std::atan2(w->kamera[2] - w->ziel[2], waag) * 180.0F / 3.14159265F;
            g_app->cam.angles[1] = std::atan2(w->ziel[1] - w->kamera[1], w->ziel[0] - w->kamera[0]) * 180.0F / 3.14159265F;
            g_app->cam.angles[2] = 0.0F;
            g_app->throughCamera = false;
            g_app->cameraSelected = false;
            g_app->showEntities = false;   // ohne die Symbole der Entities (nur fuer die Fotos)
            g_app->playing = false;
            g_app->playMs = std::max(0.0, w->ab - 150.0) + i * 16.0;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF b2b1: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char fotoName[32];
        std::snprintf(fotoName, sizeof(fotoName), "%s_%02d", praefix, i);
        add(foto(fotoName));
    }
    add(tu("KAMPF b2b1: Kamera der Szene", [] {
        g_app->throughCamera = true;
        g_app->showEntities = true;
    }));
}
// Einen geaenderten Skripttext oeffnen wie stossSzene mit Text: die anderen Reiter zu, ein leeres Dokument, dann der Text.
void textOeffnen(const std::string& text, const std::string& pfad) {
    while (g_app->tabs.size() > 1) { reiterSchliessen(static_cast<int>(g_app->tabs.size()) - 1); }
    g_app->doc = Document{Script{}};
    g_app->path.clear();
    g_app->shownName.clear();
    g_app->skriptPfad.clear();
    openScriptFromMemory(text, pfad);
    g_app->camTrackValid = false;
    g_app->throughCamera = true;
    g_app->playing = false;
    g_app->playMs = 0.0;
    g_app->audioUpTo = -1.0;
    g_app->mapDirty = true;
}
struct InhaltStand {
    std::string original;
    std::string text;
    int ok = 0;
    int faelle = 0;
};
void b2bSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<SchussStand>();
    auto in = std::make_shared<InhaltStand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    add(tu("KAMPF b2b1: Daten", [z] {
        z->daten = true;
        g_app->uiScale = z->fotoSkala;
    }));
    stossSzene(s, z, "md_dd_sith", "md_dd/cin2b_sith");
    add(pruefeMitDaten("KAMPF 54: das Geschoss endet am Koerper - st_door1 trifft st_door2, der vor ihm steht (md_dd/cin2b_sith, WP_BLASTER): "
                       "G_RunMissile mit den Figuren (Ghoul2), EV_MISSILE_HIT, CG_MissileHitPlayer blaster/flesh_impact im ersten Clientbild danach",
                       fehlt, [] { return trefferWieImSpiel("st_door1", "st_door2", "54"); }));
    add(tu("KAMPF b2b1: Text der Szene", [z, in] {
        if (!z->daten) { return; }
        in->original = skriptText();
    }));
    b2bFotos(s, z, "b2bst", "st_door1");
    // KAMPF 56: contents von st_door2 aus dem Skript
    struct Fall {
        const char* name;
        const char* zusatz;
        bool trifft;
    };
    static const Fall faelle[] = {
        {"SET_SOLID false (sichtbar: CONTENTS_CORPSE)", "\tset ( \"SET_SOLID\", \"false\" );\r\n", true},
        {"SET_INVISIBLE true, dann false (contents 0)", "\tset ( \"SET_INVISIBLE\", \"true\" );\r\n\tset ( \"SET_INVISIBLE\", \"false\" );\r\n", false},
        {"SET_INVISIBLE true, dann SET_SOLID true (unsichtbar, CONTENTS_BODY)", "\tset ( \"SET_INVISIBLE\", \"true\" );\r\n\tset ( \"SET_SOLID\", \"true\" );\r\n", true},
    };
    for (const Fall& fa : faelle) {
        const std::string name = fa.name;
        const std::string zusatz = fa.zusatz;
        const bool trifft = fa.trifft;
        add(tu("KAMPF b2b1: Fall " + name, [z, in, zusatz] {
            if (!z->daten) { return; }
            const std::string neu = mitZusatz(in->original, "st_door2", zusatz);
            if (neu.empty()) {
                z->daten = false;
                z->grund = "st_door2 nicht im Text";
                return;
            }
            textOeffnen(neu, "scripts/md_dd/cin2b_sith.txt");
        }));
        add(warteBis("KAMPF b2b1: Fall gebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
        add(pause(0.3));
        add(tu("KAMPF b2b1: Fall pruefen", [z, in, name, trifft] {
            if (!z->daten) { return; }
            ++in->faelle;
            const KampfPlan* p = schussPlanVon("st_door1");
            const int i = figur("st_door1");
            const int ziel = figur("st_door2");
            if (p == nullptr || i < 0 || ziel < 0 || p->abschuesse.empty() || p->abschuesse.front().geschosse.empty()) {
                in->text += " | " + name + ": kein Plan";
                return;
            }
            const KampfSchuss& k = p->abschuesse.front().geschosse.front();
            const KampfFlug soll = schussFlugRechnen(static_cast<std::size_t>(i), k, true);
            const KampfFlug* gez = schussFlugVon(static_cast<std::size_t>(i), 0, 0);
            const bool sollTrifft = soll.ende == KampfFlugEnde::Treffer && soll.getroffen == kSchussFigur + ziel;
            const bool gezTrifft = gez != nullptr && gez->ende == KampfFlugEnde::Treffer && gez->getroffen == kSchussFigur + ziel;
            const bool gleich = gez != nullptr && gez->ende == soll.ende && gez->endeZeit == soll.endeZeit && gez->getroffen == soll.getroffen;
            const bool richtig = sollTrifft == trifft && gezTrifft == trifft && gleich;
            in->ok += richtig ? 1 : 0;
            char t[300];
            std::snprintf(t, sizeof(t), ": Soll %s (%s im Serverbild %d), gezeichnet %s im Serverbild %d - %s", trifft ? "trifft st_door2" : "fliegt durch",
                          sollTrifft ? "trifft" : "durch", soll.endeZeit, gez == nullptr ? "-" : gezTrifft ? "trifft" : "durch",
                          gez == nullptr ? -1 : gez->endeZeit, richtig ? "OK" : "FALSCH");
            in->text += " | " + name + t + ", st_door2 sichtbar " +
                        (g_app->scene.actors[static_cast<std::size_t>(ziel)].at(static_cast<double>(soll.endeZeit)).visible ? "ja" : "nein");
        }));
    }
    add(pruefeMitDaten("KAMPF 56: was das Skript an den contents aendert, sieht die Spur (SV_ClipMoveToEntities: contentmask & contents) - "
                       "SET_SOLID false laesst CONTENTS_CORPSE (trifft), SET_INVISIBLE true macht 0 (auch wieder sichtbar), SET_SOLID true "
                       "CONTENTS_BODY (auch unsichtbar)",
                       fehlt, [in] {
                           diag::detail("Knopftest: KAMPF 56 " + std::to_string(in->ok) + " von " + std::to_string(in->faelle) + in->text);
                           return in->faelle == 3 && in->ok == 3;
                       }));
    add(tu("KAMPF b2b1: Regelwerk OpenJK", [z, m, in] {
        if (!z->daten) { return; }
        m->regelVorher = g_app->settings.regelwerk;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        textOeffnen(in->original, "scripts/md_dd/cin2b_sith.txt");
    }));
    add(warteBis("KAMPF b2b1: Szene unter OpenJK", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    // Unter OpenJK schiessen die Sturmtruppen anders (Takt, Geschwindigkeit 1150, BOTH_ATTACK3 aus der Huefte): dort trifft st_door2 den
    // st_door4 - der erste der Sturmtruppler, dessen Schuss an einer Figur endet.
    add(pruefeMitDaten("KAMPF 55: unter OpenJK ebenso - ein Sturmtruppler trifft einen anderen (md_dd/cin2b_sith), blaster/flesh_impact "
                       "(FX_BlasterWeaponHitPlayer, FX_Blaster.cpp:106-116 OJ)",
                       fehlt, [] { return !regelwerkMovieDuels() && trefferWieImSpiel("st_door1,st_door2,st_door3,st_door4,st_door5", nullptr, "55"); }));
    add(tu("KAMPF b2b1: Regelwerk zurueck", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = m->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF b2b1: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    // KAMPF 57: der Klon-Karabiner (Movie Duels) trifft einen Superkampfdroiden - clone/flesh_impact (FX_CloneWeaponHitPlayer)
    add(tu("KAMPF b2b1: md_egg", [z] {
        z->daten = true;
        z->grund.clear();
    }));
    stossSzene(s, z, "md_egg_jedi", "md_egg/cin3_jedi");
    add(pruefeMitDaten("KAMPF 57: der Klon-Karabiner trifft einen Superkampfdroiden - cl2 trifft bd2 (md_egg/cin3_jedi, WP_CLONECARBINE): "
                       "CG_MissileHitPlayer clone/flesh_impact (cg_weapons.cpp:6254-6256 MD)",
                       fehlt, [] { return trefferWieImSpiel("cl2", "bd2", "57"); }));
}
// --- KAMPF c1 (23.11.2026): der Schaden der Kampf-Geschosse --------------------------------------------------------------------------
// G_MissileImpacted -> G_Damage mit dem Schuetzen als Angreifer (hurtTodeBerechnen, ueber den Fixpunkt von prepareScene), die Movie-Duels-
// Schmerzanimation, der Tod (deathscript, Leiche) und dass ein Toter nicht weiter feuert (DeadThink). Rot: BHED_KAMPF_C1=0.
const App::KampfSchaden* schadenVon(const char* schuetze, const char* ziel) {
    const int i = figur(schuetze);
    const int z = figur(ziel);
    if (i < 0 || z < 0) { return nullptr; }
    for (const App::KampfSchaden& k : g_app->kampfSchaeden) {
        if (k.schuetze == static_cast<std::size_t>(i) && k.ziel == kSchussFigur + z) { return &k; }
    }
    return nullptr;
}
std::string schadenText(const App::KampfSchaden& k) {
    const std::string wer = k.schuetze < g_app->scene.actors.size() ? g_app->scene.actors[k.schuetze].name : "?";
    std::string wen = "#" + std::to_string(k.ziel);
    if (k.ziel >= kSchussFigur && static_cast<std::size_t>(k.ziel - kSchussFigur) < g_app->scene.actors.size()) {
        wen = g_app->scene.actors[static_cast<std::size_t>(k.ziel - kSchussFigur)].name;
    }
    static const char* const folge[] = {"Gegner", "Verbuendet", "Nichts"};
    char t[400];
    if (k.ziel < kSchussFigur) {
        std::snprintf(t, sizeof(t), "%s -> Entity #%d bei %.0f ms: damage %d (G_Damage an der Entity, wenn sie takedamage hat)", wer.c_str(), k.ziel, k.ms,
                      k.schaden);
        return t;
    }
    std::snprintf(t, sizeof(t), "%s -> %s bei %.0f ms: damage %d, take %d, Ort %d, Team %s%s, Lebenspunkte %d -> %d%s%s%s%s%s%s%s%s", wer.c_str(),
                  wen.c_str(), k.ms, k.schaden, k.take, k.trefferOrt, folge[std::min(k.teamFolge, 2)], k.knockbackNull ? " (knockback 0)" : "",
                  k.vorher, k.nachher, k.tot ? " (tot)" : "", k.schmerz.empty() ? "" : ", NPC_Pain ", k.schmerz.c_str(),
                  k.universal.empty() ? "" : ", Universal ", k.universal.c_str(), k.umwerfen ? ", G_Knockdown (Hocke)" : "",
                  k.offen.empty() ? "" : ", offen ", k.offen.c_str());
    return t;
}
// Steht die Schmerzanimation von k in der Szene - in SzenenHilfe::schmerzen dieses Aufbaus und als Schritt der Figur (ab dem Treffer plus
// kKampfNachTrefferMs)?
bool schmerzInSzene(const App::KampfSchaden& k, const std::string& anim) {
    if (anim.empty() || k.ziel < kSchussFigur) { return false; }
    const Actor& a = g_app->scene.actors[static_cast<std::size_t>(k.ziel - kSchussFigur)];
    bool liste = false;
    for (const SchmerzAufruf& s : g_app->schmerzen) {
        liste = liste || (s.figur == a.name && s.anim == anim && std::fabs(s.ms - k.ms - kKampfNachTrefferMs) < 1e-6);
    }
    bool schritt = false;
    for (const ActorStep& x : a.steps) {
        schritt = schritt || (x.kind == ActorStep::Kind::Anim && x.schmerz && x.text == anim && std::fabs(x.startMs - k.ms - kKampfNachTrefferMs) < 1e-6);
    }
    return liste && schritt;
}
// Was der Plan einer Figur nach der Zeit t noch enthaelt (Stuecke, Abschuesse, Klaenge) - nach dem Tod nichts mehr (DeadThink).
int planNach(const Actor& a, double t) {
    if (!a.kampf) { return 0; }
    int n = 0;
    for (const KampfStueck& k : a.kampf->torso) { n += k.abMs > t + 1e-6 ? 1 : 0; }
    for (const KampfStueck& k : a.kampf->beine) { n += k.abMs > t + 1e-6 ? 1 : 0; }
    for (const KampfPlan::Abschuss& ab : a.kampf->abschuesse) { n += ab.ms > t + 1e-6 ? 1 : 0; }
    return n;
}
struct C1Stand {
    std::string original;
    std::string text;
    double schmerzAb = -1.0;
    double schmerzBis = -1.0;
    std::string schmerzAnim;
    std::vector<int> abschuesseVorher;
    int regelVorher = 0;
    std::vector<App::KampfSchaden> merk;
};
void c1Fotos(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const char* praefix, const char* wer, const char* wen) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto w = std::make_shared<FotoWahl>();
    const std::string a = wer;
    const std::string b = wen;
    add(tu("KAMPF c1: Ort der Fotos", [z, w, a, b] {
        *w = FotoWahl{};
        if (!z->daten) { return; }
        const TrefferWahl t = ersterTreffer(a.c_str());
        const int zi = figur(b.c_str());
        if (!t.da || zi < 0) { return; }
        const ActorState st = g_app->scene.actors[static_cast<std::size_t>(zi)].at(static_cast<double>(t.f.endeZeit));
        const KampfFlugBahn& bahn = t.f.bahnen.front();
        float d[3] = {bahn.geschw[0], bahn.geschw[1], 0.0F};
        const float l = std::max(std::sqrt(d[0] * d[0] + d[1] * d[1]), 1.0F);
        d[0] /= l;
        d[1] /= l;
        const float seite[3] = {-d[1], d[0], 0.0F};
        w->ab = static_cast<double>(kampfEreignisBild(t.f.endeZeit));
        for (int q = 0; q < 3; ++q) {
            w->ziel[q] = st.pos[q];
            w->kamera[q] = st.pos[q] + seite[q] * 150.0F - d[q] * 40.0F;
        }
        w->ziel[2] += 10.0F;
        w->kamera[2] += 30.0F;
        w->da = true;
    }));
    for (int i = 0; i < 30; ++i) {
        add(tu("KAMPF c1: Zeit fuer Foto " + std::to_string(i), [z, w, i] {
            if (!z->daten || !w->da) { return; }
            for (int q = 0; q < 3; ++q) { g_app->cam.pos[q] = w->kamera[q]; }
            const float waag = std::hypot(w->ziel[0] - w->kamera[0], w->ziel[1] - w->kamera[1]);
            g_app->cam.angles[0] = std::atan2(w->kamera[2] - w->ziel[2], waag) * 180.0F / 3.14159265F;
            g_app->cam.angles[1] = std::atan2(w->ziel[1] - w->kamera[1], w->ziel[0] - w->kamera[0]) * 180.0F / 3.14159265F;
            g_app->cam.angles[2] = 0.0F;
            g_app->throughCamera = false;
            g_app->cameraSelected = false;
            g_app->showEntities = false;
            g_app->playing = false;
            g_app->playMs = std::max(0.0, w->ab - 100.0) + i * 40.0;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF c1: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char fotoName[32];
        std::snprintf(fotoName, sizeof(fotoName), "%s_%02d", praefix, i);
        add(foto(fotoName));
    }
    add(tu("KAMPF c1: Kamera der Szene", [] {
        g_app->throughCamera = true;
        g_app->showEntities = true;
    }));
}
void c1Schritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<C1Stand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    add(tu("KAMPF c1: Daten", [z] {
        z->daten = true;
        z->grund.clear();
        g_app->uiScale = z->fotoSkala;
    }));
    stossSzene(s, z, "md_dd_sith", "md_dd/cin2b_sith");
    add(tu("KAMPF c1: Text der Szene", [z, m] {
        if (!z->daten) { return; }
        m->original = skriptText();
        for (const App::KampfSchaden& k : g_app->kampfSchaeden) { diag::detail("Knopftest: KAMPF c1 md_dd/cin2b_sith " + schadenText(k)); }
    }));
    // KAMPF 58: zwei Sturmtruppler (TEAM_ENEMY) - der leere else-Zweig von "//two clients": health bleibt; GEntity_PainFunc (NPC_Pain: "hit
    // by a teammate" spielt die Schmerzanimation); knockback 0 ("an NPC fired ... on same team"); Movie Duels die Universal directional pain
    add(pruefeMitDaten("KAMPF 58: st_door1 trifft st_door2 (md_dd/cin2b_sith, beide TEAM_ENEMY) - G_Damage zwischen zwei Clients desselben "
                       "Teams: Lebenspunkte bleiben, knockback 0, Schmerz (NPC_Pain bzw. die Universal directional pain von Movie Duels) "
                       "in der Szene; der gezeichnete Flug ist derselbe",
                       fehlt, [] {
                           const App::KampfSchaden* k = schadenVon("st_door1", "st_door2");
                           if (k == nullptr) {
                               diag::detail("Knopftest: KAMPF 58 kein Schaden von st_door1 an st_door2 (" + std::to_string(g_app->kampfSchaeden.size()) +
                                            " Eintraege)");
                               return false;
                           }
                           const KampfFlug* f = schussFlugVon(k->schuetze, k->abschuss, k->geschoss);
                           const bool gleicherFlug = f != nullptr && f->ende == KampfFlugEnde::Treffer && static_cast<double>(f->endeZeit) == k->ms &&
                                                     f->getroffen == k->ziel;
                           const bool schmerz = schmerzInSzene(*k, k->schmerz) || schmerzInSzene(*k, k->universal);
                           diag::detail("Knopftest: KAMPF 58 " + schadenText(*k) + "; gezeichneter Flug " + (gleicherFlug ? "derselbe" : "ANDERS") +
                                        "; Schmerz in der Szene " + (schmerz ? "ja" : "nein"));
                           return k->teamFolge == static_cast<int>(KampfTeamFolge::Nichts) && k->vorher == k->nachher && k->take > 0 &&
                                  k->knockbackNull && gleicherFlug && schmerz && (!regelwerkMovieDuels() || !k->universal.empty() || !k->schmerz.empty());
                       }));
    // KAMPF 59: der Schmerz des getroffenen Schuetzen st_door2 erreicht seinen Plan - NPC_SetAnim( SETANIM_BOTH, pain, OVERRIDE | HOLD )
    // setzt ps.torsoAnim und torsoAnimTimer, der Plan bekommt ihn im ersten Denkbild danach als Skriptanimation des Oberkoerpers. Ob er
    // dann feuert, entscheidet die Quelle woertlich: PM_Weapon setzt die Schussanimation mit SETANIM_FLAG_OVERRIDE (bg_pmove.cpp:32639 MD),
    // bevor ClientEvents PM_PainAnim( torsoAnim ) fragt (g_active.cpp:2424-2479 MD) - der Schuss im Schmerz faellt darum nicht aus.
    add(pruefeMitDaten("KAMPF 59: der Schmerz des getroffenen Schuetzen erreicht seinen Plan - st_door2 bekommt BOTH_PAIN* im ersten "
                       "Denkbild nach dem Treffer als Oberkoerper mit dem Timer bis zum Ende der Animation (NPC_SetAnim SETANIM_BOTH | HOLD)",
                       fehlt, [] {
                           const App::KampfSchaden* k = schadenVon("st_door1", "st_door2");
                           const int i = figur("st_door2");
                           if (k == nullptr || i < 0) { return false; }
                           const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
                           const std::string anim = !k->universal.empty() ? k->universal : k->schmerz;
                           const std::shared_ptr<const KampfQuelle> q = a.schussQuelle ? a.schussQuelle : a.kampfQuelle;
                           // das erste Denkbild des Plans nach dem Treffer (der Plan beginnt mit dem ersten Denkbild, in dem er feuert)
                           int denk = (static_cast<int>(k->ms) / kKampfDenkMs + 1) * kKampfDenkMs;
                           if (q && q->abZeit > denk) { denk = q->abZeit; }
                           const ActorState st = a.at(static_cast<double>(denk) - 0.5);
                           const double bis = st.torsoTimerBisMs;
                           std::string eingabe = "keine";
                           bool gut = false;
                           if (q) {
                               for (const KampfTaktEingabe& e : q->eingaben) {
                                   if (e.zeit != denk) { continue; }
                                   eingabe = e.torsoSkript + " Timer " + std::to_string(e.torsoSkriptTimer);
                                   gut = !anim.empty() && e.torsoSkript == anim && std::abs(static_cast<double>(e.torsoSkriptTimer) - (bis - denk)) < 1.0;
                               }
                           }
                           std::string schuesse;
                           int imSchmerz = 0;
                           if (a.kampf) {
                               for (const KampfPlan::Abschuss& ab : a.kampf->abschuesse) {
                                   schuesse += " " + std::to_string(static_cast<int>(ab.ms));
                                   if (ab.ms > k->ms + 1e-6 && ab.ms < bis - 1e-6) { ++imSchmerz; }
                               }
                           }
                           std::string plan;
                           if (a.kampf) {
                               for (const KampfStueck& p : a.kampf->torso) {
                                   if (p.abMs >= k->ms - 100.0 && p.abMs <= bis + 100.0) { plan += " " + std::to_string(static_cast<int>(p.abMs)) + ":" + p.anim; }
                               }
                           }
                           diag::detail("Knopftest: KAMPF 59 st_door2 Schmerz " + anim + " ab " + std::to_string(static_cast<int>(k->ms)) +
                                        ", Oberkoerper bis " + std::to_string(static_cast<int>(bis)) + "; Eingabe im Denkbild " + std::to_string(denk) +
                                        ": " + eingabe + "; Abschuesse:" + schuesse + " (im Schmerz " + std::to_string(imSchmerz) +
                                        "); Oberkoerper des Plans:" + plan);
                           return gut;
                       }));
    add(tu("KAMPF c1: Merken fuer Spulen", [z, m] {
        if (!z->daten) { return; }
        m->merk = g_app->kampfSchaeden;
    }));
    // KAMPF 63: Spulen und Springen - die Zeitleiste springt vor und zurueck und spielt; Schaden und Fluege bleiben dieselben
    for (const double ms : {9000.0, 2000.0, 4300.0, 0.0}) {
        add(tu("KAMPF c1: springen " + std::to_string(static_cast<int>(ms)), [z, ms] {
            if (!z->daten) { return; }
            g_app->playing = false;
            g_app->playMs = ms;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF c1: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
    }
    add(tu("KAMPF c1: spielen", [z] {
        if (!z->daten) { return; }
        g_app->playMs = 3800.0;
        g_app->playing = true;
    }));
    add(pause(1.5));
    add(tu("KAMPF c1: anhalten", [] { g_app->playing = false; }));
    add(pruefeMitDaten("KAMPF 63: Spulen und Springen - nach Spruengen und Abspielen dieselben Treffer, derselbe Schaden und dieselben "
                       "gezeichneten Fluege (eine Quelle: flugBei)",
                       fehlt, [m] {
                           const std::vector<KampfTreffer> jetzt = kampfTrefferSammeln();
                           std::size_t gleich = 0;
                           for (const App::KampfSchaden& k : m->merk) {
                               bool da = false;
                               for (const KampfTreffer& t : jetzt) {
                                   da = da || (t.schuetze == k.schuetze && t.abschuss == k.abschuss && t.geschoss == k.geschoss &&
                                               static_cast<double>(t.ms) == k.ms && t.ziel == k.ziel);
                               }
                               bool schaden = false;
                               for (const App::KampfSchaden& n : g_app->kampfSchaeden) {
                                   schaden = schaden || (n.schuetze == k.schuetze && n.ms == k.ms && n.ziel == k.ziel && n.take == k.take &&
                                                         n.nachher == k.nachher && n.schmerz == k.schmerz && n.universal == k.universal);
                               }
                               gleich += (da && schaden) ? 1U : 0U;
                           }
                           diag::detail("Knopftest: KAMPF 63 " + std::to_string(gleich) + " von " + std::to_string(m->merk.size()) +
                                        " Treffern gleich nach dem Springen (" + std::to_string(jetzt.size()) + " Treffer jetzt)");
                           return !m->merk.empty() && gleich == m->merk.size() && jetzt.size() == m->merk.size();
                       }));
    c1Fotos(s, z, "c1st", "st_door1", "st_door2");
    // KAMPF 60: der Tod - st_door2 in TEAM_PLAYER mit 1 Lebenspunkt (ein Zusatz am Anfang seines Blocks): der erste Treffer von st_door1
    // toetet ihn ("on opposite team"), danach kein Plan mehr (DeadThink: kein WeaponThink)
    add(tu("KAMPF c1: Fall Tod", [z, m] {
        if (!z->daten) { return; }
        const std::string neu = mitZusatz(m->original, "st_door2", "\tset ( \"SET_PLAYER_TEAM\", \"TEAM_PLAYER\" );\r\n\tset ( \"SET_HEALTH\", 1 );\r\n");
        if (neu.empty()) {
            z->daten = false;
            z->grund = "st_door2 nicht im Text";
            return;
        }
        textOeffnen(neu, "scripts/md_dd/cin2b_sith.txt");
    }));
    add(warteBis("KAMPF c1: Fall gebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.3));
    add(pruefeMitDaten("KAMPF 60: der Tod durch ein Kampf-Geschoss - st_door2 (TEAM_PLAYER, 1 Lebenspunkt) stirbt am Treffer von st_door1 "
                       "(G_Damage -> player_die: Leiche, deathscript), und ein Toter feuert nicht weiter (NPC_Think: DeadThink)",
                       fehlt, [] {
                           const App::KampfSchaden* k = schadenVon("st_door1", "st_door2");
                           const int i = figur("st_door2");
                           if (k == nullptr || i < 0) {
                               diag::detail("Knopftest: KAMPF 60 kein Schaden von st_door1 an st_door2");
                               return false;
                           }
                           const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
                           bool hurt = false;
                           for (const AblaufWelt::HurtTod& h : g_app->hurtTode) { hurt = hurt || (h.figur == a.name && h.ms == k->ms && !h.unsterblich); }
                           const int nach = planNach(a, a.getoetetMs + kKampfDenkMs);
                           diag::detail("Knopftest: KAMPF 60 " + schadenText(*k) + "; getoetet bei " + std::to_string(static_cast<int>(a.getoetetMs)) +
                                        " ms, im Ablauf " + (hurt ? "ja" : "nein") + ", Plan danach noch " + std::to_string(nach) + " Stuecke");
                           return k->teamFolge == static_cast<int>(KampfTeamFolge::Gegner) && k->tot && hurt && std::fabs(a.getoetetMs - k->ms) < 0.5 &&
                                  nach == 0;
                       }));
    // KAMPF 61: unter OpenJK - G_MissileImpacted ohne die Universal directional pain; st_door2 trifft st_door4 (dasselbe Team)
    add(tu("KAMPF c1: Regelwerk OpenJK", [z, m] {
        if (!z->daten) { return; }
        m->regelVorher = g_app->settings.regelwerk;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        textOeffnen(m->original, "scripts/md_dd/cin2b_sith.txt");
    }));
    add(warteBis("KAMPF c1: Szene unter OpenJK", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 61: unter OpenJK ebenso - zwei Sturmtruppler desselben Teams: Lebenspunkte bleiben, NPC_Pain, keine "
                       "Universal directional pain (nur Movie Duels)",
                       fehlt, [] {
                           if (regelwerkMovieDuels()) { return false; }
                           int n = 0;
                           bool gut = !g_app->kampfSchaeden.empty();
                           for (const App::KampfSchaden& k : g_app->kampfSchaeden) {
                               diag::detail("Knopftest: KAMPF 61 " + schadenText(k));
                               ++n;
                               gut = gut && k.universal.empty() && (k.teamFolge != static_cast<int>(KampfTeamFolge::Nichts) || k.vorher == k.nachher);
                           }
                           return gut && n > 0;
                       }));
    add(tu("KAMPF c1: Regelwerk zurueck", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = m->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF c1: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    // KAMPF 62: Gegner - der Klon cl2 (TEAM_PLAYER) trifft den Superkampfdroiden bd2 (TEAM_ENEMY): health -= take
    add(tu("KAMPF c1: md_egg", [z] {
        z->daten = true;
        z->grund.clear();
    }));
    stossSzene(s, z, "md_egg_jedi", "md_egg/cin3_jedi");
    add(pruefeMitDaten("KAMPF 62: Gegner - cl2 (Klon, TEAM_PLAYER) trifft bd2 (Superkampfdroide, TEAM_ENEMY) in md_egg/cin3_jedi: G_Damage "
                       "zieht take von den Lebenspunkten ab (\"on opposite team\"), mit dem Trefferort am Netz; der Droide ist nicht "
                       "zerlegbar (kein G_LocationDamage)",
                       fehlt, [] {
                           const App::KampfSchaden* k = schadenVon("cl2", "bd2");
                           for (const App::KampfSchaden& x : g_app->kampfSchaeden) { diag::detail("Knopftest: KAMPF 62 " + schadenText(x)); }
                           if (k == nullptr) { return false; }
                           const bool abgezogen = k->tot ? k->nachher == 0 : k->nachher == k->vorher - k->take;
                           return k->teamFolge == static_cast<int>(KampfTeamFolge::Gegner) && k->take > 0 && abgezogen && !k->knockbackNull;
                       }));
}
// KAMPF 64: die Zaehlung - je Movie-Duels-Szene (BHED_KAMPF_C1_LISTE=<Datei>, je Zeile "karte skript") die Treffer der Kampf-Geschosse
// (Schaden, Tod, Schmerz, G_Knockdown in der Hocke, Teil b3 offen) und je Figur mit einem Plan, die stirbt: was der Plan danach noch
// enthaelt (DeadThink: nichts mehr - auch die Schwertkaempfer der Stufen 1 und 2 und die Kraefte).
struct C1Zaehl {
    int szenen = 0;
    int fehlen = 0;
    int treffer = 0;
    int tote = 0;
    int schmerz = 0;
    int umwerfen = 0;
    int offen = 0;
    int planTote = 0;
    int planNachTod = 0;
    std::string text;
};
void c1ZaehlSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<C1Zaehl>();
    std::vector<std::pair<std::string, std::string>> liste = {{"md_dd_sith", "md_dd/cin2b_sith"}, {"md_egg_jedi", "md_egg/cin3_jedi"}};
    if (const char* d = std::getenv("BHED_KAMPF_C1_LISTE"); d != nullptr && *d != 0) {
        liste.clear();
        std::ifstream f(::bhed::utf8Pfad(d));
        std::string k;
        std::string sk;
        while (f >> k >> sk) { liste.emplace_back(k, sk); }
    }
    for (const auto& [karte, skript] : liste) {
        const std::string name = skript;
        add(tu("KAMPF c1: " + name, [z] {
            z->daten = true;
            z->grund.clear();
        }));
        stossSzene(s, z, karte, skript);
        add(tu("KAMPF c1: zaehlen " + name, [z, m, name] {
            if (!z->daten) {
                ++m->fehlen;
                m->text += " | " + name + ": fehlt (" + z->grund + ")";
                return;
            }
            ++m->szenen;
            std::string zeilen;
            for (const App::KampfSchaden& k : g_app->kampfSchaeden) {
                ++m->treffer;
                m->tote += k.tot ? 1 : 0;
                m->schmerz += (!k.schmerz.empty() || !k.universal.empty()) ? 1 : 0;
                m->umwerfen += k.umwerfen ? 1 : 0;
                m->offen += k.offen.empty() ? 0 : 1;
                zeilen += "; " + schadenText(k);
            }
            for (const Actor& a : g_app->scene.actors) {
                if (!a.kampf || a.getoetetMs < 0.0) { continue; }
                ++m->planTote;
                const int nach = planNach(a, a.getoetetMs + kKampfDenkMs);
                m->planNachTod += nach;
                zeilen += "; Plan " + a.name + " tot bei " + std::to_string(static_cast<int>(a.getoetetMs)) + ": danach " + std::to_string(nach);
            }
            m->text += " | " + name + ": " + std::to_string(g_app->kampfSchaeden.size()) + " Treffer" + zeilen;
        }));
    }
    add(pruefe("KAMPF 64: Zaehlung - Schaden der Kampf-Geschosse und Plaene nach dem Tod, je Movie-Duels-Szene", [m] {
        diag::detail("Knopftest: KAMPF 64 " + std::to_string(m->szenen) + " Szenen (" + std::to_string(m->fehlen) + " fehlen), " +
                     std::to_string(m->treffer) + " Treffer, " + std::to_string(m->tote) + " Tote, " + std::to_string(m->schmerz) + " mit Schmerz, " +
                     std::to_string(m->umwerfen) + " G_Knockdown in der Hocke, " + std::to_string(m->offen) + " Teil b3 offen; " +
                     std::to_string(m->planTote) + " Figuren mit Plan sterben, " + std::to_string(m->planNachTod) + " Stuecke nach dem Tod" + m->text);
        return m->szenen >= 1 && m->planNachTod == 0;
    }));
}
// --- KAMPF c2 (23.11.2026): Schwerttreffer am Koerper -----------------------------------------------------------------------------
// KAMPF 65: die Zaehlung - je Szene (BHED_KAMPF_C2_LISTE=<Datei>, je Zeile "karte skript"; BHED_KAMPF_C2_REGEL=oj unter OpenJK) die
// Serverbilder, in denen eine Klinge einen Koerper traf (WP_SaberDamageForTrace -> WP_SaberDamageEffects): wessen Klinge (Kaempfer mit Plan
// oder Skriptfigur, BHED_KAMPF_C2_ALLE=1), wen, und was das Ziel da ist (Gottmodus, undying, Lebenspunkte, contents), was der Angreifer
// da tut (Schlag mit WEAPON_FIRING, sonst).
struct C2Zaehl {
    int szenen = 0;
    int fehlen = 0;
    int szenenMitTreffer = 0;
    int bilder = 0;            // (Serverbild, Angreifer, Ziel)
    int bilderKaempfer = 0;
    int bilderSkript = 0;
    int kaempferGott = 0;      // Kaempfer -> Ziel im Gottmodus (kein Schaden, kein Schmerz)
    int kaempferOffen = 0;     // Kaempfer -> Ziel ohne Gottmodus
    int offenSchlag = 0;       // davon im Schlag mit WEAPON_FIRING (baseDamage nach Staerke)
    int offenUnsterblich = 0;  // davon undying
    int beruehrungen = 0;      // zusammenhaengende Folgen von Serverbildern je Angreifer und Ziel
    int ohneNetz = 0;
    // was G_Damage daraus machte (hurtTodeBerechnen, App::KampfSchaden mit schwert)
    int schaeden = 0;          // G_Damage-Auftraege der Klingen
    int mitTake = 0;           // Lebenspunkte abgezogen
    int schmerz = 0;           // NPC_Pain mit Animation
    int tote = 0;
    int keinSchaden = 0;       // DAMAGE_NO_DAMAGE (baseDamage <= 0.1: nur die Reaktion)
    std::map<std::string, int> unerwartet;   // was die Klingen melden und die Vorschau nicht nachbildet (WP_SaberWearAdd, WP_BreakSaber ...)
    std::string text;
};
std::string festStand(const std::string& name, double ms);   // KAMPF b2b1 (unten)
bool zurZeitWert(const std::vector<std::pair<double, bool>>& v, double t) {
    bool an = false;
    for (const auto& [ms, w] : v) {
        if (ms > t + 1e-6) { break; }
        an = w;
    }
    return an;
}
std::string unerwartetText(const std::map<std::string, int>& m) {
    std::string t;
    for (const auto& [name, n] : m) { t += " " + name + " " + std::to_string(n); }
    return t.empty() ? std::string(" nichts") : t;
}
void c2ZaehlSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<C2Zaehl>();
    std::vector<std::pair<std::string, std::string>> liste = {{"md_afif_sith", "md_afif/cutscene2_sith"}};
    if (const char* d = std::getenv("BHED_KAMPF_C2_LISTE"); d != nullptr && *d != 0) {
        liste.clear();
        std::ifstream f(::bhed::utf8Pfad(d));
        std::string k;
        std::string sk;
        while (f >> k >> sk) { liste.emplace_back(k, sk); }
    }
    const char* rv = std::getenv("BHED_KAMPF_C2_REGEL");
    const bool oj = rv != nullptr && std::strcmp(rv, "oj") == 0;
    auto regelVorher = std::make_shared<int>(0);
    add(tu("KAMPF c2: Regelwerk", [oj, regelVorher] {
        *regelVorher = g_app->settings.regelwerk;
        if (oj) {
            g_app->settings.regelwerk = kRegelwerkOpenJK;
            regelwerkAnwendenJetzt();
        }
    }));
    for (const auto& [karte, skript] : liste) {
        const std::string name = skript;
        add(tu("KAMPF c2: " + name, [z] {
            z->daten = true;
            z->grund.clear();
        }));
        stossSzene(s, z, karte, skript);
        add(tu("KAMPF c2: zaehlen " + name, [z, m, name] {
            if (!z->daten) {
                ++m->fehlen;
                m->text += " | " + name + ": fehlt (" + z->grund + ")";
                return;
            }
            ++m->szenen;
            const double ende = std::max(g_app->camTrack.durationMs, g_app->timeline.practicalEndMs) + 5000.0;
            saberRechneBis(ende);
            const std::vector<SaberKoerperTreffer> treffer = saberKoerperBis(ende);
            // je (Serverbild, Angreifer, Ziel) einmal
            std::map<std::tuple<long long, int, int>, const SaberKoerperTreffer*> bild;
            for (const SaberKoerperTreffer& t : treffer) {
                bild.emplace(std::make_tuple(static_cast<long long>(t.ms), t.figur, t.opfer), &t);
                m->ohneNetz += t.ohneNetz ? 1 : 0;
            }
            std::map<std::pair<int, int>, long long> zuletzt;
            std::string zeilen;
            int n = 0;
            for (const auto& [schluessel, t] : bild) {
                const auto [ms, wer, wen] = schluessel;
                if (wer < 0 || wen < 0 || static_cast<std::size_t>(wer) >= g_app->scene.actors.size() ||
                    static_cast<std::size_t>(wen) >= g_app->scene.actors.size()) {
                    continue;
                }
                const Actor& a = g_app->scene.actors[static_cast<std::size_t>(wer)];
                const Actor& b = g_app->scene.actors[static_cast<std::size_t>(wen)];
                ++n;
                const bool kaempfer = a.kampfQuelle != nullptr;
                (kaempfer ? m->bilderKaempfer : m->bilderSkript) += 1;
                const auto zl = zuletzt.find({wer, wen});
                if (zl == zuletzt.end() || ms - zl->second > kKampfDenkMs) { ++m->beruehrungen; }
                zuletzt[{wer, wen}] = ms;
                const double t0 = static_cast<double>(ms);
                const bool gott = zurZeitWert(b.gottmodus, t0);
                int gesundheit = b.gesundheitStart;
                for (const auto& [ab, wert] : b.gesundheitGesetzt) {
                    if (ab <= t0 + 1e-6) { gesundheit = wert; }
                }
                bool schlag = false;
                bool feuert = false;
                std::string anim;
                if (a.kampf) {
                    feuert = kampfFeuertBei(*a.kampf, t0);
                    if (const KampfStueck* st = kampfStueckBei(a.kampf->torso, t0)) {
                        schlag = st->schlag;
                        anim = st->anim;
                    }
                }
                if (anim.empty()) { anim = a.at(t0).torsoAnimation; }
                if (kaempfer) {
                    if (gott) {
                        ++m->kaempferGott;
                    } else {
                        ++m->kaempferOffen;
                        m->offenSchlag += (schlag && feuert) ? 1 : 0;
                        m->offenUnsterblich += zurZeitWert(b.unsterblich, t0) ? 1 : 0;
                    }
                }
                if (n <= 12) {
                    char z2[400];
                    std::snprintf(z2, sizeof(z2), "; %lld %s(%s%s%s %s) -> %s(%s, %d LP%s, %s, %zu Koll.)", ms, a.name.c_str(),
                                  kaempfer ? "Plan" : "Skript", feuert ? " feuert" : "", schlag ? " Schlag" : "", anim.c_str(), b.name.c_str(),
                                  gott ? "Gott" : "verwundbar", gesundheit, zurZeitWert(b.unsterblich, t0) ? ", undying" : "",
                                  festStand(b.name, t0).c_str(), t->kollisionen.size());
                    zeilen += z2;
                }
            }
            m->bilder += n;
            m->szenenMitTreffer += n > 0 ? 1 : 0;
            std::string schaden;
            int sn = 0;
            for (const App::KampfSchaden& k : g_app->kampfSchaeden) {
                if (!k.schwert) { continue; }
                ++m->schaeden;
                m->mitTake += k.take > 0 && k.nachher < k.vorher ? 1 : 0;
                m->schmerz += k.schmerz.empty() ? 0 : 1;
                m->tote += k.tot ? 1 : 0;
                m->keinSchaden += (k.dflags & 0x00000200) != 0 ? 1 : 0;
                if (++sn <= 8) { schaden += "; " + schadenText(k); }
            }
            for (const KampfKlingeTreffer& kt : saberSchwertTrefferBis(ende)) {
                for (const std::string& u : kt.aus.unerwartet) { ++m->unerwartet[u]; }
            }
            if (sn > 0) { schaden = "; G_Damage " + std::to_string(sn) + schaden; }
            if (n > 0) { m->text += " | " + name + ": " + std::to_string(n) + " Bilder" + zeilen + schaden; }
        }));
    }
    add(tu("KAMPF c2: Regelwerk zurueck", [regelVorher] {
        if (g_app->settings.regelwerk != *regelVorher) {
            g_app->settings.regelwerk = *regelVorher;
            regelwerkAnwendenJetzt();
        }
    }));
    add(pruefe(std::string("KAMPF 65: Zaehlung - Klingen am Koerper (WP_SaberDamageEffects), je Szene, ") + (oj ? "OpenJK" : "Movie Duels"), [m] {
        diag::detail("Knopftest: KAMPF 65 " + std::to_string(m->szenen) + " Szenen (" + std::to_string(m->fehlen) + " fehlen), " +
                     std::to_string(m->szenenMitTreffer) + " mit Treffern, " + std::to_string(m->bilder) + " Serverbilder (" +
                     std::to_string(m->bilderKaempfer) + " Kaempfer, " + std::to_string(m->bilderSkript) + " Skript), " +
                     std::to_string(m->beruehrungen) + " Beruehrungen; Kaempfer an Gottmodus " + std::to_string(m->kaempferGott) +
                     ", an Verwundbare " + std::to_string(m->kaempferOffen) + " (davon im Schlag " + std::to_string(m->offenSchlag) +
                     ", undying " + std::to_string(m->offenUnsterblich) + "), ohne Netz " + std::to_string(m->ohneNetz) + "; G_Damage " +
                     std::to_string(m->schaeden) + " (Lebenspunkte ab " + std::to_string(m->mitTake) + ", DAMAGE_NO_DAMAGE " +
                     std::to_string(m->keinSchaden) + "), Schmerz " + std::to_string(m->schmerz) + ", Tote " + std::to_string(m->tote) +
                     "; unerwartet:" + unerwartetText(m->unerwartet) + m->text);
        return m->szenen >= 1;
    }));
}
// --- KAMPF c2: die Punkte 66 bis 72 ------------------------------------------------------------------------------------------------
// md_dotf/cin3_jedi (Movie Duels): obi4 und qui4 gegen mau4, alle verwundbar - der erste Schwerttreffer, der Lebenspunkte nimmt, sein
// Effekt, sein Klang, der Schmerz, ein Weg (Spulen und Abspielen), der Tod; md_afif/cutscene2_sith: die Klinge an einer Figur im
// Gottmodus; unter OpenJK dieselbe Szene. Rot: BHED_KAMPF_C2=0 (Stufe 2 Teil A: die Klingen gehen durch die Koerper).
struct C2Stand {
    std::string original;
    std::vector<App::KampfSchaden> merk;
    std::map<std::string, std::string> plaene;   // je Kaempfer die Stuecke seines Plans (Actor::kampf) nach dem Aufbau
    std::string angreifer;
    std::string opfer;
    double ms = -1.0;
    int regelVorher = 0;
};
// Wie mitZusatz, aber am Anfang des Blocks "affect ( \"name\", ... )" der Figur (sonst nach der ersten Nennung)
std::string mitZusatzImBlock(const std::string& text, const std::string& figurName, const std::string& zusatz) {
    const std::size_t a = text.find("affect ( \"" + figurName + "\"");
    if (a == std::string::npos) { return mitZusatz(text, figurName, zusatz); }
    const std::size_t k = text.find('{', a);
    if (k == std::string::npos) { return {}; }
    const std::size_t z = text.find('\n', k);
    if (z == std::string::npos) { return {}; }
    return text.substr(0, z + 1) + zusatz + text.substr(z + 1);
}
double c2Ende() { return std::max(g_app->camTrack.durationMs, g_app->timeline.practicalEndMs) + 5000.0; }
// Der erste Schwerttreffer an einer Figur (mitLebenspunkten: einer, der Lebenspunkte nimmt)
const App::KampfSchaden* ersterSchwertSchaden(bool mitLebenspunkten) {
    for (const App::KampfSchaden& k : g_app->kampfSchaeden) {
        if (k.schwert && k.ziel >= kSchussFigur && (!mitLebenspunkten || (k.take > 0 && k.nachher < k.vorher))) { return &k; }
    }
    return nullptr;
}
std::string c2FigurName(std::size_t i) {
    std::string n = i < g_app->scene.actors.size() ? g_app->scene.actors[i].name : std::string();
    for (char& c : n) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }   // wie figur()
    return n;
}
std::string c2ZielName(int ziel) { return ziel >= kSchussFigur ? c2FigurName(static_cast<std::size_t>(ziel - kSchussFigur)) : std::string(); }
// Die Klinge im Speicher der Schwerter, deren G_Damage k ist (dasselbe Serverbild, derselbe Angreifer, dasselbe Schwert, dieselbe Klinge,
// dasselbe Opfer)
const KampfKlingeTreffer* klingeVon(const std::vector<KampfKlingeTreffer>& v, const App::KampfSchaden& k) {
    for (const KampfKlingeTreffer& kt : v) {
        if (std::fabs(kt.ms - k.ms) > 1e-6 || kt.figur != static_cast<int>(k.schuetze) || kt.schwert != static_cast<int>(k.abschuss) ||
            kt.klinge != k.klinge) {
            continue;
        }
        for (const KampfSchwertSchaden& s : kt.aus.schaden) {
            if (kSchussFigur + s.opfer == k.ziel) { return &kt; }
        }
    }
    return nullptr;
}
const KampfKlingeTreffer* klingeVon(std::vector<KampfKlingeTreffer>&& v, const App::KampfSchaden& k) = delete;   // der Zeiger zeigt in v
std::map<std::string, std::string> kaempferPlaene() {
    std::map<std::string, std::string> m;
    for (const Actor& a : g_app->scene.actors) {
        if (!a.kampf) { continue; }
        std::string t;
        for (const KampfStueck& p : a.kampf->torso) { t += std::to_string(static_cast<long>(p.abMs * 100.0)) + ":" + p.anim + " "; }
        t += "| ";
        for (const KampfStueck& p : a.kampf->beine) { t += std::to_string(static_cast<long>(p.abMs * 100.0)) + ":" + p.anim + " "; }
        m[a.name] = t;
    }
    return m;
}
bool gleicherSchwertSchaden(const App::KampfSchaden& a, const App::KampfSchaden& b) {
    return a.schwert && b.schwert && a.schuetze == b.schuetze && a.ms == b.ms && a.ziel == b.ziel && a.abschuss == b.abschuss && a.klinge == b.klinge &&
           a.schaden == b.schaden && a.take == b.take && a.vorher == b.vorher && a.nachher == b.nachher && a.dflags == b.dflags &&
           a.trefferOrt == b.trefferOrt && a.schmerz == b.schmerz && a.tot == b.tot;
}
std::string schwertText(const App::KampfSchaden& k) {
    return schadenText(k) + ", Schwert " + std::to_string(k.abschuss) + " Klinge " + std::to_string(k.klinge) + ", dflags " + std::to_string(k.dflags);
}
// Fotos fuer den Nutzer: eine freie Kamera seitlich am Opfer des ersten Schwerttreffers mit Lebenspunkten, ab 150 ms davor alle 40 ms.
// Rot (BHED_KAMPF_C2=0) gibt es keinen Treffer - dann Zeit und Figuren aus BHED_KAMPF_C2_FOTO=<ms>:<angreifer>:<opfer> (aus dem gruenen Lauf).
void c2Fotos(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const std::shared_ptr<C2Stand>& m, const char* praefix,
             float seite = 1.0F) {   // seite -1: die Kamera auf der anderen Seite (eine Wand)
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto w = std::make_shared<FotoWahl>();
    add(tu("KAMPF c2: Ort der Fotos", [z, w, m, seite] {
        *w = FotoWahl{};
        if (!z->daten) { return; }
        double ms = m->ms;
        std::string wer = m->angreifer;
        std::string wen = m->opfer;
        if (const char* v = std::getenv("BHED_KAMPF_C2_FOTO"); v != nullptr && *v != 0) {
            const std::string t = v;
            const std::size_t a = t.find(':');
            const std::size_t b = a == std::string::npos ? std::string::npos : t.find(':', a + 1);
            if (b != std::string::npos) {
                ms = std::atof(t.substr(0, a).c_str());
                wer = t.substr(a + 1, b - a - 1);
                wen = t.substr(b + 1);
            }
        }
        const int ai = figur(wer.c_str());
        const int bi = figur(wen.c_str());
        if (ms < 0.0 || ai < 0 || bi < 0) { return; }
        const ActorState sa = g_app->scene.actors[static_cast<std::size_t>(ai)].at(ms);
        const ActorState sb = g_app->scene.actors[static_cast<std::size_t>(bi)].at(ms);
        float d[3] = {sb.pos[0] - sa.pos[0], sb.pos[1] - sa.pos[1], 0.0F};
        const float l = std::max(std::sqrt(d[0] * d[0] + d[1] * d[1]), 1.0F);
        d[0] /= l;
        d[1] /= l;
        const float quer[3] = {-d[1] * seite, d[0] * seite, 0.0F};
        w->ab = ms;
        for (int q = 0; q < 3; ++q) {
            w->ziel[q] = (sa.pos[q] + sb.pos[q]) * 0.5F;
            w->kamera[q] = w->ziel[q] + quer[q] * 120.0F;
            // seite 0: laengs hinter dem Angreifer, etwas zur Seite (zwischen zwei Waenden)
            if (seite == 0.0F) { w->kamera[q] = sa.pos[q] - d[q] * 95.0F + d[(q + 1) % 2] * (q == 0 ? -28.0F : 28.0F) * (q < 2 ? 1.0F : 0.0F); }
        }
        w->ziel[2] += 20.0F;
        w->kamera[2] += seite == 0.0F ? 50.0F : 30.0F;
        w->text = wer + " -> " + wen + " bei " + std::to_string(static_cast<long>(ms));
        w->da = true;
        diag::detail("Knopftest: KAMPF c2 Fotos: " + w->text + " ms");
    }));
    for (int i = 0; i < 30; ++i) {
        add(tu("KAMPF c2: Zeit fuer Foto " + std::to_string(i), [z, w, i] {
            if (!z->daten || !w->da) { return; }
            for (int q = 0; q < 3; ++q) { g_app->cam.pos[q] = w->kamera[q]; }
            const float waag = std::hypot(w->ziel[0] - w->kamera[0], w->ziel[1] - w->kamera[1]);
            g_app->cam.angles[0] = std::atan2(w->kamera[2] - w->ziel[2], waag) * 180.0F / 3.14159265F;
            g_app->cam.angles[1] = std::atan2(w->ziel[1] - w->kamera[1], w->ziel[0] - w->kamera[0]) * 180.0F / 3.14159265F;
            g_app->cam.angles[2] = 0.0F;
            g_app->throughCamera = false;
            g_app->cameraSelected = false;
            g_app->showEntities = false;
            g_app->playing = false;
            g_app->playMs = std::max(0.0, w->ab - 150.0) + i * 40.0;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF c2: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char fotoName[32];
        std::snprintf(fotoName, sizeof(fotoName), "%s_%02d", praefix, i);
        add(foto(fotoName));
    }
    add(tu("KAMPF c2: Kamera der Szene", [] {
        g_app->throughCamera = true;
        g_app->showEntities = true;
    }));
}
// Eine Szene fuer die Punkte der Schwerttreffer: nr ist der erste Punkt (Treffer, Effekt und Klang, Schmerz, ein Weg, Tod).
struct C2Szene {
    std::string name;       // in den Texten der Punkte
    std::string karte;
    std::string skript;     // scripts/<skript>.txt
    const char* text = nullptr;   // eine eigene Szene (sonst das Skript aus den Spieldaten)
    int nr = 66;
    std::string praefix;    // der Fotos
    bool openjk = false;    // das Regelwerk OpenJK fuer diese Szene (sonst wie eingestellt)
    float fotoSeite = 1.0F;  // c2Fotos
};
std::string c2Nr(int nr) { return "KAMPF " + std::to_string(nr); }
// Die ersten fuenf Punkte einer Szene; m behaelt Text, Opfer und Treffer fuer die folgenden Punkte.
void c2Punkte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, const std::shared_ptr<C2Stand>& m, const C2Szene& c) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    const std::string name = c.name;
    const int nr = c.nr;
    add(tu("KAMPF c2: Daten " + name, [z, m, c] {
        z->daten = true;
        z->grund.clear();
        g_app->uiScale = z->fotoSkala;
        m->regelVorher = g_app->settings.regelwerk;
        if (c.openjk && g_app->settings.regelwerk != kRegelwerkOpenJK) {
            g_app->settings.regelwerk = kRegelwerkOpenJK;
            regelwerkAnwendenJetzt();
        }
    }));
    stossSzene(s, z, c.karte, c.skript, c.text);
    add(tu("KAMPF c2: Text der Szene " + name, [z, m, name] {
        if (!z->daten) { return; }
        m->original = skriptText();
        for (const App::KampfSchaden& k : g_app->kampfSchaeden) {
            if (k.schwert) { diag::detail("Knopftest: KAMPF c2 " + name + " " + schwertText(k)); }
        }
    }));
    // Punkt nr: WP_SaberDamageTrace (wp_saber.cpp:4499 OJ, :8312 MD) -> WP_SaberDamageForTrace -> WP_SaberDamageEffects/Add ->
    // WP_SaberApplyDamage (JKA, MD) -> G_Damage( victim, ent, ent, dmgDir, dmgSpot, damage, dflags, MOD_SABER, hitDismemberLoc )
    add(pruefeMitDaten(c2Nr(nr) + ": die Klinge trifft den Koerper - der erste Schwerttreffer in " + name + ", der Lebenspunkte nimmt: "
                       "WP_SaberDamageTrace -> WP_SaberApplyDamage -> G_Damage(MOD_SABER) im Fixpunkt von hurtTodeBerechnen, aus derselben Klinge "
                       "im Speicher der Schwerter, die die Ansicht zeichnet (eine Quelle); Lebenspunkte -= take, dflags mit DAMAGE_NO_HIT_LOC "
                       "(Movie Duels, g_saberRealisticCombat 1: DAMAGE_DISMEMBER)",
                       fehlt, [m, nr] {
                           const std::string p = c2Nr(nr);
                           const App::KampfSchaden* k = ersterSchwertSchaden(true);
                           if (k == nullptr) {
                               diag::detail("Knopftest: " + p + " kein Schwerttreffer mit Lebenspunkten (" + std::to_string(g_app->kampfSchaeden.size()) +
                                            " Eintraege)");
                               return false;
                           }
                           const double ende = c2Ende();
                           const std::vector<KampfKlingeTreffer> klingen = saberSchwertTrefferBis(ende);
                           const KampfKlingeTreffer* kt = klingeVon(klingen, *k);
                           bool spur = false;
                           for (const SaberKoerperTreffer& t : saberKoerperBis(ende)) {
                               spur = spur || (std::fabs(t.ms - k->ms) < 1e-6 && t.figur == static_cast<int>(k->schuetze) && kSchussFigur + t.opfer == k->ziel &&
                                               t.schwert == static_cast<int>(k->abschuss) && t.klinge == k->klinge);
                           }
                           const bool md = regelwerkMovieDuels();
                           const bool flaggen = (k->dflags & 0x00000010) != 0 && (!md || (k->dflags & 0x00000400) != 0);
                           const bool abgezogen = k->tot ? k->nachher <= 0 : k->nachher == k->vorher - k->take;
                           m->angreifer = c2FigurName(k->schuetze);
                           m->opfer = c2ZielName(k->ziel);
                           m->ms = k->ms;
                           diag::detail("Knopftest: " + p + " " + schwertText(*k) + "; Klinge im Speicher " + (kt != nullptr ? "dieselbe" : "FEHLT") +
                                        ", Spur am Koerper " + (spur ? "ja" : "nein") + (md ? " (Movie Duels)" : " (OpenJK)"));
                           return kt != nullptr && spur && flaggen && abgezogen && k->teamFolge == static_cast<int>(KampfTeamFolge::Gegner);
                       }));
    // Punkt nr + 1: WP_SaberDamageEffects: G_PlayEffect( hitPersonEffect bzw. "blood_sparks", mCollisionPosition, mCollisionNormal ) und
    // WP_SaberHitSound: G_Sound( ent, hitSound bzw. saberhit ) - EV_PLAY_EFFECT / EV_GENERAL_SOUND ueber den Snapshot
    add(pruefeMitDaten(c2Nr(nr + 1) + ": der Treffer zeigt den Effekt und spielt den Klang des Spiels - WP_SaberDamageEffects (G_PlayEffect am Ort "
                       "der G2-Kollision) und WP_SaberHitSound, aus derselben Klinge: saberEffekteBei zeigt den Effekt ab dem Serverbild, wenn seine "
                       "Datei etwas enthaelt (wie im Spiel)",
                       fehlt, [nr] {
                           const std::string p = c2Nr(nr + 1);
                           const App::KampfSchaden* k = ersterSchwertSchaden(true);
                           if (k == nullptr) { return false; }
                           const std::vector<KampfKlingeTreffer> klingen = saberSchwertTrefferBis(c2Ende());
                           const KampfKlingeTreffer* kt = klingeVon(klingen, *k);
                           if (kt == nullptr || kt->aus.effekte.empty() || kt->aus.klaenge.empty()) {
                               diag::detail("Knopftest: " + p + " " + std::string(kt == nullptr ? "keine Klinge" : "Klinge mit " +
                                            std::to_string(kt->aus.effekte.size()) + " Effekten, " + std::to_string(kt->aus.klaenge.size()) +
                                            " Klaengen, " + std::to_string(kt->aus.marken) + " Wunden, unerwartet" +
                                            unerwartetText([&kt] { std::map<std::string, int> u; for (const std::string& x : kt->aus.unerwartet) { ++u[x]; } return u; }())));
                               return false;
                           }
                           const KampfSchwertEffekt& e = kt->aus.effekte.front();
                           const std::vector<EffectInstance> fx = saberEffekteBei(k->ms + 2.0 * kSaberClientTaktMs);
                           bool gezeigt = false;
                           for (const EffectInstance& f : fx) {
                               gezeigt = gezeigt || (std::fabs(f.startMs - kt->ms) < 1e-6 && std::fabs(f.origin[0] - e.ort[0]) < 0.01F &&
                                                     std::fabs(f.origin[1] - e.ort[1]) < 0.01F && std::fabs(f.origin[2] - e.ort[2]) < 0.01F);
                           }
                           const std::string& klang = kt->aus.klaenge.front();
                           const bool datei = effectByName(e.datei) != nullptr;
                           char o[120];
                           std::snprintf(o, sizeof(o), "%.1f %.1f %.1f", static_cast<double>(e.ort[0]), static_cast<double>(e.ort[1]),
                                         static_cast<double>(e.ort[2]));
                           diag::detail("Knopftest: " + p + " Effekt " + e.datei + " (" + std::to_string(kt->aus.effekte.size()) + ") bei " + o +
                                        ", gezeigt " + (gezeigt ? "ja" : "nein") + " (Effektdatei " + (datei ? "mit Inhalt" : "leer oder fehlt") +
                                        "), Klang " + klang + " (" + std::to_string(kt->aus.klaenge.size()) + ")");
                           // eine leere Effektdatei (Movie Duels Update 9: effects/sparks/blood_sparks.efx hat 0 Bytes) zeigt auch im Spiel nichts
                           return gezeigt == datei && klang.rfind("sound/", 0) == 0;
                       }));
    // Punkt nr + 2: G_Damage -> GEntity_PainFunc (NPC_Pain, NPC_Jedi_Pain): die Schmerzanimation ab dem Treffer (+ kKampfNachTrefferMs)
    add(pruefeMitDaten(c2Nr(nr + 2) + ": der Schmerz - G_Damage ruft GEntity_PainFunc (NPC_Pain): der Getroffene spielt die Schmerzanimation ab "
                       "dem Treffer, als Schritt der Figur in der Szene",
                       fehlt, [nr] {
                           const std::string p = c2Nr(nr + 2);
                           const App::KampfSchaden* k = nullptr;
                           for (const App::KampfSchaden& x : g_app->kampfSchaeden) {
                               if (x.schwert && !x.schmerz.empty() && k == nullptr) { k = &x; }
                           }
                           if (k == nullptr) {
                               diag::detail("Knopftest: " + p + " kein Schwerttreffer mit Schmerz");
                               return false;
                           }
                           const bool inSzene = schmerzInSzene(*k, k->schmerz);
                           diag::detail("Knopftest: " + p + " " + schwertText(*k) + "; Schmerz in der Szene " + (inSzene ? "ja" : "nein"));
                           return inSzene;
                       }));
    add(tu("KAMPF c2: Merken fuer Spulen", [z, m] {
        if (!z->daten) { return; }
        m->merk.clear();
        for (const App::KampfSchaden& k : g_app->kampfSchaeden) {
            if (k.schwert) { m->merk.push_back(k); }
        }
        m->plaene = kaempferPlaene();
    }));
    // Punkt nr + 3: ein Weg - die Kontakte (Stufe 2) und die Treffer stehen nach dem Aufbau fest; Springen, Spulen und Abspielen aendern nichts
    for (const double ms : {9000.0, 2000.0, 2600.0, 0.0}) {
        add(tu("KAMPF c2: springen " + std::to_string(static_cast<int>(ms)), [z, ms] {
            if (!z->daten) { return; }
            g_app->playing = false;
            g_app->playMs = ms;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF c2: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
    }
    add(tu("KAMPF c2: spielen", [z] {
        if (!z->daten) { return; }
        g_app->playMs = 1800.0;
        g_app->playing = true;
    }));
    add(pause(1.5));
    add(tu("KAMPF c2: anhalten", [] { g_app->playing = false; }));
    add(warteBis("KAMPF c2: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
    add(pruefeMitDaten(c2Nr(nr + 3) + ": ein Weg - nach Spruengen, Spulen und Abspielen dieselben Schwerttreffer mit demselben Schaden und "
                       "dieselben Plaene der Kaempfer: Kontakte und Treffer stehen nach dem Aufbau fest (hurtTodeBerechnen rechnet den Speicher der "
                       "Schwerter bis zum Ende), das Abspielen veroeffentlicht keinen neuen Plan",
                       fehlt, [m, nr] {
                           std::size_t gleich = 0;
                           std::size_t jetzt = 0;
                           for (const App::KampfSchaden& n : g_app->kampfSchaeden) { jetzt += n.schwert ? 1U : 0U; }
                           for (const App::KampfSchaden& k : m->merk) {
                               bool da = false;
                               for (const App::KampfSchaden& n : g_app->kampfSchaeden) { da = da || gleicherSchwertSchaden(k, n); }
                               gleich += da ? 1U : 0U;
                           }
                           const std::map<std::string, std::string> plaene = kaempferPlaene();
                           std::string anders;
                           for (const auto& [figurName, plan] : m->plaene) {
                               const auto it = plaene.find(figurName);
                               if (it == plaene.end() || it->second != plan) { anders += " " + figurName; }
                           }
                           diag::detail("Knopftest: " + c2Nr(nr + 3) + " " + std::to_string(gleich) + " von " + std::to_string(m->merk.size()) +
                                        " Schwerttreffern gleich (" + std::to_string(jetzt) + " jetzt), " + std::to_string(m->plaene.size()) +
                                        " Plaene, anders:" + (anders.empty() ? std::string(" keiner") : anders));
                           return !m->merk.empty() && gleich == m->merk.size() && jetzt == m->merk.size() && anders.empty() && !m->plaene.empty();
                       }));
    c2Fotos(s, z, m, c.praefix.c_str(), c.fotoSeite);
    // Punkt nr + 4: der Tod - das Opfer des ersten Schwerttreffers mit Lebenspunkten bekommt SET_HEALTH 1 (ein Zusatz am Anfang seines Blocks)
    const std::string pfad = "scripts/" + c.skript + ".txt";
    add(tu("KAMPF c2: Fall Tod", [z, m, pfad] {
        // ohne Schwerttreffer (Rot) bleibt die Szene - der Punkt ist dann rot, nicht uebersprungen
        if (!z->daten || m->opfer.empty()) { return; }
        const std::string neu = mitZusatzImBlock(m->original, m->opfer, "\tset ( \"SET_HEALTH\", 1 );\r\n");
        if (neu.empty()) {
            z->daten = false;
            z->grund = m->opfer + " nicht im Text";
            return;
        }
        textOeffnen(neu, pfad);
    }));
    add(warteBis("KAMPF c2: Fall gebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.3));
    add(pruefeMitDaten(c2Nr(nr + 4) + ": der Tod an der Klinge - mit SET_HEALTH 1 stirbt das Opfer am ersten Schwerttreffer, der es erreicht: "
                       "G_Damage -> player_die (Leiche, deathscript) im Serverbild des Treffers (+0,01 ms), die Todesanimation nach dem Trefferort "
                       "(G_PickDeathAnim: hitDismemberLoc, bei HL_NONE aus dem Punkt), danach kein Stueck seines Plans mehr (DeadThink)",
                       fehlt, [m, nr] {
                           const std::string p = c2Nr(nr + 4);
                           const int i = figur(m->opfer.c_str());
                           if (i < 0) { return false; }
                           const App::KampfSchaden* k = nullptr;
                           for (const App::KampfSchaden& x : g_app->kampfSchaeden) {
                               if (x.schwert && x.tot && x.ziel == kSchussFigur + i && k == nullptr) { k = &x; }
                           }
                           if (k == nullptr) {
                               for (const App::KampfSchaden& x : g_app->kampfSchaeden) {
                                   if (x.schwert) { diag::detail("Knopftest: " + p + " " + schwertText(x)); }
                               }
                               diag::detail("Knopftest: " + p + " " + m->opfer + " stirbt an keiner Klinge");
                               return false;
                           }
                           const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
                           bool hurt = false;
                           for (const AblaufWelt::HurtTod& h : g_app->hurtTode) { hurt = hurt || (h.figur == a.name && h.ms == k->ms && !h.unsterblich); }
                           const int nach = planNach(a, a.getoetetMs + kKampfDenkMs);
                           const std::string anim = a.at(a.getoetetMs + 50.0).animation;
                           diag::detail("Knopftest: " + p + " " + schwertText(*k) + "; getoetet bei " + std::to_string(a.getoetetMs) + " ms, im Ablauf " +
                                        (hurt ? "ja" : "nein") + ", Todesanimation " + anim + ", Plan danach noch " + std::to_string(nach) + " Stuecke");
                           return hurt && std::fabs(a.getoetetMs - k->ms - kKampfNachTrefferMs) < 1e-3 && anim.find("DEATH") != std::string::npos &&
                                  nach == 0;
                       }));
}
// Im Gottmodus (SET_INVINCIBLE true: FL_GODMODE) - G_Damage endet vor dem Schaden (g_combat.cpp:6064-6075 OJ, :9586-9597 MD), die Effekte
// und der Klang kommen vorher aus WP_SaberDamageEffects / WP_SaberHitSound.
bool c2Gottmodus(int nr, const std::string& wo) {
    const std::vector<KampfKlingeTreffer> klingen = saberSchwertTrefferBis(c2Ende());
    int n = 0;
    int gott = 0;
    bool gut = true;
    for (const App::KampfSchaden& k : g_app->kampfSchaeden) {
        if (!k.schwert || k.ziel < kSchussFigur) { continue; }
        ++n;
        const Actor& b = g_app->scene.actors[static_cast<std::size_t>(k.ziel - kSchussFigur)];
        if (!zurZeitWert(b.gottmodus, k.ms)) { continue; }
        ++gott;
        const KampfKlingeTreffer* kt = klingeVon(klingen, k);
        const bool effekt = kt != nullptr && !kt->aus.effekte.empty();
        if (gott <= 6) { diag::detail("Knopftest: " + c2Nr(nr) + " " + schwertText(k) + ", Effekt " + (effekt ? "ja" : "nein")); }
        gut = gut && k.take == 0 && k.nachher == k.vorher && k.schmerz.empty() && effekt;
    }
    diag::detail("Knopftest: " + c2Nr(nr) + " " + std::to_string(gott) + " von " + std::to_string(n) + " Schwerttreffern im Gottmodus (" + wo + ")");
    return gut && gott > 0;
}
void c2Schritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<C2Stand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    C2Szene c;
    c.name = "md_dotf/cin3_jedi";
    c.karte = "md_dotf_jedi";
    c.skript = "md_dotf/cin3_jedi";
    c.nr = 66;
    c.praefix = "c2dotf";
    c2Punkte(s, z, m, c);
    // KAMPF 71: unter OpenJK - dieselbe Szene, WP_SaberApplyDamage von OpenJK (g_saberRealisticCombat 0: DAMAGE_DISMEMBER nur mit
    // hitDismember, kein G_LocationDamage)
    add(tu("KAMPF c2: Regelwerk OpenJK", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        textOeffnen(m->original, "scripts/md_dotf/cin3_jedi.txt");
    }));
    add(warteBis("KAMPF c2: Szene unter OpenJK", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 71: unter OpenJK ebenso - die Klingen der Kaempfer treffen die Koerper und richten den Schaden von OpenJK an "
                       "(WP_SaberApplyDamage, G_Damage MOD_SABER mit DAMAGE_NO_HIT_LOC, aus derselben Klinge im Speicher)",
                       fehlt, [] {
                           if (regelwerkMovieDuels()) { return false; }
                           const std::vector<KampfKlingeTreffer> klingen = saberSchwertTrefferBis(c2Ende());
                           int n = 0;
                           bool gut = true;
                           for (const App::KampfSchaden& k : g_app->kampfSchaeden) {
                               if (!k.schwert) { continue; }
                               if (++n <= 8) { diag::detail("Knopftest: KAMPF 71 " + schwertText(k)); }
                               gut = gut && klingeVon(klingen, k) != nullptr && (k.dflags & 0x00000010) != 0;
                           }
                           diag::detail("Knopftest: KAMPF 71 " + std::to_string(n) + " Schwerttreffer unter OpenJK");
                           return gut && n > 0;
                       }));
    add(tu("KAMPF c2: Regelwerk zurueck", [z, m] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = m->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF c2: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    // KAMPF 72: im Gottmodus in md_afif/cutscene2_sith (ani2 und obi2 haben SET_INVINCIBLE true)
    add(tu("KAMPF c2: md_afif", [z] {
        z->daten = true;
        z->grund.clear();
    }));
    stossSzene(s, z, "md_afif_sith", "md_afif/cutscene2_sith");
    add(pruefeMitDaten("KAMPF 72: im Gottmodus - die Klinge trifft ani2 bzw. obi2 (SET_INVINCIBLE: FL_GODMODE) in md_afif/cutscene2_sith: G_Damage "
                       "endet vor dem Schaden (take 0, Lebenspunkte bleiben, kein Schmerz), der Effekt am Koerper kommt trotzdem",
                       fehlt, [] { return c2Gottmodus(72, "md_afif/cutscene2_sith"); }));
}
// --- KAMPF c2 auf den Daten von Jedi Academy (27.11.2026) ----------------------------------------------------------------------------
// In keiner Zwischensequenz von Jedi Academy kaempft eine Figur mit dem Schwert im Kinomodus (die 12 Skripte mit SET_FIRE_WEAPON sind
// Schuetzen oder ohne BS_CINEMATIC - KAMPF 65 ueber sie: 0 Kaempfer). Darum eine eigene kleine Szene, wie sie ein Nutzer baut: in
// t1_inter (Zwischenspiel der Akademie) stellt sich Rosh (Rosh_Penin, TEAM_ENEMY) Kyle gegenueber, beide greifen im Kinomodus an
// (SET_FIRE_WEAPON). Jaden (NPC_Player an der Stelle hinter Rosh) wird entfernt. Unter OpenJK.
const char* const kC2JkaSzene = R"ICARUS(//Generated by BehavEd
remove ( "jaden" );
affect ( "rosh", FLUSH )
{
	set ( "SET_ORIGIN", < -64.000 -216.000 88.000 > );
	set ( "SET_ANGLES", < 0.000 90.000 0.000 > );
	set ( "SET_BEHAVIOR_STATE", "BS_CINEMATIC" );
	set ( "SET_PLAYER_TEAM", "TEAM_ENEMY" );
	set ( "SET_SOLID", "true" );
	set ( "SET_NO_ACROBATICS", "true" );
	set ( "SET_NO_FORCE", "true" );
	set ( "SET_WEAPON", "WP_SABER" );
	set ( "SET_SABERACTIVE", "true" );
	set ( "SET_WATCHTARGET", "kyle" );
	set ( "SET_FIRE_WEAPON", "true" );
}
affect ( "kyle", FLUSH )
{
	set ( "SET_BEHAVIOR_STATE", "BS_CINEMATIC" );
	set ( "SET_SOLID", "true" );
	set ( "SET_NO_ACROBATICS", "true" );
	set ( "SET_NO_FORCE", "true" );
	set ( "SET_WEAPON", "WP_SABER" );
	set ( "SET_SABERACTIVE", "true" );
	set ( "SET_WATCHTARGET", "rosh" );
	set ( "SET_FIRE_WEAPON", "true" );
	wait ( 10000.000 );
}
)ICARUS";
void c2JkaSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<C2Stand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    C2Szene c;
    c.name = "t1_inter (eigene Szene Kyle gegen Rosh)";
    c.karte = "t1_inter";
    c.skript = "kampftest/c2_kyle_rosh";
    c.text = kC2JkaSzene;
    c.nr = 73;
    c.praefix = "c2jka";
    c.openjk = true;
    c.fotoSeite = 0.0F;   // Kyle und Rosh stehen in t1_inter zwischen zwei Felswaenden: laengs hinter dem Angreifer
    c2Punkte(s, z, m, c);
    // KAMPF 78: im Gottmodus - das Opfer des ersten Treffers bekommt SET_INVINCIBLE true
    add(tu("KAMPF c2: Fall Gottmodus", [z, m] {
        if (!z->daten || m->opfer.empty()) { return; }
        const std::string neu = mitZusatzImBlock(m->original, m->opfer, "\tset ( \"SET_INVINCIBLE\", \"true\" );\r\n");
        if (neu.empty()) {
            z->daten = false;
            z->grund = m->opfer + " nicht im Text";
            return;
        }
        textOeffnen(neu, "scripts/kampftest/c2_kyle_rosh.txt");
    }));
    add(warteBis("KAMPF c2: Gottmodus gebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.3));
    add(pruefeMitDaten("KAMPF 78: im Gottmodus (OpenJK, Jedi Academy) - mit SET_INVINCIBLE true am Opfer: die Klinge trifft, G_Damage endet vor dem "
                       "Schaden (take 0, Lebenspunkte bleiben, kein Schmerz), der Effekt am Koerper kommt trotzdem",
                       fehlt, [] { return c2Gottmodus(78, "t1_inter"); }));
    add(tu("KAMPF c2: Regelwerk zurueck (Jedi Academy)", [m] {
        if (g_app->settings.regelwerk != m->regelVorher) {
            g_app->settings.regelwerk = m->regelVorher;
            regelwerkAnwendenJetzt();
        }
    }));
}
// --- KAMPF b1b (22.11.2026): der Kampf laeuft bis zum Ende der Zeitleiste ---------------------------------------------------------
// Je Szene die Plaene zweimal: mit dem alten Ende (kampfEndeAlt: bis zum letzten Schritt einer Figur) und mit dem neuen (Ende der
// Zeitleiste). Bis zum alten Ende muessen sie gleich sein - danach darf es nur weitergehen. Rot: BHED_KAMPF_ENDE_ALT=1 (beide alt).
// Alles, was ein Plan vor der Zeit t enthaelt, als Text (die Stuecke bei t abgeschnitten).
std::string planBis(const KampfPlan& p, double t) {
    std::string s;
    char b[400];
    const auto stuecke = [&](const char* art, const std::vector<KampfStueck>& v) {
        for (const KampfStueck& k : v) {
            if (k.abMs >= t) { continue; }
            std::snprintf(b, sizeof(b), "%s %s %s %.1f-%.1f %.4f %.1f %.1f %d%d%d|", art, k.zug.c_str(), k.anim.c_str(), k.abMs, std::min(k.bisMs, t),
                          static_cast<double>(k.tempo), k.blendMs, k.versatzMs, k.angriff ? 1 : 0, k.schlag ? 1 : 0, k.schleife ? 1 : 0);
            s += b;
        }
    };
    stuecke("T", p.torso);
    stuecke("B", p.beine);
    for (const KampfKlang& k : p.klaenge) {
        if (k.ms < t) { s += "K" + std::to_string(k.ms) + k.name + "|"; }
    }
    const auto bits = [&](const char* art, const std::vector<std::uint8_t>& v) {
        s += art;
        for (std::size_t i = 0; i < v.size() && p.abMs + static_cast<double>(i) * kKampfDenkMs < t; ++i) { s += std::to_string(v[i]) + ","; }
        s += "|";
    };
    bits("F", p.feuert);
    bits("L", p.blitz);
    bits("S", p.stoss);
    bits("G", p.griff);
    bits("W", p.wut);
    for (const KampfPlan::MachtKlang& k : p.machtKlaenge) {
        if (k.ms < t) { s += "MK" + std::to_string(k.ms) + k.klang.datei + std::to_string(k.klang.kanal) + "/" + std::to_string(k.klang.figur) + "|"; }
    }
    for (const auto& [ms, n] : p.schleife) {
        if (ms < t) { s += "SL" + std::to_string(ms) + n + "|"; }
    }
    for (const KampfPlan::ZielFolge& zf : p.zielFolgen) {
        if (zf.ms < t) {
            s += "Z" + std::to_string(zf.ms) + "/" + std::to_string(zf.folge.nummer) + zf.folge.torso + zf.folge.beine + zf.folge.geblockt +
                 std::to_string(static_cast<int>(zf.folge.geworfen)) + std::to_string(static_cast<int>(zf.folge.griff)) +
                 std::to_string(static_cast<int>(zf.folge.gegriffen)) + "|";
        }
    }
    for (const KampfPlan::MachtEffekt& e : p.machtEffekte) {
        if (e.ms < t) { s += "E" + std::to_string(e.ms) + e.effekt.datei + e.effekt.bolzen + (e.effekt.stopp ? "!" : "") + "|"; }
    }
    for (const auto& [von, bis] : p.stossBild) {
        if (von < t) { s += "P" + std::to_string(von) + "-" + std::to_string(std::min(bis, t)) + "|"; }
    }
    for (const KampfPlan::Abschuss& ab : p.abschuesse) {
        if (ab.ms < t) { s += "A" + std::to_string(ab.ms) + (ab.alt ? "a" : "") + std::to_string(ab.geschosse.size()) + "|"; }
    }
    for (const std::string& u : p.unerwartet) { s += "U" + u + "|"; }
    return s;
}
// Was ein Plan ab der Zeit t noch enthaelt (Stuecke, Klaenge, Effekte, Abschuesse).
int planAb(const KampfPlan& p, double t) {
    int n = 0;
    for (const KampfStueck& k : p.torso) { n += k.abMs >= t ? 1 : 0; }
    for (const KampfStueck& k : p.beine) { n += k.abMs >= t ? 1 : 0; }
    for (const KampfKlang& k : p.klaenge) { n += k.ms >= t ? 1 : 0; }
    for (const KampfPlan::MachtKlang& k : p.machtKlaenge) { n += k.ms >= t ? 1 : 0; }
    for (const KampfPlan::MachtEffekt& e : p.machtEffekte) { n += e.ms >= t ? 1 : 0; }
    for (const KampfPlan::Abschuss& ab : p.abschuesse) { n += ab.ms >= t ? 1 : 0; }
    return n;
}
// Das alte Ende wie in kampfPlaeneRechnen: die Dauer der Szene aus den Schritten der Figuren.
double altesEnde() {
    double e = g_app->scene.durationMs;
    for (const Actor& a : g_app->scene.actors) {
        for (const ActorStep& st : a.steps) {
            if (st.endMs < 600000.0) { e = std::max(e, st.endMs); }
        }
    }
    return e;
}
struct EndeStand {
    std::map<std::string, std::shared_ptr<const KampfPlan>> alt;
    double altEnde = 0.0;
    double ablaufEnde = 0.0;
    int szenen = 0;
    int gleich = 0;
    int ungleich = 0;
    int weiter = 0;      // Szenen, in denen der Kampf nach dem alten Ende weitergeht
    int ueberEnde = 0;   // Eintraege nach dem Ende der Zeitleiste (darf es nicht geben)
    std::string text;
};
// Der Plan einer Figur zum Vergleich: bei Schwertkaempfern aus ihrer Quelle bis zum Ende gerechnet (ohne die Kopplung von Stufe 2, die
// gui/app_saber.cpp nach und nach veroeffentlicht - je nach Stand der Zeichnung), sonst der Plan der Szene.
std::shared_ptr<const KampfPlan> planZumVergleich(const Actor& a) {
    if (a.kampfQuelle) {
        KampfLauf l(a.kampfQuelle);
        while (l.schritt()) {}
        return std::make_shared<const KampfPlan>(l.plan());
    }
    return a.kampf;
}
bool endeAltVorgabe() {
    const char* v = std::getenv("BHED_KAMPF_ENDE_ALT");
    return v != nullptr && std::strcmp(v, "1") == 0;
}
void endeNeuBauen(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z, bool alt, const std::string& was) {
    s.push_back(tu("KAMPF b1b: " + was, [z, alt] {
        if (!z->daten) { return; }
        kampfEndeAltSetzen(alt || endeAltVorgabe());
        g_app->playing = false;
        g_app->playMs = 0.0;
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    s.push_back(warteBis("KAMPF b1b: " + was + " gebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
}
// KAMPF b1b: eine eigene kleine Zwischensequenz wie sie ein Nutzer baut - obi2 und ani2 aus md_afif/cutscene2_sith (Movie Duels) gehen
// aufeinander zu und kaempfen; die Kamera laeuft nach dem letzten Schritt einer Figur (Ankunft von ani2) noch 6 s weiter. Im Spiel
// kaempfen beide so lange weiter (SET_FIRE_WEAPON bleibt "true"); vor b1b endete der Plan beim letzten Schritt.
const char* const kB1bSzene = R"ICARUS(//Generated by BehavEd
affect ( "obi2", FLUSH )
{
	set ( "SET_INVISIBLE", "false" );
	set ( "SET_SOLID", "false" );
	set ( "SET_NO_ACROBATICS", "true" );
	set ( "SET_INVINCIBLE", "true" );
	set ( "SET_WEAPON", "WP_SABER" );
	set ( "SET_SABERACTIVE", "true" );
	set ( "SET_NO_KNOCKBACK", "true" );
	set ( "SET_NO_IMPACT_DAMAGE", "true" );
	set ( "SET_NO_FORCE", "true" );
	set ( "SET_NOAVOID", "true" );
	set ( "SET_WALKING", "true" );
	set ( "SET_WALKSPEED", 146.000 );
	set ( "SET_WATCHTARGET", "ani2" );
	set ( "SET_FIRE_WEAPON", "true" );
	task ( "obi2_walk" )
	{
		set ( "SET_NAVGOAL", "obi2_nav2" );
	}
	do ( "obi2_walk" );
}
affect ( "ani2", FLUSH )
{
	set ( "SET_INVISIBLE", "false" );
	set ( "SET_SOLID", "false" );
	set ( "SET_NO_ACROBATICS", "true" );
	set ( "SET_INVINCIBLE", "true" );
	set ( "SET_WEAPON", "WP_SABER" );
	set ( "SET_SABERACTIVE", "true" );
	set ( "SET_WATCHTARGET", "obi2" );
	set ( "SET_NO_KNOCKBACK", "true" );
	set ( "SET_NO_IMPACT_DAMAGE", "true" );
	set ( "SET_NO_FORCE", "true" );
	set ( "SET_NOAVOID", "true" );
	set ( "SET_WALKING", "true" );
	set ( "SET_WALKSPEED", 110.000 );
	set ( "SET_FIRE_WEAPON", "true" );
	task ( "ani2_walk" )
	{
		set ( "SET_NAVGOAL", "ani2_nav2" );
	}
	do ( "ani2_walk" );
	camera ( ENABLE );
	camera ( MOVE, < 2500.000 -859.000 90.000 >, 0.000 );
	camera ( FOLLOW, "obi2", 0.000, 0.000 );
	camera ( ZOOM, 55.000, 0.000 );
	wait ( "ani2_walk" );
	wait ( 6000.000 );
	camera ( DISABLE );
}
)ICARUS";
// KAMPF 47 auf der eigenen Szene: mit dem alten Ende (BHED_KAMPF_ENDE_ALT=1, rot) endet der Plan bei der Ankunft von ani2, mit dem neuen
// schlagen beide bis zum Ende der Kamerafahrt weiter - und bis zum alten Ende ist alles gleich.
void endeEigeneSzene(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<EndeStand>();
    add(tu("KAMPF b1b: eigene Szene", [z] {
        z->daten = true;
        z->grund.clear();
    }));
    stossSzene(s, z, "md_afif_sith", "kampftest/b1b_ende", kB1bSzene);
    endeNeuBauen(s, z, true, "eigene Szene altes Ende");
    add(tu("KAMPF b1b: eigene Szene, Plaene mit altem Ende", [z, m] {
        m->alt.clear();
        if (!z->daten) { return; }
        m->altEnde = altesEnde();
        m->ablaufEnde = std::max(g_app->timeline.durationMs, g_app->camTrack.durationMs);
        for (const Actor& a : g_app->scene.actors) {
            if (const std::shared_ptr<const KampfPlan> p = planZumVergleich(a)) { m->alt[a.name] = p; }
        }
    }));
    endeNeuBauen(s, z, false, "eigene Szene neues Ende");
    add(pruefeMitDaten("KAMPF 47: eine eigene Zwischensequenz, deren Kamera nach dem letzten Schritt einer Figur noch 6 s weiterlaeuft - obi2 und "
                       "ani2 kaempfen weiter wie im Spiel bis zum Ende der Kamerafahrt; bis zum letzten Schritt ist der Plan derselbe",
                       [z] { return z->daten ? std::string() : z->grund; }, [m] {
                           bool gleich = true;
                           int schlaegeDanach = 0;
                           double letzter = 0.0;
                           std::string text;
                           for (const char* n : {"obi2", "ani2"}) {
                               const int i = figur(n);
                               if (i < 0) { return false; }
                               const std::shared_ptr<const KampfPlan> neu = planZumVergleich(g_app->scene.actors[static_cast<std::size_t>(i)]);
                               const auto it = m->alt.find(n);
                               if (!neu || it == m->alt.end()) { return false; }
                               gleich = gleich && planBis(*it->second, m->altEnde) == planBis(*neu, m->altEnde);
                               int danach = 0;
                               // Angriffe, die mindestens 1 s nach dem letzten Schritt beginnen (der alte Plan laeuft noch ein Denkbild und den
                               // letzten Zug aus), und der letzte Angriff, der beginnt
                               for (const KampfStueck& k : neu->torso) {
                                   if (!k.angriff) { continue; }
                                   if (k.abMs >= m->altEnde + 1000.0) { ++danach; }
                                   letzter = std::max(letzter, k.abMs);
                               }
                               schlaegeDanach += danach;
                               text += std::string(" | ") + n + ": Plan bis " + std::to_string(static_cast<int>(neu->bisMs)) + " (alt bis " +
                                       std::to_string(static_cast<int>(it->second->bisMs)) + "), Angriffe ab 1 s nach dem letzten Schritt " + std::to_string(danach);
                           }
                           char t[200];
                           std::snprintf(t, sizeof(t), "Knopftest: KAMPF 47 letzter Schritt %.0f, Kamerafahrt bis %.0f, bis dahin gleich %s, letzter Angriff %.0f",
                                         m->altEnde, m->ablaufEnde, gleich ? "ja" : "nein", letzter);
                           diag::detail(t + text);
                           // wie bisher am letzten Schritt (rot: letzter Schritt 12500, letzter Angriff 12650): Eingaben bis ein Denkbild nach dem
                           // Ende, der Zug beginnt bis zu zwei Denkbilder spaeter
                           return gleich && m->ablaufEnde > m->altEnde + 3000.0 && schlaegeDanach >= 2 && letzter <= m->ablaufEnde + 3.0 * kKampfDenkMs;
                       }));
}
// KAMPF b1b, Befund Kopplung (nur gemeldet, keine Pruefung): gui/app_saber.cpp veroeffentlicht die gekoppelten Plaene (Stufe 2) nach und
// nach, je nachdem wie weit rechneBis gerechnet hat. Sieht der Kampf bei 12 s gleich aus, ob man direkt dorthin springt oder ueber 6 s?
// Verglichen wird der veroeffentlichte Plan bis 12 s (er bestimmt das Bild bei 12 s) und eine Pruefsumme zum Vergleich zweier Laeufe.
struct KoppelStand {
    std::map<std::string, std::string> direkt;
};
void kopplungSichtbar(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto k = std::make_shared<KoppelStand>();
    add(tu("KAMPF b1b: Kopplung", [z] {
        z->daten = true;
        z->grund.clear();
    }));
    stossSzene(s, z, "md_dotf_sith", "md_dotf/cin3_sith");
    const auto springe = [&](double ms, const char* was) {
        add(tu(std::string("KAMPF b1b: Kopplung ") + was, [z, ms] {
            if (!z->daten) { return; }
            g_app->playing = false;
            g_app->playMs = ms;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF b1b: Kopplung gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        add(pause(0.3));
    };
    springe(12000.0, "direkt nach 12 s");
    add(tu("KAMPF b1b: Kopplung merken", [z, k] {
        if (!z->daten) { return; }
        for (const Actor& a : g_app->scene.actors) {
            if (a.kampf && a.kampfQuelle) { k->direkt[a.name] = planBis(*a.kampf, 12000.0); }
        }
    }));
    endeNeuBauen(s, z, false, "Kopplung neu aufbauen");
    springe(6000.0, "ueber 6 s");
    springe(12000.0, "nach 12 s");
    add(tu("KAMPF b1b: Kopplung vergleichen", [z, k] {
        if (!z->daten) { return; }
        std::string text;
        std::uint64_t summe = 1469598103934665603ULL;
        for (const Actor& a : g_app->scene.actors) {
            if (!a.kampf || !a.kampfQuelle) { continue; }
            const std::string jetzt = planBis(*a.kampf, 12000.0);
            for (const char c : jetzt) { summe = (summe ^ static_cast<unsigned char>(c)) * 1099511628211ULL; }
            const auto it = k->direkt.find(a.name);
            text += " " + a.name + (it != k->direkt.end() && it->second == jetzt ? " gleich" : " ANDERS");
        }
        char t[120];
        std::snprintf(t, sizeof(t), ", Pruefsumme bis 12 s %016llx", static_cast<unsigned long long>(summe));
        diag::detail("Knopftest: KAMPF b1b Kopplung md_dotf/cin3_sith, direkt gesprungen gegen ueber 6 s:" + text + t);
    }));
}
void endeSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<EndeStand>();
    const std::pair<const char*, const char*> szenen[] = {
        {"md_afif_sith", "md_afif/cutscene2_sith"}, {"md_dd_sith", "md_dd/end_sith"},      {"md_tfu_jedi", "md_tfu/cin1_jedi"},
        {"md_gd_jedi", "md_gd/cin3_jedi"},           {"md_roc_jedi", "md_roc/cin2_jedi"},   {"md_wote_sith", "md_wote/cin3"},
        {"md_dotf_sith", "md_dotf/cin1_sith"},       {"md_dotf_sith", "md_dotf/cin3_sith"}, {"md_luke_jedi", "md_luke/cin1_jedi"},
        {"md_mof_sith", "md_mof/cin1_sith"},         {"md_gb_jedi", "md_gb/cin1_jedi"},       {"md_afif_sith", "md_afif/cutscene3_sith"},
        {"md_afif_jedi", "md_afif/cutscene7_jedi"},  {"md_dotf_jedi", "md_dotf/cin5_jedi"},   {"md_ka_sith", "md_ka/intro_sith"},
        {"md_po_sith", "md_po/cin2_sith"},           {"md_luke_sith", "md_luke/cin1_sith"},   {"md_mof_jedi", "md_mof/cin1_jedi"},
        {"md_acc_jedi", "md_acc/cliff_jedi"}};
    // BHED_KAMPF_B1B_LISTE=<Datei>: statt der Liste oben die Szenen der Datei (je Zeile "karte skript") - fuer die Suche nach Szenen, die
    // nach dem letzten Schritt einer Figur weiterlaufen
    std::vector<std::pair<std::string, std::string>> liste;
    if (const char* d = std::getenv("BHED_KAMPF_B1B_LISTE"); d != nullptr && *d != 0) {
        std::ifstream f(::bhed::utf8Pfad(d));
        std::string k;
        std::string sk;
        while (f >> k >> sk) { liste.emplace_back(k, sk); }
    } else {
        for (const auto& [karte, skript] : szenen) { liste.emplace_back(karte, skript); }
    }
    for (const auto& [karte, skript] : liste) {
        const std::string name = skript;
        add(tu("KAMPF b1b: " + name, [z] {
            z->daten = true;
            z->grund.clear();
        }));
        stossSzene(s, z, karte, skript);
        endeNeuBauen(s, z, true, name + " altes Ende");
        add(tu("KAMPF b1b: Plaene mit altem Ende", [z, m] {
            m->alt.clear();
            if (!z->daten) { return; }
            m->altEnde = altesEnde();
            m->ablaufEnde = std::max(g_app->timeline.durationMs, g_app->camTrack.durationMs);
            for (const Actor& a : g_app->scene.actors) {
                if (const std::shared_ptr<const KampfPlan> p = planZumVergleich(a)) { m->alt[a.name] = p; }
            }
        }));
        endeNeuBauen(s, z, false, name + " neues Ende");
        add(tu("KAMPF b1b: vergleichen", [z, m, name] {
            if (!z->daten) {
                m->text += " | " + name + ": fehlt (" + z->grund + ")";
                return;
            }
            ++m->szenen;
            int ab = 0;
            int ungleich = 0;
            std::string wer;
            for (const Actor& a : g_app->scene.actors) {
                const auto it = m->alt.find(a.name);
                const KampfPlan* alt = it == m->alt.end() ? nullptr : it->second.get();
                const std::shared_ptr<const KampfPlan> neuHalt = planZumVergleich(a);
                const KampfPlan* neu = neuHalt.get();
                if (alt == nullptr && neu == nullptr) { continue; }
                const std::string sa = alt == nullptr ? std::string() : planBis(*alt, m->altEnde);
                const std::string sn = neu == nullptr ? std::string() : planBis(*neu, m->altEnde);
                if (sa != sn) {
                    ++ungleich;
                    std::size_t i = 0;
                    while (i < sa.size() && i < sn.size() && sa[i] == sn[i]) { ++i; }
                    const std::size_t v = i > 60 ? i - 60 : 0;
                    wer += " " + a.name + "(ungleich ab Zeichen " + std::to_string(i) + ": alt ..." + sa.substr(v, 160) + " / neu ..." + sn.substr(v, 160) + ")";
                }
                // was erst das neue Ende bringt (Schuetzen rechnen schon seit b1 in beiden bis zum Ende der Zeitleiste)
                const int n = (neu == nullptr ? 0 : planAb(*neu, m->altEnde)) - (alt == nullptr ? 0 : planAb(*alt, m->altEnde));
                if (n != 0) {
                    ab += n;
                    wer += " " + a.name + "(+" + std::to_string(n) + ")";
                }
                if (neu != nullptr) { m->ueberEnde += planAb(*neu, std::max(m->ablaufEnde, m->altEnde) + kKampfDenkMs + 0.5); }
            }
            (ungleich == 0 ? m->gleich : m->ungleich) += 1;
            m->weiter += ab > 0 ? 1 : 0;
            char t[200];
            std::snprintf(t, sizeof(t), ": altes Ende %.0f, Zeitleiste %.0f, danach %d Eintraege", m->altEnde, m->ablaufEnde, ab);
            m->text += " | " + name + t + wer;
        }));
    }
    endeEigeneSzene(s, z);
    kopplungSichtbar(s, z);
    add(tu("KAMPF b1b: Ende wie eingestellt", [] { kampfEndeAltSetzen(endeAltVorgabe()); }));
    add(pruefeMitDaten("KAMPF 46: bis zum alten Ende (letzter Schritt einer Figur) sind die Plaene mit dem neuen Ende gleich - Stufe 1-2, a1-a5, b1",
               [m] { return m->szenen > 0 ? std::string() : std::string("keine der Szenen (Movie Duels) in den Spielordnern"); },
               [m] {
                   diag::detail("Knopftest: KAMPF 46 " + std::to_string(m->szenen) + " Szenen, gleich " + std::to_string(m->gleich) + ", ungleich " +
                                std::to_string(m->ungleich) + ", nach dem Ende der Zeitleiste " + std::to_string(m->ueberEnde) + m->text);
                   return m->szenen >= 6 && m->ungleich == 0;
               }));
}

// --- KAMPF b2b1 (22.11.2026): das Geschoss endet am Koerper ----------------------------------------------------------------------------
// KAMPF 53: die Zaehlung - in welchen Movie-Duels-Szenen endet ein Kino-Geschoss an einer Figur (EV_MISSILE_HIT)? Je Szene (Liste unten oder
// BHED_KAMPF_B2B_LISTE=<Datei>, je Zeile "karte skript") jeder Flug jedes Schuetzen mit Plan: wie er mit den Figuren endet und wie ohne
// (b2a); bei einem Treffer die Figur, ihre Klasse, ihr contents-Stand (Ablauf::schussInhalt, NavFigurKoerper::fest) und was erst Teil b3
// kann (KampfFlug::offen).
struct ZaehlStand {
    int szenen = 0;
    int fehlen = 0;
    int fluege = 0;
    int treffer = 0;
    int offen = 0;
    int szenenMitTreffer = 0;
    std::string text;
};
std::string festStand(const std::string& name, double ms) {
    const Ablauf& ab = g_app->ablauf;
    std::string t = "?";
    for (std::size_t i = 0; i < ab.laufFiguren.size() && i < ab.laufFigurNamen.size(); ++i) {
        if (ab.laufFigurNamen[i] != name) { continue; }
        const NavFigurKoerper& f = ab.laufFiguren[i];
        t = f.sfbNichtFest ? "SFB_NOTSOLID" : "Spawn";
        for (const auto& [wann, art] : f.fest) {
            if (wann > ms + 1e-6) { break; }
            t = art == kNavFestUnsichtbar ? "SET_INVISIBLE" : art == kNavFestNicht ? "SET_SOLID false" : "SET_SOLID true";
        }
    }
    return t;
}
void zaehlSchritte(std::vector<Schritt>& s, const std::shared_ptr<Stand>& z) {
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto m = std::make_shared<ZaehlStand>();
    std::vector<std::pair<std::string, std::string>> liste = {
        {"md_dd_jedi", "md_dd/cin2_jedi"},   {"md_dd_sith", "md_dd/cin2_sith"},   {"md_dd_sith", "md_dd/cin2b_sith"},
        {"md_egg_jedi", "md_egg/cin3_jedi"}, {"md_egg_sith", "md_egg/cin3_sith"}, {"md_egg_jedi", "md_egg/cin4_jedi"},
        {"md_ga_jedi", "md_ga/starwars"},    {"md_ga_sith", "md_ga/starwars_sith"}, {"md_gb_jedi", "md_gb/cin1_jedi"}};
    if (const char* d = std::getenv("BHED_KAMPF_B2B_LISTE"); d != nullptr && *d != 0) {
        liste.clear();
        std::ifstream f(::bhed::utf8Pfad(d));
        std::string k;
        std::string sk;
        while (f >> k >> sk) { liste.emplace_back(k, sk); }
    }
    for (const auto& [karte, skript] : liste) {
        const std::string name = skript;
        add(tu("KAMPF b2b1: " + name, [z] {
            z->daten = true;
            z->grund.clear();
        }));
        stossSzene(s, z, karte, skript);
        add(tu("KAMPF b2b1: zaehlen " + name, [z, m, name] {
            if (!z->daten) {
                ++m->fehlen;
                m->text += " | " + name + ": fehlt (" + z->grund + ")";
                return;
            }
            ++m->szenen;
            int fluege = 0;
            int treffer = 0;
            std::string zeilen;
            for (std::size_t ai = 0; ai < g_app->scene.actors.size(); ++ai) {
                const Actor& a = g_app->scene.actors[ai];
                if (!a.kampf || a.kampf->abschuesse.empty()) { continue; }
                for (std::size_t n = 0; n < a.kampf->abschuesse.size(); ++n) {
                    const KampfPlan::Abschuss& ab = a.kampf->abschuesse[n];
                    for (std::size_t g = 0; g < ab.geschosse.size(); ++g) {
                        const KampfFlug* f = schussFlugVon(ai, n, g);
                        if (f == nullptr) { continue; }
                        ++fluege;
                        if (f->ende != KampfFlugEnde::Treffer) { continue; }
                        ++treffer;
                        if (!f->offen.empty()) { ++m->offen; }
                        const KampfFlug alt = flugOhneFiguren(ab.geschosse[g]);
                        std::string ziel = "?";
                        std::string klasse;
                        std::string fest;
                        bool sichtbar = false;
                        if (f->getroffen >= kSchussFigur && static_cast<std::size_t>(f->getroffen - kSchussFigur) < g_app->scene.actors.size()) {
                            const Actor& t = g_app->scene.actors[static_cast<std::size_t>(f->getroffen - kSchussFigur)];
                            ziel = t.name;
                            klasse = t.klasse;
                            fest = festStand(t.name, f->endeZeit);
                            sichtbar = t.at(f->endeZeit).visible;
                        }
                        char z2[400];
                        std::snprintf(z2, sizeof(z2), " %s(%s) Abschuss %.0f -> %s (%s, %s, %s) im Serverbild %d an %.0f/%.0f/%.0f%s%s; ohne Figuren %s %d",
                                      a.name.c_str(), ab.geschosse[g].waffe.c_str(), ab.ms, ziel.c_str(), klasse.c_str(), fest.c_str(),
                                      sichtbar ? "sichtbar" : "unsichtbar", f->endeZeit, static_cast<double>(f->endeOrt[0]),
                                      static_cast<double>(f->endeOrt[1]), static_cast<double>(f->endeOrt[2]), f->offen.empty() ? "" : ", offen ",
                                      f->offen.c_str(), alt.ende == KampfFlugEnde::Einschlag ? "Einschlag" : alt.ende == KampfFlugEnde::Lebenszeit ? "Lebenszeit" : "anders",
                                      alt.endeZeit);
                        if (treffer <= 40) { zeilen += z2; }
                    }
                }
            }
            m->fluege += fluege;
            m->treffer += treffer;
            m->szenenMitTreffer += treffer > 0 ? 1 : 0;
            char t[160];
            std::snprintf(t, sizeof(t), ": %d Fluege, %d am Koerper", fluege, treffer);
            m->text += " | " + name + t + zeilen;
        }));
    }
    add(pruefe("KAMPF 53: Zaehlung - Kino-Geschosse, die an einer Figur enden (EV_MISSILE_HIT), je Movie-Duels-Szene", [m] {
        diag::detail("Knopftest: KAMPF 53 " + std::to_string(m->szenen) + " Szenen (" + std::to_string(m->fehlen) + " fehlen), " +
                     std::to_string(m->fluege) + " Fluege, " + std::to_string(m->treffer) + " am Koerper in " + std::to_string(m->szenenMitTreffer) +
                     " Szenen, davon " + std::to_string(m->offen) + " mit Teil b3 offen" + m->text);
        return m->szenen >= 1;
    }));
}
}  // namespace kampftest

std::vector<Schritt> kampfSchritte() {
    std::vector<Schritt> s;
    auto add = [&](Schritt x) { s.push_back(std::move(x)); };
    auto z = std::make_shared<kampftest::Stand>();
    const auto fehlt = [z] { return z->daten ? std::string() : z->grund; };
    // KAMPF a: nur die Punkte der Machtkraefte (schneller fuer Rot/Gruen und die Bildfolge); KAMPF a3: BHED_KAMPF_NUR_STOSS=1 nur
    // die des Stosses
    const char* nurStoss = std::getenv("BHED_KAMPF_NUR_STOSS");
    const bool nurStossAn = nurStoss != nullptr && std::strcmp(nurStoss, "1") == 0;
    // KAMPF a4: BHED_KAMPF_NUR_GRIFF=1 nur die Punkte des Griffs
    const char* nurGriff = std::getenv("BHED_KAMPF_NUR_GRIFF");
    const bool nurGriffAn = nurGriff != nullptr && std::strcmp(nurGriff, "1") == 0;
    // KAMPF a5: BHED_KAMPF_NUR_A5=1 nur die Punkte der Rage und B27
    const char* nurA5 = std::getenv("BHED_KAMPF_NUR_A5");
    const bool nurA5An = nurA5 != nullptr && std::strcmp(nurA5, "1") == 0;
    // KAMPF b1b: BHED_KAMPF_NUR_B1B=1 nur die Punkte zum Ende des Kampfs
    if (const char* v = std::getenv("BHED_KAMPF_NUR_B1B"); v != nullptr && std::strcmp(v, "1") == 0) {
        add(tu("KAMPF b1b: Fenster 2560 x 1440", [z] {
            z->skala = g_app->uiScale;
            z->saatVorher = g_app->settings.kampfSaat;
            (void)platform::hauptfensterGroesse(2560, 1440);
            g_app->leftMode = 1;
        }));
        kampftest::endeSchritte(s, z);
        add(tu("KAMPF b1b: Fenster zurueck", [z] {
            g_app->uiScale = z->skala;
            g_app->settings.kampfSaat = z->saatVorher;
        }));
        return s;
    }
    // KAMPF c2: BHED_KAMPF_NUR_C2=1 nur die Punkte zu den Schwerttreffern (BHED_KAMPF_C2_ZAEHLEN=1: nur die Zaehlung KAMPF 65)
    if (const char* v = std::getenv("BHED_KAMPF_NUR_C2"); v != nullptr && std::strcmp(v, "1") == 0) {
        add(tu("KAMPF c2: Fenster 2560 x 1440", [z] {
            z->skala = g_app->uiScale;
            z->saatVorher = g_app->settings.kampfSaat;
            (void)platform::hauptfensterGroesse(2560, 1440);
            if (const char* f = std::getenv("BHED_KAMPF_FOTO_SKALA")) { z->fotoSkala = std::clamp(static_cast<float>(std::atof(f)), 1.0F, 1.5F); }
            g_app->leftMode = 1;
        }));
        if (const char* zv = std::getenv("BHED_KAMPF_C2_ZAEHLEN"); zv != nullptr && std::strcmp(zv, "1") == 0) {
            kampftest::c2ZaehlSchritte(s, z);
        } else {
            kampftest::c2Schritte(s, z);
            kampftest::c2JkaSchritte(s, z);   // KAMPF c2 auf den Daten von Jedi Academy
        }
        add(tu("KAMPF c2: Fenster zurueck", [z] {
            g_app->uiScale = z->skala;
            g_app->settings.kampfSaat = z->saatVorher;
        }));
        return s;
    }
    // KAMPF c1: BHED_KAMPF_NUR_C1=1 nur die Punkte zum Schaden (BHED_KAMPF_C1_ZAEHLEN=1: nur die Zaehlung KAMPF 64)
    if (const char* v = std::getenv("BHED_KAMPF_NUR_C1"); v != nullptr && std::strcmp(v, "1") == 0) {
        add(tu("KAMPF c1: Fenster 2560 x 1440", [z] {
            z->skala = g_app->uiScale;
            z->saatVorher = g_app->settings.kampfSaat;
            (void)platform::hauptfensterGroesse(2560, 1440);
            if (const char* f = std::getenv("BHED_KAMPF_FOTO_SKALA")) { z->fotoSkala = std::clamp(static_cast<float>(std::atof(f)), 1.0F, 1.5F); }
            g_app->leftMode = 1;
        }));
        if (const char* zv = std::getenv("BHED_KAMPF_C1_ZAEHLEN"); zv != nullptr && std::strcmp(zv, "1") == 0) {
            kampftest::c1ZaehlSchritte(s, z);
        } else {
            kampftest::c1Schritte(s, z);
        }
        add(tu("KAMPF c1: Fenster zurueck", [z] {
            g_app->uiScale = z->skala;
            g_app->settings.kampfSaat = z->saatVorher;
        }));
        return s;
    }
    // KAMPF b2b1: BHED_KAMPF_NUR_B2B=1 nur die Punkte zum Treffer am Koerper (BHED_KAMPF_B2B_ZAEHLEN=1: nur die Zaehlung KAMPF 53)
    if (const char* v = std::getenv("BHED_KAMPF_NUR_B2B"); v != nullptr && std::strcmp(v, "1") == 0) {
        add(tu("KAMPF b2b1: Fenster 2560 x 1440", [z] {
            z->skala = g_app->uiScale;
            z->saatVorher = g_app->settings.kampfSaat;
            (void)platform::hauptfensterGroesse(2560, 1440);
            if (const char* f = std::getenv("BHED_KAMPF_FOTO_SKALA")) { z->fotoSkala = std::clamp(static_cast<float>(std::atof(f)), 1.0F, 1.5F); }
            g_app->leftMode = 1;
        }));
        if (const char* zv = std::getenv("BHED_KAMPF_B2B_ZAEHLEN"); zv != nullptr && std::strcmp(zv, "1") == 0) {
            kampftest::zaehlSchritte(s, z);
        } else {
            kampftest::b2bSchritte(s, z);
        }
        add(tu("KAMPF b2b1: Fenster zurueck", [z] {
            g_app->uiScale = z->skala;
            g_app->settings.kampfSaat = z->saatVorher;
        }));
        return s;
    }
    // KAMPF b2a: BHED_KAMPF_NUR_B2=1 nur die Punkte zum Flug und Einschlag der Geschosse
    if (const char* v = std::getenv("BHED_KAMPF_NUR_B2"); v != nullptr && std::strcmp(v, "1") == 0) {
        add(tu("KAMPF b2a: Fenster 2560 x 1440", [z] {
            z->skala = g_app->uiScale;
            z->saatVorher = g_app->settings.kampfSaat;
            (void)platform::hauptfensterGroesse(2560, 1440);
            if (const char* f = std::getenv("BHED_KAMPF_FOTO_SKALA")) { z->fotoSkala = std::clamp(static_cast<float>(std::atof(f)), 1.0F, 1.5F); }
            g_app->leftMode = 1;
        }));
        kampftest::flugSchritte(s, z);
        add(tu("KAMPF b2a: Fenster zurueck", [z] {
            g_app->uiScale = z->skala;
            g_app->settings.kampfSaat = z->saatVorher;
        }));
        return s;
    }
    // KAMPF b1: BHED_KAMPF_NUR_B1=1 nur die Punkte der Schuesse
    const char* nurB1 = std::getenv("BHED_KAMPF_NUR_B1");
    if (nurB1 != nullptr && std::strcmp(nurB1, "1") == 0) {
        add(tu("KAMPF b1: Fenster 2560 x 1440", [z] {
            z->skala = g_app->uiScale;
            z->saatVorher = g_app->settings.kampfSaat;
            (void)platform::hauptfensterGroesse(2560, 1440);
            if (const char* f = std::getenv("BHED_KAMPF_FOTO_SKALA")) { z->fotoSkala = std::clamp(static_cast<float>(std::atof(f)), 1.0F, 1.5F); }
            g_app->leftMode = 1;
        }));
        kampftest::schussSchritte(s, z);
        add(tu("KAMPF b1: Fenster zurueck", [z] {
            g_app->uiScale = z->skala;
            g_app->settings.kampfSaat = z->saatVorher;
        }));
        return s;
    }
    if (const char* v = std::getenv("BHED_KAMPF_NUR_MACHT"); nurStossAn || nurGriffAn || nurA5An || (v != nullptr && std::strcmp(v, "1") == 0)) {
        add(tu("KAMPF a: Fenster 2560 x 1440", [z] {
            z->skala = g_app->uiScale;
            z->saatVorher = g_app->settings.kampfSaat;
            (void)platform::hauptfensterGroesse(2560, 1440);
            if (const char* f = std::getenv("BHED_KAMPF_FOTO_SKALA")) { z->fotoSkala = std::clamp(static_cast<float>(std::atof(f)), 1.0F, 1.5F); }
            g_app->leftMode = 1;
        }));
        if (!nurStossAn && !nurGriffAn && !nurA5An) { kampftest::machtSchritte(s, z); }
        if (!nurGriffAn && !nurA5An) { kampftest::stossSchritte(s, z); }
        if (!nurStossAn && !nurA5An) { kampftest::griffSchritte(s, z); }
        if (!nurStossAn && !nurGriffAn) { kampftest::wutSchritte(s, z); }   // KAMPF a5
        add(tu("KAMPF a: Fenster zurueck", [z] {
            g_app->uiScale = z->skala;
            g_app->settings.kampfSaat = z->saatVorher;
        }));
        return s;
    }
    add(tu("KAMPF: Fenster 2560 x 1440, Karte md_afif_sith", [z] {
        z->skala = g_app->uiScale;
        z->saatVorher = g_app->settings.kampfSaat;
        (void)platform::hauptfensterGroesse(2560, 1440);   // Fotos mindestens 1920 breit (ohne Fensterrahmen)
        g_app->uiScale = 1.5F;
        g_app->settings.kampfSaat = 0;
        g_app->leftMode = 1;
        if (!loadMapFromArchive("maps/md_afif_sith.bsp")) {
            z->daten = false;
            z->grund = "maps/md_afif_sith.bsp (Movie Duels) nicht in den Spielordnern";
        }
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF: Karte bereit", [z] { return !z->daten || g_app->mapBereit; }, 2400));
    add(tu("KAMPF: md_afif/cutscene2_sith oeffnen", [z] {
        if (!z->daten) { return; }
        if (!kampftest::skriptOeffnen("md_afif/cutscene2_sith")) {
            z->daten = false;
            z->grund = "scripts/md_afif/cutscene2_sith (Movie Duels) nicht in den Spielordnern";
        }
    }));
    add(warteBis("KAMPF: Szene aufgebaut", [z] { return !z->daten || g_app->camTrackValid; }, 2400));
    // Einmal durchlaufen, damit Modelle, Skelette und der zweite Aufbau (mit animation.cfg) da sind.
    add({"KAMPF: vorlaufen", [z](int b) {
             if (!z->daten) { return true; }
             if (b >= 12) {
                 g_app->playing = false;
                 g_app->playMs = 0.0;
                 g_app->mapDirty = true;
                 return true;
             }
             g_app->playing = false;
             g_app->playMs = b * 400.0;
             g_app->mapDirty = true;
             return false;
         }});
    add(warteBis("KAMPF: Szene steht", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 1200));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF: obi2 und ani2 sind in der Szene, Kino-NPCs mit Schwert und SET_FIRE_WEAPON", fehlt, [z] {
        z->obi = kampftest::figur("obi2");
        z->ani = kampftest::figur("ani2");
        if (z->obi < 0 || z->ani < 0) { return false; }
        bool gut = true;
        for (const int i : {z->obi, z->ani}) {
            const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
            const ActorState st = a.at(1000.0);
            diag::detail("Knopftest: KAMPF " + a.name + " bei 1000 ms: verhalten " + st.verhalten + ", waffe " +
                         (st.waffe.empty() ? a.startWaffe : st.waffe) + ", feuert " + (st.firing ? "ja" : "nein") + ", Stil " +
                         std::to_string(a.startStil) + ", Rang " + a.rang + ", Klasse " + a.klasse);
            gut = gut && st.firing && st.verhalten == "BS_CINEMATIC";
        }
        return gut;
    }));
    // --- 1: Angriffe in den ersten drei Sekunden ---
    add(pruefeMitDaten("KAMPF 1: beide Figuren fuehren in den ersten drei Sekunden Angriffe aus (Zug am Oberkoerper)", fehlt, [z] {
        bool gut = z->obi >= 0 && z->ani >= 0;
        for (const int i : {z->obi, z->ani}) {
            if (i < 0) { continue; }
            const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
            int bilderMitZug = 0;
            std::set<std::string> zuege;
            for (double t = 0.0; t <= 3000.0; t += 50.0) {
                const ActorState st = a.at(t);
                if (!st.kampfZug.empty()) {
                    ++bilderMitZug;
                    zuege.insert(st.torsoAnimation);
                }
            }
            std::string liste;
            for (const std::string& n : zuege) { liste += n + " "; }
            diag::detail("Knopftest: KAMPF 1 " + a.name + ": " + std::to_string(bilderMitZug) + " von 61 Bildern mit Zug, Animationen: " +
                         liste + "| Plan: " + (a.kampf ? std::to_string(a.kampf->zuege) + " Schlaege, " +
                                                           std::to_string(a.kampf->wuerfe) + " Wuerfe"
                                                       : std::string("keiner")));
            gut = gut && bilderMitZug >= 10 && zuege.size() >= 2 && a.kampf && a.kampf->zuege >= 1;
        }
        return gut;
    }));
    add(pruefeMitDaten("KAMPF 7: keine Stelle der Engine-Scheibe erreicht, die als unerreichbar beantwortet ist", fehlt, [z] {
        bool gut = true;
        for (const int i : {z->obi, z->ani}) {
            if (i < 0) { continue; }
            const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
            if (a.kampf && !a.kampf->unerwartet.empty()) {
                gut = false;
                diag::detail("Knopftest: KAMPF 7 " + a.name + ": unerwartet " + a.kampf->unerwartet.front());
            }
        }
        return gut;
    }));
    // --- 3: Weg und Abstand wie im Skript ---
    add(pruefeMitDaten("KAMPF 3: der Ort jeder Figur ist der ihres Wegs (der Kampf verschiebt niemanden); Abstandskurve im Protokoll", fehlt,
                       [z] {
                           if (z->obi < 0 || z->ani < 0) { return false; }
                           const Actor& o = g_app->scene.actors[static_cast<std::size_t>(z->obi)];
                           const Actor& a = g_app->scene.actors[static_cast<std::size_t>(z->ani)];
                           bool gut = true;
                           std::string kurve;
                           float kleinster = 1.0e9F;
                           float groesster = 0.0F;
                           double beiKlein = 0.0;
                           double beiGross = 0.0;
                           const double ende = std::max(g_app->camTrack.durationMs, 1000.0);
                           for (double t = 0.0; t <= ende; t += 250.0) {
                               const ActorState so = o.at(t);
                               const ActorState sa = a.at(t);
                               const float dx = so.pos[0] - sa.pos[0];
                               const float dy = so.pos[1] - sa.pos[1];
                               const float d = std::sqrt(dx * dx + dy * dy);
                               if (d < kleinster) {
                                   kleinster = d;
                                   beiKlein = t;
                               }
                               if (d > groesster) {
                                   groesster = d;
                                   beiGross = t;
                               }
                               if (static_cast<int>(t) % 1000 == 0) {
                                   kurve += std::to_string(static_cast<int>(t)) + ":" + std::to_string(static_cast<int>(d)) + " ";
                               }
                               // der Ort aus dem Weg (wegOrtBei) ist derselbe - der Kampfplan aendert nur Animationen
                               for (const Actor* f : {&o, &a}) {
                                   const ActorState st = f->at(t);
                                   for (const ActorStep& w : f->steps) {
                                       if (w.kind != ActorStep::Kind::WalkTo || !w.lauf || t < w.startMs || t > w.endMs) { continue; }
                                       const NavVec p = ortBei(*w.lauf, t);
                                       gut = gut && std::fabs(p[0] - st.pos[0]) < 0.5F && std::fabs(p[1] - st.pos[1]) < 0.5F;
                                   }
                               }
                           }
                           char zl[320];
                           std::snprintf(zl, sizeof(zl),
                                         "Knopftest: KAMPF 3 Abstand obi2-ani2 je Sekunde (ms:Einheiten): %s| kleinster %.0f bei %.0f ms, "
                                         "groesster %.0f bei %.0f ms, Dauer %.0f ms",
                                         kurve.c_str(), static_cast<double>(kleinster), beiKlein, static_cast<double>(groesster), beiGross, ende);
                           diag::detail(zl);
                           return gut;
                       }));
    // --- 5: der Zustand haengt nicht von der Reihenfolge der Abfragen ab ---
    add(pruefeMitDaten("KAMPF 5: ein Sprung auf der Zeitleiste gibt denselben Zustand wie das Durchspielen", fehlt, [z] {
        if (z->obi < 0) { return false; }
        const Actor& o = g_app->scene.actors[static_cast<std::size_t>(z->obi)];
        std::vector<std::string> der;
        for (double t = 0.0; t <= 4000.0; t += 50.0) {
            const ActorState st = o.at(t);
            der.push_back(st.torsoAnimation + "@" + std::to_string(static_cast<int>(st.torsoStartMs)));
        }
        bool gut = true;
        for (const double t : {3350.0, 150.0, 2700.0, 900.0, 3950.0, 50.0}) {
            const ActorState st = o.at(t);
            const std::string jetzt = st.torsoAnimation + "@" + std::to_string(static_cast<int>(st.torsoStartMs));
            gut = gut && jetzt == der[static_cast<std::size_t>(t / 50.0)];
        }
        return gut;
    }));
    // --- Fotos: die ersten vier Sekunden, alle 100 ms, durch die Kamera der Szene ---
    // Fuer eine weitere Bildfolge (nicht fuer die Pruefungen): BHED_KAMPF_FOTO_SAAT=<n> und BHED_KAMPF_FOTO_SKALA=<1.0 bis 1.5>
    // gelten nur fuer diese Fotos; davor und danach laeuft alles mit Saat 0 und Oberflaeche 1,5. Ohne die Variablen
    // aendert sich nichts.
    add(tu("KAMPF: Saat und Oberflaeche fuer die Fotos", [z] {
        if (!z->daten) { return; }
        if (const char* v = std::getenv("BHED_KAMPF_FOTO_SAAT")) { z->fotoSaat = std::clamp(std::atoi(v), 0, 999999); }
        if (const char* v = std::getenv("BHED_KAMPF_FOTO_SKALA")) {
            z->fotoSkala = std::clamp(static_cast<float>(std::atof(v)), 1.0F, 1.5F);
        }
        if (z->fotoSaat != 0) { kampfSaatSetzen(z->fotoSaat); }
        g_app->uiScale = z->fotoSkala;
    }));
    add(warteBis("KAMPF: Szene fuer die Fotos steht", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(tu("KAMPF: Figuren fuer die Fotos", [z] {
        z->obi = kampftest::figur("obi2");
        z->ani = kampftest::figur("ani2");
    }));
    for (int i = 0; i <= 40; ++i) {
        const double t = i * 100.0;
        add(tu("KAMPF: Zeit " + std::to_string(i * 100) + " ms", [z, t] {
            if (!z->daten) { return; }
            g_app->throughCamera = true;
            g_app->playing = false;
            g_app->playMs = t;
            g_app->mapDirty = true;
        }));
        add(warteBis("KAMPF: gezeichnet", [z] { return !z->daten || !g_app->mapDirty; }, 600));
        char name[32];
        std::snprintf(name, sizeof(name), "kampf_%04d", i * 100);
        add(foto(name));
        add(tu("KAMPF: Klingenabstand messen", [z, t] {
            if (!z->daten) { return; }
            const std::vector<SaberGezeichnet> g = saberGezeichnetesBild();
            for (const SaberGezeichnet& x : g) {
                if (x.figur != z->obi) { continue; }
                for (const SaberGezeichnet& y : g) {
                    if (y.figur != z->ani) { continue; }
                    const float d = kampftest::streckenAbstand(x.wurzel, x.spitze, y.wurzel, y.spitze);
                    if (d < z->klingenNah) {
                        z->klingenNah = d;
                        z->klingenNahMs = t;
                    }
                }
            }
        }));
    }
    add(tu("KAMPF: nach den Fotos zurueck auf Saat 0 und Oberflaeche 1,5", [z] {
        if (!z->daten) { return; }
        if (z->fotoSaat != 0) { kampfSaatSetzen(0); }
        g_app->uiScale = 1.5F;
    }));
    add(warteBis("KAMPF: Szene nach den Fotos steht", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(tu("KAMPF: Figuren nach den Fotos", [z] {
        z->obi = kampftest::figur("obi2");
        z->ani = kampftest::figur("ani2");
    }));
    // --- 2: die Klingen treffen sich ---
    add(pruefeMitDaten("KAMPF 2: wo sich die Klingen beruehren, klirrt es (Klirren zwischen obi2 und ani2); Messzeile im Protokoll", fehlt, [z] {
        const double ende = std::max(g_app->camTrack.durationMs, 1000.0);
        int zahl = 0;
        int frueh = 0;
        double erste = -1.0;
        for (const SaberKlirren& k : saberKlirrenBis(ende)) {
            const bool paar = (k.figur == z->obi && k.gegner == z->ani) || (k.figur == z->ani && k.gegner == z->obi);
            if (!paar) { continue; }
            ++zahl;
            if (k.ms <= 4000.0) { ++frueh; }
            if (erste < 0.0) { erste = k.ms; }
        }
        char zl[260];
        std::snprintf(zl, sizeof(zl),
                      "Knopftest: KAMPF 2 Klirren obi2-ani2 (Saat 0): %d in der ganzen Szene, %d in den ersten vier Sekunden, erstes bei %.0f ms; "
                      "kleinster Klingenabstand in den Fotobildern %.1f bei %.0f ms",
                      zahl, frueh, erste, static_cast<double>(z->klingenNah), z->klingenNahMs);
        diag::detail(zl);
        z->klirren = zahl;
        // Ob sich die Klingen treffen, haengt am gewuerfelten Kampf (die beiden sind nur am Anfang nah genug):
        // die Pruefung gilt ueber mehrere Saaten (2b).
        return true;
    }));
    for (int saat = 1; saat <= 5; ++saat) {
        add(tu("KAMPF: Saat " + std::to_string(saat), [z, saat] {
            if (!z->daten) { return; }
            kampfSaatSetzen(saat);
        }));
        add(warteBis("KAMPF: Szene neu aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
        add(tu("KAMPF: Klirren zaehlen", [z, saat] {
            if (!z->daten) { return; }
            const int o = kampftest::figur("obi2");
            const int a = kampftest::figur("ani2");
            int zahl = 0;
            int folgen = 0;
            std::string liste;
            // Stufe 2 (Punkt 10): nach dem Klirren spielt der Treffende im naechsten Pmove den Abpraller (BOTH_B<n>_...) oder
            // die Ablenkung (BOTH_D<n>_...) - saberKlirrenBis hat den Speicher bis zum Ende gerechnet, die Plaene stehen.
            const auto prall = [](const std::string& t) {
                return t.size() > 7 && t.compare(0, 5, "BOTH_") == 0 && (t[5] == 'B' || t[5] == 'D') && t[6] >= '1' && t[6] <= '9' &&
                       t[7] == '_';
            };
            for (const SaberKlirren& k : saberKlirrenBis(std::max(g_app->camTrack.durationMs, 1000.0))) {
                if (!((k.figur == o && k.gegner == a) || (k.figur == a && k.gegner == o))) { continue; }
                ++zahl;
                const Actor& wer = g_app->scene.actors[static_cast<std::size_t>(k.figur)];
                std::string danach;
                for (double t = k.ms + 25.0; t <= k.ms + 275.0 && danach.empty(); t += 50.0) {
                    const ActorState st = wer.at(t);
                    if (prall(st.torsoAnimation)) { danach = st.torsoAnimation; }
                }
                if (!danach.empty()) { ++folgen; }
                liste += " " + std::to_string(static_cast<int>(k.ms)) + ":" + wer.name + ":" + (danach.empty() ? std::string("-") : danach);
            }
            diag::detail("Knopftest: KAMPF 2b Saat " + std::to_string(saat) + ": " + std::to_string(zahl) + " Klirren obi2-ani2, davon " +
                         std::to_string(folgen) + " mit Abpraller oder Ablenkung des Treffenden danach (Zeit:Figur:Animation)" + liste);
            z->klirren += zahl;
            z->abpraller += folgen;
        }));
    }
    add(pruefeMitDaten("KAMPF 2b: ueber die Saaten 0 bis 5 treffen sich die Klingen mindestens einmal (Klirren zwischen obi2 und ani2)", fehlt,
                       [z] { return z->klirren >= 1; }));
    add(pruefeMitDaten("KAMPF 10: nach einem Klirren spielt der Treffende den Abpraller oder die Ablenkung (ueber die Saaten 1 bis 5 "
                       "mindestens einmal)",
                       fehlt, [z] { return z->abpraller >= 1; }));
    add(tu("KAMPF: zurueck auf Saat 0", [z] {
        if (!z->daten) { return; }
        kampfSaatSetzen(0);
    }));
    add(warteBis("KAMPF: Szene neu aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(tu("KAMPF: Figuren neu suchen", [z] {
        z->obi = kampftest::figur("obi2");
        z->ani = kampftest::figur("ani2");
    }));
    // --- 4: gleiche Saat, gleicher Kampf; andere Variante, anderer Kampf ---
    add(tu("KAMPF: Zuege merken, Szene mit derselben Saat neu bauen", [z] {
        if (!z->daten) { return; }
        z->folge[0] = kampftest::folgeVon(z->obi);
        z->folge[1] = kampftest::folgeVon(z->ani);
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF: Szene neu aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pruefeMitDaten("KAMPF 4a: dieselbe Saat gibt denselben Kampf", fehlt, [z] {
        z->obi = kampftest::figur("obi2");
        z->ani = kampftest::figur("ani2");
        return !z->folge[0].empty() && !z->folge[1].empty() && kampftest::folgeVon(z->obi) == z->folge[0] &&
               kampftest::folgeVon(z->ani) == z->folge[1];
    }));
    add(pruefeMitDaten("KAMPF 4b: die Szene hat einen gewuerfelten Kampf - \"Andere Variante\" ist da", fehlt,
                       [] { return kampfInDerSzene() && g_app->scene.kampfFiguren == 2; }));
    // --- 9 (Nachtrag 2): der Knopf nimmt der Leiste der Zeitleiste nichts weg - bei 1920 und bei 2538 Breite ---
    const auto leiste = [&add, z](bool mit, int nr, int breite, int hoehe, float skala, const char* bild) {
        add(tu(std::string("KAMPF: Fenster ") + std::to_string(breite) + " x " + std::to_string(hoehe) + " fuer die Leiste (" + bild + ")",
               [z, breite, hoehe, skala] {
                   if (!z->daten) { return; }
                   (void)platform::hauptfensterGroesse(breite, hoehe);
                   g_app->uiScale = skala;
                   g_app->playing = false;
                   g_app->playMs = 800.0;
                   g_app->mapDirty = true;
               }));
        add(pause(0.8));
        add(tu(std::string("KAMPF: Leiste merken (") + bild + ")", [z, mit, nr, bild] {
            if (!z->daten) { return; }
            (mit ? z->leisteMit : z->leisteOhne)[nr] = kampftest::leisteSichtbar(bild);
        }));
        add(foto(bild));
    };
    leiste(true, 1, 1942, 1136, 1.0F, "kampf_leiste_1920_mit");
    leiste(true, 0, 2560, 1440, 1.5F, "kampf_leiste_2538_mit");
    add(tu("KAMPF: Andere Variante", [z] {
        if (!z->daten) { return; }
        kampfAndereVariante();
    }));
    add(warteBis("KAMPF: Szene neu aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pruefeMitDaten("KAMPF 4c: die andere Variante ist ein anderer Kampf (Saat 1)", fehlt, [z] {
        z->obi = kampftest::figur("obi2");
        z->ani = kampftest::figur("ani2");
        z->folgeNeu[0] = kampftest::folgeVon(z->obi);
        z->folgeNeu[1] = kampftest::folgeVon(z->ani);
        return g_app->settings.kampfSaat == 1 && !z->folgeNeu[0].empty() && z->folgeNeu[0] != z->folge[0] && z->folgeNeu[1] != z->folge[1];
    }));
    add(tu("KAMPF: zurueck auf Saat 0", [z] {
        if (!z->daten) { return; }
        kampfSaatSetzen(0);
    }));
    add(warteBis("KAMPF: Szene neu aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pruefeMitDaten("KAMPF 4d: zurueck auf der alten Saat ist es wieder der erste Kampf", fehlt, [z] {
        z->obi = kampftest::figur("obi2");
        z->ani = kampftest::figur("ani2");
        return kampftest::folgeVon(z->obi) == z->folge[0] && kampftest::folgeVon(z->ani) == z->folge[1];
    }));
    // --- 8: unter OpenJK ---
    add(tu("KAMPF: Regelwerk OpenJK", [z] {
        if (!z->daten) { return; }
        z->regelVorher = g_app->settings.regelwerk;
        g_app->settings.regelwerk = kRegelwerkOpenJK;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF: Szene unter OpenJK aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 8: unter OpenJK kaempfen beide ebenfalls (Zugwahl von OpenJK), nichts Unerreichbares", fehlt, [z] {
        z->obi = kampftest::figur("obi2");
        z->ani = kampftest::figur("ani2");
        bool gut = z->obi >= 0 && z->ani >= 0;
        for (const int i : {z->obi, z->ani}) {
            if (i < 0) { continue; }
            const Actor& a = g_app->scene.actors[static_cast<std::size_t>(i)];
            diag::detail("Knopftest: KAMPF 8 " + a.name + " unter OpenJK: " +
                         (a.kampf ? std::to_string(a.kampf->zuege) + " Schlaege, " + std::to_string(a.kampf->torso.size()) + " Stuecke" +
                                        (a.kampf->unerwartet.empty() ? std::string() : ", unerwartet " + a.kampf->unerwartet.front())
                                  : std::string("kein Plan")));
            gut = gut && a.kampf && a.kampf->zuege >= 1 && a.kampf->unerwartet.empty();
        }
        return gut && !regelwerkMovieDuels();
    }));
    add(tu("KAMPF: zurueck zum Regelwerk davor", [z] {
        if (!z->daten) { return; }
        g_app->settings.regelwerk = z->regelVorher;
        regelwerkAnwendenJetzt();
        g_app->camTrackValid = false;
        g_app->mapDirty = true;
    }));
    add(warteBis("KAMPF: Szene wieder aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    // --- 6: eine Szene ohne SET_FIRE_WEAPON mit Schwert ---
    add(tu("KAMPF: md_afif/cutscene4_sith oeffnen (einstudierte Zuege, kein SET_FIRE_WEAPON)", [z] {
        if (!z->daten) { return; }
        if (!kampftest::skriptOeffnen("md_afif/cutscene4_sith")) {
            z->daten = false;
            z->grund = "scripts/md_afif/cutscene4_sith (Movie Duels) nicht in den Spielordnern";
        }
    }));
    add(warteBis("KAMPF: Szene aufgebaut", [z] { return !z->daten || (g_app->camTrackValid && !g_app->mapDirty); }, 2400));
    add(pause(0.5));
    add(pruefeMitDaten("KAMPF 6: ohne SET_FIRE_WEAPON mit Schwert kein Kampfplan, kein Knopf", fehlt, [] {
        bool keiner = true;
        for (const Actor& a : g_app->scene.actors) { keiner = keiner && !a.kampf; }
        return keiner && g_app->scene.kampfFiguren == 0 && !kampfInDerSzene();
    }));
    leiste(false, 1, 1942, 1136, 1.0F, "kampf_leiste_1920_ohne");
    leiste(false, 0, 2560, 1440, 1.5F, "kampf_leiste_2538_ohne");
    add(pruefeMitDaten("KAMPF 9: was in der Leiste der Zeitleiste ohne Kampf zu sehen ist, ist es mit Kampf auch (Fenster 2538 und 1920 "
                       "breit); \"Andere Variante\" steht nur mit Kampf in der Leiste",
                       fehlt, [z] {
                           bool gut = true;
                           const std::string knopf = tr(Str::KampfVariante);
                           for (int nr = 0; nr < 2; ++nr) {
                               std::string weg;
                               for (const std::string& l : z->leisteOhne[nr]) {
                                   if (z->leisteMit[nr].count(l) == 0U) { weg += "\"" + l + "\" "; }
                               }
                               const bool knopfMit = z->leisteMit[nr].count(knopf) == 1U;
                               const bool knopfOhne = z->leisteOhne[nr].count(knopf) == 1U;
                               diag::detail(std::string("Knopftest: KAMPF 9 Fenster ") + (nr == 0 ? "2538" : "1920") + " breit: ohne Kampf " +
                                            std::to_string(z->leisteOhne[nr].size()) + " zu sehen, mit Kampf " +
                                            std::to_string(z->leisteMit[nr].size()) + "; mit Kampf verschwunden: " +
                                            (weg.empty() ? std::string("nichts") : weg) + "; \"" + knopf + "\" mit Kampf " +
                                            (knopfMit ? "da" : "nicht da") + ", ohne Kampf " + (knopfOhne ? "da" : "nicht da"));
                               gut = gut && !z->leisteOhne[nr].empty() && weg.empty() && knopfMit && !knopfOhne;
                           }
                           return gut;
                       }));
    kampftest::machtSchritte(s, z);
    kampftest::stossSchritte(s, z);
    kampftest::griffSchritte(s, z);   // KAMPF a4
    kampftest::wutSchritte(s, z);     // KAMPF a5
    kampftest::schussSchritte(s, z);  // KAMPF b1
    kampftest::flugSchritte(s, z);    // KAMPF b2a
    kampftest::b2bSchritte(s, z);     // KAMPF b2b1
    kampftest::c1Schritte(s, z);      // KAMPF c1
    kampftest::c2Schritte(s, z);      // KAMPF c2
    kampftest::c2JkaSchritte(s, z);   // KAMPF c2 (Jedi Academy)
    kampftest::endeSchritte(s, z);    // KAMPF b1b
    add(tu("KAMPF: Fenster und Saat zurueck", [z] {
        g_app->uiScale = z->skala;
        g_app->settings.kampfSaat = z->saatVorher;
    }));
    return s;
}
