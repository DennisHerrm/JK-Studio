// app_karte_modelle.cpp - Karten-Editor: die Modelle der misc_model-
// Entitaeten aus dem Dateisystem des Spiels (ModelCache, ModelResource).
//
// Portiert aus NetRadiant-Custom 20260114: radiant/referencecache.cpp:182-202
// (ModelResource_load: "Loaded Model:", "Model load failed:"), 280-305
// ("Model type not supported:"), 655-665 (RefreshReferences,
// FlushReferences: Map_Free leert die Ablage), plugins/entity/model.h:58-63
// (EModel::modelChanged: PathCleaned), plugins/entity/miscmodel.cpp:241-249
// (der Schluessel aus der Klasse, miscmodel_key), q3map2 model.cpp:1571-1572
// ("_skin" vor "skin") und 1227-1280 (die .skin-Datei).
//
//   Copyright (C) 1999-2006 Id Software, Inc. and contributors.
//   For a list of contributors, see the accompanying CONTRIBUTORS file.
//   This file is part of GtkRadiant.
//
//   GtkRadiant is free software; you can redistribute it and/or modify it under
//   the terms of the GNU General Public License as published by the Free
//   Software Foundation; either version 2 of the License, or (at your option)
//   any later version. GtkRadiant is distributed in the hope that it will be
//   useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
//   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
//   Public License for more details (LICENSE).
#include "karteneditor.h"

#include "app_internal.h"
#include "karte_tempo6.h"

#include "bhed/karte/eklasse.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace bhed::gui::karteneditor {

