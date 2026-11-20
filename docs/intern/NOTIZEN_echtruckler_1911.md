# ECHTRUCKLER: lange Bilder im Echtzeit-Licht nach einem langen Bild (Zeitbudget der Schattenwürfel)

Auftrag `JKStudio_Uebergabe\auftraege\auftrag_echtruckler.md` (19.11.2026), Worktree `Y:\p_ap5`, Zweig `p_echtruckler`, Basis karte1
45958daa9, umgesetzt auf karte1 1f370f545. Werkzeuge `Y:\werkzeuge\echtruckler` (`UEBERGABE.md` dort). Begonnen von einem ersten Agenten
(Fable 5.2, WIP 42de368ef: Zähler, Testhaken), weitergeführt und abgeschlossen mit Opus 5.5. Sicherungszweig `p_echtruckler_sicherung`
(alle WIP-Stände, darunter e922c2153 mit der Diagnose im Testteil tempo).

## 1. Die Stelle und die Ursache
- `gui/app_karte_echtlicht.cpp`, `echtLichtBildVorbereiten`, Schritt 4 (Schattenwürfel): je Bild werden ausstehende Würfel bis zu einem
  Zeitbudget gerechnet, `kBildMs` = 8 ms, beim ersten Bild einer Ansicht `kErstesBildMs` = 1500 ms (rc610 LICHT1, a81fe01f0).
- Bis jetzt: `budgetMs = (jetzt - g_letzterAufruf) > 0,25 s ? kErstesBildMs : kBildMs`. „Erstes Bild“ wurde an der Uhr erkannt. Ein
  einzelnes langes Bild derselben Ansicht (der Rechner ist beschäftigt, eine Pause im Programm) bekam damit im nächsten Bild 1500 ms und
  rechnete alle ausstehenden Würfel auf einmal – das nächste Bild wurde wieder lang.
- Jetzt: das große Budget kommt von Ereignissen, nicht vom Abstand.
  - Kamera (`gui/app_karte_cam.cpp`, `kameraZeichnen`): das Echtzeit-Licht soll nach einem gezeichneten Bild ohne es gezeigt werden
    (eingeschaltet, Textur-Modus, gebackene Ansicht vorbei); das Kamerafenster war im vorigen Programmbild nicht da
    (`ImGui::GetFrameCount()` beim letzten Aufruf von `kameraZeichnen`, also anderer Tab, geschlossen). Nach Programmbildern, nicht nach
    gezeichneten Bildern: ein ruhendes Fenster zeichnet nach Bedarf, ist aber da. Das Ereignis gilt bis zum nächsten Bild mit Echtzeit-Licht
    (auch über das Bild hinweg, in dem neue Geometrie erst auf die Grafikkarte geht und das Echtzeit-Licht ruht); bleibt das Bild stehen,
    fängt nichts neu an. Weitergabe über `echtLichtNeuAnfang()` (`gui/karte_echtlicht.h`).
  - Echtzeit-Licht: eine Karte wurde geladen (`ladeZaehler`), oder kein Würfel mit Platz im Atlas ist mehr fertig (alle ungültig: neue
    Karte, neues Grafikgerät, zurück von den Schattenstrahlen).
  - Sonst `kBildMs`. `g_letzterAufruf` ist weg.
- Was sich für den Nutzer ändert: Karten mit vielen Lichtern, solange Würfel ausstehen (nach einer Änderung, die viele Hüllen trifft):
  ein langes Bild zieht kein weiteres langes Bild nach sich; die Würfel kommen weiter mit 8 ms je Bild nach. Nach einem Bearbeiten in
  einer ruhenden Ansicht gilt dasselbe (bisher bekam auch das 1500 ms, wenn die Ansicht länger als 0,25 s nicht gezeichnet hatte; aus
  dem Code geschlossen, nicht gemessen – mit den Effekten der Echtzeit-Ansicht, Vorgabe an, zeichnet sie ohnehin jedes Bild).
  Einschalten, Tab weg und zurück, Karte laden: weiter alles im ersten Bild.
