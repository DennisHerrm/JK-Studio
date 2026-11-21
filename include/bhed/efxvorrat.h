// efxvorrat.h - EFXGRENZE: der Vorrat der Effekt-Primitive des Spiels (MAX_EFFECTS) und wann ein Effekt ueberhaupt Teilchen anlegt.
//
// Die Vorschau rechnet jedes Teilchen geschlossen zur Zeit (buildEffectMesh). Das Spiel legt Teilchen in Bildern an und hat fuer ALLE
// Effekte zusammen hoechstens 1200 Plaetze. Diese Buchhaltung spielt das Anlegen und Raeumen in Spielbildern nach und sagt der
// Vorschau nur, welche ihrer Teilchen das Spiel gar nicht anlegt oder vorzeitig raeumt ("gestrichen"). Ort, Farbe und Bahn der
// uebrigen bleiben die der Vorschau; streicht die Buchhaltung nichts, bleibt das Bild Byte fuer Byte dasselbe.
//
// Nachgebildet (OpenJK code/cgame, Movie Duels 9 ebenso):
//   * MAX_EFFECTS 1200 (FxPrimitives.h:31, MD9 :31). Im Mehrspieler sind es 1800 (codemp/client/FxPrimitives.h:27) - noch nicht
//     benutzt, JK Studio spielt alle Karten nach den Regeln des Einzelspielers.
//   * FX_AddPrimitive (FxUtil.cpp:387-400, MD9 :395-417): mKillTime = mTime + killTime (ganze ms).
//   * FX_GetValidEffect (FxUtil.cpp:157-186, MD9 :164-198): ist nextValidEffect frei, dieser Platz; sonst der erste freie von Platz 0
//     an; ist keiner frei, FX_FreeMember(&effectList[0]) und Platz 0 ("just trashing the first effect in the list is a poor
//     approach", :181). Bei vollem Vorrat raeumt also jedes neue Primitiv das vorige neue.
//   * FX_FreeMember (FxUtil.cpp:136-146, MD9 :133-154): nextValidEffect = der geraeumte Platz.
//   * FX_Add (FxUtil.cpp:205-244, MD9 :215 ff.): je Bild Platz 0..MAX der Reihe nach; mTime > mKillTime -> frei.
//   * Reihenfolge je Bild: erst die Ereignisse (PlayEffect, FxScheduler.cpp:1116-1293: cullrange vom Auge :1166-1173, count je
//     Gruppe, Verzoegerung < 1 sofort angelegt :1199-1211, sonst vorn in den Zeitplan :1270), dann AddScheduledEffects (:1353-1450,
//     die Liste von vorn, faellig bei mStartTime <= mTime), zuletzt FX_Add (:1447) - neue Primitive entstehen VOR dem Freigeben.
//   * Im Vorrat: Particle, Line, Tail, Electricity, Cylinder, Emitter, OrientedParticle, Light, Flash (CreateEffect,
//     FxScheduler.cpp:1690-1960); nicht Sound, Decal (eigener Markenspeicher), FxRunner, CameraShake.
//   * Ein fx_runner spielt ueber ein Ereignis (EV_PLAY_EFFECT, g_fx.cpp:64), das der Client nur fuer Entities in seinem
//     Schnappschuss sieht (SV_AddEntitiesVisibleFromPoint, code/server/sv_snapshot.cpp:342-490: PVS, Gebiete; im Kameramodus vom
//     Ort der Kamera, :551) - Kasten +-32 (FX_ENT_RADIUS, g_fx.cpp:29/268) und +1 von SV_LinkEntity.
//   * Bildtakt com_maxfps 125 = 8 ms (shared/sys/sys_main.cpp:162).
// Abweichungen, mit Absicht oder offen:
//   * Die Durchgaenge eines Laeufers sind die der Vorschau (delay + random/2, nicht das 50-ms-Raster des Servers und nicht je think
//     neu gewuerfelt) - sonst waeren es nicht dieselben Teilchen.
//   * Innerhalb einer Gruppe legt das Spiel in der Reihenfolge der Wuerfe an, die Vorschau kennt nur den nach der Zeit geordneten
//     Plan (efx::sim::schedule) - hier: Gruppe fuer Gruppe, darin nach dem Plan.
//   * Geraeumte Teilchen mit deathFx spielen ihn im Spiel beim Raeumen (CParticle::Die, FxPrimitives.cpp:102-114) - nicht
//     nachgebildet. Tod vor der Zeit (killOnImpact, Update() == false) ebenso nicht.
//
//   Copyright (C) 2026 BehavEd-Remake contributors. GPL v2 (LICENSE).
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

#include "bhed/efx/effect.h"
#include "bhed/efxdraw.h"