namespace {

std::string bereinigt(std::string s) {   // PathCleaned
    std::replace(s.begin(), s.end(), '\\', '/');
    return s;
}

std::string klein(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

class KartenModelle final : public karte::ModellQuelle {
public:
    [[nodiscard]] karte::ModellAnsicht ansicht(const karte::Entitaet& e) const override {
        // MRESTE Teil 4: misc_model_ghoul wie im Spiel - G2API_InitGhoul2Model ohne Haut (g_misc_model.cpp:184-185 OpenJK), also
        // Bild 0 der GLA und die Shader der Datei wie ein .glm-model2 (nachPfad), keine model_default.skin
        if (klein(e.klassenname()) == "misc_model_ghoul") { return nachPfad(modellPfad(e)); }
        karte::ModellAnsicht a;
        a.modell = modell(modellPfad(e));
        a.shader = shaderNachSkin(e, *a.modell);
        return a;
    }

    [[nodiscard]] static std::string modellPfad(const karte::Entitaet& e) {
        const karte::EntitaetsKlasse* kl = e.klasse();
        const std::string schluessel = kl != nullptr && !kl->miscmodelKey.empty() ? kl->miscmodelKey : std::string("model");
        return bereinigt(e.wert(schluessel));
    }

    // InsertModel (q3map2 model.cpp:1227-1301): je Flaeche der Shader nach der .skin-Datei und _remap
    [[nodiscard]] std::vector<std::string> shaderNachSkin(const karte::Entitaet& e, const karte::Modell& m) const {
        const std::string pfad = modellPfad(e);
        // q3map2: e.read_keyvalue( skin, "_skin", "skin" )
        const std::string skin = !e.wert("_skin").empty() ? e.wert("_skin") : e.wert("skin");
        const karte::Umbenennungen* sk = skin.empty() || pfad.empty() ? nullptr : &skinFuer(karte::skinDateiName(pfad, skin));
        std::vector<std::string> v;
        for (const karte::ModellFlaeche& f : m.flaechen) {
            std::string name = f.shader;
            if (sk != nullptr && !sk->empty()) {   // handle .skin file
                const auto it = std::find_if(sk->begin(), sk->end(), [&](const auto& u) { return klein(u.first) == klein(f.shader); });
                name = it != sk->end() ? it->second : std::string();   // not mapping -> weg
            }
            if (!name.empty()) {   // handle shader remapping (getRemap)
                const std::string r = karte::remapFuer(e, name);
                if (!r.empty()) { name = r; }
            }
            v.push_back(name);
        }
        return v;
    }

    // ModelNode::setModel im Modell-Browser: das Modell ohne Skin und _remap
    [[nodiscard]] bool ursprungsShader(const std::string& shader) const override {
        const Editor& ed = editor();
        const auto& sp = ed.karteSpiel ? ed.karteSpiel : ed.spiel;   // wie surfaceparmsVon (app_karte_spielen.cpp)
        const karte::ShaderEintrag* se = sp ? sp->inventar.shaderFinden(shader) : nullptr;
        return se != nullptr && std::find(se->surfaceparms.begin(), se->surfaceparms.end(), "origin") != se->surfaceparms.end();
    }

    [[nodiscard]] karte::ModellAnsicht nachPfad(const std::string& pfad) const override {
        karte::ModellAnsicht a;
        const std::string p = bereinigt(pfad);
        a.modell = istGlm(p) ? ghoul2ImSpiel(p) : modell(p);
        for (const karte::ModellFlaeche& f : a.modell->flaechen) { a.shader.push_back(f.shader); }
        return a;
    }

    void leeren() {   // FlushReferences / ModelCache_clear
        std::lock_guard<std::mutex> l(m_sperre);
        m_modelle.clear();
        m_skins.clear();
    }

    // TEMPO6 (Modell-Browser): der Schluessel eines Pfads in der Ablage (wie nachPfad), ob er schon da ist, das Lesen ohne Ablage (im
    // Arbeitsfaden; dieselben Leser und Meldungen wie modell() / ghoul2ImSpiel()) und das Einsetzen im Hauptfaden - gibt die Meldungen
    // aus wie das Laden selbst; war das Modell inzwischen schon da, bleibt es (wie ein zweites nachPfad).
    [[nodiscard]] static std::string ablageSchluessel(const std::string& pfad) {
        const std::string p = bereinigt(pfad);
        return istGlm(p) ? kGhoul2Vorsatz + p : p;
    }
    [[nodiscard]] bool da(const std::string& pfad) const {
        std::lock_guard<std::mutex> l(m_sperre);
        return m_modelle.count(ablageSchluessel(pfad)) != 0U;
    }
    [[nodiscard]] static ModellVorab vorlesen(const std::shared_ptr<Spielkontext>& spiel, const std::string& pfad) {
        ModellVorab v;
        v.schluessel = ablageSchluessel(pfad);
        const std::string p = bereinigt(pfad);
        v.modell = istGlm(p) ? ghoul2Lesen(*spiel, p, v.meldungen) : lesen(*spiel, p, v.meldungen);
        return v;
    }
    void einsetzen(ModellVorab&& v) const {
        std::lock_guard<std::mutex> l(m_sperre);
        if (m_modelle.count(v.schluessel) != 0U) { return; }
        melden(v.meldungen);
        m_modelle.emplace(v.schluessel, std::make_shared<karte::Modell>(std::move(v.modell)));
    }

    void testSetzen(const std::string& pfad, std::shared_ptr<const karte::Modell> m) {   // TEMPO6 (Selbsttest B23)
        std::lock_guard<std::mutex> l(m_sperre);
        m_modelle.erase(ablageSchluessel(pfad));
        if (m) { m_modelle.emplace(ablageSchluessel(pfad), std::move(m)); }
    }

    void vergessen(const std::string& pfad) {   // rc609 M0
        std::lock_guard<std::mutex> l(m_sperre);
        m_modelle.erase(bereinigt(pfad));
        m_modelle.erase(kGhoul2Vorsatz + bereinigt(pfad));
    }

private:
    static constexpr const char* kGhoul2Vorsatz = "model2|";

    [[nodiscard]] static bool istGlm(const std::string& p) { return p.size() > 4 && klein(p.substr(p.size() - 4)) == ".glm"; }

    // TEMPO6: die Meldungen eines Ladens (true: Fehler) in ihrer Reihenfolge - der Hauptfaden gibt sie aus
    static void melden(const std::vector<std::pair<bool, std::string>>& meldungen) {
        for (const auto& [istFehler, text] : meldungen) {
            if (istFehler) {
                fehler(text);
            } else {
                ausgabe(text);
            }
        }
    }

    // MRESTE 4 / TEMPO6: das .glm als model2 lesen, ohne Ablage (ghoul2ImSpiel; auch im Arbeitsfaden)
    [[nodiscard]] static karte::Modell ghoul2Lesen(Spielkontext& spiel, const std::string& pfad, std::vector<std::pair<bool, std::string>>& meldungen) {
        karte::Modell ergebnis = karte::nullModell();
        std::string bytes;
        if (spiel.fs.dateiLesen(pfad, bytes)) {
            karte::Modell neu;
            std::string fehlerText;
            if (karte::glmLesenImSpiel(bytes, [&spiel](const std::string& p, std::string& b) { return spiel.fs.dateiLesen(p, b); }, neu, &fehlerText)) {
                meldungen.emplace_back(false, "Loaded Model: \"" + pfad + "\"");
                ergebnis = std::move(neu);
            } else {
                meldungen.emplace_back(true, "Model load failed: \"" + pfad + "\" " + fehlerText);
            }
        } else {
            meldungen.emplace_back(true, "Model load failed: \"" + pfad + "\"");
        }
        return ergebnis;
    }

    // ModelResource_load / TEMPO6: das Modell lesen, ohne Ablage (modell(); auch im Arbeitsfaden)
    [[nodiscard]] static karte::Modell lesen(Spielkontext& spiel, const std::string& pfad, std::vector<std::pair<bool, std::string>>& meldungen) {
        karte::Modell ergebnis = karte::nullModell();
        if (pfad.empty()) { return ergebnis; }
        if (!karte::modellArtBekannt(pfad)) {
            meldungen.emplace_back(true, "Model type not supported: \"" + pfad + "\"");
            return ergebnis;
        }
        std::string bytes;
        if (!spiel.fs.dateiLesen(pfad, bytes)) {
            meldungen.emplace_back(true, "Model load failed: \"" + pfad + "\"");
            return ergebnis;
        }
        meldungen.emplace_back(false, "Loaded Model: \"" + pfad + "\"");
        karte::Modell neu;
        const std::size_t punkt = pfad.find_last_of('.');
        const std::string ende = klein(pfad.substr(punkt));   // modellArtBekannt: es gibt eine Endung
        bool ok = false;
        if (ende == ".md3") {
            ok = karte::md3Lesen(bytes, neu);
        } else if (karte::modellArtAssimp(pfad)) {   // rc609 KEMD: NRC assmodel, q3map2 LoadModel
            std::string fehlerText;
            ok = karte::assimpLesen(pfad, [&spiel](const std::string& p, std::string& b) { return spiel.fs.dateiLesen(p, b); }, neu, &fehlerText);
            if (!ok && !fehlerText.empty()) { meldungen.emplace_back(true, fehlerText); }
        } else if (ende == ".ase") {
            std::string fehlerText;
            ok = karte::aseLesen(bytes, pfad, neu, &fehlerText);
            if (!ok && !fehlerText.empty()) { meldungen.emplace_back(true, fehlerText); }   // PICO_ERROR
        } else {   // .glm in der Grundhaltung mit model_default.skin (wie im Spiel)
            std::string skin;
            (void)spiel.fs.textLesen(pfad.substr(0, pfad.find_last_of('/') + 1) + "model_default.skin", skin);
            ok = karte::glmLesen(bytes, skin, neu);
        }
        if (ok) { ergebnis = std::move(neu); }
        return ergebnis;
    }

    // MRESTE 4: ein .glm als model2 eines Movers - so, wie das Spiel es zeichnet (karte::glmLesenImSpiel: Bild 0 der GLA,
    // Shader der Datei), nicht in der Grundhaltung mit model_default.skin wie ein misc_model des Editors.
    [[nodiscard]] std::shared_ptr<const karte::Modell> ghoul2ImSpiel(const std::string& pfad) const {
        std::lock_guard<std::mutex> l(m_sperre);
        const std::string schluessel = kGhoul2Vorsatz + pfad;
        const auto it = m_modelle.find(schluessel);
        if (it != m_modelle.end()) { return it->second; }
        const std::shared_ptr<Spielkontext>& spiel = editor().karteSpiel;
        if (!spiel) { return std::make_shared<karte::Modell>(karte::nullModell()); }   // noch kein Spiel: nicht merken
        std::vector<std::pair<bool, std::string>> meldungen;
        auto m = std::make_shared<karte::Modell>(ghoul2Lesen(*spiel, pfad, meldungen));
        melden(meldungen);
        m_modelle.emplace(schluessel, m);
        return m;
    }

    // ModelResource_load ueber das Dateisystem des Spiels
    [[nodiscard]] std::shared_ptr<const karte::Modell> modell(const std::string& pfad) const {
        std::lock_guard<std::mutex> l(m_sperre);
        const auto it = m_modelle.find(pfad);
        if (it != m_modelle.end()) { return it->second; }
        const std::shared_ptr<Spielkontext>& spiel = editor().karteSpiel;
        if (!spiel) { return std::make_shared<karte::Modell>(karte::nullModell()); }   // noch kein Spiel: nicht merken
        std::vector<std::pair<bool, std::string>> meldungen;
        auto m = std::make_shared<karte::Modell>(lesen(*spiel, pfad, meldungen));
        melden(meldungen);
        m_modelle.emplace(pfad, m);
        return m;
    }

    [[nodiscard]] const karte::Umbenennungen& skinFuer(const std::string& datei) const {
        std::lock_guard<std::mutex> l(m_sperre);
        auto it = m_skins.find(datei);
        if (it != m_skins.end()) { return it->second; }
        karte::Umbenennungen u;
        const std::shared_ptr<Spielkontext>& spiel = editor().karteSpiel;
        std::string text;
        if (spiel && spiel->fs.textLesen(datei, text)) { u = karte::skinLesen(text); }
        return m_skins.emplace(datei, std::move(u)).first->second;
    }

    mutable std::mutex m_sperre;
    mutable std::map<std::string, std::shared_ptr<const karte::Modell>> m_modelle;
    mutable std::map<std::string, karte::Umbenennungen> m_skins;
};

KartenModelle& ablage() {
    static KartenModelle m;
    return m;
}

}  // namespace

const karte::ModellQuelle& kartenModelle() { return ablage(); }

karte::ModellAnsicht kartenModellPfad(const std::string& pfad) { return ablage().nachPfad(pfad); }

std::string kartenModellSchluessel(const karte::Entitaet& e) { return KartenModelle::modellPfad(e); }

std::vector<std::string> kartenModellShader(const karte::Entitaet& e, const karte::Modell& m) { return ablage().shaderNachSkin(e, m); }

bool kartenModellDa(const std::string& pfad) { return ablage().da(pfad); }
ModellVorab kartenModellVorlesen(const std::shared_ptr<Spielkontext>& spiel, const std::string& pfad) { return KartenModelle::vorlesen(spiel, pfad); }
void kartenModellEinsetzen(ModellVorab&& v) { ablage().einsetzen(std::move(v)); }
void kartenModellTestSetzen(const std::string& pfad, std::shared_ptr<const karte::Modell> modell) { ablage().testSetzen(pfad, std::move(modell)); }

void modelleLeeren() {   // FlushReferences
    ablage().leeren();
    ++editor().sichtStand;
    ++editor().neuGeladen;
}

void modellVergessen(const std::string& pfad) {
    ablage().vergessen(pfad);
    ++editor().sichtStand;
    ++editor().neuGeladen;
}

}  // namespace bhed::gui::karteneditor