- Was es nicht erklärt: die Zeitprüfung „Stufe 7: große Karte – keine Ruckler“ (ke_licht). Auf duel_mos_espa stehen während der
  240 gemessenen Bilder keine Würfel aus (gemessen: 0 Aufrufe mit großem Budget, 0 gerechnet, 0 standen am Anfang aus) – das Budget
  greift dort nicht. Ihre Ausreißer unter Last (TESTER1811: p99 1343 ms) kommen nicht von hier.

## 2. Rot/Grün (selber Prüfschritt)
Testteil `ruckler` der Gruppe stufe7 (`gui/selbsttest_karte7.inc`, allein mit `BHED_KARTE_GRUPPEN=stufe7 BHED_STUFE7_NUR=ruckler`,
läuft in ke_licht mit): eine Halle 2048 × 2048 × 384 mit 256 Säulen und 576 Punktlichtern (light 150, Hülle 1061), dazu ein Licht
3000 Einheiten vor der Halle – eine Änderung in der Halle macht so nie alle Würfel ungültig. Zähler je Aufruf von Schritt 4:
`e.echtLicht.wuerfelBudgetMs`, `wuerfelMs`, `wuerfelImAufruf`, `wuerfelAufrufe`, `wuerfelGross`; dazu im Protokoll
„Echtzeit-Licht: langer Aufruf …“ ab 100 ms je Aufruf mit der Aufteilung auf die Schritte.

| Prüfschritt | Rot (exe_rot, Budget nach der Uhr) | Grün (Behebung) |
|---|---|---|
| Nach der Säule, dieselbe Ansicht | Budget 8 ms, 8,3 ms, 21 gerechnet, 555 von 577 aus | Budget 8 ms, 8,1 ms, 21 gerechnet, 555 aus |
| **Bild nach dem langen Bild (300 ms Pause)** | **Budget 1500 ms, 209,6 ms verbraucht, 555 gerechnet; D3D12 langes Bild 215 ms – FEHLER** (auch mit Pausen nach Bildern) | **Budget 8 ms, 8,5 ms, 12 gerechnet, 543 aus – OK**; der Rest in 32 weiteren Bildern |
| Einschalten, erstes Bild | 1500 ms, 330 ms, 577 gerechnet, 0 aus – OK | 1500 ms, 476 ms, 577, 0 aus – OK |
| Aus, Säule setzen, wieder ein | 1500 ms, 235 ms, 576 gerechnet (das ferne nicht), 0 aus – OK | 1500 ms, 298 ms, 576, 0 aus – OK |
| Säule weg im anderen Tab, zurück | 1500 ms, 253 ms, 576 gerechnet, 0 aus – OK | 1500 ms, 242 ms, 576, 0 aus – OK |

Laufordner `Y:\werkzeuge\echtruckler\laeufe\r1_ruckler_ke_licht` (rot) und `g1_ruckler_ke_licht` (grün).

## 3. Messung (20.11. vormittags, Rechner vom Nutzer belegt, laut Hauptchat rund 66 % CPU ohne unsere Prozesse; Läufe im Wechsel)
Programme: B = Basis 45958daa9 (`exe_basis`, vom Hauptchat), R = Basis + Zähler + Test, Budget noch nach der Uhr (`exe_rot`,
5d7070909), N = Endstand 95a933239 auf karte1 1f370f545 (`exe_end1`). Alle unter Direct3D 12, Leerlauf-Priorität, Platz „jk“.

**ke_licht, „Stufe 7: große Karte“** (duel_mos_espa, 172 Lichter, 240 Bilder, Bildabstand in ms), Reihenfolge B1 N1 B2 N2 B3 N3:

| Lauf | B Mittel / p99 / max | N Mittel / p99 / max |
|---|---|---|
| 1 | 9,86 / 18,95 / 35,51 | 10,06 / 15,18 / 23,85 |
| 2 | 10,91 / 19,82 / 28,71 | 12,39 / 34,93 / 41,38 |
| 3 | 12,54 / 22,39 / 64,60 | 11,01 / 16,94 / 29,07 |
| Median | 10,91 / 19,82 | 11,01 / 16,94 |

