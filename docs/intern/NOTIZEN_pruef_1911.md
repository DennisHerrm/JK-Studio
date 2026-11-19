# Notizen PRÜF (19.11.): Code-Prüfung seit rc613 und des ungeprüften Rests davor - angefangen

Auftrag des Hauptchats (19.11.): die zurückgestellte Codeprüfung. Zweig `p_pruef` auf karte1 9aa04d261, Worktree `Y:\p_ap9`,
Agent ZUSTAND. **Angefangen, nicht fertig** - die Befundliste mit allen Stellen und die Arbeitsliste stehen ausführlich in
`JKStudio_Uebergabe/plaene/codepruefung_seit_rc613.md`, der Stand für einen Nachfolger in `Y:\werkzeuge\zustand\UEBERGABE.md`.
Dieser Zweig ändert keinen Code.

## Umfang

- A `73c18113f..914b8aa62`: 182 Commits seit der letzten allgemeinen Prüfung (12.11.) bis rc613, 28 539 neue Zeilen in `src`,
  `gui`, `include`, `starter` ohne Selbsttests und erzeugte i18n-Dateien.
- B `914b8aa62..9aa04d261`: 50 Commits seit rc613, 9 277 neue Zeilen.

## Funde bisher

Behoben und in karte1 (Einzelheiten in `NOTIZEN_zustand_1811.md`, Teil 2 und 3): K4 (H, Malen: Zugriff auf gelöschte Leinwände
nach dem Schließen eines Reiters, im Rot-Lauf Absturz), K1 (M, Programmordner in der Wurzel eines Laufwerks), K3 (M, eigenes
Skelett und Reiter), K5 (M, Bolt an einem Knochen außerhalb), K6 (N, Merker der Knochenkette), K7 (Fehler des Tests `teil11`),
Teil 3 (N, fehlende Meldung bei „Add bolt“).

Offen, nur gelesen, nicht rot gesehen:

| Nr. | Schwere | Stelle | Was | Probe |
|---|---|---|---|---|
| P1 | N | `starter/starter_win32.cpp:219`, `:239-250`, `:275-284` | Lässt sich die Zieldatei beim Laden nicht anlegen (Ordner in TEMP fehlt oder ist nicht beschreibbar; `src/update_delta.cpp:337` übergeht den Fehler von `create_directories`), hängt der Starter das ganze Paket an den Speicher und meldet Erfolg; das Einspielen scheitert danach mit einem anderen Grund. `gui/update_win32.cpp:443-449` prüft dieselbe Stelle richtig | `tools/karte/starter_test.py`: TEMP zeigt auf eine Datei - erwartet `UpdErrWrite`, kein vollständiger Download |
| P2 | N | `starter/starter_win32.cpp:450`, `:552` | `fs::exists(o.exe)` ohne Fehlercode im Arbeitsfaden (`std::thread` ohne `try`): wirft es (Zugriff verweigert, getrenntes Netzlaufwerk), endet der Starter mit `std::terminate` - im Fall „offline“ oder „Fehler“ | Überladung mit `std::error_code`; Auslöser nicht nachgestellt |
| P3 | N, Verdacht | `gui/app_modelltab_lod.cpp:246-248`, `:395` | Der Bericht des letzten „Generate“ ist nach Pfad und `dok.stand()` gemerkt und steht in keinem Fach der Reiter: dasselbe Modell neu geladen mit gleichem Stand zeigt die „vorher“-Zahlen des alten Laufs. Nur Anzeige; ob der Stand zusammenfallen kann, ist nicht geprüft | Selbsttest: Generate, Reiter schließen, dasselbe Modell laden, `probeZeilen` lesen |
| K2 | N, Verdacht | `gui/app_karte_cam.cpp` (gebackenes Licht) | Im durchscheinenden Durchgang ist `g_spielPatch` nicht ausgenommen wie im deckenden: Patchstücke im Nebel würden doppelt gezeichnet. Datei von NEBEL3/TESTER1811 - nur Befund | Karte mit Patch und durchscheinendem Shader im Nebel, Schnell-Backen, gegen das Spielbild |

## Gelesen, kein Fund

