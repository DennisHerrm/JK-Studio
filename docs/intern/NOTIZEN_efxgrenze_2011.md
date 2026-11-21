# EFXGRENZE: der Vorrat von 1200 Effekt-Primitiven wie im Spiel - Schritt 1 (Plan)

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_efxgrenze.md` (20.11.2026), Worktree `Y:\p_ap8`, Zweig `p_efxgrenze`, Basis a35dc38e7
(BILDSPEICHER). Werkzeuge `Y:\werkzeuge\efxgrenze` (`UEBERGABE.md` dort). Opus 5.5. Schritt 1: messen, Spielquelle lesen,
Moeglichkeiten, Empfehlung - am Programmverhalten nichts geaendert (nur ein Messteil im Selbsttest, Abschnitt 4).

## 1. Ergebnis zuerst

- Der Vorrat ist auf den meisten Karten NICHT der groesste Unterschied zum Spiel. Groesser ist, dass die Vorschau jeden fx_runner
  abspielt, auch ausserhalb des PVS (das Spiel schickt sein Ereignis nicht), und dass Mission-Vorschau und Spielbild `cullrange`
  nicht auswerten. kor1 (292 env/small_fire): Vorschau 5110 lebende Primitive, Spiel je nach Ort 40-315 - der Vorrat wird dort nie
  voll.
- Voll wird der Vorrat dort, wo viele langlebige Rauchlaeufer gleichzeitig im PVS stehen: md_extra (42 black_smoke2, alle von ueberall
  sichtbar): in 92 % der Bilder voll, es bleiben 24 % der Teilchen. duel_mos_espa (Movie Duels): an 23 (Gebietsportale zu) bis 29
  (offen) von 38 Orten voll, dort bleiben 23-67 % der Teilchen; vom Feuer bleiben am ersten Startpunkt nur 6 % (Rauch 35 %) - wer lange lebt, haelt den Platz.
- Die Buchhaltung des Vorrats in Spielbildern kostet 6-22 us je 8-ms-Bild (ein Faden, schwerste Karte); 60 s nachspielen ~0,15 s.

## 2. Wie das Spiel es macht (OpenJK = Y:/werkzeuge/sp_af9c/m3/ojq/src, MD9 = Y:/werkzeuge/sp_654alt/md9, cb841d7)

Vorrat
- `MAX_EFFECTS` 1200 im Einzelspieler: OpenJK code/cgame/FxPrimitives.h:31, MD9 code/cgame/FxPrimitives.h:31. Im Mehrspieler
  1800: OpenJK codemp/client/FxPrimitives.h:27, MD9 codemp/client/FxPrimitives.h:27.
- `FX_AddPrimitive` (OpenJK code/cgame/FxUtil.cpp:387-400, MD9 :395-417): Platz von `FX_GetValidEffect`, mKillTime = mTime + killTime.
- `FX_GetValidEffect` (OpenJK :157-186, MD9 :164-198): ist `nextValidEffect` frei, dieser Platz; sonst der erste freie von Platz 0
  an; ist keiner frei, `FX_FreeMember(&effectList[0])` ("just trashing the first effect in the list is a poor approach", :181) und
  Platz 0. Folge: bei vollem Vorrat raeumt jedes neue Primitiv das vorige neue (es steht dann auf Platz 0) - von den neuen eines
  Bilds bleibt nur das letzte, bis Platz 0 wieder geraeumt wird. Plaetze werden nur frei, wenn Primitive regulaer sterben. Wer lange
  lebt, haelt seinen Platz; kurzlebige Teilchen (Feuer, Funken) bekommen kaum noch einen.
- `FX_FreeMember` (OpenJK :136-146, MD9 :133-154): `mEffect->Die()` - ein Teilchen mit deathFx spielt ihn auch, wenn es geraeumt wird
  (CParticle::Die, OpenJK code/cgame/FxPrimitives.cpp:102-114) -, `nextValidEffect = obj`.
- `FX_Add` (OpenJK :205-244, MD9 :215-...): je Bild Platz 0..1199 der Reihe nach; `theFxHelper.mTime > ef->mKillTime` (:227, MD9 :237)
  oder `Update() == false` (killOnImpact usw.) -> FX_FreeMember.
- Im Vorrat sind Particle, Line, Tail, Electricity, Cylinder, Emitter, OrientedParticle, Light, Flash (CreateEffect, OpenJK
  code/cgame/FxScheduler.cpp:1690-1960); nicht Sound, Decal (CG_ImpactMark, eigener Markenspeicher), FxRunner (spielt nur einen
  Effekt), CameraShake.

Reihenfolge in einem Bild (cg_view.cpp OpenJK :2205)
- Ereignisse der Schnappschuesse (CG_CheckEvents -> cg_event.cpp:808-838 EV_PLAY_EFFECT -> PlayEffect): je Primitiv-Gruppe `cullrange`
  vom Auge (FxScheduler.cpp:1166-1173, MD9 :1174-1176), count; Verzoegerung < 1 sofort angelegt (:1199-1211, MD9 :1210), sonst vorn in
  den Zeitplan (`mFxSchedule.push_front`, :1270, MD9 :1277).
- `AddScheduledEffects` (OpenJK :1353-1450, MD9 :1360-1507): AddLoopedEffects, dann die Liste von vorn (zuletzt geplante zuerst), was
  faellig ist (mStartTime <= mTime), wird angelegt; danach `FX_Add` (:1447, MD9 :1506). Neue Primitive entstehen also, BEVOR die
  abgelaufenen desselben Bilds frei werden.
- Bildtakt com_maxfps 125 = 8 ms (OpenJK shared/sys/sys_main.cpp:162), Server sv_fps 20 = 50 ms (code/server/sv_init.cpp:397).

Wann ein fx_runner spielt (Einzelspieler)
- SP_fx_runner (OpenJK code/game/g_fx.cpp:234-270): nextthink +400, Kasten +-32 (FX_ENT_RADIUS :29, :268), gelinkt; fx_runner_link
  (:162-231): ohne STARTOFF/ONESHOT nextthink +200 (:223); fx_runner_think (:56-96): `G_AddEvent( ent, EV_PLAY_EFFECT )` (:64),
  nextthink = level.time + delay + Q_flrand * random (:70). MD9 g_fx.cpp:58-...: :66, :73 gleich.
- Der Client sieht das Ereignis nur, wenn die Entity in seinem Schnappschuss ist: SV_AddEntitiesVisibleFromPoint (OpenJK
  code/server/sv_snapshot.cpp:342-490): SVF_BROADCAST immer (:417), isPortalEnt immer (:423), sonst Gebiete verbunden (Tueren,
  :443-449) und ein Cluster des Kastens im PVS des Auges (:461-475). Das Auge ist im Kameramodus die Kamera (CG_CAMERA_POS, :551),
  sonst der Spieler (origin + viewheight). fx_runner_use setzt bei Portal-Entities SVF_BROADCAST (g_fx.cpp:99-104). Ereignisse
  bleiben 300 ms an der Entity (EVENT_VALID_MSEC, code/game/g_local.h:44, g_main.cpp:1947).
- Mehrspieler (fuer JKA-MP-Karten): fx_runner ist ET_FX, der Client spielt den Effekt selbst fuer jede Entity im Schnappschuss mit
  eigener Uhr (CG_FX, codemp/cgame/cg_ents.c:3208-3279; codemp/game/g_misc.c:2314-2541).

## 3. Was die Vorschau heute macht

- Geschlossen zur Zeit (`buildEffectMesh` -> `baueEffekte`, src/efxdraw.cpp): jedes Teilchen jedes Durchgangs lebt von Geburt bis
  Geburt + life. Kein gemeinsamer Vorrat; je Laeufer hoechstens 64 Durchgaenge (`durchgaenge`), je Instanz 2000 Vierecke
  (`kMaxQuadsPerEffect`, include/bhed/efxdraw.h:303), Folgeeffekte 8 Stufen / 1200 Instanzen (:339-340).
- Kein PVS fuer das Abspielen: jeder Laeufer spielt immer (Karten-Editor `fxLaeuferBauen` gui/app_karte_echtfx.inc:238-301, Vorschau und
  Spielbild `fxRunnerAus` gui/app_view3d_spiel.inc:1305-1438). Die Mission-Vorschau hat eine Sichtbarkeitstabelle, nutzt sie aber nur
  (abgeschaltet) zum Weglassen beim Zeichnen (`EffectCull::sichtTabelle`).
- `cullrange`: nur die Echtzeit-Ansicht des Karten-Editors wertet es aus (`fxNachAbstand`, gui/app_karte_echtfx.inc:183-207, mit dem
  Auge des Bilds); Mission-Vorschau und Spielbild nicht (include/bhed/efxdraw.h Kopf, "cullrange wird nicht ausgewertet").
- Betroffen: Echtzeit-Ansicht des Karten-Editors (`echtEffekteZeichnen`), Spielbild der Karte (`effektNetzBauen`,
  gui/app_karte_spielbild.cpp:183-210), Mission-Vorschau (`baueEffektNetz`, gui/app_view3d_bedienung.inc:2376-2468).

## 4. Messwerkzeug

- `Y:\werkzeuge\efxgrenze\messung\efxvorrat.cpp` (nicht im Repo; eigenes CMake-Projekt gegen `build/Release/bhed_core.lib` dieses
  Worktrees). Laeufer wie `fxRunnerAus`; Durchgaenge, Plaene, Samen und Lebensdauern aus src/efxdraw.cpp abgeschrieben (`durchgaenge`,
  `planSamen`, `teilchenSamen`, `lebensdauerVorab`). Gegenprobe `--pruefen`: die Zahl lebender Teilchen gleich `gezogen` von
  `buildEffectMesh` zu 1, 5, 10, 30, 60 s - auf allen 12 Karten gleich (duel_mos_espa mit JKA-base-Effekten 6463/6460 wie ECHTFX).
- Das Spiel nachgespielt: 8-ms-Bilder; je Durchgang ein Ereignis, gespielt nur, wenn der Laeufer im Schnappschuss ist
  (`bhed::kastenImSnapshot`, Kasten +-33, Gebietsportale am Anfang zu bzw. alle offen); cullrange vom Auge; Reihenfolge
  Ereignisse -> Zeitplan von vorn -> FX_Add; FX_GetValidEffect/FX_FreeMember wie oben. "gewollt" = dasselbe ohne Vorrat.
  Nicht nachgebildet: Folgeeffekte (auf den Messkarten nur 2 Laeufer mit rockfall), Tod vor der Zeit (killOnImpact), das 50-ms-Raster
  des Servers und die Streuung von `random` (die Durchgaenge sind die der Vorschau), Portal-Entities des Himmelsportals.
- Augen: die Startpunkte (info_player_*, +36) und 30 Orte gleichmaessig aus waypoint/NPC_* (ohne solche: 64 Einheiten neben den
  Laeufern), je 60 s, ausgewertet ab 10 s.
- Messteil fuer Zwischensequenzen (nur Selbsttest): `BHED_TEIL13C_NUR=efxbahn` (gui/selbsttest_teil13c.inc) schreibt je 8 ms die
  Kamera (`camStateAt`) und die Effekte der Vorschau (Laeufer samt use-Starts, Schuesse, Schwerteffekte) in eine Datei;
  `efxvorrat --szene` spielt sie nach.

## 5. Messung (Movie Duels 9 = MD vor base; JKA = Steam base)

| Karte | Vorschau (alle Laeufer, Mittel) | Spiel gewollt je Ort: Median / Max (Portale zu; offen) | Vorrat voll an Orten | Bilder voll: Median / Max | vom Gewollten bleiben |
|---|---|---|---|---|---|
| md_extra (MD, 42 black_smoke2) | 5078 | 5081 / 5081 (ebenso) | 31 von 31 | 92 % / 92 %, bis 4,6 s am Stueck | 24 % |
| duel_mos_espa (MD, 166) | 8694 | 1773 / 4304 (4268 / 5300) | 23 von 38 (29) | 65 % / 82 % (82 / 92 %) | 28-100 %, Median 67 % (offen 23-100 %, Median 28 %) |
| duel_mos_espa, Effekte JKA base | 6409 | 1329 / 2610 (2532 / 3480) | 23 von 38 (28) | 28 % / 38 % (46 / 74 %) | 46-100 % |
| md_am_sith (MD, 26) | 1842 | 94 / 1204 (241 / 1479) | 3 von 31 (8) | 0 / 1,4 % (0 / 21 %) | ab 98 % (81 %) |
| md_ga_jedi (MD, 28) | 2754 | 492 / 1241 (492 / 1688) | 4 von 31 (5) | 0 / 4,7 % (0 / 39 %) | ab 94 % (71 %) |
| kor1 (JKA, 292 small_fire) | 5110 | 122 / 315 | 0 | 0 | 100 % |
| t1_rail, yavin2, t3_hevil (JKA) | 561, 702, 205 | 49 / 72, 23 / 181, 37 / 64 | 0 | 0 | 100 % |
| siege_korriban (JKA MP, Vorrat 1800) | 3103 | 15 / 22 | 0 | 0 | 100 % |
| md_lod_jedi, duel_jedi_battleground (MD) | 377, 242 | 0 / 164, 61 / 182 | 0 | 0 | 100 % |

- duel_mos_espa (MD) am ersten Startpunkt (635 647 -161, 78 % der Ereignisse im PVS): gewollt 4304, im Vorrat 1198; Feuer gewollt
  1076, bleiben 68 (6 %); black_smoke2 3140 -> 1115 (35 %); smoke 88 -> 15. Ohne PVS (alle Laeufer, wie ein Editor ohne Sichttabelle)
  6366 gewollt, voll in 95 % der Bilder.
- Ueber die Zeit (laeufe/*.csv, je Sekunde): der Vorrat ist nach 1-2 s voll und bleibt es (mos_espa ab 1,2 s, md_extra ab 2,0 s); die
  Zahl der Geraeumten je 5 s schwankt mit den Wellen der gleichzeitig startenden Laeufer (alle haben dieselbe Phase: +600 ms, delay 200).

### 5b. Zwischensequenzen der Mission-Vorschau (Messteil efxbahn, Auge = Szenenkamera je 8 ms)

| Szene | Dauer | Vorschau (alle) | Spiel gewollt entlang der Kamera | Vorrat voll | Bemerkung |
|---|---|---|---|---|---|
| md_am/intro2_sith (md_am_sith, 30 Effekte) | 62,6 s | 1231-2101 | 17-1269, Mittel 550 (Portale offen 787); 68 % der Ereignisse ausserhalb des PVS | 0,8 % der Bilder (offen 6,9 %), je hoechstens 0,1 s, bei 8-16 s und 57-62 s | Rauch 98 % behalten |
| md_ga/intro_jedi (md_ga_jedi, 29 Laeufer + 760 Schuss-/Schwerteffekte) | 54,5 s | ~2700-2840, im Gefecht am Ende bis 7176 | 450-530, ab 49,5 s bis 4131 | 2,2 % der Bilder, ab 49,5 s; 113 je s geraeumt | sbd/wall_impact behaelt 24 % |
| md_roc/cin1_jedi (33) | 14,1 s | 118-193 | Mittel 57 | nie | |
| md_afif/cutscene2_jedi (22) | 13,2 s | bis 1181 | bis 1184 | nie (knapp darunter) | |

- md_extra/intro und md_extra/1 haben keine Kamera (intro: 4 Befehle, Ende 0 ms).
- Laeufer ausserhalb des PVS sind in den Zwischensequenzen der groessere Unterschied (Vorschau 1700-2100 gegen Mittel 550 bei
  intro2_sith); der Vorrat greift in Gefechten (Einschlaege) und wo viel Rauch im Bild steht.

## 6. Moeglichkeiten und Entscheidung

- A: wie im Spiel - die Teilchen bleiben geschlossen gerechnet, eine Buchhaltung in 8-ms-Spielbildern entscheidet nur "entsteht
  (PVS, cullrange) / wird geraeumt (Vorrat)"; B: zaehlen und zeigen ohne Bildaenderung; C: A wo eine Sichttabelle und ein klares
  Auge da sind, B sonst. Plan mit Zahlen an main (20.11. ~22:55).
- Entscheidung main (20.11. ~23:00): C. A (Vorrat, PVS, cullrange) in Mission-Vorschau und Spielbild der Karte, B (Zahl, Anteil,
  groesste Verursacher, Hinweis "ohne PVS") in der Echtzeit-Ansicht des Karten-Editors. PVS und cullrange mit hinein - dass sich
  dadurch auch Bilder unter 1200 aendern, ist gewollt; belegt mit Zahlen je Testkarte, Byte-Gleichheit weiter fuer alles, wo nichts
  gestrichen wird. Auge der Mission-Vorschau: Szenenkamera bzw. Spieler wie im Spiel (nicht die freie Ansichtskamera). MP (1800,
  CG_FX): offene Luecke. Schalter "Effects as in game" (ab Werk an; aus = wie bisher). deathFx beim Raeumen: mit hinein, wenn es ohne
  grossen Umbau passt, sonst Luecke. In Teilen: 1 Buchhaltung (bhed_core, Einheitstest, Zwischenstaende, ohne Bildaenderung),
  2 Mission-Vorschau, 3 Spielbild, 4 Editor-Anzeige.

## 8. Teil 1: die Buchhaltung (bhed/efxvorrat.h, src/efxvorrat.cpp)

- `bhed::EffektVorrat`: `einrichten(laeufer, welt, einstellung)`, `bis(ms)`, `quelle(schluessel)`, `durchgangGestrichen`,
  `teilchenGestrichen`, `zahlen`, `lebendVon`. Die Welt gibt das Auge zur Zeit (`auge`), die Sicht des Servers (`imSchnappschuss`,
  fuer Karten `vorratSichtDerKarte` = `kastenImSnapshot` mit Sichttabelle und Gebietsportalen) und unterwegs entstehende Quellen
  (`neueQuellen`, je 50 ms gefragt: Schuesse, Schwerteffekte).
- Dieselben Teilchen wie die Vorschau: Durchgaenge wie `durchgaenge` (startMs + n * intervalMs, endMs), Plan, Samen und Lebensdauer
  ueber `effektPlanSamen`, `effektTeilchenSamen`, `effektLebensdauer`, `effektLaengsteMs` (neu in bhed/efxdraw.h, rufen dieselben
  Funktionen wie buildEffectMesh - an buildEffectMesh aendert sich nichts).
- Im Spiel genau: FX_GetValidEffect (nextValidEffect, erster freier ueber eine Bitleiste, sonst Platz 0 raeumen), FX_FreeMember
  (nextValidEffect), FX_Add (Platz 0..MAX, mTime > mKillTime), mKillTime = Bild + (int)life, Verzoegerung (int), < 1 sofort, sonst
  push_front, AddScheduledEffects von vorn, Ereignisse vor dem Zeitplan vor FX_Add; cullrange vom Auge beim Ereignis (fuer jede Art,
  auch Klang, Decal und FxRunner, die nicht in den Vorrat kommen); Laeufer nur im
  Schnappschuss (Kasten +-33). "Gestrichen" ist, was nicht gespielt, weggeschnitten oder vorzeitig geraeumt wurde; was noch nicht
  angelegt ist, ist nicht gestrichen. Ohne Streichung (alle sichtbar, nichts voll) ist nichts gestrichen -> dasselbe Bild.
- Zwischenstaende je 1 s Zeitleiste (ein voller Stand: Plaetze, Zeitplan, Gestrichenes, Zahlen), darueber 64 MB wird jeder zweite
  verworfen. Rueckwaerts: der letzte Zwischenstand davor, dann Bild fuer Bild. Gestrichenes wird an den Zwischenstaenden vergessen,
  sobald es auch in der Vorschau tot ist (`nachlaufMs` haelt es laenger, fuer Folgeeffekte in Teil 2).
- Abweichungen (Kopf von bhed/efxvorrat.h): Durchgaenge der Vorschau statt 50-ms-Raster und Wurf je think; innerhalb einer Gruppe nach
  dem Plan statt in der Wurfreihenfolge; deathFx beim Raeumen und Tod vor der Zeit (killOnImpact) nicht nachgebildet - deathFx beim
  Raeumen braucht den Ort des Teilchens zur Raeumzeit (die Bahn aus efxdraw), das ist in Teil 2 zu pruefen.

### Rot/Gruen (Einheitstest efxvorrat_probe, tests/efxvorrat.cpp, 32 Pruefungen)

Je eine bewusst falsche Fassung von src/efxvorrat.cpp (`Y:\werkzeuge\efxgrenze\mutation.py`, nur im Arbeitsstand), dann die echte:

| Fassung | rot an |
|---|---|
| den aeltesten (fruehestes mKillTime) raeumen statt Platz 0 | "das kurzlebige auf Platz 0 ... das bei 32 ms raeumt es - die beiden aelteren bleiben" |
| ohne nextValidEffect (immer der erste freie) | "das naechste neue kommt auf den zuletzt freigegebenen Platz 2, nicht auf Platz 0" |
| Zeitplan hinten statt vorn (push_back) | "zuletzt geplant zuerst: das dritte auf Platz 0 ..." |
| FX_Add vor den Ereignissen | "life 1 ist bei 8 ms abgelaufen, aber das neue Teilchen kommt vor FX_Add: Platz 0 wird geraeumt" |
| echt | alle ok (31; danach kam die Pruefung "Klang mit cullrange" dazu: 32 ok) |

Dazu im Test: PVS ueber eine kleine Sichttabelle (zwei Raeume), PVS ueber eine Sicht-Funktion, cullrange an/aus und fuer einen Klang, Zwischenstaende
(zurueck auf 2300 ms = frisch gerechnet, hoechstens 38 Bilder nachgerechnet; wieder vor = wie zuerst), Quellen unterwegs (doppelt
gemeldet zaehlt einmal, nach dem Zurueckspringen dieselben), 20 Laeufer unter 1200 ohne Streichung, Vergessen und Nachlauf.

### Gegenprobe gegen das Messwerkzeug (gemessen)

`efxvorrat --modul`: dieselben Quellen, Augen und Sicht durch bhed::EffektVorrat - auf md_extra, duel_mos_espa (3 Startpunkte),
md_am_sith und der Zwischensequenz md_ga/intro_jedi dieselben Zahlen wie die unabhaengige Nachbildung im Werkzeug:

| Fall | im Vorrat Mittel | Bilder voll | geraeumt | angelegt | us je 8-ms-Bild (mit Zwischenstaenden) |
|---|---|---|---|---|---|
| md_extra | 1198 / 1198 | 92,2 % / 92,2 % | 37730 / 37730 | 49827 / 49827 | 4,7-4,8 |
| duel_mos_espa, 1. Startpunkt | 1198 / 1198 | 82,3 % / 82,3 % | 100272 / 100272 | 119053 / 119053 | 16,6 |
| md_am_sith, Startpunkt | 1184 / 1184 | 1,4 % / 1,4 % | 187 / 187 | 11799 / 11799 | 1,5 |
| md_ga/intro_jedi, Kamerabahn | 529 / 529 | 2,2 % / 2,2 % | 6143 / 6143 | 16568 / 16568 | 4,0 |

Die Frage "ist dieses Teilchen gestrichen" kostet je lebendes Teilchen ~18 ns (Messwerkzeug `--filterzeit`, mos_espa 8710 lebende:
+0,15 ms je Bild).

### Gemeinsame Dateien (Teil 1)

- Neu: include/bhed/efxvorrat.h, src/efxvorrat.cpp, tests/efxvorrat.cpp (Ziel efxvorrat_probe, ctest "efxvorrat").
- Geaendert: CMakeLists.txt (src/efxvorrat.cpp in bhed_core, efxvorrat in der Liste der Proben), include/bhed/efxdraw.h und
  src/efxdraw.cpp (vier Funktionen nach aussen, zwei falsche Kommentare "der aelteste Platz" richtiggestellt),
  gui/selbsttest_teil13c.inc (Messteil efxbahn, nur mit BHED_TEIL13C_NUR=efxbahn), gui/selbsttest.cpp (Vorwaertsdeklaration
  shotEffectsAt fuer den Messteil).
- Das Programm benutzt die Buchhaltung noch nicht: kein Bild aendert sich, keine Texte, keine Handbuchbilder.

### Gegenprobe Teil 1

- efxvorrat_probe 32 ok, efxtest_probe (Effektproben) bestanden.
- Selbsttest (jkstudio mit Teil 1, Direct3D 12): teil13c 8 OK, teil13 3 OK, effektgrund 3 OK, je 0 FEHLER. Die uebrigen Gruppen des
  Auftrags nicht: das Programm ruft die Buchhaltung noch nicht auf, an buildEffectMesh aendert sich nichts (Teil 2 faehrt sie).
- Lints (`hauptchat_lints.py`): 0 von 33 rot (lint_portability war rot: <cstddef>/<cstdint> in src/efxvorrat.cpp, ergaenzt).

## 10. Teil 2: Mission-Vorschau

- `EffectInstance::vorrat` / `vorratQuelle` (include/bhed/efxdraw.h): gesetzt, laesst jede Aufzaehlung in src/efxdraw.cpp weg, was die
  Buchhaltung streicht - `baueEffekte` (Netz, auch Decals im Markenfenster), `sammleBahnen`, `emitterModelsAt`, `folgeEffekte` und
  `sammleFolgeBahnen` (ein gestrichenes Teilchen loest nichts aus), `effectScreenFlashesAt`, `effectLightsAt` und `effectShakeAt` (je
  Durchgang), `klangStarts` (kein Ereignis, kein Klang). Ohne (nullptr) wie bisher; Folgeeffekte erben es nicht.
- gui/app_effektvorrat.cpp (neu): `effektVorratVorschau(ms)` je Bild vor dem Wackeln (app_view3d_bedienung.inc) - richtet die
  Buchhaltung ein, wenn sich Karte, Laeufer, Kamerabahn oder der Weg des Spielers aendern (eine Signatur), bringt sie auf ms und haengt
  sie an g_app->effectRunners; `effektVorratAnhaengen(alle)` fuer Schuesse, Schwerteffekte und Geschuetze. Auge: `camStateAt(ms)`,
  solange die Kamera an ist (CG_CAMERA_POS, sv_snapshot.cpp:551), sonst die Figur "player" (+36), sonst info_player_start (+36). Sicht:
  `kastenImSnapshot` mit den Gebietsportalen zur Zeit (`portalOffenImSpiel`). Schuesse und Schwerteffekte kommen ueber `neueQuellen`.
- Schalter **Effects as in game** (`MapEffectsAsGame`, Tooltip `MapEffectsAsGameHint` mit MAX_EFFECTS 1200, PVS, cullrange) in den
  Ansichtseinstellungen der Vorschau unter "Show player"; Einstellung `effekteWieImSpiel` (ab Werk an). Aus: abgehaengt, alles wie
  bis rc613. Texte in tools/i18n_efxgrenze.py (6 Sprachen), beide Erzeuger ohne Unterschied. Handbuch: ein Absatz in
  tools/handbuch/inhalt_szene.py (dazu inhalt_es.py, inhalt_cs.py) vor "Figure settings of the game".
- Fuer Ansichten mit Wanduhr (Teil 3, 4) kann die Buchhaltung spaet anfangen (`VorratEinstellung::anfangMs`, Probe 34 ok).

### Rot/Gruen (Lauf efxvorrat = teil13c mit `BHED_TEIL13C_NUR=efxvorrat`, Block efxVorrat) - "aus" ist das alte Verhalten

Lauf p2b_ (jkstudio mit Teil 2, D3D12): 7 OK, 0 FEHLER.

| Fall | aus (bis rc613) | an (wie im Spiel) | Pruefung |
|---|---|---|---|
| md_extra, Karte allein, 20 s | 5047 Teilchen, 42 von 42 Laeufern | 1195 Teilchen, Vorrat 1196, 11837 geraeumt | an <= 1260 und Vorrat <= 1200, aus > 4000 |
| md_am_sith, Karte allein, 20 s | 1817 Teilchen, 26 von 26 | 59 Teilchen, 8 von 26 Laeufern spielen | an: Laeufer ausserhalb des PVS fehlen |
| md_afif/cutscene2_jedi, 4/8/12 s | 1125/878/866 Teilchen | dieselben, dieselbe Pruefsumme des Netzes | nichts gestrichen -> Netz gleich (3 von 3) |
| md_ga/intro_jedi, 52 s (Gefecht) | 2848 Teilchen, 28 von 28 | 600 Teilchen, Vorrat 1199, 315 geraeumt, 12 von 28 | an <= 1260, aus > 2 x an |
| md_ga, 52 -> 20 -> 52 s, frisch | - | dieselbe Pruefsumme | Springen = frisch gerechnet |

- Auge in den Faellen "Karte allein": die Kamera des Startskripts der Karte (Kartenstart) ist an und steht vor ihrem ersten MOVE bei
  0 0 0 - so wie im Spiel (CGCam_Init leert client_camera, cg_camera.cpp:62-69; geschlossen, nicht im Spiel gemessen). Bei md_extra
  liegt 0 0 0 im Festen (alles sichtbar), bei md_am_sith in einem Raum, von dem aus 8 der 26 Laeufer im PVS sind. md_afif: Kamera
  2500 -859 90, md_ga: 232 1936 1266.
- Gleiches Bild: wo nichts gestrichen wird (md_afif cutscene2), ist das Netz mit und ohne Schalter Byte fuer Byte gleich (Pruefsumme
  aller Ecken in Zeichenreihenfolge mit dem Zustand ihres Stapels) - die Vorschau zeichnet aus diesem Netz.

### Tempo (gemessen im Lauf, Rechner nicht exklusiv)

- md_ga/intro_jedi abgespielt in 16-ms-Bildern (54 s): `effektVorratVorschau` je Bild Mittel 72-90 us, Median 21-24 us, p99 2,2-2,9 ms
  (Bilder mit Zwischenstand und mit der Frage nach Schuessen); springen auf 1 s 0,04-0,06 ms, wieder auf 54 s 79-99 ms (53 s nachgerechnet).
- Die Abfrage je Teilchen ~18 ns (Messwerkzeug); gezeichnet wird weniger (md_ga 52 s: 600 statt 2848 Teilchen).

### Gegenprobe Teil 2

- jkstudio mit Teil 2 (Stand 2638acb01), 21.11. morgens, drei Laeufe nebeneinander (Volllast frei), Direct3D 12: ke_karte 348 OK, 0 FEHLER,
  1 uebersprungen (Handbuchpruefung, Daten fehlen - wie vorher); ke_licht 159 OK; teil13 3, teil13b 7, teil13c 13 (mit dem Block
  efxVorrat), teil13d 7, effektgrund 3, missionsbau 97, spulen 16 OK - je 0 FEHLER. Direct3D 11: ke_karte 332 OK, 0 FEHLER, 1
  uebersprungen.
- efxvorrat_probe 34 ok, efxtest_probe bestanden. Lints (`hauptchat_lints.py`): 0 von 33 rot.
- Handbuchbilder: keine neu. Die Ansichtseinstellungen der Mission-Vorschau haben eine Zeile mehr (der Schalter) - ein Handbuchbild,
  das dieses Fenster zeigt, aendert sich beim naechsten Bildlauf. Bilder mit Effekten der Mission-Vorschau koennen sich aendern, wo
  Laeufer ausserhalb des PVS der Szenenkamera stehen oder der Vorrat ueberlaeuft (gewollt).

### Speicher (nach der Abnahme durch main: teil13c unter D3D12 bei 8 GB beendet)

Messteil `efxspeicher` (teil13c, `BHED_TEIL13C_NUR=efxspeicher`, nur Messung): die Karten des Blocks efxVorrat nacheinander, je 60
gezeichnete Bilder bei 20 s (md_ga 52 s), danach md_extra noch einmal; Arbeitssatz / privat in MB, je ein Lauf allein (21.11. ~09:30):

| nach | Teil 1 (4b0c1bcad + Messteil, exe_teil1) | Teil 2+, Schalter an | Teil 2+, Schalter aus |
|---|---|---|---|
| Anfang | 316 / 341 | 315 / 344 | 316 / 345 |
| md_extra | 963 / 1384 | 965 / 1387 | 968 / 1394 |
| md_am_sith | 1942 / 2627 | 1934 / 2622 | 1917 / 2627 |
| md_afif_jedi + cutscene2 | 1765 / 2234 | 1735 / 2236 | 1738 / 2235 |
| md_ga_jedi + intro_jedi | 5612 / 7087 | 5611 / 7092 | 5613 / 7094 |
| md_extra (wieder) | 1531 / 1995 | 1552 / 2037 | 1533 / 2000 |

- Die Buchhaltung haelt keinen Speicher: mit und ohne Schalter und gegen das Programm ohne Anbindung dieselben Zahlen (+-20 MB). Beim
  Kartenwechsel wird frei, was die vorige Karte brauchte (md_ga 5,6 GB -> md_extra 1,5 GB). md_ga_jedi mit intro_jedi braucht schon im
  Programm von Teil 1 rund 5,6 GB Arbeitssatz / 7,1 GB privat (Spitze 5,7 GB) - eigener Punkt fuer main, nicht in EFXGRENZE gebaut.
- Darum steht der Block jetzt in einem eigenen Lauf `efxvorrat` (tools/testrunde.py, Modus teil13c mit BHED_TEIL13C_NUR=efxvorrat,
  Bereich vorschau; tools/test_betroffen.py: gui/app_effektvorrat.cpp -> vorschau, karteneditor), teil13c wieder ohne ihn.
- Mit dem Schalter aus gibt die Vorschau jetzt die Zwischenstaende der Buchhaltung frei (vorher blieben sie bis zur naechsten Karte).

## 11. Teil 3: Spielbild der Karte

- `WanduhrVorrat` (gui/app_internal.h, gui/app_effektvorrat.cpp `wanduhrVorratBis`/`wanduhrVorratAnhaengen`): die Buchhaltung fuer eine
  Ansicht mit Wanduhr und eigener Kamera. Sie spielt nur die letzten 30 s nach (`anfangMs`), faengt neu an, wenn die Laeufer wechseln,
  die Zeit zurueckgeht (feste Zeit im Selbsttest) oder mehr als 30 s auf einmal vergingen. Auge: die Kamera der Ansicht in diesem Bild.
- gui/app_karte_spielbild.cpp `effektNetzBauen`: die Hauptsicht bringt die Buchhaltung auf die Zeit des Spielbilds (Laeufer mit PVS ueber
  die Sichttabelle der gebauten .bsp und die Gebietsportale beim Laden; die Portal-Entities ohne PVS - sie gehen immer in den
  Schnappschuss, sv_snapshot.cpp:423, und teilen denselben Vorrat), das Himmelsportal nimmt den Stand des letzten Bilds.
  SpielbildStand hat dazu effektVorrat, effektGeraeumt, effektGezogen, effektSpielen (Selbsttest).
- Pruefung (eigene Karte, gui/selbsttest_karte9d.inc `efxSpielbild`, in ke_karte; allein `BHED_KARTE_GRUPPEN=stufe9d
  BHED_STUFE9D_NUR=efxvorrat`): der Raum von Stufe 9d mit einer Wand bei x = 0 (q3map2 -vis -fast trennt die Haelften), links 40
  volumetric/black_smoke2, rechts 6 volumetric/pressurized_steam, Schnell-Backen, Spielbild, feste Zeit 20 s, ohne Mehrfachabtastung.

| Kamera | aus (bis rc613) | an (wie im Spiel) |
|---|---|---|
| links, Blick auf den Rauch | 5148 Teilchen, 46 von 46 Laeufern | 1193 Teilchen, Vorrat 1195 (11123 geraeumt), 40 von 46 - die 6 hinter der Wand spielen nicht |
| rechts, Blick auf den Dampf | 5148 Teilchen, 46 von 46 | 260 Teilchen, Vorrat 262, 6 von 46; das Bild Byte fuer Byte gleich (0 Bildpunkte) |

- Rot zuerst (p3a_): mit dem Rauch naeher an der Wand (x bis -130) war das Bild rechts an gegen aus in 10056 Bildpunkten verschieden -
  die Vierecke des Rauchs (bis 90 gross, seitlich bis 60 getrieben) ragten durch die Wand in die rechte Haelfte. Das ist genau, was das
  Spiel nicht zeigt (die Laeufer links sind aus dem PVS rechts nicht im Schnappschuss) - die alte Vorschau zeigte Rauch aus dem
  Nachbarraum durch die Wand. Fuer den Beweis "gleiches Bild, wo das Gestrichene ohnehin verdeckt ist" steht der Rauch jetzt
  mindestens 310 Einheiten vor der Wand (p3b_: 0 Bildpunkte).
- teil13c "fx_runner im Spielbild - dasselbe Effektnetz wie die Vorschau" vergleicht den Weg des Netzes ohne Buchhaltung: dort ist der
  Schalter fuer diese Pruefung aus (rot nach Teil 3 im Lauf g4b_, weil das Spielbild jetzt strich).

## 12. Teil 4: Hinweis in der Echtzeit-Ansicht des Karten-Editors

- Die Echtzeit-Ansicht hat keine Sichttabelle; sie zeichnet weiter jeden Effekt (das Bild bleibt) und rechnet daneben eine
  `WanduhrVorrat` fuer alle Laeufer ohne PVS, mit cullrange vom Auge (gui/app_karte_echtfx.inc `effektVorratHinweis`). Haette das Spiel
  mehr als 1200 gleichzeitig, steht oben rechts unter dem Hinweis des Echtzeit-Lichts (orange): "Effects: N at once - the game keeps at
  most 1200, about P % would stay (without PVS); most: <Datei> (<n> fx_runner)" (KeEffekteVorrat, 6 Sprachen).
- Im Modul neu `VorratZahlen::gewollt` und `gewolltVon` (angelegte Primitive bis zu ihrem Ende in der Vorschau, auch geraeumte) -
  Probe: gewollt mit 50 Plaetzen = mit 1200 (bis 5 %), Summe je Quelle stimmt.
- Schalter: **View > Effects as in game** und im Rechtsklick-Menue des Echtzeit-Lichts neben Glow (gui/app_karte_bau.cpp
  `echtAnsichtSchalter`), derselbe Wert wie in der Mission-Vorschau (gespeichert); Hilfe-Suche (src/hilfe.cpp, KeLView>MapEffectsAsGame);
  ke_karte: das View-Menue ist eine Zeile hoeher (gui/selbsttest_karte3bis5.inc, vermerkte Abweichung wie Glow). Handbuch: Notiz in
  tools/handbuch/inhalt_r3.py nach den gespiegelten Modellen (6 Sprachen).
- Pruefung im selben Block `efxSpielbild` (Echtzeit-Ansicht, Kamera links, Effektuhr 20 s, msaa 1): an - gewollt > 2000, im Vorrat <= 1200,
  der Hinweis nennt black_smoke2; aus - kein Hinweis; das Kamerabild an gegen aus Byte fuer Byte gleich.

### Gegenprobe Teile 2 bis 4 (jk10 = 9dfa4d277 + Notizen, 21.11. ~09:40, drei Laeufe nebeneinander)

- Direct3D 12: ke_karte 351 OK, 0 FEHLER, 1 uebersprungen (wie vorher; +3: Spielbild links, rechts, Echtzeit-Hinweis); ke_licht 159;
  teil13 3, teil13b 7, teil13c 8 (2950 MB), teil13d 7, effektgrund 3, efxvorrat 7 (5601 MB), missionsbau 97, spulen 16, ke_echtglow
  36 - je 0 FEHLER.
- Direct3D 11: ke_karte 335 OK, 0 FEHLER, 1 uebersprungen; efxvorrat 6 OK (die Zeile des D3D12-Abgebers fehlt dort), 0 FEHLER.
- Echtzeit-Hinweis im Lauf: "Effects: 2606 at once - the game keeps at most 1200, about 45 % would stay (without PVS); most:
  volumetric/black_smoke2 (40 fx_runner)"; Bild an gegen aus 0 Bildpunkte (D3D12 und D3D11), ebenso das Spielbild rechts.
- efxvorrat_probe 35 ok, efxtest_probe bestanden, Lints 0 von 33.
- Handbuchbilder: keines neu. Das View-Menue des Karten-Editors und die Ansichtseinstellungen der Vorschau haben je eine Zeile mehr;
  Bilder mit vielen Effekten im Spielbild und in der Vorschau koennen sich aendern (gewollt).

## 7. Am Rand

- Erledigt in Teil 1: der falsche Kommentar "der aelteste Platz" (include/bhed/efxdraw.h, src/efxdraw.cpp ueber `durchgaenge`).
- Erledigt in Teil 2 fuer die Mission-Vorschau (mit dem Schalter): `cullrange`, die Klaenge der fx_runner ausserhalb des PVS
  (`klangStarts` laesst gestrichene Durchgaenge weg), Wackeln und Lichter der gestrichenen Durchgaenge.
- Offen: Zwei Stellen bauen Laeufer nach denselben Regeln (`fxLaeuferBauen` im Karten-Editor, `fxRunnerAus` in Vorschau/Spielbild).
- Offen: Mehrspieler-Karten (MAX_EFFECTS 1800, codemp/client/FxPrimitives.h:27; der Client spielt ET_FX selbst, CG_FX
  codemp/cgame/cg_ents.c:3208-3279) - JK Studio spielt alle Karten nach den Regeln des Einzelspielers.
- Offen: Folgeeffekte zaehlen nicht im Vorrat; deathFx beim Raeumen (CParticle::Die, FxPrimitives.cpp:102-114) fehlt (der Ort des
  Teilchens zur Raeumzeit kaeme aus der Bahn in efxdraw - zu grosser Umbau); ein gestrichenes Teilchen loest gar keine Folge aus,
  auch keinen Aufprall vor dem Raeumen.

## 9. Changelog (nur, was Nutzer merken)

### English
- Mission preview: effects as in the game (switch Effects as in game in the view settings, on by default). The game keeps at most 1200
  living effect particles of all effects together, plays an fx_runner only while it is in the PVS of the camera (or of the player) and
  drops parts with cullrange on distant effects; the preview now does the same, so dense smoke, fire and battles look as thin as in the
  game, and effects behind walls in other rooms stay off. Jumping on the timeline gives the same picture. Off shows every effect
  everywhere as before.

### Deutsch
- Mission-Vorschau: Effekte wie im Spiel (Schalter Effekte wie im Spiel in den Ansichtseinstellungen, ab Werk an). Das Spiel hält für alle
  Effekte zusammen höchstens 1200 lebende Teilchen, spielt einen fx_runner nur, solange er im PVS der Kamera (bzw. des Spielers) ist, und
  lässt Teile mit cullrange bei fernen Effekten weg; die Vorschau macht es jetzt ebenso - dichter Rauch, Feuer und Gefechte sind so dünn
  wie im Spiel, Effekte hinter Wänden in anderen Räumen bleiben aus. Springen auf der Zeitleiste ergibt dasselbe Bild. Aus zeigt wie bisher
  jeden Effekt überall.

### 中文
- 任务预览:特效与游戏一致(视图设置中的“特效与游戏一致”开关,默认开启)。游戏中所有特效合计最多保留 1200 个存活粒子,fx_runner 只有在
  摄像机(或玩家)的 PVS 内才播放,远处特效中带有 cullrange 的部分会被省略;预览现在也是如此 - 浓烟、火焰和战斗与游戏中一样稀疏,
  其他房间墙后的特效不再显示。在时间轴上跳转得到相同的画面。关闭后与以前一样到处显示所有特效。

### 日本語
- ミッションプレビュー:エフェクトをゲーム通りに(表示設定の「エフェクトをゲーム通りに」、既定でオン)。ゲームはすべてのエフェクト合計で
  最大 1200 個の生存パーティクルしか保持せず、fx_runner はカメラ(またはプレイヤー)の PVS 内にある間だけ再生し、遠くのエフェクトでは
  cullrange のある部分を省きます。プレビューも同じになりました - 濃い煙、炎、戦闘はゲームと同じくらい薄くなり、別の部屋の壁の向こうの
  エフェクトは表示されません。タイムライン上でジャンプしても同じ画面です。オフにすると従来どおりすべてのエフェクトをどこでも表示します。

### Español
- Vista previa de misión: efectos como en el juego (interruptor Efectos como en el juego en los ajustes de la vista, activado por
  defecto). El juego mantiene como máximo 1200 partículas vivas de todos los efectos juntos, reproduce un fx_runner solo mientras está en
  el PVS de la cámara (o del jugador) y omite las partes con cullrange en los efectos lejanos; la vista previa ahora hace lo mismo: el humo
  denso, el fuego y los combates se ven tan escasos como en el juego, y los efectos tras las paredes de otras salas no aparecen. Saltar en
  la línea de tiempo da la misma imagen. Desactivado muestra cada efecto en todas partes como antes.

### Čeština
- Náhled mise: efekty jako ve hře (přepínač Efekty jako ve hře v nastavení zobrazení, výchozí zapnuto). Hra drží pro všechny efekty
  dohromady nejvýše 1200 živých částic, fx_runner přehrává jen, dokud je v PVS kamery (nebo hráče), a u vzdálených efektů vynechá části s
  cullrange; náhled teď dělá totéž - hustý kouř, oheň a souboje jsou stejně řídké jako ve hře a efekty za stěnami v jiných místnostech
  se nezobrazují. Skok na časové ose dá stejný obraz. Vypnuto ukazuje jako dosud každý efekt všude.

### English (parts 3 and 4)
- Map editor: the built-map view shows effects as in the game too (at most 1200 particles, an fx_runner only in the PVS of the camera,
  cullrange) - smoke from a neighbouring room no longer pokes through the wall. The real-time light keeps drawing every effect and says
  at the top right when the game would have more particles at once than it keeps, how many would stay and which effect wants the most.
  View > Effects as in game and the right-click menu switch it, the same switch as in the Mission tab.

### Deutsch (Teil 3 und 4)
- Karten-Editor: Auch das Spielbild der Karte zeigt Effekte wie im Spiel (höchstens 1200 Teilchen, ein fx_runner nur im PVS der Kamera,
  cullrange) - Rauch aus dem Nachbarraum ragt nicht mehr durch die Wand. Das Echtzeit-Licht zeichnet weiter jeden Effekt und sagt oben
  rechts, wenn das Spiel gleichzeitig mehr Teilchen hätte, als es hält, wie viele blieben und welcher Effekt am meisten will. Umschalten mit
  View > Effects as in game oder im Rechtsklick-Menü, derselbe Schalter wie im Mission-Tab.

### 中文(第 3、4 部分)
- 地图编辑器:编译后的地图视图也按游戏显示特效(最多 1200 个粒子,fx_runner 只在摄像机的 PVS 内播放,cullrange)- 相邻房间的烟雾不再
  穿过墙壁。实时光照仍绘制所有特效,并在右上角提示:当游戏同时需要的粒子超过其容量时,会保留多少、哪个特效需要最多。可用 View >
  Effects as in game 或右键菜单切换,与任务选项卡中的开关相同。

### 日本語(パート 3・4)
- マップエディター:ビルドしたマップの表示もゲーム通りのエフェクトになりました(最大 1200 個、fx_runner はカメラの PVS 内だけ、cullrange)-
  隣の部屋の煙が壁を突き抜けて見えることはなくなりました。リアルタイムライトはすべてのエフェクトを描画し続け、ゲームが保持できる以上の
  パーティクルを同時に必要とするとき、右上に残る数と最も多く求めるエフェクトを表示します。View > Effects as in game または右クリック
  メニューで切り替えます(ミッションタブと同じスイッチ)。

### Español (partes 3 y 4)
- Editor de mapas: la vista del mapa compilado también muestra los efectos como en el juego (como máximo 1200 partículas, un fx_runner
  solo en el PVS de la cámara, cullrange) - el humo de una sala vecina ya no atraviesa la pared. La luz en tiempo real sigue dibujando
  todos los efectos e indica arriba a la derecha cuándo el juego tendría a la vez más partículas de las que mantiene, cuántas quedarían
  y qué efecto pide más. Se cambia con View > Effects as in game o en el menú contextual, el mismo interruptor que en la pestaña Mission.

### Čeština (části 3 a 4)
- Editor map: i pohled na sestavenou mapu ukazuje efekty jako ve hře (nejvýše 1200 částic, fx_runner jen v PVS kamery, cullrange) -
  kouř ze sousední místnosti už neprochází stěnou. Světlo v reálném čase dál kreslí každý efekt a vpravo nahoře řekne, kdyby hra měla
  najednou víc částic, než udrží, kolik by zůstalo a který efekt chce nejvíc. Přepíná se přes View > Effects as in game nebo v kontextové
  nabídce, stejný přepínač jako na kartě Mission.