Kein Unterschied über die Streuung hinaus – wie erwartet: in N stehen während der Messung keine Würfel aus (in allen drei Läufen:
0 Aufrufe mit großem Budget, 0 gerechnet, 0 standen am Anfang aus, längster Schritt 0,0 ms, kein Bild über 250 ms). ke_licht ganz:
B 154 OK, N 159 OK (die fünf Prüfungen des Teils ruckler dazu), je 0 FEHLER.

**Die Halle (Teil ruckler), das Bild nach dem gestellten langen Bild**, Reihenfolge R1 N1 R2 N2 R3 N3:

| Lauf | R: Budget, verbraucht, gerechnet, Länge dieses Bilds (D3D12) | N: Budget, verbraucht, gerechnet, Bilder bis alle fertig |
|---|---|---|
| 1 | 1500 ms, 187,9 ms, 552, 192 ms | 8 ms, 8,0 ms, 29, 17 weitere |
| 2 | 1500 ms, 201,3 ms, 561, 206 ms | 8 ms, 8,2 ms, 14, 18 weitere |
| 3 | 1500 ms, 406,7 ms, 564, 415 ms | 8 ms, 8,1 ms, 22, 18 weitere |

In N folgt auf das gestellte lange Bild kein weiteres Bild über 100 ms (keine Zeile „D3D12: langes Bild“); die Würfel kommen in
17 bis 18 Bildern zu je 8 ms nach. R: 18 OK, 1 FEHLER (je Lauf, auch mit Pausen nach Bildern); N: 19 OK, 0 FEHLER.
Direct3D 11 (N, ke_licht ganz): 158 OK, 0 FEHLER; Halle nach dem langen Bild Budget 8 ms, 8,1 ms, 82 gerechnet.

**Gleiches Bild:** Fotos der Gruppen stufe9c, stufe9d, r3 (ke_karte mit `BHED_KARTE_GRUPPEN=stufe9c,stufe9d,r3`, je 54 OK),
B gegen N, Byte für Byte (`py/fotovergleich.py`): 14 von 19 gleich. Anders sind die vier, die auch ohne Änderung von Lauf zu Lauf streuen
(s9c_himmel_gebacken: Sekunden des Backens im Text; s9d_effekt: Feuer zu anderer Zeit; s9d_modellschatten: Flackern des Lichtkegels,
höchstens 3 Stufen; s9d_shaderlive: Pfad des Laufordners im Text), dazu karteneditor_start: nur die Mauskoordinate in der Statuszeile
(„x: -112.0“ gegen „x: -96.0“; der Rechner wurde dabei benutzt). Kein Unterschied durch diesen Auftrag.

**Gegenprobe** (N): ke_licht D3D12 dreimal je 159 OK, 0 FEHLER; ke_licht D3D11 158 OK, 0 FEHLER; ke_tester1811 D3D12 71 OK,
0 FEHLER, D3D11 70 OK, 0 FEHLER. Lints (`hauptchat_lints.py`): 0 von 33 rot. Den vollen ctest fährt der Hauptchat.

## 4. Teil tempo (TESTER1811): wohin die 0,5 bis 1,4 s gingen
- Im Rot-Lauf (alle sieben Fassungen) stehen die Würfel nicht aus: in jedem langen Bild Schattenwürfel 0,0 ms, 0 im Atlas, Licht
  0,0–0,1 ms; die Kamera braucht 194–322 ms. Mit dem 1500-ms-Budget haben diese Bilder nichts zu tun.
- Diagnose (e922c2153, nur Testcode): `BHED_T1811_FASSUNGEN=1`, also nur die Fassung „neu“ ohne jeden Schalter, 10 Runden à 80 Bilder auf
  duel_mos_espa. Mittel je Runde 12,5 / 8,8 / 7,9 / 8,6 / 91,8 / 637 / 503 / 382 / 264 / 181 ms, p99 bis 2308 ms, Rechenzeit des Programms
  bis 216 ms je Bild. Ab Runde 5, Bild 62 (rund 10 s Kamerafahrt nach den Texturen) eine Welle, erst steigend, dann fallend.