namespace bhed {

inline constexpr int kEffektVorratSp = 1200;   // MAX_EFFECTS, code/cgame/FxPrimitives.h:31
inline constexpr int kEffektVorratMp = 1800;   // codemp/client/FxPrimitives.h:27 (offen: Mehrspieler)
inline constexpr int kEffektBildMs = 8;        // com_maxfps 125
inline constexpr float kFxRunnerKasten = 33.0F;   // FX_ENT_RADIUS 32 + 1 (SV_LinkEntity: absmin/absmax)

// Legt CreateEffect fuer diese Art ein Primitiv im Vorrat an?
[[nodiscard]] bool kommtInVorrat(efx::PrimitiveType t) noexcept;

// Ein Effekt, den die Vorschau abspielt.
struct VorratQuelle {
    EffectInstance inst;            // wie die Vorschau ihn abspielt; inst.effect muss leben, solange die Buchhaltung ihn kennt
    std::uint64_t schluessel = 0;   // stabil ueber alle Bilder (die Vorschau fragt damit nach); doppelte zaehlen einmal
    bool laeufer = true;            // fx_runner: sein Ereignis nur, wenn er im Schnappschuss ist; sonst immer
};

struct VorratWelt {
    // Das Auge zur Zeit ms (Ort des Schnappschusses und cg.refdef.vieworg fuer cullrange). Pflicht.
    std::function<void(double ms, float auge[3])> auge;
    // Kaeme eine Entity mit diesem Kasten zur Zeit ms in den Schnappschuss? Leer: immer (z. B. ohne Sichttabelle).
    std::function<bool(const float auge[3], const float absmin[3], const float absmax[3], double ms)> imSchnappschuss;
    // Effekte, die erst unterwegs entstehen (Schuesse, Schwerteffekte): alle mit inst.startMs in [vonMs, bisMs). Leer: keine.
    std::function<void(double vonMs, double bisMs, std::vector<VorratQuelle>& neu)> neueQuellen;
};

// Die Sicht des Servers fuer VorratWelt::imSchnappschuss: bhed::kastenImSnapshot mit der Sichttabelle der Karte und ihren
// Gebietsportalen (beide muessen leben, solange die Welt benutzt wird; portale nullptr: Gebiete ungeprueft).
struct BspGeometry;
class AreaPortale;
[[nodiscard]] std::function<bool(const float auge[3], const float absmin[3], const float absmax[3], double ms)> vorratSichtDerKarte(
    const BspGeometry& geo, const AreaPortale* portale);

struct VorratEinstellung {
    int plaetze = kEffektVorratSp;
    int bildMs = kEffektBildMs;
    int zwischenMs = 1000;                         // ein Zwischenstand je so viele ms Zeitleiste
    bool pvs = true;
    bool cullrange = true;
    double nachlaufMs = 0.0;                       // Gestrichenes so lange nach seinem Ende merken (Folgeeffekte fragen spaeter)
    // Erst ab hier nachspielen (leerer Vorrat): fuer Ansichten mit Wanduhr (Spielbild, Karten-Editor), deren Zeit schon weit ist.
    // Durchgaenge davor kennt die Buchhaltung nicht - ihre Teilchen sind nicht gestrichen.
    double anfangMs = 0.0;
    std::size_t zwischenHoechstBytes = 64U << 20U;   // darueber werden die Zwischenstaende ausgeduennt
};

struct VorratZahlen {
    double ms = -1.0;                  // Zeit des zuletzt gerechneten Bilds (-1: keins)
    int aktiv = 0;                     // activeFx
    std::size_t angelegt = 0;
    std::size_t geraeumt = 0;          // vorzeitig (Vorrat voll)
    std::size_t ereignisse = 0;
    std::size_t ausserhalb = 0;        // Ereignisse ausserhalb des Schnappschusses
    std::size_t weggeschnitten = 0;    // Primitive, die cullrange nicht anlegen liess
    std::size_t bilder = 0;
    std::size_t bilderVoll = 0;        // Bilder, in denen geraeumt wurde
    bool vollImLetztenBild = false;
    // Primitive, die das Spiel jetzt ohne Vorrat haette: angelegt (auch die spaeter geraeumten), bis zu ihrem Ende in der Vorschau
    std::size_t gewollt = 0;
};

class EffektVorrat {
public:
    EffektVorrat();
    ~EffektVorrat();
    EffektVorrat(const EffektVorrat&) = delete;
    EffektVorrat& operator=(const EffektVorrat&) = delete;

    // Alles auf den Anfang (Zeit 0, leerer Vorrat, keine Zwischenstaende). `laeufer`: die Effekte, die von Anfang an bekannt sind.
    void einrichten(std::vector<VorratQuelle> laeufer, VorratWelt welt, VorratEinstellung e = {});
    // Den Stand auf das letzte Spielbild <= ms bringen: vorwaerts Bild fuer Bild, rueckwaerts ueber den naechsten Zwischenstand.
    void bis(double ms);

    // -1: nicht in der Buchhaltung (dann ist nichts davon gestrichen)
    [[nodiscard]] int quelle(std::uint64_t schluessel) const;
    // Spielt dieser Durchgang (durchgangMs wie in der Vorschau) nicht (ausserhalb des Schnappschusses)?
    [[nodiscard]] bool durchgangGestrichen(int quelle, double durchgangMs) const;
    // Gibt es das Teilchen Nummer `nummer` (Stelle im Plan des Durchgangs) im Spiel zum jetzigen Stand nicht - nicht gespielt,
    // von cullrange weggelassen oder vorzeitig geraeumt? Was die Buchhaltung noch nicht angelegt hat, ist nicht gestrichen.
    [[nodiscard]] bool teilchenGestrichen(int quelle, double durchgangMs, std::size_t nummer) const;

    [[nodiscard]] const VorratZahlen& zahlen() const;
    [[nodiscard]] std::size_t quellen() const;
    [[nodiscard]] const VorratQuelle& quelleBei(int quelle) const;
    [[nodiscard]] int lebendVon(int quelle) const;   // Primitive dieser Quelle jetzt im Vorrat
    [[nodiscard]] int gewolltVon(int quelle) const;  // ... und ohne Vorrat (VorratZahlen::gewollt je Quelle)
    // Fuer Pruefungen: der Platz eines Teilchens im Vorrat (-1: nicht drin), Zahl der Zwischenstaende, nachgerechnete Bilder seit
    // dem Einrichten.
    [[nodiscard]] int platzVon(int quelle, double durchgangMs, std::size_t nummer) const;
    [[nodiscard]] std::size_t zwischenstaende() const;
    [[nodiscard]] std::size_t nachgerechnet() const;

private:
    struct Innen;
    std::unique_ptr<Innen> d_;
};

}  // namespace bhed