- Updater mit Delta (`src/update_delta.cpp`, `src/update_einspielen.cpp`), Freigabefaden von Direct3D 12 (`gui/abgeber12_*`),
  E2 `src/modell/werkzeugleiste.cpp` gegen Blender v5.0.0, `src/shaderscript.cpp` Nebelfarbe gegen OpenJK,
  `include/bhed/programmordner.h`, `gui/bildtext.cpp`.
- Starter `starter/starter_win32.cpp:145-558` (Netz, Ort, Start, Ablauf) außer P1 und P2.
- Model-Tab, Zustand je Reiter: alle Module mit Zustand auf Dateiebene gegen `kTausch` und `modellNebenTauschen` abgeglichen;
  ohne Fach bleiben `g_lod` (P3) und `g_feld` (nur Oberfläche), `modellRetargetTauschen` tauscht das gebackene Ergebnis mit.
- `gui/app_modelltab_lod.cpp:213-310` (Erzeugen, Entfernen, .md3 daneben schreiben).

## Noch zu lesen

F = bestätigte Fehler dürfen behoben werden, B = nur Befund (dort arbeiten andere).

- A, S1 Starter und Updater (F): Fenster des Starters `starter/starter_win32.cpp:560-931`, `include/bhed/nachplatz.h`,
  `include/bhed/update.h`.
- A, S2 Clone-Wars-Kartenwerkzeuge (F): `src/karte/optimierer_cw.cpp` (1830 neue Zeilen), `src/karte/cwwerkzeuge.cpp`,
  `gui/app_karte_cwimport.cpp`, `gui/app_karte_optimierer.cpp`, `gui/app_karte_bau.cpp`, `gui/app_karte_geoimport.cpp`,
  `src/karte/optimierer_pruefen.cpp`, `gui/app_karte_dialoge.cpp`, `src/karte/baupause.cpp`.
- A, S3 Modellbibliothek (F): `src/modell/rigformen.cpp`, `detailstufen.cpp`, `stapel.cpp`, `ablage.cpp`, `drehmodus.cpp`,
  `stapelbegleit.cpp`, `gewichte.cpp`, `ik.cpp`, `rig.cpp`; `bolts.cpp` und `skelett.cpp` nur teilweise gelesen.
- A, S4 Model-Tab, Oberfläche (F): `gui/app_modelltab_knochen.cpp`, `_stapel.cpp`, `app_modelltabs.cpp`, `_cwskelett.cpp`,
  `app_modelltab.cpp`, `_lod.cpp`, `_gewichte.cpp`, `_ansicht.cpp`, `_ent3a.cpp`, `_malen.cpp`, `_rig.cpp`, `_explorer.cpp`,
  `_blender.cpp`, `_anim.cpp` - je nur die Stellen der Funde gelesen. Zeitleiste `_zeit.cpp` (B, MODELLTAB).
- A, S5 Einstellungen, Plattform, Oberfläche (F): `src/settings.cpp`, `gui/backend_win32.cpp`, `gui/ui_menue.cpp`,
  `gui/ui_rollout.cpp`.
- A, S6 Direct3D 12, DXR, Echtzeit-Licht (B, TESTER1811/NEBEL3): `gui/karte_dxr_win32.cpp`, `gui/backend_d3d12_win32.cpp`,
  `gui/abgeber12_geraet_win32.cpp`, `gui/abgeber12_kontext_win32.cpp`, `gui/app_karte_echtlicht.cpp`, `gui/gpumap_formen.inc`.
- A, S7 Mission-Vorschau (B, KAMPF): `gui/app_view3d_spiel.inc`.
- B: Nebel (B) `src/karte/kameraszene.cpp`, `gui/karte_gpu_win32.cpp`, `gui/gpumap_win32.cpp`, `gui/app_karte_cam.cpp`,
  `src/gpushader.cpp`, `src/karte/echtlicht.cpp`; MD9OD (B) `src/menue/*`; MODELLTAB (B) `gui/app_modelltab_zeit.cpp`,
  `gui/app_modelltab_kurven.cpp`; `gui/app_ablage.inc` (F) noch einmal ansehen.