- In jedem langen Bild steckt die Zeit in der Kamera, davon 97–99 % in den Effekten der Echtzeit-Ansicht: `effektMs` 144–351 ms bei 166
  fx_runner und 5 700 bis 12 300 Ecken; Licht 0,0–1,1 ms, Würfel 0, Wetter 0 Teilchen, kein Neubau der Szene.
- Die Stelle: `echtEffekteZeichnen` in `gui/app_karte_echtfx.inc` – darin `effectFollowUpsAt`, `buildEffectMesh` (Simulation nach der
  Zeit seit dem Start, `src/efx_sim.cpp`) und die Zeichenschleife; die drei sind nicht einzeln gemessen.
- Ein Nutzer erreicht das ohne Testschalter: Echtzeit-Licht an, RealtimeEffects an (Vorgabe), eine Karte mit vielen fx_runner, mehr als
  etwa 10 s in der Ansicht. „Stufe 7: große Karte“ misst nur 240 Bilder (~4 s) und endet vor der Welle (17,2 ms).
- Nachbauen (Sicherungszweig, Commit e922c2153): `BHED_T1811=tempo BHED_T1811_FASSUNGEN=1 BHED_T1811_RUNDEN=10 BHED_T1811_BILDER=80
  BHED_KARTE_GROSS=<duel_mos_espa.map>`, Lauf ke_tester1811. Wird ein eigener Auftrag (main, 20.11.).
- Der Testteil tempo ist herausgenommen (taugt nicht als Zeitmessung), mit ihm `t1811VorherSetzen`.
- Am Rand, nicht weiter gesucht: in ke_tester1811 meldet die Runde „Lichter 0“ (`e.echtLicht.lichter`), von Anfang an und auch ohne
  Schalter; in ke_licht hat dieselbe Karte 172. Gesehen in `laeufe/r1_tempo_ke_tester1811` und `d1_tempo1_ke_tester1811`.

## 5. Gemeinsame Dateien, Handbuch
- Geändert: `gui/app_karte_echtlicht.cpp`, `gui/app_karte_cam.cpp`, `gui/karte_echtlicht.h`, `gui/karteneditor.h`,
  `gui/selbsttest_karte7.inc`, `gui/selbsttest_tester1811.inc`.
- Keine neuen Texte, keine Handbuchbilder. Das Handbuch (`tools/handbuch/inhalt_karte7.py`: „when you switch the real-time light on,
  all cubes are computed first … so walking around computes nothing new“) stimmt weiter.

## 6. Changelog

### English
- Map editor, real-time light: on maps with many lights, one slow frame no longer makes the next one slow while shadows are still being computed. Before, a frame that took longer than a quarter of a second let the next frame compute all remaining shadow cubes at once.

### Deutsch
- Karten-Editor, Echtzeit-Licht: Auf Karten mit vielen Lichtern macht ein langsames Bild das nächste nicht mehr langsam, solange noch Schatten gerechnet werden. Bisher rechnete nach einem Bild über einer Viertelsekunde das nächste alle ausstehenden Schattenwürfel auf einmal.

### 中文
- 地图编辑器, 实时光照: 在灯光很多的地图上, 阴影仍在计算时, 一帧变慢不再导致下一帧也变慢。以前一帧超过四分之一秒后, 下一帧会一次性计算所有剩余的阴影立方体。

### 日本語
- マップエディター、リアルタイムライト: ライトの多いマップで影の計算中に1フレームが遅くなっても、次のフレームまで遅くなることはなくなりました。以前は4分の1秒を超えたフレームの次のフレームで、残りの影キューブをすべて一度に計算していました。

### Español
- Editor de mapas, luz en tiempo real: en mapas con muchas luces, un fotograma lento ya no hace lento el siguiente mientras se siguen calculando sombras. Antes, tras un fotograma de más de un cuarto de segundo, el siguiente calculaba de golpe todos los cubos de sombra pendientes.

### Čeština
- Editor map, světlo v reálném čase: na mapách s mnoha světly už jeden pomalý snímek nezpomalí ten další, dokud se ještě počítají stíny. Dříve po snímku delším než čtvrt sekundy další snímek spočítal všechny zbývající stínové krychle najednou.
