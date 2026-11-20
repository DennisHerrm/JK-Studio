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

## 7. Am Rand (nicht gebaut)

- include/bhed/efxdraw.h:325-327 und src/efxdraw.cpp (Kommentar ueber `durchgaenge`): "ist er voll, wird der aelteste Platz geraeumt"
  - falsch, geraeumt wird Platz 0 der Liste (FxUtil.cpp:181-182), nicht der aelteste.
- Mission-Vorschau und Spielbild werten `cullrange` nicht aus (Abschnitt 3); env/fire.efx hat zwei von drei Gruppen mit cullrange 350
  und 275.
- Klaenge der fx_runner ausserhalb des PVS spielt das Spiel nicht (kein Ereignis); die Vorschau (`klangStarts`) - nicht geprueft.
- Zwei Stellen bauen Laeufer nach denselben Regeln (`fxLaeuferBauen` im Karten-Editor, `fxRunnerAus` in Vorschau/Spielbild).
