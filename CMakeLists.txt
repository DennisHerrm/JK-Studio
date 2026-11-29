cmake_minimum_required(VERSION 3.20)
project(behaved VERSION 0.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# --- Statische C++-Laufzeit (rc601 release) ------------------------------
#
# shank: "bei jedem Release sollte es auch eine .exe geben, die gebaut wird,
# dass die Leute sie runterladen und nutzen koennen". Bis rc600 band MSVC die
# Laufzeit dynamisch (/MD): behaved.exe brauchte MSVCP140.dll,
# MSVCP140_ATOMIC_WAIT.dll, VCRUNTIME140.dll, VCRUNTIME140_1.dll und elf
# api-ms-win-crt-*.dll - keine davon lag im Zip. tools/check_exe_imports.py
# meldete am veroeffentlichten rc600 "Importpruefung: 16 Beanstandung(en)".
# Ohne VC++-Redistributable, das mindestens so neu ist wie die Bauwerkzeuge
# (so verlangt es Microsoft), startet so ein Programm gar nicht.
#
# /MT bindet die Laufzeit ins Programm (etwa 1 MB mehr). Die DLLs NEBEN die
# .exe zu legen waere keine Loesung: der Updater ersetzt alles ausser der
# laufenden .exe mit MoveFileExW, und eine geladene DLL laesst sich nicht
# ersetzen (gui/update_win32.cpp). Seit rc601 prueft der ctest exe_importe
# die Importtabelle bei jedem Testlauf.
#
# Eigene Bauordner (Fuzzing mit AddressSanitizer) koennen weiterhin
# -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL angeben.
if(MSVC AND NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# --- REL-TEMPO: Uebersetzungs-Cache (ccache) ----------------------------------
#
# shank 14.11.: ein Release soll nicht jedes Mal alles neu uebersetzen ("nur der neue
# Code"). rc612 brauchte im Runner 55-60 min Bau, und im Visual-Studio-Generator
# uebersetzt cl die Dateien eines Projekts nacheinander (kein /MP: bhed_core allein).
# Mit -DBEHAVED_CCACHE=<ccache.exe> wird jede Datei ein eigener cl-Aufruf (MSBuild
# MultiToolTask, parallel wie /MP) ueber ccache; dafuer stehen die Debug-Infos in der
# .obj (/Z7 statt /Zi - eine gemeinsame Compiler-PDB kann kein Cache liefern). Der Code
# bleibt derselbe, die PDB schreibt weiter der Linker (Vergleich und Messung:
# docs/intern/NOTIZEN_reltempo_1511.md). Gedacht fuer frische Bauordner wie im Runner.
# Leer (Vorgabe): alles wie bisher.
set(BEHAVED_CCACHE "" CACHE FILEPATH "ccache.exe: Uebersetzungs-Cache (je Datei ein cl-Aufruf, /Z7 statt /Zi)")
set(BHED_DEBUGINFO /Zi)
if(BEHAVED_CCACHE)
  if(NOT EXISTS "${BEHAVED_CCACHE}")
    message(FATAL_ERROR "BEHAVED_CCACHE=${BEHAVED_CCACHE}: die Datei fehlt")
  endif()
  if(CMAKE_GENERATOR MATCHES "^Visual Studio")
    # ccache als "cl.exe": MSBuild ruft es statt cl auf, ccache findet das echte cl im
    # PATH, den MSBuild fuer die Werkzeuge setzt. MultiToolTask: eine Datei je Aufruf
    # (ccache kann keine Buendel), EnforceProcessCountAcrossBuilds: zusammen hoechstens
    # so viele cl wie Kerne, auch wenn mehrere Projekte gleichzeitig bauen.
    # TrackFileAccess=false: sonst verbucht der FileTracker die Dateien, die ccache in
    # seinen Cache schreibt, als Ausgaben des Projekts, und "Clean" loescht sie wieder
    # (gemessen 15.11.: jeder Neubau ein Fehlgriff). Ohne Tracker uebersetzt MSBuild bei
    # jedem Bau jede Datei - ueber den Cache, also schnell und nie veraltet.
    set(BHED_CCACHE_CL ${CMAKE_BINARY_DIR}/ccache_cl)
    configure_file(${BEHAVED_CCACHE} ${BHED_CCACHE_CL}/cl.exe COPYONLY)
    set(CMAKE_VS_GLOBALS "CLToolExe=cl.exe" "CLToolPath=${BHED_CCACHE_CL}" "UseMultiToolTask=true"
                         "EnforceProcessCountAcrossBuilds=true" "TrackFileAccess=false")
  else()
    set(CMAKE_C_COMPILER_LAUNCHER ${BEHAVED_CCACHE})
    set(CMAKE_CXX_COMPILER_LAUNCHER ${BEHAVED_CCACHE})
    # clang-cl unter Ninja (bhed_q3map2): CMake laesst die Abhaengigkeiten mit -clang:-MD/-MF schreiben (gcc-Form) - die
    # kennt ccache nicht (gemessen 16.11.: alle 429 Aufrufe "unsupported compiler option"). Mit /showIncludes wie bei cl;
    # dieselben Abhaengigkeiten, an den Objektdateien aendert das nichts. C: src/q3map2/CMakeLists.txt nach enable_language(C).
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
      set(CMAKE_DEPFILE_FLAGS_CXX "/showIncludes")
      set(CMAKE_CXX_DEPFILE_FORMAT msvc)
    endif()
  endif()
  set(BHED_DEBUGINFO /Z7)
  message(STATUS "Uebersetzungs-Cache: ${BEHAVED_CCACHE} (/Z7)")
endif()

add_library(bhed_core STATIC
  src/script.cpp
  src/update.cpp
  # Stufe 8c: die Einstellungen aus %APPDATA%\behaved nach %APPDATA%\jkstudio uebernehmen
  src/umzug.cpp
  # rc601 tour: JSON lesen und schreiben (der Leser stammt aus update.cpp).
  src/json.cpp
  # rc601 tour: Tutorials im Programm - Daten, Zielangaben, Pruefungen,
  # Ablauf, Fortschritt, Suche im Handbuch (die Oberflaeche: gui/tour.cpp).
  src/tour.cpp
  # p_render: Zeilenumbruch mit CJK-Zeichen (gui/textumbruch.cpp nutzt ihn fuer ImGui-Text).
  src/umbruch.cpp
  # MR4 Punkt 7: Texturkompression wie das Spiel (DXT5) fuer die Vorschau unter Jedi Academy / Jedi Outcast.
  src/dxt.cpp
  # H1: der Helfer - Index ueber Touren, Handbuch, Menues und Einstellungen.
  src/hilfe.cpp
  # H1: die freiwillige KI-Anbindung - Werkzeuge, MCP (JSON-RPC), HTTP-Pruefung, Chat.
  src/ki.cpp
  src/bhc.cpp
  src/validate.cpp
  src/tree.cpp
  src/edit.cpp
  src/ibi.cpp
  src/befehlszeile.cpp
  src/i18n.cpp
  src/changelog.cpp
  src/mpfelder.cpp
  src/theme.cpp
  src/settings.cpp
  src/fensteranordnung.cpp
  src/keys.cpp
  src/diag.cpp
  src/bsp.cpp
  src/enttext.cpp
  # rc609 B2: Mission <-> Map, Abgleich der Entities nach dem Bau
  src/kartemission.cpp
  src/inflate.cpp
  src/pk3.cpp
  src/pk3write.cpp
  # rc609 W2a Punkt 5 (F5): Temp-Datei, Schliessen pruefen, atomar umbenennen
  src/sicherschreiben.cpp
  src/entdefs.cpp
  src/missionbau.cpp
  src/wegpunkte.cpp
  # rc609 M0: vorhandene Modelle in die Karte (Klassen je Spiel, Lage, Boden, Browser, Live)
  src/modellsetzen.cpp
  src/moveranim.cpp
  src/roffanim.cpp
  src/missionsgraph.cpp
  src/sound.cpp
  src/timeline.cpp
  src/spuren.cpp
  src/pmanim.cpp
  src/rumpfwinkel.cpp
  # Zeitleiste 2: Untertitel wie das Spiel (Pakete, Schluessel, CG_CaptionText)
  src/untertitel.cpp
  # Zeitleiste 2 Punkt 1: Aufnehmen (gesteuerte Figur -> Laufziele, nur wo noetig)
  src/aufnahme.cpp
  src/bspgeo.cpp
  src/gpucam.cpp
  src/gpuconst.cpp
  src/gpudraw.cpp
  src/gpushader.cpp
  src/gpuskin.cpp
  src/gpustate.cpp
  src/mapview.cpp
  # rc601 saber: Lichtschwerter beruehren Waende und einander (Funken, Klang,
  # gekuerzte Klinge) wie WP_SaberDamageTrace/CG_AddSaberBladeGo. Siehe
  # bhed/saberkontakt.h.
  src/saberkontakt.cpp
  # KAMPF (19.11.2026): Kaempfe in Zwischensequenzen wie im Spiel - die Zugwahl des Lichtschwerts als
  # woertlich geschnittene Engine-Scheibe je Regelwerk (tools/kampf_scheibe.py). Siehe bhed/kampf.h.
  src/kampfszene.cpp
  src/kampf/kampf.cpp
  src/kampf/kampf_flug.cpp
  src/kampf/kampf_md.cpp
  src/kampf/kampf_oj.cpp
  # rc601 integ: der zentrale Schalter OpenJK / Movie Duels. Siehe
  # bhed/regelwerk.h.
  src/regelwerk.cpp
  # rc601 saber (Review): Brandspuren an Waenden - CG_CreateSaberMarks,
  # R_MarkFragments, cg_marks.cpp. Siehe bhed/saberspuren.h.
  src/saberspuren.cpp
  src/image.cpp
  src/interplay.cpp
  src/image_jpeg.cpp
  src/image_png.cpp
  src/shaderscript.cpp
  # MR8 Punkt 1: ein Bild je Name wie im Spiel (R_FindImageFile_NoLoad). Siehe bhed/bildregister.h.
  src/bildregister.cpp
  # REST4 Punkt 2: was das Spiel vor der Welt registriert (Menues, HUD, NPC-Klassen, Fahrzeuge). Siehe bhed/vorwelt.h.
  src/vorwelt.cpp
  src/glm.cpp
  src/gla.cpp
  # Modell-Block 1a-1: das Modelldokument (Halbkanten, LOD, Undo) und die Ghoul2-Regeln
  # (Flaechen an/aus, Wurzel, LOD, Grenzen je Zielspiel). Siehe bhed/modell/.
  src/modell/dokument.cpp
  src/modell/g2.cpp
  src/modell/gewichte.cpp
  src/modell/animcfg.cpp
  src/modell/glmdatei.cpp
  src/modell/xsiaufnahme.cpp
  src/modell/rig.cpp
  src/modell/animkurven.cpp
  src/modell/ik.cpp
  src/modell/figuranim.cpp
  src/modell/physik.cpp
  src/modell/retarget.cpp
  src/modell/animimport.cpp
  src/modell/md3datei.cpp
  # mbvers: Bearbeiten in der Pose - gezogene Wege je Ecke ueber die Umkehrung ihrer Knochenmischung in die Bindepose
  src/modell/posiert.cpp
  # Modell-Block 1b: UV erstellen - abgeleitet aus WhiteoutLib/WhiteoutFlakes (BSD-3 mit LICENSE-AI.md), eigener Ordner
  # wof/ mit Lizenzkopf je Datei (licenses/WhiteoutFlakes-BSD-3.txt). Siehe bhed/modell/wof/uv.h.
  src/modell/wof/uv_inseln.cpp
  src/modell/wof/uv_abflachen.cpp
  src/modell/wof/uv_anordnen.cpp
  src/modell/wof/uv_naehte.cpp
  src/modell/wof/uv_pruefen.cpp
  src/modell/wof/uv_befehle.cpp
  src/modell/wof/uv_formkarten.cpp
  # Modell-Block 1d: Modellieren (Vielecke, Werkzeuge, Grundkoerper) - ebenso aus WhiteoutLib/WhiteoutFlakes abgeleitet,
  # siehe bhed/modell/wof/poly.h
  src/modell/wof/mesh_netz.cpp
  src/modell/wof/mesh_werkzeuge.cpp
  src/modell/wof/mesh_werkzeuge2.cpp
  src/modell/wof/mesh_grundkoerper.cpp
  # MRESTE 3b: Chamfer-Segmente wie Blenders Bevel (Profile, gleiche Sehnen, Eckengitter) - aus Blender 5.0
  # bmesh_bevel.cc portiert, GPL-2.0-or-later, siehe src/modell/wof/fase_blender.h
  src/modell/wof/fase_blender.cpp
  # Modell-Block 1c: Texture Painting (neu geschrieben) - siehe bhed/modell/malen.h
  src/modell/malen.cpp
  src/modell/malen_datei.cpp
  src/camtrack.cpp
  src/scene.cpp
  # rc602: SP_NPC_* -> NPC_type (beide Regelwerke), siehe bhed/npcklasse.h.
  src/npcklasse.cpp
  # rc602: Abgleich aller Karten mit dem Spiel (Selbsttest kartenpruefung).
  src/kartenpruefung.cpp
  # rc602: Gegenstaende der Karte (items.dat, G_CallSpawn, FinishSpawningItem).
  src/gegenstaende.cpp
  # rc602: Shaderstufen der Figuren (ComputeColors/ComputeTexCoords).
  src/figurstufen.cpp
  # rc604: surfaceSprites (Gras, Buesche, Regenspritzer) wie
  # tr_surfacesprites.cpp. Siehe bhed/grasflaechen.h.
  src/grasflaechen.cpp
  # Waffe und Lichtschwerter einer Figur ueber die Zeit (SET_WEAPON,
  # SET_SABER*, Handmodelle). Siehe den Kopf der Datei.
  src/ausruestung.cpp
  src/mover.cpp
  # EINE Uhr fuer Kamerabahn, Zeitleiste und Szene. Warum, steht in
  # bhed/clock.h.
  src/clock.cpp
  # Der ICARUS-Nachbau: alle Skripte einer Zwischensequenz Bild fuer Bild
  # ausfuehren (run, affect, do/dowait, use, Spawner). Siehe bhed/ablauf.h.
  src/ablauf.cpp
  # rc601 bewegung: Schwerkraft wie Pmove (fallen, Stufen, Boden). Siehe
  # bhed/scene.h, schwerkraftEinrechnen.
  src/schwerkraft.cpp
  src/todesanim.cpp
  src/abwurf.cpp
  src/gesicht.cpp
  src/holster.cpp
  src/areaportal.cpp
  src/portalsicht.cpp   # rc609 P: Spiegel und Portalkameras wie die Engine
  src/himmelbox.cpp
  src/schmerz.cpp
  src/geschuetz.cpp
  # rc601 bewegung: Laufziele ohne Weg im Wegnetz (STEER::SafeToGoTo /
  # NAV::GoTo). Siehe bhed/scene.h, navZieleOhneWeg.
  src/navweg.cpp
  # rc601 bewegung: Laufen und Wege wie im Spiel (STEER, NAV::GoTo, A*,
  # Pmove je Denkbild). Siehe bhed/navlauf.h.
  src/navlauf.cpp
  # rc601 bewegung: Spuren gegen die Brushes der Karte (CM_BoxTrace) fuer
  # NAV/STEER. Siehe bhed/kollision.h.
  src/kollision.cpp
  # ROFF-Bahnen (*.rof) fuer play ( "PLAY_ROFF", ... ): lesen wie
  # G_LoadRoff, abspielen wie G_Roff. Siehe bhed/roff.h.
  src/roff.cpp
  # Zahlen aus Textdateien lesen, ohne Ausnahmen. EINE Stelle, die weiss,
  # dass std::from_chars keine fuehrenden Leerzeichen ueberspringt.
  src/num.cpp
  # .md3-Modelle: Konsolen, Kisten, Rohre, Raumschiffe. 1549 Entities in den
  # Karten der Mod zeigen darauf.
  src/md3.cpp
  # Die Wellenformen der Shader: deformVertexes wave, rgbGen wave.
  src/wave.cpp
  # Effekte. Der Leser und die Simulation stammen aus efxed und sind dort
  # gegen FxScheduler.cpp und FxPrimitives.cpp gebaut; hier kommt nur das
  # Zeichnen dazu (src/efxdraw.cpp).
  src/efx_gp2.cpp
  src/efx_effect.cpp
  src/efx_read.cpp
  src/efx_sim.cpp
  src/efx_curve.cpp
  src/efxdraw.cpp
  # EFXGRENZE: der Vorrat der Effekt-Primitive des Spiels (MAX_EFFECTS), PVS und cullrange - Siehe bhed/efxvorrat.h.
  src/efxvorrat.cpp
  src/arbeiter.cpp
  src/mission.cpp)
target_include_directories(bhed_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
# third_party als SYSTEM: dann schweigt der Uebersetzer ueber fremden Code.
#
# minimp3.h erzeugt bei /W4 ein Dutzend C4244 ("moeglicher Datenverlust").
# Die sind nicht falsch, aber wir koennen sie nicht beheben - es ist fremder
# Code, und ein Eingriff ginge beim naechsten Abgleich verloren. Warnungen,
# die niemand beheben kann, verdecken nur die eigenen.
target_include_directories(bhed_core SYSTEM PUBLIC
                           ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
# Modell-Block Stufe 2: G2C (third_party/g2c, DennisHerrm/G2C-toolkit, GPL-2.0) - dotXSI lesen und gegen ein Skelett
# auswerten wie Carcass, Knochen in 14 Bytes packen. Fremder Code als eigenes Ziel ohne unsere Warnungspolitik (wie imgui).
# (die Liste ueber file(GLOB): lint_sources prueft Pfade "src/*.cpp" gegen die eigenen Quellen)
file(GLOB BHED_G2C_QUELLEN CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/g2c/src/*.cpp)
add_library(g2c STATIC ${BHED_G2C_QUELLEN})
target_include_directories(g2c SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/g2c/include)
if(MSVC)
  target_compile_options(g2c PRIVATE /W0 /utf-8)
else()
  target_compile_options(g2c PRIVATE -w)
endif()
target_link_libraries(bhed_core PRIVATE g2c)
# Modell-Block 1b: xatlas (third_party/xatlas, jpcy/xatlas f700c779 wie WhiteoutFlakes, MIT) - Karten nach der Form
# (Quick unwrap "Requisit", Naehte nach Form). Eine Uebersetzungseinheit, fremder Code ohne unsere Warnungspolitik.
add_library(xatlas STATIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/xatlas/xatlas.cpp)
target_include_directories(xatlas SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/xatlas)
if(MSVC)
  target_compile_options(xatlas PRIVATE /W0 /EHsc /bigobj /utf-8)
else()
  target_compile_options(xatlas PRIVATE -w)
endif()
target_link_libraries(bhed_core PRIVATE xatlas)
# CW-MODELL (15.11.): meshoptimizer (third_party/meshoptimizer, zeux/meshoptimizer v1.3, MIT) - der Vereinfacher fuer die
# Detailstufen (simplifier.cpp, allocator.cpp; bhed/modell/detailstufen.h). Fremder Code ohne unsere Warnungspolitik.
add_library(meshoptimizer STATIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/meshoptimizer/simplifier.cpp
                                 ${CMAKE_CURRENT_SOURCE_DIR}/third_party/meshoptimizer/allocator.cpp)
target_include_directories(meshoptimizer SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/meshoptimizer)
if(MSVC)
  target_compile_options(meshoptimizer PRIVATE /W0 /utf-8)
else()
  target_compile_options(meshoptimizer PRIVATE -w)
endif()
target_link_libraries(bhed_core PRIVATE meshoptimizer)

if(MSVC)
  target_compile_options(bhed_core PUBLIC /W4 /permissive- /utf-8 /Zc:__cplusplus)
  # Stufe 8d Punkt 3: der eigene Code hat 0 Warnungen (bis 8g 130) - und behaelt sie: /WX fuer
  # alles, was bhed_core bindet (Programm, Tests, Werkzeuge). third_party und imgui sind eigene
  # Ziele bzw. SYSTEM-Includes und bleiben ausgenommen; ebenso bhed_q3map2 (Flags von q3map2).
  option(BEHAVED_WARNUNGEN_FEHLER "Warnungen im eigenen Code als Fehler (/WX)" ON)
  if(BEHAVED_WARNUNGEN_FEHLER)
    target_compile_options(bhed_core PUBLIC /WX)
  endif()
  target_compile_definitions(bhed_core PUBLIC _CRT_SECURE_NO_WARNINGS NOMINMAX)

  # Ausweg fuer einen INTERNEN COMPILERFEHLER.
  #
  # MSVC 14.50 (Visual Studio 18) stuerzt bei manchen Rechnern in der
  # Codeerzeugung ab - "INTERNER COMPILERFEHLER in CL.exe", Rueckgabe
  # -1073741819, das ist eine Zugriffsverletzung IM UEBERSETZER. Nicht unser
  # Code ist falsch; der Uebersetzer kommt mit ihm nicht zurecht.
  #
  # Zwei Stellschrauben, die in solchen Faellen fast immer helfen:
  #
  #   /Ob1   weniger Einbetten von Funktionen. Die Codeerzeugung arbeitet
  #          dann mit kleineren Einheiten, und genau dort stuerzt sie ab.
  #   /MP-   jede Datei einzeln statt in Buendeln. Das Buendel war hier
  #          image_png + shaderscript + glm + gla + camtrack + scene +
  #          mission; einzeln uebersetzt faellt oft auf, WELCHE Datei es
  #          ist.
  #
  # Kostet etwas Geschwindigkeit im fertigen Programm - aber ein Programm,
  # das sich nicht bauen laesst, ist unendlich langsam.
  option(BEHAVED_MSVC_SAFE_CODEGEN
         "Vorsichtige Codeerzeugung - Ausweg bei internem Compilerfehler" OFF)
  if(BEHAVED_MSVC_SAFE_CODEGEN)
    target_compile_options(bhed_core PRIVATE /Ob1)
    message(STATUS "Vorsichtige Codeerzeugung: /Ob1")
  endif()
else()
  # -Wshadow dazu.
  #
  # MSVC meldet Verdeckungen seit jeher als C4456 und hatte bei /W4 sechs
  # Stellen gefunden, die hier stumm durchliefen - GCC macht das nur mit
  # -Wshadow, und das war nicht eingeschaltet. Ein Bau, der weniger findet
  # als der andere, ist der schlechtere Bau.
  #
  # Eine verdeckte Variable ist selten sofort ein Fehler, aber sie ist
  # immer eine Falle: wer spaeter die aeussere meint und die innere
  # erwischt, sucht lange.
  target_compile_options(bhed_core PUBLIC -Wall -Wextra -Wshadow)
endif()

# --- Eingebaute Daten (rc601 release) ------------------------------------
#
# Eine behaved.exe ALLEIN lief bis rc600 nicht: ohne data\base daneben kam
# "behaved.bhc not found in ..." und das Programm endete mit 2
# (gui/main_win32.cpp). Fuer die eigenstaendige .exe im Release stecken die
# Dateien von data/base jetzt im Programm (bhed/eingebaut.h); fehlt der Ordner
# neben der .exe, packt behaved sie in den Einstellungsordner aus.
target_sources(bhed_core PRIVATE src/eingebaut.cpp)
# Stufe 8d: Echtheit des Updates (SHA-256 und ECDSA P-256 mit BCrypt, Windows-Bordmittel)
# und das Einspielen ueber einen Zwischenordner (src/update_einspielen.cpp, ctest update).
if(WIN32)
  # REL-TEMPO: Manifest, Delta-Pakete und der ganze Ablauf (Programm und Starter, src/update_delta.cpp)
  target_sources(bhed_core PRIVATE src/update_einspielen.cpp src/update_delta.cpp)
  target_link_libraries(bhed_core PUBLIC bcrypt)
  # H1: KI-Anbindung - DPAPI, WinHTTP (TLS), lokaler MCP-Server (nur 127.0.0.1), stdio.
  target_sources(bhed_core PRIVATE src/ki_win32.cpp)
  target_link_libraries(bhed_core PUBLIC winhttp ws2_32 crypt32)
endif()
include(${CMAKE_CURRENT_SOURCE_DIR}/tools/eingebaute_daten.cmake)
file(GLOB BEHAVED_EINGEBAUT CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/base/*")
# rc604: der Befehlssatz fuer Jedi Outcast (data/jk2, tools/gen_jk2daten.py)
# kommt mit - im Programm unter "jk2/<name>", ausgepackt neben data/base.
file(GLOB BEHAVED_EINGEBAUT_JK2 CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/jk2/*")
list(APPEND BEHAVED_EINGEBAUT ${BEHAVED_EINGEBAUT_JK2})
# Karten-Editor (Stufe 1b): die Entitaetsklassen data/karte/<spiel>/*.def -
# im Programm unter "karte/<spiel>/<name>", ausgepackt nach data/karte.
file(GLOB BEHAVED_EINGEBAUT_KARTE CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/karte/*/*")
list(APPEND BEHAVED_EINGEBAUT ${BEHAVED_EINGEBAUT_KARTE})
# Preset-Bibliothek (Animations-Import): data/presets/presets.txt und data/presets/<quelle>/*.bvh, ausgepackt nach data/presets
file(GLOB BEHAVED_EINGEBAUT_PRESETS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/presets/*.txt" "${CMAKE_CURRENT_SOURCE_DIR}/data/presets/*/*")
list(APPEND BEHAVED_EINGEBAUT ${BEHAVED_EINGEBAUT_PRESETS})
behaved_eingebaute_daten(bhed_core ${CMAKE_BINARY_DIR}/eingebaut/eingebaute_daten.inc ${BEHAVED_EINGEBAUT})

# Werkzeug
add_executable(bhed tools/bhed_cli.cpp tools/bhed.manifest)   # rc610 F78: UTF-8 als Codepage
target_link_libraries(bhed PRIVATE bhed_core)

# Befehlsmodell neben die .exe legen, damit bhed ohne --data laeuft
add_custom_command(TARGET bhed POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_CURRENT_SOURCE_DIR}/data/base
          $<TARGET_FILE_DIR:bhed>/data/base
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_CURRENT_SOURCE_DIR}/data/jk2
          $<TARGET_FILE_DIR:bhed>/data/jk2)

# --- REL-TEMPO: JK-Studio-Starter.exe, der eine Download-Link ----------------------
#
# shank 14.11.: "lassen wir die aktuelle exe einfach weg in Zukunft und bieten eine zentrale an und
# der Rest wird automatisch geupdated". Klein: kein ImGui, nicht bhed_core (dessen Uebersetzungstabelle
# allein mehrere MB hat) - nur der Updater (update*.cpp) mit dem Zip-Leser und den eigenen Texten
# (starter/starter_texte.inc, tools/gen_starter_texte.py). Pruefung: ctest starter, starter_texte.
if(WIN32 AND MSVC)
  add_executable(jkstudio_starter WIN32
    starter/starter_win32.cpp starter/starter.rc
    src/update.cpp src/update_einspielen.cpp src/update_delta.cpp src/json.cpp src/pk3.cpp src/inflate.cpp src/diag.cpp
    src/sicherschreiben.cpp)
  set_target_properties(jkstudio_starter PROPERTIES OUTPUT_NAME JK-Studio-Starter)
  target_include_directories(jkstudio_starter PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_options(jkstudio_starter PRIVATE /W4 /permissive- /utf-8 /Zc:__cplusplus)
  if(BEHAVED_WARNUNGEN_FEHLER)
    target_compile_options(jkstudio_starter PRIVATE /WX)
  endif()
  target_compile_definitions(jkstudio_starter PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
  target_link_libraries(jkstudio_starter PRIVATE bcrypt winhttp)
  # das Manifest steht in starter/starter.rc (wie bei jkstudio.exe)
  target_link_options(jkstudio_starter PRIVATE /MANIFEST:NO /ENTRY:wWinMainCRTStartup)
endif()

# --- Stufe 3: q3map2 aus NetRadiant-Custom 20260114 als bhed_q3map2.exe -----------
# (src/q3map2/CMakeLists.txt; die Quellen liegen unveraendert unter third_party).
option(BEHAVED_Q3MAP2 "q3map2 (Karten bauen) mitbauen" ${MSVC})
# Stufe 5 Punkt 6: q3map2 mit clang-cl statt MSVC - dieselben Ergebnisse
# (q3map2_vergleich, der Byte-Vergleich wie Stufe 3), -light 14-21 % und -vis
# bis 25 % schneller (docs/intern/NOTIZEN_karte5.md). BEHAVED_Q3MAP2_LLVM = Ordner mit
# clang-cl.exe, lld-link.exe, llvm-lib.exe und llvm-rc.exe (LLVM 23.1.4, mit
# dieser Fassung ist verglichen); leer = MSVC wie bisher. q3map2 wird dann als
# eigenes Projekt mit Ninja und clang-cl gebaut (tools/karte/q3map2_clang.cmake,
# Ordner q3map2_clang im Bauordner) und neben behaved.exe gelegt. clang-cl und
# lld-link finden Visual Studio und das Windows SDK selbst.
set(BEHAVED_Q3MAP2_LLVM "" CACHE PATH "LLVM-bin-Ordner mit clang-cl: q3map2 damit bauen (schneller, gleiches Ergebnis)")
set(BHED_Q3MAP2_ZIEL "")
if(MSVC AND BEHAVED_Q3MAP2)
  set(BHED_Q3_CLANG OFF)
  if(BEHAVED_Q3MAP2_LLVM AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    find_program(BHED_NINJA ninja
                 HINTS "${CMAKE_GENERATOR_INSTANCE}/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja"
                       "${BEHAVED_Q3MAP2_LLVM}")
    set(BHED_Q3_FEHLT "")
    foreach(w clang-cl lld-link llvm-lib llvm-rc)
      if(NOT EXISTS "${BEHAVED_Q3MAP2_LLVM}/${w}.exe")
        string(APPEND BHED_Q3_FEHLT " ${w}.exe")
      endif()
    endforeach()
    if(NOT BHED_NINJA)
      string(APPEND BHED_Q3_FEHLT " ninja.exe")
    endif()
    if(BHED_Q3_FEHLT)
      message(WARNING "BEHAVED_Q3MAP2_LLVM=${BEHAVED_Q3MAP2_LLVM}: es fehlt${BHED_Q3_FEHLT} - q3map2 wird mit MSVC gebaut")
    else()
      set(BHED_Q3_CLANG ON)
    endif()
  endif()
  if(BHED_Q3_CLANG)
    set(BHED_Q3_CLANG_BAU ${CMAKE_BINARY_DIR}/q3map2_clang)
    # tools/karte/q3map2_clang.cmake: beim ersten Mal konfigurieren, dann
    # Ninja bauen lassen und die .exe neben behaved.exe kopieren - bei jedem
    # Bau (Ninja ist schnell, wenn nichts zu tun ist).
    add_custom_target(bhed_q3map2_clang ALL
      COMMAND ${CMAKE_COMMAND} -DQUELLE=${CMAKE_CURRENT_SOURCE_DIR} -DBAU=${BHED_Q3_CLANG_BAU} -DLLVM=${BEHAVED_Q3MAP2_LLVM}
              -DNINJA=${BHED_NINJA} -DZIEL=${CMAKE_BINARY_DIR}/bin/$<CONFIG>/bhed_q3map2.exe
              "-DCCACHE=${BEHAVED_CCACHE}"
              -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_clang.cmake
      COMMENT "bhed_q3map2 (clang-cl)"
      USES_TERMINAL VERBATIM)
    add_executable(bhed_q3map2 IMPORTED GLOBAL)
    foreach(k Release Debug RelWithDebInfo MinSizeRel)
      string(TOUPPER ${k} K)
      set_target_properties(bhed_q3map2 PROPERTIES IMPORTED_LOCATION_${K} ${CMAKE_BINARY_DIR}/bin/${k}/bhed_q3map2.exe)
    endforeach()
    set(BHED_Q3MAP2_ZIEL bhed_q3map2_clang)
    message(STATUS "q3map2: clang-cl aus ${BEHAVED_Q3MAP2_LLVM}")
  else()
    add_subdirectory(src/q3map2)
    set(BHED_Q3MAP2_ZIEL bhed_q3map2)
  endif()
endif()

# Stufe 9 Punkt 2: assimp 6.0.2 (BSD-3, GPL-vertraeglich) fuer den Geometrie-Import im Editor.
# Mit dem MSVC-q3map2 (add_subdirectory(src/q3map2)) gibt es das Ziel schon; sonst (q3map2 mit
# clang-cl als eigener Bau) hier eines. rc610 MODOBJ: mit allen Lesern, die assimp von sich aus baut -
# dieselben wie in NRCs libassimp-6.dll (assmodel: der Modell-Browser zeigt jede Endung davon) und im
# q3map2 (misc_model); ohne M3D, USD, VRML und C4D (in assimp aus, auch in NRCs DLL nicht).
if(NOT TARGET assimp)
  set(BHED_TP9 ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  if(NOT TARGET bhed_zlib)
    add_library(bhed_zlib STATIC
      ${BHED_TP9}/zlib/adler32.c ${BHED_TP9}/zlib/compress.c ${BHED_TP9}/zlib/crc32.c ${BHED_TP9}/zlib/deflate.c
      ${BHED_TP9}/zlib/gzclose.c ${BHED_TP9}/zlib/gzlib.c ${BHED_TP9}/zlib/gzread.c ${BHED_TP9}/zlib/gzwrite.c
      ${BHED_TP9}/zlib/infback.c ${BHED_TP9}/zlib/inffast.c ${BHED_TP9}/zlib/inflate.c ${BHED_TP9}/zlib/inftrees.c
      ${BHED_TP9}/zlib/trees.c ${BHED_TP9}/zlib/uncompr.c ${BHED_TP9}/zlib/zutil.c)
    target_include_directories(bhed_zlib PUBLIC ${BHED_TP9}/zlib)
    target_compile_definitions(bhed_zlib PRIVATE _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE)
    if(MSVC)
      target_compile_options(bhed_zlib PRIVATE /W0 /utf-8)
    endif()
  endif()
  set(ZLIB_FOUND TRUE CACHE INTERNAL "")
  set(ZLIB_INCLUDE_DIR ${BHED_TP9}/zlib CACHE INTERNAL "")
  set(ZLIB_INCLUDE_DIRS ${BHED_TP9}/zlib CACHE INTERNAL "")
  set(ZLIB_LIBRARIES bhed_zlib CACHE INTERNAL "")
  set(ZLIB_LIBRARY bhed_zlib CACHE INTERNAL "")
  if(NOT TARGET ZLIB::ZLIB)
    add_library(ZLIB::ZLIB ALIAS bhed_zlib)
  endif()
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT ON CACHE BOOL "" FORCE)
  foreach(o ZLIB TESTS SAMPLES ASSIMP_TOOLS DRACO USE_CCACHE)
    set(ASSIMP_BUILD_${o} OFF CACHE BOOL "" FORCE)
  endforeach()
  set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
  set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
  set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
  set(ASSIMP_INJECT_DEBUG_POSTFIX OFF CACHE BOOL "" FORCE)
  set(ASSIMP_IGNORE_GIT_HASH ON CACHE BOOL "" FORCE)
  # REL-TEMPO: mit dem Uebersetzungs-Cache dieselben Debug-Infos als /Z7 statt assimps /Zi (ASSIMP_INSTALL_PDB) - sonst
  # nimmt ccache keine der ~400 Dateien von assimp (gemessen: "Compiler option /Zi is unsupported").
  if(BEHAVED_CCACHE)
    set(ASSIMP_INSTALL_PDB OFF CACHE BOOL "" FORCE)
  endif()
  add_subdirectory(${BHED_TP9}/assimp ${CMAKE_BINARY_DIR}/assimp_editor EXCLUDE_FROM_ALL)
  if(BEHAVED_CCACHE AND MSVC)
    target_compile_options(assimp PRIVATE $<$<CONFIG:Release>:/Z7>)
  endif()
endif()
target_link_libraries(bhed_core PRIVATE assimp)

# --- Oberflaeche -------------------------------------------------------
#
# Dear ImGui 1.92 oder neuer wird erwartet. Nicht mitgeliefert:
#   git clone --depth 1 -b v1.92.9b-docking https://github.com/ocornut/imgui.git
set(IMGUI_DIR "" CACHE PATH "Pfad zu Dear ImGui (>= 1.92)")

if(WIN32 AND IMGUI_DIR AND EXISTS "${IMGUI_DIR}/imgui.cpp")
  # Direct3D 11 nur, wenn verzoegertes Laden moeglich ist.
  #
  # Fest gebunden stuenden d3d11.dll und d3dcompiler_47.dll in der
  # Importtabelle - Windows laedt das Programm dann gar nicht, wenn eine
  # davon fehlt, und der Rueckfall auf OpenGL kaeme nie zum Zug. MSVC kann
  # /DELAYLOAD, MinGW nicht; dort wird nur OpenGL gebaut.
  option(BEHAVED_D3D11 "Direct3D 11 mitbauen (braucht /DELAYLOAD)" ${MSVC})

  # Dear ImGui als eigenes Ziel, OHNE unsere Warnungspolitik.
  #
  # Mit -Werror scheitert der Bau an ImGuis eigenen Quellen: GCC meldet dort
  # falsch-positive -Warray-bounds in DockNodeTreeUpdatePosSize und
  # IsMouseDragging. Fremdcode gehoert nicht unter unsere Regeln - wir
  # koennen ihn nicht aendern, und ein abgeschalteter -Werror im ganzen
  # Projekt waere der falsche Preis dafuer.
  add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    $<$<BOOL:${BEHAVED_D3D11}>:${IMGUI_DIR}/backends/imgui_impl_dx11.cpp>
    # D3D12 Stufe 1 (rc612): die Oberflaeche wahlweise auf Direct3D 12
    $<$<BOOL:${BEHAVED_D3D11}>:${IMGUI_DIR}/backends/imgui_impl_dx12.cpp>)
  target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends
                             ${CMAKE_CURRENT_SOURCE_DIR}/gui)
  target_compile_definitions(imgui PUBLIC IMGUI_USER_CONFIG="imgui_config.h")
  if(MSVC)
    target_compile_options(imgui PRIVATE /W0)
  else()
    target_compile_options(imgui PRIVATE -w)
  endif()

  add_executable(behaved WIN32
    gui/app.cpp
    gui/app_view3d.cpp
    gui/app_portalsicht.cpp   # rc609 P: Spiegel und Portalkameras aus der .bsp (Vorschau und Karten-Editor)
    gui/app_mission.cpp
    gui/app_dateiort.cpp
    gui/app_kartemission.cpp
    gui/app_effektvorrat.cpp   # EFXGRENZE: Effekte wie im Spiel in der Mission-Vorschau
    gui/app_enttext.cpp
    gui/app_lumpedit.cpp
    gui/app_karte_texturliste.cpp
    gui/uiicons.cpp
    gui/app_ansichten.cpp
    gui/app_zeitleiste.cpp
    gui/app_kamera.cpp
    gui/app_wegpunkte.cpp
    gui/app_deckung.cpp
    gui/app_modellsetzen.cpp
    gui/app_modell.cpp
    gui/app_modelltab.cpp
    gui/app_modelltab_ansicht.cpp
    gui/app_modelltab_kopf.cpp   # MBKOPF: Kopfzeile der Ansicht bedienbar, Anzeige-Schalter dort
    gui/app_modelltab_nav.cpp    # MBNAV: Navigation in den Ansichten wie 3ds Max bzw. Blender
    gui/app_modelltab_mb2.cpp
    gui/app_modelltab_mb3.cpp
    gui/app_modelltab_rig.cpp
    gui/app_modelltab_kurven.cpp
    gui/app_modelltab_zeit.cpp
    gui/app_modelltab_ik.cpp
    gui/app_modelltab_physik.cpp
    gui/app_modelltab_retarget.cpp
    gui/wof/app_modelltab_uv.cpp
    gui/wof/app_modelltab_mesh.cpp
    gui/wof/app_modelltab_viewcube.cpp   # MBKOPF: ViewCube (Max) und Navigations-Gizmo (Blender)
    gui/app_modelltab_malen.cpp
    gui/app_modelltab_explorer.cpp
    gui/app_animation.cpp
    gui/app_figuranim.cpp
    gui/app_wetter.cpp
    gui/app_gras.cpp
    gui/app_ton.cpp
    gui/app_saber.cpp
    gui/app_macht.cpp
    gui/app_schuss.cpp
    # rc601 bewegung: Schwerkraft der Figuren gegen die Karte
    gui/app_bewegung.cpp
    # rc601 integ: der zentrale Schalter OpenJK / Movie Duels
    gui/app_regelwerk.cpp
    # Menue-Editor M1: der Arbeitsbereich Menu Editor (.menu als Text und Vorschau)
    gui/app_menue.cpp
    # M2 Punkt 2: Videos ueber Media Foundation lesen (fuer den RoQ-Import)
    gui/videoimport_win32.cpp
    gui/schrift_ttf.cpp
    # Stufe 1b: der Arbeitsbereich Karten-Editor (NetRadiant-Custom)
    gui/app_karte.cpp
    gui/app_karte_befehle.cpp
    # Stufe 3: Karten bauen (Build-Menue, Customize, RunBSP, Ueberwachung)
    gui/app_karte_bau.cpp
    gui/karte_bau_win32.cpp
    gui/app_karte_leck.cpp
    gui/app_karte_portale.cpp
    gui/app_karte_bsp.cpp
    gui/app_karte_rueck.cpp
    gui/app_karte_zusammen.cpp
    gui/app_karte_optimierer.cpp
    gui/app_karte_echtlicht.cpp
    gui/app_karte_spielbild.cpp
    gui/app_karte_shadereditor.cpp
    gui/app_karte_plugins.cpp
    gui/app_karte_brushexport.cpp
    gui/app_karte_kleineplugins.cpp
    gui/app_karte_terrain.cpp
    gui/app_karte_geoimport.cpp
    gui/app_karte_cwimport.cpp
    gui/app_karte_sprung.cpp
    gui/app_karte_assets.cpp
    gui/app_karte_modellsetzen.cpp
    gui/app_karte_ueberblenden.cpp
    gui/app_karte_spielen.cpp
    gui/app_karte_logik.cpp
    gui/app_karte_ansichtsmodi.cpp
    gui/app_karte_spiegel.cpp
    gui/app_karte_undoliste.cpp
    gui/app_karte_meshtex.cpp
    gui/karte_qtdialog.cpp
    gui/app_karte_menue.cpp
    gui/app_karte_dialoge.cpp
    gui/app_karte_csg.cpp
    gui/app_karte_formen.cpp
    gui/app_karte_transform.cpp
    gui/app_karte_patch.cpp
    gui/app_karte_si.cpp
    gui/app_karte_tags.cpp
    gui/app_karte_datei.cpp
    gui/app_karte_filter.cpp
    gui/app_karte_ebenen.cpp
    gui/app_karte_modelle.cpp
    gui/app_karte_modellbrowser.cpp
    gui/karte_vektoricons.cpp
    gui/app_karte_xy.cpp
    gui/app_karte_cam.cpp
    gui/app_karte_auswahl.cpp
    gui/app_karte_texturen.cpp
    gui/app_karte_entitaeten.cpp
    gui/app_karte_konsole.cpp
    gui/app_karte_qtmenue.cpp
    gui/karte_gpu_win32.cpp
    gui/tastatur_win32.cpp
    gui/backend_win32.cpp
    # Direct3D 12 (rc612): Geraet, Swapchain, die Befehlsliste des Bildes und die Oberflaeche; der Abgeber fuehrt die
    # Zeichenbefehle der 3D-Ansichten (Schnittstelle ID3D11Device/ID3D11DeviceContext) auf Direct3D 12 aus
    $<$<BOOL:${BEHAVED_D3D11}>:gui/backend_d3d12_win32.cpp>
    $<$<BOOL:${BEHAVED_D3D11}>:gui/abgeber12_geraet_win32.cpp>
    $<$<BOOL:${BEHAVED_D3D11}>:gui/abgeber12_kontext_win32.cpp>
    $<$<BOOL:${BEHAVED_D3D11}>:gui/abgeber12_protokoll_win32.cpp>
    gui/gpumap_win32.cpp
    gui/main_win32.cpp
    gui/platform_win32.cpp
    # Stufe 3, Punkt 0: Textbreiten wie Qt 5 (DirectWrite, Entwurfsmasse)
    gui/qttext_win32.cpp
    gui/audio_win32.cpp
    gui/icons_gen.cpp
    gui/selbsttest.cpp
    # rc601 tour: das Element-Register (bis rc600 in selbsttest.cpp) - auch
    # fuer die Tutorials im Programm, gefiltert.
    gui/elemente.cpp
    # REST613: der Text eines fertigen Bilds aus den Zeichenlisten (Laufpfade in Handbuchbildern).
    gui/bildtext.cpp
    # p_render: ImGui-Text mit Umbruch zwischen CJK-Zeichen.
    gui/textumbruch.cpp
    # UIFORM: Formular-Baustein und Mindestgroessen aller Fenster.
    gui/ui_formular.cpp
    # rc601 tour: Tutorials im Programm - Fenster, Hervorhebung, Auswertung.
    gui/tour.cpp
    # H1: Messwerte aller Bereiche fuer die Tutorials (zahl:<name>).
    gui/tour_messwerte.cpp
    # H1: der Helfer (F1) und die freiwillige KI-Anbindung (MCP, Chat).
    gui/hilfe.cpp
    gui/ki.cpp
    # dock1: Panels herausnehmen, andocken, Anordnungen je Bereich.
    gui/fenster_dock.cpp
    # rc609 T1: ganze Tabs in eigenen Fenstern.
    gui/tabfenster.cpp
    # dock4: Map Editor und Menu Editor im DockSpace (Vorgabe aus ihren Teilern).
    gui/dockvorgabe.cpp
    gui/update_win32.cpp
    gui/vektoricons.cpp
    gui/wache_win32.cpp
    # Symbol, Versionsangaben und Manifest. Ohne das zeigt der Explorer das
    # Standardsymbol, und Rechtsklick -> Details bleibt leer.
    res/behaved.rc)
  # Stufe 8c: das Programm heisst JK Studio, die Datei jkstudio.exe (das Ziel heisst
  # intern weiter "behaved"; $<TARGET_FILE:behaved> in den ctests folgt dem Namen).
  set_target_properties(behaved PROPERTIES OUTPUT_NAME jkstudio)
  # IM_ASSERT wird ueber gui/imgui_config.h umgeleitet (IMGUI_USER_CONFIG am
  # Ziel imgui), damit eine ImGui-Zusicherung im Protokoll landet und nicht
  # nur im Meldungskasten der Laufzeitbibliothek.
  # MSVC erzeugt selbst ein Manifest und legt es als Ressource 1 ab. Unseres
  # steht schon in res/behaved.rc - dann bricht der Ressourcenwandler ab:
  #     CVT1100: Doppelte Ressource. type:MANIFEST, name:1
  #     LNK1123: Fehler bei der Konvertierung in COFF
  # MinGW macht das nicht, deshalb faellt es erst beim Bau mit Visual Studio
  # auf. /MANIFEST:NO schaltet das erzeugte ab; unseres bleibt und ist das
  # bessere - es nennt die unterstuetzten Windows-Fassungen und die Codepage.
  if(MSVC)
    # target_link_options, nicht set_target_properties(LINK_FLAGS): die
    # Eigenschaft ist eine einzige Zeichenkette, und wer sie spaeter noch
    # einmal setzt, ueberschreibt alles davor. Die /DELAYLOAD-Angaben weiter
    # unten laufen ebenfalls ueber target_link_options und wuerden dabei
    # lautlos verschwinden.
    target_link_options(behaved PRIVATE /MANIFEST:NO)
    # Eine PDB auch im Release (rc596): ohne sie ist ein Absturzabbild
    # (behaved-absturz.dmp, gui/wache.h) kaum zu lesen. Am Code aendert das
    # nichts; /OPT:REF und /OPT:ICF stehen ausdruecklich da, weil /DEBUG sie
    # sonst abschaltet. Die PDB wird nicht ausgeliefert, nur aufbewahrt.
    # REL-TEMPO: mit BEHAVED_CCACHE /Z7 (die Debug-Infos in der .obj) - die PDB schreibt der Linker.
    target_compile_options(behaved PRIVATE $<$<CONFIG:Release>:${BHED_DEBUGINFO}>)
    target_compile_options(bhed_core PRIVATE $<$<CONFIG:Release>:${BHED_DEBUGINFO}>)
    target_compile_options(imgui PRIVATE $<$<CONFIG:Release>:${BHED_DEBUGINFO}>)
    target_link_options(behaved PRIVATE $<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF>)
    # Der Selbsttest ist eine einzige grosse Datei voller Lambdas - mehr als
    # die 65536 Abschnitte einer normalen Objektdatei (C1128).
    set_source_files_properties(gui/selbsttest.cpp PROPERTIES COMPILE_OPTIONS /bigobj)
    # TEST1411d: ebenso app_view3d.cpp (mit app_view3d_spiel.inc) - mit dem Zwischenspeicher der Missionsliste ueber der Grenze
    set_source_files_properties(gui/app_view3d.cpp PROPERTIES COMPILE_OPTIONS /bigobj)
  endif()

  target_link_libraries(behaved PRIVATE bhed_core imgui opengl32 gdi32 imm32 dwmapi comdlg32 ole32 shell32 uuid version winmm winhttp ws2_32)
  # reste2 Punkt 5: der Quellordner fuer den Selbsttest - liegt der Laufordner ausserhalb der
  # Arbeitskopie, findet er seine Testdaten (tests/karte/q3map2) dort, wie die ctests ihre ueber CMake.
  set_property(SOURCE gui/selbsttest.cpp APPEND PROPERTY COMPILE_DEFINITIONS "BHED_QUELLORDNER=\"${CMAKE_CURRENT_SOURCE_DIR}\"")
  # Stufe 3: das Build-Menue startet bhed_q3map2.exe neben behaved.exe - mit
  # behaved immer mitbauen (lauf_wp.sh baut nur das Ziel behaved).
  if(BHED_Q3MAP2_ZIEL)
    add_dependencies(behaved ${BHED_Q3MAP2_ZIEL})
  endif()

  if(BEHAVED_D3D11)
    target_compile_definitions(behaved PRIVATE BHED_WITH_D3D11)
    target_link_libraries(behaved PRIVATE d3d11 d3dcompiler d3d12 dxgi)
    if(MSVC)
      target_link_options(behaved PRIVATE
        # D3D12 Stufe 1: d3d12.dll und dxgi.dll ebenso verzoegert (CreateDXGIFactory2,
        # D3D12CreateDevice, imgui_impl_dx12) - fehlt D3D12, startet das Programm trotzdem
        # und nimmt Direct3D 11.
        /DELAYLOAD:d3d11.dll /DELAYLOAD:d3dcompiler_47.dll /DELAYLOAD:d3d12.dll /DELAYLOAD:dxgi.dll)
      target_link_libraries(behaved PRIVATE delayimp)
    endif()
  endif()

  if(MSVC)
    # Menue-Editor M2: Media Foundation (Video-Import) fehlt in Windows N - verzoegert
    # binden, gui/videoimport_win32.cpp prueft vor dem ersten Aufruf.
    target_link_options(behaved PRIVATE /DELAYLOAD:mfplat.dll /DELAYLOAD:mfreadwrite.dll)
    target_link_libraries(behaved PRIVATE delayimp)
    target_link_options(behaved PRIVATE /ENTRY:wWinMainCRTStartup)
  else()
    target_link_options(behaved PRIVATE -municode)
  endif()

  add_custom_command(TARGET behaved POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/data/base
            $<TARGET_FILE_DIR:behaved>/data/base
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/data/jk2
            $<TARGET_FILE_DIR:behaved>/data/jk2
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/data/karte
            $<TARGET_FILE_DIR:behaved>/data/karte
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/data/presets
            $<TARGET_FILE_DIR:behaved>/data/presets)
elseif(WIN32)
  message(STATUS "Oberflaeche wird nicht gebaut: -DIMGUI_DIR=<pfad> setzen")
endif()

# --- Tracy (rc596) ----------------------------------------------------
#
# Zuschaltbarer Profiler: -DBEHAVED_TRACY=ON holt Tracy (BSD-Lizenz) beim
# Konfigurieren und schaltet die Messpunkte aus bhed/messpunkt.h ein. Ohne
# die Option bleibt alles beim Alten.
option(BEHAVED_TRACY "Messpunkte fuer den Profiler Tracy einbauen" OFF)
if(BEHAVED_TRACY)
  include(FetchContent)
  FetchContent_Declare(tracy
    GIT_REPOSITORY https://github.com/wolfpld/tracy.git
    GIT_TAG v0.11.1
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(tracy)
  target_link_libraries(bhed_core PUBLIC TracyClient)
  target_compile_definitions(bhed_core PUBLIC BHED_TRACY TRACY_ENABLE)
endif()

# --- Fuzzing (rc596) ---------------------------------------------------
#
# Ein libFuzzer-Ziel fuer alle Dateileser (tools/fuzzziel.cpp). Nur in einem
# eigenen Build-Ordner, zusammen mit dem AddressSanitizer:
#   cmake -B build-fuzz -DBEHAVED_FUZZ=ON -DBEHAVED_TESTS=OFF
#         -DCMAKE_CXX_FLAGS="/DWIN32 /D_WINDOWS /EHsc /fsanitize=address /Zi"
# Die Leser in bhed_core bekommen die Abdeckungszaehler, damit der Fuzzer
# sieht, welche Wege eine Eingabe neu oeffnet.
option(BEHAVED_FUZZ "libFuzzer-Ziel fuer die Dateileser bauen (MSVC)" OFF)
if(BEHAVED_FUZZ AND MSVC)
  target_compile_options(bhed_core PRIVATE
    /fsanitize-coverage=inline-8bit-counters /fsanitize-coverage=edge
    /fsanitize-coverage=trace-cmp /fsanitize-coverage=trace-div)
  add_executable(fuzzziel tools/fuzzziel.cpp)
  target_link_libraries(fuzzziel PRIVATE bhed_core)
  target_compile_options(fuzzziel PRIVATE /fsanitize=fuzzer)
  target_link_options(fuzzziel PRIVATE /INCREMENTAL:NO)
endif()

# --- Pruefstaende ------------------------------------------------------
# Stufe 8d Punkt 2: statische Analyse. MSVC /analyze fuer den eigenen Code (bhed_core und das
# Programm, third_party ausgenommen: /analyze:external- und SYSTEM-Includes). Nur im eigenen
# Bauordner von tools/analyse/statische_analyse.py (Ninja, compile_commands.json fuer clang-tidy).
option(BEHAVED_ANALYSE "MSVC /analyze fuer den eigenen Code (tools/analyse)" OFF)
if(BEHAVED_ANALYSE AND MSVC)
  target_compile_options(bhed_core PRIVATE /analyze /analyze:external- /analyze:WX-)
  if(TARGET behaved)
    target_compile_options(behaved PRIVATE /analyze /analyze:external- /analyze:WX-)
  endif()
endif()
# Die Analyse als ctest (dauert mit eigenem Bauordner etwa 30 Minuten, darum nur auf Wunsch):
# cmake -DBEHAVED_ANALYSE_CTEST=ON, dann ctest -R statische_analyse.
option(BEHAVED_ANALYSE_CTEST "ctest statische_analyse (clang-tidy und /analyze, lang)" OFF)
if(BEHAVED_ANALYSE_CTEST)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_FOUND)
    add_test(NAME statische_analyse COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/analyse/statische_analyse.py)
    set_tests_properties(statische_analyse PROPERTIES TIMEOUT 7200)
  endif()
endif()
option(BEHAVED_TESTS "Pruefstaende bauen" ON)
if(BEHAVED_TESTS)
  enable_testing()
  set(BEHAVED_DATA "${CMAKE_CURRENT_SOURCE_DIR}/data/base")
  set(BEHAVED_BHC  "${BEHAVED_DATA}/behaved.bhc")
  set(BEHAVED_SUPP "${BEHAVED_DATA}/supplement.bhc")
  # Ordner mit .icarus-Skripten. Ohne ihn laufen nur die Tests, die keinen
  # brauchen. Setzen mit:  cmake -DBEHAVED_SCRIPTS=C:/pfad/zu/JAscripts
  set(BEHAVED_SCRIPTS "" CACHE PATH "Ordner mit .icarus-Skripten (JAscripts)")
  set(BEHAVED_IBI "" CACHE FILEPATH "Eine echte .ibi-Datei zum Vergleich")
  set(BEHAVED_IBIDIR "" CACHE PATH "Ordner mit echten .ibi von IBIZE.EXE")
  if(BEHAVED_IBIDIR)
    add_test(NAME engine_liest_auf
             COMMAND enginecheck ${BEHAVED_IBIDIR})
    add_test(NAME ibi_gegen_ibize
             COMMAND ibiround ${BEHAVED_IBIDIR} ${BEHAVED_BHC} ${BEHAVED_DATA} ${BEHAVED_SUPP})
  endif()

  # blockmove, einzelkind, kennungen und tabellen liefen bisher NUR ueber
  # tools/verify.sh. Wer mit CMake baut, hat sie nie gesehen - genau die
  # Sorte Luecke, die tools/verify.sh bei den Quelldateien hatte (rc531).
  foreach(t checks keytest diagtest bsptest bspgeotest mapviewtest imagetest glmtest glatest camtracktest scenetest missiontest pk3test soundtest timelinetest enginecheck screenshot roundtrip checkall edittest edittour treedump fuzz editfuzz ibitest ibiround shaderabgleich)
    add_executable(${t} tests/${t}.cpp)
    target_link_libraries(${t} PRIVATE bhed_core)
  endforeach()

  foreach(t blockmove einzelkind kennungen abweisung sprache makrozeilen rundlauf_kennung tabellen)
    add_executable(${t} tests/${t}.cpp)
    target_link_libraries(${t} PRIVATE bhed_core)
  endforeach()
  # Die Proben des GPU-Wegs und des Gluehens. Sie lagen in tests/, wurden
  # aber nicht gebaut - Aenderungen an Konstantenlagen, Shadertext und
  # Zeichenliste liefen damit ungeprueft durch (rc568, gDeformSpread).
  foreach(t gpuconst gpudraw gpushader gpustate gpucam gpuskin wavetest efxtest efxvorrat ersetzen mover leiche schmerz himmelbox arbeiter saberkontakt saberspuren kampf npcklasse kartenpruefung figurstufen grasflaechen fenster tabfenster)
    add_executable(${t}_probe tests/${t}.cpp)
    target_link_libraries(${t}_probe PRIVATE bhed_core)
    add_test(NAME ${t} COMMAND ${t}_probe)
  endforeach()
  # REST612: readSettings liest nach dem Umbau zur Tabelle Schluessel -> Leser jede Zeile wie die alte else-if-Kette
  add_executable(einstellungenalle tests/einstellungen_alle.cpp)
  target_link_libraries(einstellungenalle PRIVATE bhed_core)
  add_test(NAME einstellungen_alle COMMAND einstellungenalle ${CMAKE_CURRENT_SOURCE_DIR}/tests/einstellungen/alle_erwartet.txt)
  # FIX6 P50: Glanz/Umgebung einer skalierten Figur - der Figur-Vertex-Shader auf WARP, ohne entSkala wie mit (MSVC, D3D11).
  if(MSVC)
    add_executable(figurglanz_probe tests/figurglanz.cpp)
    target_link_libraries(figurglanz_probe PRIVATE bhed_core d3d11 d3dcompiler)
    add_test(NAME figurglanz COMMAND figurglanz_probe)
  endif()
  # Uebersetzt jeder erzeugte Shader wirklich? Braucht d3dcompiler (MSVC).
  if(MSVC)
    add_executable(hlslprobe tests/hlslprobe.cpp)
    target_link_libraries(hlslprobe PRIVATE bhed_core d3dcompiler)
    add_test(NAME hlsl COMMAND hlslprobe)
    # FIX4 P33: der HLSL-Text von tcMod turb als Compute-Shader auf WARP (und der Grafikkarte) gegen rd-vanilla, bitgleich
    add_executable(turbgpu_probe tests/turbgpu.cpp)
    target_link_libraries(turbgpu_probe PRIVATE bhed_core d3d11 d3dcompiler)
    add_test(NAME turbgpu COMMAND turbgpu_probe)
    # FIX5: deformVertexes (wave, normal, bulge, move) der Karte und der Figuren als Compute-Shader gegen rd-vanilla, bitgleich
    add_executable(defgpu_probe tests/defgpu.cpp)
    target_link_libraries(defgpu_probe PRIVATE bhed_core d3d11 d3dcompiler)
    # TESTTEMPO (rc612): der laengste ctest-Fall in zwei Teilen nebeneinander - WARP (mit den Gegenproben ohne Geraet)
    # und Grafikkarte; zusammen dieselben Zeilen wie `defgpu_probe` ohne Angabe
    add_test(NAME defgpu COMMAND defgpu_probe warp)
    add_test(NAME defgpu_grafikkarte COMMAND defgpu_probe grafikkarte)
    # REST3 Punkt 7: der Bytecode der Shader mit Bitgleichheits-Anspruch - [precise] je beitragender Anweisung, keine mad/dp/div/sqrt
    # (D3D11.3 Functional Spec 3.1.3) - der Beleg fuer Grafikkarten, auf denen nicht gemessen wird
    add_executable(precisebeleg_probe tests/precisebeleg.cpp)
    target_link_libraries(precisebeleg_probe PRIVATE bhed_core d3dcompiler)
    add_test(NAME precisebeleg COMMAND precisebeleg_probe)
  endif()
  # Alle Modelle und Karten der Spielordner laden und pruefen (lange Probe).
  # Ohne Ordner meldet sie "uebersprungen". Setzen mit:
  #   cmake -DBEHAVED_GAMEDIRS="C:/.../base;C:/.../MD"
  add_executable(meshmasse tests/meshmasse.cpp)
  target_link_libraries(meshmasse PRIVATE bhed_core)
  set(BEHAVED_GAMEDIRS "" CACHE STRING "Spielordner fuer meshmasse, mit ; getrennt")
  if(BEHAVED_GAMEDIRS)
    add_test(NAME netze COMMAND meshmasse ${BEHAVED_GAMEDIRS})
  endif()
  # Der ICARUS-Nachbau (bhed/ablauf.h): Takt, do/dowait, affect, INSERT,
  # Signale, use auf Skriptstarter und Spawner.
  # Waffe und Lichtschwerter (src/ausruestung.cpp): SET_WEAPON, SET_SABER*,
  # Klingen, Farben, Handmodelle. Mit drei Argumenten (.bhc, Kopfdateien,
  # Ordner mit ausgepackten .pk3) zaehlt sie zusaetzlich die echten Skripte.
  add_executable(waffentest tests/waffentest.cpp)
  target_link_libraries(waffentest PRIVATE bhed_core)
  add_test(NAME waffen COMMAND waffentest)
  # Auto-Updater ohne Netz: JSON von GitHub, Fassungen, Zielpfade im .zip.
  # REL-TEMPO: dazu Manifest, Delta und der Ablauf Delta -> volles Paket (tests/updatetest_delta.cpp)
  add_executable(updatetest tests/updatetest.cpp tests/updatetest_echtheit.cpp tests/updatetest_delta.cpp)
  target_link_libraries(updatetest PRIVATE bhed_core)
  add_test(NAME update COMMAND updatetest)
  # Stufe 8c: Umbenennung - der Einstellungsordner zieht von behaved nach jkstudio um (Kopie)
  add_executable(umzugtest tests/umzugtest.cpp)
  target_link_libraries(umzugtest PRIVATE bhed_core)
  add_test(NAME umzug COMMAND umzugtest)
  # rc610 F78 (B8-6, B8-7, B8-8): bhed mit Dateinamen ausserhalb der Codepage, Schreibfehler, Aufruf ueber den PATH
  add_executable(bhedclitest tests/bhedclitest.cpp)
  add_dependencies(bhedclitest bhed)
  add_test(NAME bhed_cli COMMAND bhedclitest $<TARGET_FILE:bhed> ${CMAKE_CURRENT_BINARY_DIR})
  # Stufe 8c: der Updater von rc604 (aus git 8cc7bd1e) gegen einen lokalen Testserver -
  # das Programm; den Server, das Paket und den Start danach macht tools/karte/updater_uebergang.py
  # (ctest updater_uebergang, unten bei den q3map2-Tests: braucht jkstudio.exe und bhed_q3map2.exe)
  if(WIN32)
    add_executable(uebergangtest tests/uebergangtest.cpp)
    target_include_directories(uebergangtest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_link_libraries(uebergangtest PRIVATE bhed_core winhttp)
    # der Code von rc604 ruft std::filesystem::u8path (C++20: veraltet) - so wie er war
    target_compile_definitions(uebergangtest PRIVATE _SILENCE_CXX20_U8PATH_DEPRECATION_WARNING)
    # REL-TEMPO: ebenso der Updater von rc612 (git 348f0e345, rc606-rc612) - tests/uebergang/alt612_*.inc aus
    # tools/karte/gen_uebergang612.py; holt das Release im neuen Format (Starter, Manifest, Deltas neben dem .zip)
    add_executable(uebergangtest612 tests/uebergangtest612.cpp)
    target_include_directories(uebergangtest612 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_link_libraries(uebergangtest612 PRIVATE bhed_core winhttp bcrypt)
  endif()
  # rc601 tour: die Tutorials im Programm ohne Oberflaeche - Kennung <-> Text,
  # JSON, Tourdaten, Zielangaben, Schrittfolge, Fortschritt, Suche. Das
  # Argument ist der Handbuchordner: sind handbuch/<sprache>/touren.json
  # erzeugt (tools/handbuch/gen_handbuch.py), werden sie mitgeprueft.
  add_executable(tourtest tests/tourtest.cpp)
  target_link_libraries(tourtest PRIVATE bhed_core)
  add_test(NAME tour COMMAND tourtest ${CMAKE_CURRENT_SOURCE_DIR}/handbuch)
  # p_render: Zeilenumbruch mit CJK-Zeichen (Zeilenanfang/-ende-Sperren, lateinisch wie ImGui).
  add_executable(umbruchtest tests/umbruchtest.cpp)
  target_link_libraries(umbruchtest PRIVATE bhed_core)
  add_test(NAME umbruch COMMAND umbruchtest)
  # OFFEN613: der Ordner des Programms aus dem Pfad der .exe (bhed/programmordner.h) - Wurzel eines Laufwerks, normaler Ordner,
  # langer Pfad, UNC; dazu die Verbindungen der Aufrufer ("ordner / datei" und "ordner + \\datei")
  add_executable(programmordnertest tests/programmordnertest.cpp)
  target_link_libraries(programmordnertest PRIVATE bhed_core)
  # ZUSTAND Teil 2 (K1): mit dem Quellordner sucht die Probe nach eigenen Herleitungen des Programmordners neben ordnerVon
  add_test(NAME programmordner COMMAND programmordnertest ${CMAKE_CURRENT_SOURCE_DIR})
  # MR4 Punkt 7: Texturkompression wie das Spiel (DXT5, bhed/dxt.h) - Grau 32 des Standardbilds wie im Spielfoto 33 32 33.
  add_executable(dxttest tests/dxttest.cpp)
  target_link_libraries(dxttest PRIVATE bhed_core)
  add_test(NAME dxt COMMAND dxttest)
  # H1: der Helfer - Woerter, Ortskatalog, Trefferquote (Top 3, vier Sprachen).
  add_executable(hilfetest tests/hilfetest.cpp)
  target_link_libraries(hilfetest PRIVATE bhed_core)
  add_test(NAME hilfe COMMAND hilfetest ${CMAKE_CURRENT_SOURCE_DIR}/handbuch)
  # H1: KI-Anbindung - Pruefungen (Host, Origin, Token), JSON-RPC mit boesartigen
  # Anfragen, Prompt-Injection, lokaler Fake-Server statt Netz, MCP-Testclient.
  add_executable(kitest tests/kitest.cpp)
  target_link_libraries(kitest PRIVATE bhed_core)
  add_test(NAME ki COMMAND kitest)
  # Gegenproben zur Code-Pruefung vom 03.10.2026 (Skriptkern, Kartenleser,
  # Einstellungen, Modell- und Archivleser).
  add_executable(pruefung tests/pruefung.cpp)
  target_link_libraries(pruefung PRIVATE bhed_core)
  if(WIN32)
    target_link_libraries(pruefung PRIVATE psapi)
  endif()
  add_test(NAME pruefung COMMAND pruefung ${BEHAVED_BHC} ${BEHAVED_DATA} ${BEHAVED_SUPP})
  # Das Wegnetz der NPCs: lesen wie die Engine, erzeugen, pruefen (wegpunkte.h).
  add_executable(wegpunkttest tests/wegpunkttest.cpp)
  target_link_libraries(wegpunkttest PRIVATE bhed_core)
  add_test(NAME wegpunkte COMMAND wegpunkttest)
  # rc609 W1: die Kantenpruefung des Spiels fuer den Editor = die der Simulation.
  add_executable(wegkantentest tests/wegkantentest.cpp)
  target_link_libraries(wegkantentest PRIVATE bhed_core)
  add_test(NAME wegkanten COMMAND wegkantentest)
  # rc609 W4: Kampfpunkte wie im Spiel (SP_point_combat, CP_FindCombatPointWaypoints).
  add_executable(kampfpunkttest tests/kampfpunkttest.cpp)
  target_link_libraries(kampfpunkttest PRIVATE bhed_core)
  add_test(NAME kampfpunkt COMMAND kampfpunkttest)
  # rc609 H2: Kampfpunkt-Vorschlaege hinter Deckung (NPC_FindCombatPoint CP_CLEAR|CP_COVER)
  add_executable(deckungtest tests/deckungtest.cpp)
  target_link_libraries(deckungtest PRIVATE bhed_core)
  add_test(NAME deckung COMMAND deckungtest)
  # rc609 M0: Modelle in die Karte - Klassen je Spiel, Lage wie Spiel und q3map2, Boden, Browser, Live
  add_executable(modellsetzentest tests/modellsetzentest.cpp)
  target_link_libraries(modellsetzentest PRIVATE bhed_core bhed_zlib)
  add_test(NAME modellsetzen COMMAND modellsetzentest ${CMAKE_CURRENT_BINARY_DIR})
  add_executable(moveranimtest tests/moveranimtest.cpp)
  target_link_libraries(moveranimtest PRIVATE bhed_core)
  add_test(NAME moveranim COMMAND moveranimtest)

  # Eine Mission anlegen und packen (missionbau.h, entdefs.h, writePk3).
  # rc609 W2a: einen Eintrag einer .pk3 ersetzen (Punkt 4), sicher schreiben (Punkt 5, F5)
  add_executable(pk3ersetzentest tests/pk3ersetzentest.cpp)
  target_link_libraries(pk3ersetzentest PRIVATE bhed_core bhed_zlib)
  add_test(NAME pk3ersetzen COMMAND pk3ersetzentest ${CMAKE_CURRENT_BINARY_DIR})
  add_executable(sicherschreibentest tests/sicherschreibentest.cpp)
  target_link_libraries(sicherschreibentest PRIVATE bhed_core)
  add_test(NAME sicherschreiben COMMAND sicherschreibentest ${CMAKE_CURRENT_BINARY_DIR})
  # rc609 W2b: Entities als Text, Leser wie das Spiel (F11-F13); lose Dateien wie das Spiel (F17)
  add_executable(enttexttest tests/enttexttest.cpp)
  target_link_libraries(enttexttest PRIVATE bhed_core)
  add_test(NAME enttext COMMAND enttexttest)
  # rc609 P: Spiegel und Portalkameras wie die Engine
  add_executable(portalsichttest tests/portalsichttest.cpp)
  target_link_libraries(portalsichttest PRIVATE bhed_core)
  add_test(NAME portalsicht COMMAND portalsichttest)
  # rc609 B2: Mission <-> Map, Abgleich der Entities nach dem Bau
  add_executable(kartemissiontest tests/kartemissiontest.cpp)
  target_link_libraries(kartemissiontest PRIVATE bhed_core)
  add_test(NAME kartemission COMMAND kartemissiontest)
  add_executable(losedateientest tests/losedateientest.cpp)
  target_link_libraries(losedateientest PRIVATE bhed_core bhed_zlib)
  add_test(NAME losedateien COMMAND losedateientest ${CMAKE_CURRENT_BINARY_DIR})
  add_executable(missionbautest tests/missionbautest.cpp)
  target_link_libraries(missionbautest PRIVATE bhed_core)
  add_test(NAME missionbau COMMAND missionbautest ${BEHAVED_BHC} ${BEHAVED_DATA} ${BEHAVED_SUPP}
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/md_twj_jedi.ent)
  add_executable(ablauftest tests/ablauftest.cpp)
  target_link_libraries(ablauftest PRIVATE bhed_core)
  add_test(NAME ablauf COMMAND ablauftest)
  # pruefung1: selbst gebaute Mini-Missionen je ICARUS-Befehlsgruppe, beide
  # Regelwerke, einmal mit Namen wie in den Originalen und einmal mit frischen
  # Namen - beide muessen dasselbe ergeben (nichts auf Originale zugeschnitten).
  add_executable(pruefmission tests/pruefmission.cpp)
  target_link_libraries(pruefmission PRIVATE bhed_core)
  add_test(NAME pruefmission COMMAND pruefmission)
  # Pruefung 2: Naeherungen 1:1 nach der Engine (Todesanimation, ...)
  add_executable(pruefung2 tests/pruefung2.cpp)
  target_link_libraries(pruefung2 PRIVATE bhed_core)
  add_test(NAME pruefung2 COMMAND pruefung2)
  # Pruefung 3: der Rest gegen das Spiel (Rumpfwinkel, Tod, Marken, Hocke, Hang ...)
  add_executable(pruefung3 tests/pruefung3.cpp)
  target_link_libraries(pruefung3 PRIVATE bhed_core)
  add_test(NAME pruefung3 COMMAND pruefung3)
  # Pruefung 4b: Entities, Effekte, Kamera gegen die Formeln der Engine
  add_executable(pruefung4b tests/pruefung4b.cpp)
  target_link_libraries(pruefung4b PRIVATE bhed_core)
  add_test(NAME pruefung4b COMMAND pruefung4b)
  # zeitleiste1: das Modell der Zeitleiste an einer eigenen Mini-Szene.
  add_executable(spurentest tests/spurentest.cpp)
  target_link_libraries(spurentest PRIVATE bhed_core)
  add_test(NAME spuren COMMAND spurentest)
  add_executable(pmanimtest tests/pmanimtest.cpp)
  target_link_libraries(pmanimtest PRIVATE bhed_core)
  add_test(NAME pmanim COMMAND pmanimtest)
  # Zeitleiste 6: Rumpf, Hals und Kopf (CG_G2ClientSpineAngles/NeckAngles, Motion-Bone-Korrektur)
  add_executable(rumpfwinkeltest tests/rumpfwinkeltest.cpp)
  target_link_libraries(rumpfwinkeltest PRIVATE bhed_core)
  add_test(NAME rumpfwinkel COMMAND rumpfwinkeltest)
  # Zeitleiste 2: Untertitel (Pakete je Spiel, Schluessel, eigene Mini-Dateien .str/.sp)
  add_executable(untertiteltest tests/untertiteltest.cpp)
  target_link_libraries(untertiteltest PRIVATE bhed_core)
  add_test(NAME untertitel COMMAND untertiteltest)
  # Zeitleiste 2 Punkt 1: aus einer gesteuerten Figur werden Laufziele, nur wo noetig
  add_executable(aufnahmetest tests/aufnahmetest.cpp)
  target_link_libraries(aufnahmetest PRIVATE bhed_core)
  add_test(NAME aufnahme COMMAND aufnahmetest)
  # rc601 bewegung: NPCs laufen, drehen sich und fallen wie im Spiel
  # (scene.cpp, ablauf.cpp) - reine Proben, dazu die md_twj-Daten.
  add_executable(bewegungtest tests/bewegungtest.cpp)
  target_link_libraries(bewegungtest PRIVATE bhed_core)
  add_test(NAME bewegung COMMAND bewegungtest
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/intro_jedi.txt
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/md_twj_jedi.ent)
  # rc604 fix604 (JK2 Stufe 3): Laufen wie in Jedi Outcast (NPC_MoveToGoal,
  # NPC_Accelerate, maps/<karte>.nav) - Teil 2 nur mit JK2-Installation.
  add_executable(jk2navtest tests/jk2navtest.cpp)
  target_link_libraries(jk2navtest PRIVATE bhed_core)
  add_test(NAME jk2nav COMMAND jk2navtest)
  # ROFF-Bahnen (bhed/roff.h): kleine Dateien im Speicher, beide Fassungen,
  # Zeitplan, Mover- und Figurenweg, Notizen, kaputte Dateien.
  add_executable(rofftest tests/rofftest.cpp)
  target_link_libraries(rofftest PRIVATE bhed_core)
  add_test(NAME roff COMMAND rofftest)
  # ROFF-Bahnen BAUEN (rc599): schreiben, aus Schluesseln backen, zerlegen,
  # die Markierung im Skript.
  add_executable(roffbautest tests/roffbautest.cpp)
  target_link_libraries(roffbautest PRIVATE bhed_core)
  add_test(NAME roffbau COMMAND roffbautest)
  # Jede .rof der Spielordner lesen und abspielen. Ohne BEHAVED_GAMEDIRS
  # meldet sie "uebersprungen" (wie meshmasse).
  add_executable(roffmasse tests/roffmasse.cpp)
  target_link_libraries(roffmasse PRIVATE bhed_core)
  add_test(NAME roffs COMMAND roffmasse ${BEHAVED_GAMEDIRS})
  add_test(NAME blockbewegung COMMAND blockmove)
  add_test(NAME einzelkind COMMAND einzelkind)
  add_test(NAME kennungen COMMAND kennungen)
  add_test(NAME abweisung COMMAND abweisung)
  add_test(NAME makrozeilen COMMAND makrozeilen)
  add_test(NAME sprache COMMAND sprache)
  add_executable(helferwerte tests/helferwerte.cpp)
  add_test(NAME helferwerte COMMAND helferwerte)
  add_test(NAME rundlauf_kennung COMMAND rundlauf_kennung
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/intro_jedi.txt)
  add_test(NAME tabellen COMMAND tabellen ${BEHAVED_BHC} ${BEHAVED_DATA})

  add_test(NAME tasten COMMAND keytest)
  add_test(NAME protokoll COMMAND diagtest)
  # rc610 F78 (B7-1): das Protokoll aus acht Faeden zugleich
  add_executable(diagfaeden tests/diagfaeden.cpp)
  target_link_libraries(diagfaeden PRIVATE bhed_core)
  add_test(NAME diag_faeden COMMAND diagfaeden ${CMAKE_CURRENT_BINARY_DIR})
  set(BEHAVED_BSP "" CACHE FILEPATH "Eine .bsp zum Pruefen des Entity-Lesers")
  add_test(NAME karte COMMAND bsptest ${BEHAVED_BSP})
  add_test(NAME kartengeometrie COMMAND bspgeotest ${BEHAVED_BSP})
  add_test(NAME kartenansicht COMMAND mapviewtest)
  add_test(NAME bilder COMMAND imagetest)
  set(BEHAVED_GLM "" CACHE FILEPATH "Ein .glm zum Pruefen des Modell-Lesers")
  set(BEHAVED_SKIN "" CACHE FILEPATH "Die zugehoerige .skin")
  set(BEHAVED_GLA "" CACHE FILEPATH "Eine .gla zum Pruefen des Skelett-Lesers")
  add_test(NAME modell COMMAND glmtest ${BEHAVED_GLM} ${BEHAVED_SKIN})
  # Modell-Block 1a-1: Dokument, Halbkanten, Rundlauf je LOD, Undo, Ghoul2-Regeln, Grenzen
  add_executable(modelldokumenttest tests/modell_dokument.cpp)
  target_link_libraries(modelldokumenttest PRIVATE bhed_core)
  add_test(NAME modell_dokument COMMAND modelldokumenttest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
  # Modell-Block 1a-2: Gewichte lesen, malen, spiegeln, uebernehmen wie das Spiel
  add_executable(modellgewichtetest tests/modell_gewichte.cpp)
  target_link_libraries(modellgewichtetest PRIVATE bhed_core)
  add_test(NAME modell_gewichte COMMAND modellgewichtetest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
  # Modell-Block Stufe 2: .glm/.gla schreiben, animation.cfg, Grenzen, Karten-GLA
  add_executable(modelldateientest tests/modell_dateien.cpp)
  target_link_libraries(modelldateientest PRIVATE bhed_core)
  add_test(NAME modell_dateien COMMAND modelldateientest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
  # Modell-Block Stufe 3: Knochen-Erkennung (Hand-Tabellen tests/rig_handtabelle.inc), Rig, Schicht, Backen, Posen
  add_executable(modellrigtest tests/modell_rig.cpp)
  target_link_libraries(modellrigtest PRIVATE bhed_core)
  add_test(NAME modell_rig COMMAND modellrigtest)
  # Modell-Block Stufe 3b: Kurven wie Blender, Animationswerkzeuge, Timing, Spiegeln, Aufraeumen, Reduzieren
  add_executable(modellkurventest tests/modell_kurven.cpp)
  target_link_libraries(modellkurventest PRIVATE bhed_core)
  add_test(NAME modell_kurven COMMAND modellkurventest)
  # Modell-Block Stufe 4: Zwei-Glied-IK, Fussrolle, Einrasten IK<->FK, Space Switching, Reduzieren mit Auswahl, Posen-Datei
  add_executable(modelliktest tests/modell_ik.cpp)
  target_link_libraries(modelliktest PRIVATE bhed_core)
  add_test(NAME modell_ik COMMAND modelliktest)
  # Modell-Block Stufe 7: Figuren im Mission-Tab animieren - Zeilen im Skript, Grundanimation, Wurzelweg/SET_ORIGIN, ICARUS,
  # Plaetze, Bauen (Rundlauf), fremde Raeume, IK-Schluessel im Dopesheet
  add_executable(modellfiguranimtest tests/modell_figuranim.cpp)
  target_link_libraries(modellfiguranimtest PRIVATE bhed_core)
  add_test(NAME modell_figuranim COMMAND modellfiguranimtest)
  # Modell-Block Stufe 6: Auto-Physik - Massen/Schwerpunkt, Stuetzflaeche, Parabel, Drehimpuls, Fusskontakt, Federkette, Filter
  add_executable(modellphysiktest tests/modell_physik.cpp)
  target_link_libraries(modellphysiktest PRIVATE bhed_core)
  add_test(NAME modell_physik COMMAND modellphysiktest)
  # Modell-Block Stufe 5: Retargeting - Vorlagen, Zuordnung, Retarget-Pose, Becken/FK/IK/Wurzel, Reach, Reihenfolge, Spruenge
  add_executable(modellretargettest tests/modell_retarget.cpp)
  target_link_libraries(modellretargettest PRIVATE bhed_core)
  add_test(NAME modell_retarget COMMAND modellretargettest)
  # Animations-Import (p_animimport): FBX/glTF/BVH/COLLADA aus einer eigenen Blender-Szene gegen Blenders Weltorte, BVH
  # gegen assimp, BVH-Rundlauf, Retargeting Mixamo-Namen -> JKA mit Fussrutschen; Preset-Bibliothek data/presets (Naht,
  # Quelle/Lizenz, Uebertragung)
  add_executable(modellanimimporttest tests/modell_animimport.cpp)
  target_link_libraries(modellanimimporttest PRIVATE bhed_core assimp)
  add_test(NAME modell_animimport COMMAND modellanimimporttest ${CMAKE_CURRENT_SOURCE_DIR}/tests/animimport ${CMAKE_CURRENT_SOURCE_DIR}/data/presets)
  # Werkzeug fuer die Preset-Bibliothek data/presets (kein Test, nicht ausgeliefert): tools/presetbau/presetbau.cpp
  add_executable(presetbau tools/presetbau/presetbau.cpp)
  target_link_libraries(presetbau PRIVATE bhed_core)
  # FIX2 P17: --von/--bis ausserhalb der Animation (testgang.bvh: 31 Bilder) gibt eine Meldung statt Lesen ausserhalb von roh
  add_test(NAME presetbau_bereich COMMAND presetbau ${CMAKE_CURRENT_SOURCE_DIR}/tests/animimport/testgang.bvh "#0" presetbau_bereich.bvh --von 50 --einmal)
  add_test(NAME presetbau_bereich2 COMMAND presetbau ${CMAKE_CURRENT_SOURCE_DIR}/tests/animimport/testgang.bvh "#0" presetbau_bereich2.bvh --von 20 --bis 10)
  set_tests_properties(presetbau_bereich presetbau_bereich2 PROPERTIES PASS_REGULAR_EXPRESSION "FEHLER --von/--bis")
  # Modell-Block 1b: UV erstellen - Inseln/Keile, LSCM, minimale Dehnung, Entspannen, Begradigen, Projektion, Packen ohne
  # Ueberlappung, Stapel, Naehte (Weg, Ring, Skelett, Winkel, Form), Pruefen; Abwickeln eines JKA-Modells mit Verzerrung und
  # Dichte; Rundlauf GLM/MD3 ohne Aenderung Byte fuer Byte, UV -> Datei -> UV gleich, Naht-Teilung behaelt Gewichte, Grenze
  add_executable(modelluvtest tests/modell_uv.cpp)
  target_link_libraries(modelluvtest PRIVATE bhed_core)
  add_test(NAME modell_uv COMMAND modelluvtest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
  # Modell-Block 1d: Modellieren (Werkzeuge, Grundkoerper, Grenzen, Rundlauf)
  # mbvers: Bearbeiten in der Pose (Umkehrung der Knochenmischung, Arbeitsnetz in die Pose und zurueck)
  add_executable(modellposierttest tests/modell_posiert.cpp)
  target_link_libraries(modellposierttest PRIVATE bhed_core)
  add_test(NAME modell_posiert COMMAND modellposierttest)
  add_executable(modellmeshtest tests/modell_mesh.cpp)
  target_link_libraries(modellmeshtest PRIVATE bhed_core)
  add_test(NAME modell_mesh COMMAND modellmeshtest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
  # Modell-Block 1c: Texture Painting - Strich auf bekannter UV, Ausbluten, Spiegeln, Rueckgaengig in Kacheln, Ebenen,
  # Werkzeuge, Umbacken, TGA/JPEG/PNG unbemalt bytegleich und bemalt im Format des Originals
  add_executable(modellmalentest tests/modell_malen.cpp)
  target_link_libraries(modellmalentest PRIVATE bhed_core)
  add_test(NAME modell_malen COMMAND modellmalentest)
  # pfix: Funde der Code-Pruefung Modell-Block - kaputte .md3/.gla/Figur-Kommentare/animation.cfg, Dokument-Schritte
  add_executable(modellpfixtest tests/modell_pfix.cpp)
  target_link_libraries(modellpfixtest PRIVATE bhed_core)
  add_test(NAME modell_pfix COMMAND modellpfixtest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
  add_test(NAME skelett COMMAND glatest ${BEHAVED_GLA})
  add_test(NAME mission COMMAND missiontest)
  add_test(NAME szene COMMAND scenetest
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/intro_jedi.txt
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/md_twj_jedi.ent)
  add_test(NAME kamerabahn COMMAND camtracktest
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/intro_jedi.txt
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/cin2_jedi.txt)
  set(BEHAVED_PK3 "" CACHE FILEPATH "Ein .pk3 zum Pruefen des Archivlesers")
  add_test(NAME archiv COMMAND pk3test ${BEHAVED_PK3})
  add_test(NAME klang COMMAND soundtest)
  add_test(NAME zeitleiste COMMAND timelinetest ${BEHAVED_BHC} ${BEHAVED_DATA}
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/intro_jedi.txt
           ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/cin2_jedi.txt)
  add_test(NAME gegenproben COMMAND checks ${BEHAVED_BHC} ${BEHAVED_DATA} ${BEHAVED_SUPP})
  add_test(NAME bildschirmfoto COMMAND screenshot ${BEHAVED_BHC} ${BEHAVED_DATA} ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/intro_jedi.txt
                   ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/gonkability.txt
                   ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/cin2_jedi.txt
                   ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/cin3_jedi.txt)
  if(BEHAVED_SCRIPTS)
    # Benannte Ausnahme: in seccam_planted.icarus fehlt in Zeile 55 das
    # Leerzeichen vor der schliessenden Klammer. Das ist Ravens Handarbeit -
    # genau ein Fall unter 30158 Argumentlisten, gemessen. Unser Schreiber
    # ist gleichmaessiger als die Vorlage.
    add_test(NAME rundlauf COMMAND roundtrip ${BEHAVED_SCRIPTS} seccam_planted.icarus)
    add_test(NAME befehlsmodell COMMAND checkall ${BEHAVED_SCRIPTS} ${BEHAVED_BHC} ${BEHAVED_DATA} ${BEHAVED_SUPP})
    add_test(NAME bearbeitungsrundgang COMMAND edittour ${BEHAVED_SCRIPTS} ${BEHAVED_BHC} ${BEHAVED_DATA} ${BEHAVED_SUPP})
    add_test(NAME bearbeiten COMMAND edittest ${BEHAVED_SCRIPTS} ${BEHAVED_BHC} ${BEHAVED_DATA} ${BEHAVED_SUPP})
    add_test(NAME fuzzer   COMMAND fuzz ${BEHAVED_SCRIPTS} ${BEHAVED_BHC} ${BEHAVED_DATA} 5000)
    add_test(NAME fuzzer_bearbeiten COMMAND editfuzz ${BEHAVED_SCRIPTS} ${BEHAVED_BHC} ${BEHAVED_DATA} 300)
    # Die .ibi-Probe laeuft IMMER.
    #
    # Hier stand `if(BEHAVED_IBI)`. Wer die Variable nicht setzte, bekam die
    # Probe schweigend gar nicht - und im Prueflauf sieht das genauso aus
    # wie bestanden. Von rc347 bis rc359 hat sie deshalb nichts geprueft.
    #
    # `-` heisst: die eingebaute start_cin2.IBI nehmen (30 Byte, siehe
    # tests/ibitest.cpp). Ein gesetztes BEHAVED_IBI geht weiterhin vor.
    if(BEHAVED_IBI)
      set(BEHAVED_IBI_ARG ${BEHAVED_IBI})
    else()
      set(BEHAVED_IBI_ARG "-")
    endif()
    add_test(NAME ibi COMMAND ibitest ${BEHAVED_IBI_ARG} ${BEHAVED_SCRIPTS} ${BEHAVED_BHC} ${BEHAVED_DATA} ${BEHAVED_SUPP})
  endif()
endif()

# --- Pruefungen fuer das Release (rc601 release) -------------------------
#
# Was beim Herunterladen zaehlt, lief bisher nirgends als Test: die
# Importpruefung meldete nur in build.bat einen Hinweis, das Zip entstand von
# Hand (siehe .github/workflows/release.yml und tools/release_paket.py).
if(BEHAVED_TESTS)
  # data/base im Programm (bhed/eingebaut.h): Byte fuer Byte gleich, und
  # loadCommandDb zaehlt aus der ausgepackten Kopie dasselbe wie aus data/base.
  add_executable(eingebautedatentest tests/eingebautedatentest.cpp)
  target_link_libraries(eingebautedatentest PRIVATE bhed_core)
  add_test(NAME eingebaute_daten COMMAND eingebautedatentest ${BEHAVED_DATA})

  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_Interpreter_FOUND)
    # Was behaved.exe FEST braucht. Nur Windows-DLLs duerfen dort stehen -
    # am rc600 standen die VC-Laufzeit (MSVCP140, VCRUNTIME140 ...) und elf
    # api-ms-win-crt-*.dll darin, die kein Zip mitbrachte.
    if(TARGET behaved)
      add_test(NAME exe_importe
               COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_exe_imports.py
                       $<TARGET_FILE:behaved>)
    endif()
    # REL-TEMPO: der Starter - seine Texte sind aktuell (tools/gen_starter_texte.py aus src/i18n.cpp), er bindet nur
    # Windows-DLLs fest, und er tut gegen einen lokalen Testserver, was er soll (tools/karte/starter_test.py: erster Start
    # voll, dann Delta, kaputtes Delta -> volles Paket, ohne Netz, Abbrechen, Ordner nicht beschreibbar); jkstudio.exe ist
    # dort eine Attrappe (tests/starter_attrappe.cpp), die nur aufschreibt, dass sie lief.
    add_test(NAME starter_texte COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_starter_texte.py --check)
    if(TARGET jkstudio_starter)
      add_executable(starter_attrappe tests/starter_attrappe.cpp)
      add_test(NAME starter_importe
               COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_exe_imports.py $<TARGET_FILE:jkstudio_starter>)
      add_test(NAME starter
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/starter_test.py
                       $<TARGET_FILE:jkstudio_starter> $<TARGET_FILE:starter_attrappe>)
      set_tests_properties(starter PROPERTIES TIMEOUT 600)
    endif()
    # Das Werkzeug fuer Zip, Pruefung und Notizen prueft sich selbst: es muss
    # die Fehler eines kaputten Zips finden (zwei oberste Ordner, "..",
    # Rueckstrich, Packverfahren 9, VC-Laufzeit in der .exe, falscher Name).
    add_test(NAME release_paket
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/release_paket.py selbsttest)
    # rc601: jede Handbuchseite in den vier ersten Sprachen (en, de, zh, ja) - kein
    # Text faellt auf Englisch zurueck, kein Bild mit Oberflaeche fehlt in
    # einer Sprache (Bilder nur, wenn handbuch/bilder vorhanden ist). Die
    # weiteren Sprachen (tools/sprachen.py) fallen auf Englisch zurueck; der
    # Bau nennt, was ihnen fehlt.
    add_test(NAME handbuch_sprachen
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/handbuch/gen_handbuch.py --pruefen)
    # Die Suche im Handbuch faltet Akzente ("animacion" findet das spanische
    # Wort mit Akut, "cestina" das tschechische mit Hacek) und markiert im Original - geprueft im Browser ohne Fenster
    # (Edge/Chrome; ohne Browser uebersprungen).
    add_test(NAME handbuch_suche
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/handbuch/suche_pruefen.py)
    # GESCHUETZHELL: das Licht der 3D-Ansicht in Handbuchbildern (tools/handbuch/bildlicht.txt) wie im Programm, in allen
    # Sprachen - geschuetz_feuer zeigte von rc608 bis rc613 das Licht vor der Umstellung auf das des Spiels (ohne Pillow
    # uebersprungen). Den Programmteil prueft der Selbsttest geschuetze mit BHED_GESCHUETZ_BILD=1.
    add_test(NAME handbuch_bildlicht
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/handbuch/bildlicht.py)
    # Changelog: neue Fassungen duerfen die weiteren Sprachen haben, alte ohne
    # sie bleiben gueltig (gen_changelog.py ohne Abbruch).
    add_test(NAME changelog_sprachen
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_changelog.py --selbsttest)
    # H1: der Ortskatalog des Helfers (src/hilfe_orte.inc) passt zu den Menues und
    # Einstellungen - sonst fand "Zeig es mir" einen umbenannten Menuepunkt nicht mehr.
    add_test(NAME hilfe_orte
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_hilfe_orte.py --check)
    # rc609 F9: was zur Karte gehoert, raeumt auch der Kartenwechsel weg (wie clearMap); der
    # Selbsttest nimmt absichtlich Zustaende heraus und muss sie gemeldet bekommen.
    add_test(NAME lint_mapstate
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_mapstate.py)
    add_test(NAME lint_mapstate_selbsttest
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_mapstate.py --selbsttest)
    # rc609 F: kein return zwischen BeginTable und EndTable (Lambdas ausgenommen)
    add_test(NAME lint_endtable
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_endtable.py)
    add_test(NAME lint_endtable_selbsttest
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_endtable.py --selbsttest)
    # MR4 Punkt 5: jeder umbrochene Text der Oberflaeche geht durch gui/textumbruch.h (CJK zwischen den Zeichen)
    add_test(NAME lint_cjkumbruch
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_cjkumbruch.py)
    add_test(NAME lint_cjkumbruch_selbsttest
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_cjkumbruch.py --selbsttest)
    # Stufe 3 Punkt 1/2: bhed_q3map2.exe bindet nur Windows-DLLs fest (statische
    # Laufzeit wie behaved.exe), und jede Stufe (-bsp, -vis, -light) schreibt,
    # was NRCs q3map2.exe unter denselben Bedingungen schreibt
    # (tools/karte/q3map2_vergleich.py, Erwartungen tests/karte/q3map2).
    if(TARGET bhed_q3map2)
      add_test(NAME q3map2_importe
               COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_exe_imports.py
                       $<TARGET_FILE:bhed_q3map2>)
      # Stufe 6 (NRC#130): Pfade mit Umlaut, Leerzeichen, chinesischen und japanischen Zeichen
      # (das q3map2 neben behaved.exe: MSVC oder clang-cl)
      add_test(NAME q3map2_pfade
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_pfade.py
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe)
      # Stufe 6: bekannte q3map2-Fehler (NRC#270, #43, #72, ...) an bhed_q3map2 nachgestellt
      add_test(NAME q3map2_funde
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_funde.py
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe)
      set_tests_properties(q3map2_funde PROPERTIES TIMEOUT 3600)
      # Stufe 9 Punkt 9: eine func_group mit _indexmap baut die Schicht- und Uebergangs-Shader
      if(TARGET karteueberblenden)
        add_test(NAME q3map2_ueberblenden
                 COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_ueberblenden.py
                         $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe $<TARGET_FILE:karteueberblenden>)
      endif()
      # Stufe 8b Punkt 9: -light -bhedgpu (Schattentests auf der GPU) gibt dieselben 18 Lumps wie
      # -light ohne GPU; ohne Direct-3D-11-GPU rechnet die CPU (und der Vergleich gilt trotzdem)
      add_test(NAME q3map2_gpu
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_gpu.py
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe)
      set_tests_properties(q3map2_gpu PROPERTIES TIMEOUT 1800)
      # Stufe 8c Punkt 2: -light -bhedgpubake (Lichtbeitraege auf der GPU) gegen die CPU: feste
      # Obergrenze der Abweichung, mit double Byte-gleich, wiederholtes Backen gleich,
      # vorgetaeuschter Geraeteverlust mitten im Backen, float-Weg ohne double
      add_test(NAME q3map2_gpubake
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_gpubake.py
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe)
      set_tests_properties(q3map2_gpubake PROPERTIES TIMEOUT 1800)
      # Stufe 8c Punkt 3e: der Updater von rc604 (uebergangtest, Code aus git 8cc7bd1e) holt das
      # JK-Studio-Paket ueber den alten Repository-Namen (301) von einem lokalen Testserver -
      # Ordner-Installation und eigenstaendige .exe, danach startet die eingespielte .exe
      if(TARGET uebergangtest)
        add_test(NAME updater_uebergang
                 COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/updater_uebergang.py
                         $<TARGET_FILE:behaved> $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe $<TARGET_FILE:uebergangtest>
                         --rc612 $<TARGET_FILE:uebergangtest612>)
        set_tests_properties(updater_uebergang PROPERTIES TIMEOUT 900)
      endif()
      # Stufe 6: die Regressionsfaelle aus NRC-PR #316 (regression_tests/auto-pigeon des Forks
      # auto-pigeon/q3map2, nicht im Repo) - mit -DBEHAVED_Q3MAP2_PR316=<Ordner mit cases.json>
      # Nicht unter %TEMP% ablegen: die Windows-Speicheroptimierung loescht dort Dateien (07.11.: die Shader aus
      # gameroot/baseq3/scripts); der Test prueft den Ordner vorher gegen q3map2_pr316_dateien.json.
      set(BEHAVED_Q3MAP2_PR316 "" CACHE PATH "Ordner regression_tests/auto-pigeon aus NRC-PR #316 (optional)")
      if(BEHAVED_Q3MAP2_PR316)
        add_test(NAME q3map2_pr316
                 COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_pr316.py
                         $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${BEHAVED_Q3MAP2_PR316}
                         --erwartet ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_pr316_erwartet.json
                         --dateien ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_pr316_dateien.json)
        set_tests_properties(q3map2_pr316 PROPERTIES TIMEOUT 3600)
      endif()
      # Stufe 6 (GL#173): -bsp/-vis/-light je 3 Laeufe gleich und gleich -threads 1
      add_test(NAME q3map2_determinismus
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_determinismus.py ctest
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
      # Auftrag vis1: -vis -bhedvisexact mit 8 und 32 Threads Byte fuer Byte gleich -threads 1 (auch
      # -nopassage, -passageOnly), der Visibility-Lump gleich NRCs q3map2.exe -threads 1
      add_test(NAME q3map2_visgleich
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_visgleich.py ctest
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${CMAKE_CURRENT_BINARY_DIR}/q3map2_visgleich)
      set_tests_properties(q3map2_visgleich PROPERTIES TIMEOUT 900)
      # Auftrag vis2 Punkt 3: -vis anhalten (Stoppdatei) und fortsetzen (-bhedvisstate) Byte fuer Byte gleich dem
      # VIS ohne Pause (auch -nopassage, -passageOnly, zwei Pausen, beschaedigter oder fremder Zwischenstand)
      add_test(NAME q3map2_vispause
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_vispause.py ctest
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${CMAKE_CURRENT_BINARY_DIR}/q3map2_vispause)
      set_tests_properties(q3map2_vispause PROPERTIES TIMEOUT 900)
      # Auftrag vis3: die feste VIS-Regel -bhedvisfixed - mit jeder Thread-Zahl dieselben Bytes, mit einer Kette NRCs
      # -threads 1, gueltig (-bhedvischeck: Sichtlinien durch die Portale, portalflood), anhalten und fortsetzen
      add_test(NAME q3map2_visfest
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_visfest.py ctest
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${CMAKE_CURRENT_BINARY_DIR}/q3map2_visfest)
      set_tests_properties(q3map2_visfest PROPERTIES TIMEOUT 900)
      # Auftrag vis4: fast doppelte Portal-Ecken - Trennebenen mit der Quelle auf beiden Seiten und Portal-Ebenen aus
      # den ersten drei Punkten verdecken bei NRC ganze Cluster (kleinste Karte: zwei Ketten aus vier Blaettern);
      # die Vorgabe zeigt sie, -bhedvisnrcplanes gibt NRCs Lump, -bhedvischeck meldet die Luecken
      add_test(NAME q3map2_visecken
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_visecken.py ctest
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${CMAKE_CURRENT_BINARY_DIR}/q3map2_visecken)
      set_tests_properties(q3map2_visecken PROPERTIES TIMEOUT 900)
      # Stufe 8a Punkt 5: Teil-Kompilierungen Byte fuer Byte gleich der vollen (VIS wiederverwenden, ...).
      # lcb2: vier Tests nebeneinander, je ein Teil des Skripts (BHED_TEILBAU_NUR) im eigenen Arbeitsordner - mit den
      # Faellen von lcb1 und lcb2 passt der eine Test unter Last nicht mehr in seine Zeitgrenze (die vier Teile brauchten
      # neben anderen Laeufen 44 + 634 + 1213 + 239 s). q3map2_teilbau: VIS und Licht-Cache
      # ohne Bounce (a-d); _bounce: Licht-Cache je Durchgang (e); _geometrie: nach Geometrie-Aenderungen (f); _offen:
      # der Hof unter dem Himmel (g).
      foreach(teil karten bounce offen)
        if(teil STREQUAL "karten")
          set(bhed_teilbau q3map2_teilbau)
        else()
          set(bhed_teilbau q3map2_teilbau_${teil})
        endif()
        add_test(NAME ${bhed_teilbau}
                 COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_teilbau.py
                         $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2
                         ${CMAKE_CURRENT_BINARY_DIR}/${bhed_teilbau})
        # rc612: auf dem GitHub-Runner (4 Kerne) brauchte _geometrie ueber 1800 s (lokal 104 s) - Grenze 3600 s.
        set_tests_properties(${bhed_teilbau} PROPERTIES TIMEOUT 3600 ENVIRONMENT "BHED_TEILBAU_NUR=${teil}")
      endforeach()
      # REL-TEMPO: _geometrie (im Runner 2237 s, die Haelfte aller Unit-Tests) als vier Tests, je eine Reihe von f)
      # (BHED_TEILBAU_REIHE) - die Reihen hingen nicht voneinander ab; zusammen dieselben 52 Pruefzeilen wie vorher
      # (docs/intern/NOTIZEN_reltempo_1511.md). So laufen sie bei ctest -j nebeneinander.
      foreach(reihe 0 1 2 3)
        add_test(NAME q3map2_teilbau_geometrie_${reihe}
                 COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_teilbau.py
                         $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2
                         ${CMAKE_CURRENT_BINARY_DIR}/q3map2_teilbau_geometrie_${reihe})
        # rc614: 5400 s - Reihe 3 ([Final] Fast mit GPU-Backen) laeuft im Runner ohne Grafikkarte in Software und brauchte
        # 3550 s (rc613), im CI-Lauf von rc614 knapp ueber 3600 s (Zeitgrenze statt Fehler); der Job darf 300 min.
        set_tests_properties(q3map2_teilbau_geometrie_${reihe} PROPERTIES TIMEOUT 5400
                             ENVIRONMENT "BHED_TEILBAU_NUR=geometrie;BHED_TEILBAU_REIHE=${reihe}")
      endforeach()
      # Stufe 8a Punkt 5c: Zur fertigen Karte hinzufuegen (-mergebsp -world -fixnames, Pruefungen, Kollision)
      add_test(NAME q3map2_zusammen
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_zusammen.py
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe $<TARGET_FILE:kartezusammen> ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2
                       ${CMAKE_CURRENT_BINARY_DIR}/q3map2_zusammen)
      # rc609 B1: Brush-Entities in fertige Karten einfuegen - Teil-Compile, Untermodelle anhaengen, Welt Byte-gleich
      add_test(NAME bspmerge
               COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/bspmerge_test.py
                       $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe $<TARGET_FILE:bspmergetest> ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2
                       ${CMAKE_CURRENT_BINARY_DIR}/bspmerge)
      add_test(NAME q3map2_vergleich
               COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_vergleich.py pruefen
                       $<TARGET_FILE:bhed_q3map2> ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
      # Stufe 5 Punkt 6: mit BEHAVED_Q3MAP2_LLVM liegt die clang-cl-q3map2 neben behaved.exe
      if(BHED_Q3MAP2_ZIEL STREQUAL "bhed_q3map2_clang")
        # Stufe 8c: dazu genau die verglichene LLVM-Fassung 23.1.4 (release.yml laedt dieselbe)
        set(BHED_Q3_SOLL clang ${BEHAVED_Q3MAP2_LLVM}/clang-cl.exe 23.1.4)
      else()
        set(BHED_Q3_SOLL msvc)
      endif()
      add_test(NAME q3map2_uebersetzer
               COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_vergleich.py uebersetzer
                       $<TARGET_FILE:bhed_q3map2> ${BHED_Q3_SOLL})
    endif()
  endif()
endif()

# --- Karten-Editor (Stufe 1a, ab karte1) -------------------------------------
#
# Der neue Tab baut eigene Karten fuer Jedi Academy und Jedi Outcast, Vorlage
# NetRadiant-Custom (Entscheidung shank, 21.10.2026). Der Kern steht ohne
# Oberflaeche in src/karte/ und include/bhed/karte/ (Namensraum bhed::karte),
# 1:1 portiert aus NRC - damit ist das Programm GPL v2 (LICENSE).
target_sources(bhed_core PRIVATE
  src/karte/wicklung.cpp
  # REST8: welcher Eintrag eines doppelten Shadernamens beim Kompilieren gilt (q3map2 vfs.cpp, scriplib.cpp, LoadShaderInfo)
  src/karte/q3map2shader.cpp
  src/karte/texdef.cpp
  src/karte/rueckgaengig.cpp
  src/karte/pinsel.cpp
  src/karte/patch.cpp
  src/karte/eklasse.cpp
  src/karte/eklasse_lesen.cpp
  src/karte/karte.cpp
  src/karte/kartenformat.cpp
  src/karte/texturen.cpp
  # Stufe 1b: Kernteile der Oberflaeche (zuletzt geoeffnete Karten, ...)
  src/karte/zuletzt.cpp
  # Stufe 1b: Befehlstabelle, Menues, Werkzeugleisten, Tastenkuerzel wie NRC/Qt
  src/karte/befehle.cpp
  src/karte/raster.cpp
  # Stufe 1b: Platzverteilung wie Qt 5.15 (QSplitter, QStatusBar)
  src/karte/teiler.cpp
  # Stufe 1b: 2D-Ansichten (XYWnd: Raster, Zoom, Kanten, Entities)
  src/karte/xyansicht.cpp
  # Stufe 1b: 3D-Kamera (CamWnd: Bewegung, Freelook, Fokus, Szene)
  src/karte/kamera.cpp
  src/karte/kameraszene.cpp
  # Stufe 1b: Auswahl und Bearbeiten (SelectionSystem, Manipulatoren, select.cpp)
  src/karte/auswahltest.cpp
  src/karte/auswahlsystem.cpp
  src/karte/manipulator.cpp
  src/karte/bearbeitung.cpp
  src/karte/auswahlbefehle.cpp
  src/karte/quickhull.cpp
  # Stufe 2: Komponenten (Ecken, Kanten, Flaechen, Patch-Punkte; brush.h, patch.h)
  src/karte/komponenten.cpp
  # Stufe 2: CSG und Clipper (csg.cpp, clippertool.cpp)
  src/karte/csg.cpp
  src/karte/grundformen.cpp
  src/karte/patchwerkzeuge.cpp
  src/karte/patchbefehle.cpp
  src/karte/texturbefehle.cpp
  src/karte/texturtags.cpp
  src/karte/region.cpp
  src/karte/kartendatei.cpp
  src/karte/filter.cpp
  src/karte/ebenen.cpp
  src/karte/modell.cpp
  # rc609 KEMD: .obj/.fbx/.gltf/.glb im Karten-Editor ueber assimp (wie NRCs assmodel und q3map2)
  src/karte/modell_assimp.cpp
  src/karte/modellbrowser.cpp
  src/karte/spielbeschreibung.cpp
  # Stufe 9 Punkt 1: Im Spiel testen (Suchpfad, Archiv, Befehlszeile)
  src/karte/spieltest.cpp
  # Stufe 9 Punkt 2: Geometrie zu Brushes (obj/fbx/glb ueber assimp)
  src/karte/geometrieimport.cpp
  # CW-IMPORT: Clone-Wars-Kette Teil 2 (Testfigur, Massstab, Clip-Werkzeuge)
  src/karte/cwimport.cpp
  src/karte/cwwerkzeuge.cpp
  # Stufe 9 Punkt 3: Modell-Import (MD3 samt Shader und Texturen)
  src/karte/modellimport.cpp
  # Stufe 9 Punkt 4: Sprungweite und Platz pruefen
  src/karte/sprungpruefung.cpp
  # Stufe 9 Punkt 5: NPC-Wege
  src/karte/npcwege.cpp
  # TESTER1811: was sich in der Karte von selbst bewegt (Bruecke zu MoverSim)
  src/karte/bewegung.cpp
  # Stufe 9 Punkt 6: verknuepfte Prefabs
  src/karte/prefabverbund.cpp
  # Stufe 9 Punkt 7: Kurven-Werkzeug
  src/karte/kurven.cpp
  # Stufe 9 Punkt 8: Modelle verteilen
  src/karte/streuen.cpp
  # Stufe 9 Punkt 9: Gelaende formen
  src/karte/gelaende.cpp
  # Stufe 9 Punkt 12: nach einem Absturz wiederherstellen
  src/karte/wiederherstellen.cpp
  # Stufe 9 Punkt 11: Asset-Browser
  src/karte/assets.cpp
  # Stufe 9 Punkt 9: Texturen ueberblenden (q3map2 _indexmap)
  src/karte/ueberblenden.cpp
  # Stufe 1b: Texturbrowser (texwindow.cpp, aktive Shader)
  src/karte/texturbrowser.cpp
  # Stufe 1b: Texturen mit M3 kopieren und auftragen (TexManipulator, surfacedialog.cpp)
  src/karte/texturkopie.cpp
  # Stufe 1b: Entitaeten erzeugen, umwandeln, verbinden, Schluessel (entity.cpp, entityinspector.cpp)
  src/karte/entitaetbefehle.cpp
  # Stufe 3: Build-Menue (build.cpp) und der XML-Leser dafuer und fuer den
  # Rueckkanal von q3map2 (watchbsp.cpp)
  src/karte/xmlstrom.cpp
  src/karte/bau.cpp
  src/karte/baumonitor.cpp
  src/karte/baufortschritt.cpp
  src/karte/baupause.cpp
  src/karte/editordaten.cpp
  src/karte/modellrueck.cpp
  src/karte/lichtschaetzung.cpp
  src/karte/zusammenfuehren.cpp
  # Stufe 3 Punkt 5: der Portal Viewer (contrib/prtview) ohne Oberflaeche
  src/karte/portale.cpp
  # Stufe 4 Punkte 1/2: fertige Karten oeffnen, Originallicht (-onlyents)
  src/karte/bspoeffnen.cpp
  # rc609 J: Shader-, Fog- und Flaechen-Lump fertiger Karten
  src/karte/bsplumps.cpp
  # rc609 K: Texturen der Karte - Liste, Waehlen, Ersetzen (auch Ordner)
  src/karte/texturliste.cpp
  # rc609 B1: Brush-Entities in fertige Karten einfuegen (Teil-Compile und BSP-Merge)
  src/karte/bspmerge.cpp
  # Stufe 4 Punkt 3: das Plugin bobToolz (contrib/bobtoolz) ohne Oberflaeche
  src/karte/bobtoolz_d.cpp
  src/karte/bobtoolz.cpp
  src/karte/bobtoolz_vis.cpp
  # Stufe 4 Punkt 3: brushexport2 (contrib/brushexport/export.cpp)
  src/karte/brushexport.cpp
  # Stufe 4 Punkt 3: ShaderPlug, SunPlug, UFO:AI
  src/karte/kleineplugins.cpp
  # Stufe 4 Punkt 3: MeshTex (contrib/meshtex/MeshEntity.cpp)
  src/karte/meshtex.cpp
  # Stufe 8b Punkt 1: Terrain Generator (NRC master, contrib/terrain_generator)
  src/karte/terraingen.cpp
  # Stufe 8b Punkt 3: Im Editor spielen - Kollision aus den Brushes (q3map2 + CM_LoadMap)
  src/karte/spielkollision.cpp
  # Stufe 8b Punkt 4: Logik-Ansicht (Verknuepfungen der Entities)
  src/karte/logik.cpp
  src/karte/spiegel.cpp
  # Stufe 5 Punkt 1: die Grenzen von JKA / MP / Movie Duels / JK2 als Daten
  src/karte/grenzen.cpp
  # Stufe 5 Punkt 2: der Optimierer zaehlt (cm_patch.cpp fuer die Patch-Kollision)
  src/karte/patchkollision.cpp
  src/karte/optimierer.cpp
  # Stufe 5 Punkt 3: Pruefungen auf Bauprobleme
  src/karte/optimierer_pruefen.cpp
  # CW-PRUEF: Pruefungen der Clone-Wars-Kette (Sicht gegen Kollision, Masse, Texturen, Modelle, Requisiten)
  src/karte/optimierer_cw.cpp
  # Stufe 5 Punkt 4: Beheben auf Knopfdruck (mit Rueckgaengig)
  src/karte/optimierer_beheben.cpp
  # Stufe 7 Punkt 5: Echtzeit-Licht (die Lichter der Karte wie q3map2 -light)
  src/karte/echtlicht.cpp
  # rc610 LICHT1: Plaetze der Schattenwuerfel des Echtzeit-Lichts (eigener Code)
  src/schattenatlas.cpp)
# Menue-Editor M1: .menu lesen wie die Engine (SP COM_ParseExt, MP botlib),
# Modell mit Quelltext-Spannen, @MENUS-Texte, Spieldaten.
target_sources(bhed_core PRIVATE
  src/menue/lexer.cpp
  src/menue/parser.cpp
  src/menue/bearbeiten.cpp
  src/menue/texte.cpp
  src/menue/spieldaten.cpp
  # Punkt 2: Vorschau wie Menu_Paint/Item_Paint/RE_Font_DrawString
  src/menue/vorschau.cpp
  # Punkt 3: Textpuffer des Code-Editors
  src/menue/textpuffer.cpp
  # Punkt 6: Bedienung wie im Spiel (Skripte, Fokus, Cvars nur in der Vorschau)
  src/menue/skript.cpp
  # Punkt 4: Werkzeuge der Arbeitsflaeche (Einrasten, Ausrichten, Items ueber Spannen)
  src/menue/werkzeuge.cpp
  # M5 Punkt 1: Layouts wie Qt (Kommentarzeile // jkstudio:layout)
  src/menue/layout.cpp
  src/menue/projekt.cpp
  src/menue/profil.cpp
  # M5 Punkt 2: Ereignisse wie Unreal UMG (Bausteine, Hover-Effekte)
  src/menue/ereignisse.cpp
  # M6 Punkt 1: Menuefluss (open/close, Einstiege, Sackgassen)
  src/menue/fluss.cpp
  # M6 Punkt 4: Stile zentral (Farben, Schriften, Textgroessen, Hintergruende)
  src/menue/stile.cpp
  # M6 Punkt 5: Vorlagen ganzer Menues (Hauptmenue, Einstellungen mit Reitern, Credits, Ladebildschirm)
  src/menue/seitenvorlagen.cpp
  # M6 Punkt 6: Einstellungsseiten-Assistent (Steuerungen aus den Original-Menues)
  src/menue/assistent.cpp
  # M6 Punkt 9: Lesbarkeit (Schriftgroesse, Kontrast, Textlaenge je Sprache)
  src/menue/lesbarkeit.cpp
  # M2 Punkt 2: RoQ abspielen (cl_cin.cpp) und schreiben, GIF-Import
  src/menue/roq.cpp
  src/menue/roq_kodierer.cpp
  src/menue/roq_import.cpp
  # M2 Punkt 1: Listbox-Feeder aus den Spieldaten (UI_FeederItemText)
  src/menue/feeder.cpp
  # M7 Punkt 14: UI_OwnerDraw je Nummer (MP-Kraefte, Server, GL-Treiber, Datapad, Pazaak ...)
  src/menue/ownerdraw.cpp
  src/menue/datapad.cpp
  src/menue/pazaak.cpp
  # M7: Tastenbelegung aus der Vorgabe-Config (Item_Bind_Paint/BindingFromName)
  src/menue/tasten.cpp
  # M7 Punkt 11: Lade- und Verbindungsmenues (CG_DrawInformation, UI_DrawConnectScreen)
  src/menue/ladebild.cpp
  # M7 Punkt 3: Komponenten (verknuepfte Kopien mit Kommentar-Kennung)
  src/menue/komponenten.cpp
  # M2 Punkt 1: ITEM_TYPE_MODEL (Item_Model_Paint) mit der Figurendarstellung
  src/menue/modell.cpp
  # M2 Punkt 3/4: Detailbereich in drei Ebenen, Bauteil-Bibliothek
  src/menue/bauteile.cpp
  # M2 Punkt 7: Pruefungen vor dem Export (Grenzen, nie sichtbar, Dateien, Vertraeglichkeit)
  src/menue/pruefung.cpp
  # M2: Live-Diagnose (Klammern, Schluessel, Ziele, Cvars, dazu die Pruefungen)
  src/menue/diagnose.cpp
  # M2 Punkt 8/9: Im Spiel testen, Schrift aus TTF bauen
  src/menue/imspiel.cpp
  src/menue/schriftbau.cpp
  # M3 Punkt 7: eigene Texte in den asiatischen Kodierungen der Engine (tr_font.cpp)
  src/menue/kodierung.cpp
  # M3 Punkt 5: HUD-Editor - was cgame ueber die HUD-Menues zeichnet (cg_draw.cpp)
  src/menue/hud.cpp)
if(BEHAVED_TESTS)
  # Punkt 1: LICENSE ist GPL v2, README nennt Lizenz und Herkunft, jede
  # portierte Datei traegt ihren Herkunftskopf.
  add_executable(kartelizenz tests/kartelizenz.cpp)
  add_test(NAME karte_lizenz COMMAND kartelizenz ${CMAKE_CURRENT_SOURCE_DIR})
  # Punkt 2a: Ebenen, Wicklungen, Aufraeumen, Kanten/Ecken, Detail, Undo.
  add_executable(kartegeometrie tests/kartegeometrie.cpp)
  target_link_libraries(kartegeometrie PRIVATE bhed_core)
  add_test(NAME karte_geometrie COMMAND kartegeometrie)
  # Punkt 2b: Texturprojektion AP/BP/Valve, Umrechnung, Texture Lock, Fit.
  add_executable(kartetexdef tests/kartetexdef.cpp)
  target_link_libraries(kartetexdef PRIVATE bhed_core)
  add_test(NAME karte_texdef COMMAND kartetexdef)
  # Punkt 2c: Patches - adaptive und feste Tesselierung, setDims, Undo.
  add_executable(kartepatch tests/kartepatch.cpp)
  target_link_libraries(kartepatch PRIVATE bhed_core)
  add_test(NAME karte_patch COMMAND kartepatch)
  # Punkt 2d: Entitaeten (Schluessel wie EntityKeyValues), Klassen, Baum,
  # worldspawn, Auswahl, Rueckgaengig ueber die ganze Karte.
  add_executable(karteentitaet tests/karteentitaet.cpp)
  target_link_libraries(karteentitaet PRIVATE bhed_core)
  add_test(NAME karte_entitaet COMMAND karteentitaet)
  # Punkt 2e: .map lesen/schreiben wie NRC - bytegleicher Rundlauf fuer
  # NRC-geschriebene Karten (tests/karte), Fehlerverhalten, Zahlenformat.
  # Weitere NRC-Karten und fremde Karten (Ravens JA-Beispiele) optional:
  #   cmake -DBEHAVED_KARTEN_NRC=<Ordner> -DBEHAVED_KARTEN_FREMD=<Ordner>
  set(BEHAVED_KARTEN_NRC "" CACHE PATH "Ordner mit von NetRadiant-Custom geschriebenen .map")
  set(BEHAVED_KARTEN_FREMD "" CACHE PATH "Ordner mit .map in anderem Format (z. B. JA-Beispielkarten)")
  add_executable(karterundlauf tests/karterundlauf.cpp)
  target_link_libraries(karterundlauf PRIVATE bhed_core)
  add_test(NAME karte_rundlauf COMMAND karterundlauf ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte
           "${BEHAVED_KARTEN_NRC}" "${BEHAVED_KARTEN_FREMD}")
  # Punkt 2f: Entitaetsklassen aus .def/.ent (data/karte, aus OpenJK erzeugt).
  # Mit -DBEHAVED_NRC_GAMEPACKS=<NRC>/gamepacks zusaetzlich der Vergleich.
  set(BEHAVED_NRC_GAMEPACKS "" CACHE PATH "gamepacks-Ordner von NetRadiant-Custom (nur Vergleich)")
  add_executable(karteklassen tests/karteklassen.cpp)
  target_link_libraries(karteklassen PRIVATE bhed_core)
  add_test(NAME karte_klassen COMMAND karteklassen ${CMAKE_CURRENT_SOURCE_DIR}/data/karte "${BEHAVED_NRC_GAMEPACKS}")
  # Punkt 2g: Dateisystem und Textur-Inventar. Ohne Spielordner nur der
  # selbst gebaute Spielordner; mit -DBEHAVED_KARTE_JA=<JA base>,
  # -DBEHAVED_KARTE_JK2=<JK2 base> und -DBEHAVED_KARTE_MD="<base>;<MD>"
  # zusaetzlich die Zahlen der echten Daten (nur lesen).
  set(BEHAVED_KARTE_JA "" CACHE PATH "Jedi Academy base (nur lesen)")
  set(BEHAVED_KARTE_JK2 "" CACHE PATH "Jedi Outcast base (nur lesen)")
  set(BEHAVED_KARTE_MD "" CACHE STRING "Movie Duels base;MD (nur lesen)")
  # Menue-Editor M1 Punkt 1: Parser, Modell, Spannen-Aenderungen, Texte;
  # mit den Spielordnern zusaetzlich alle Originalmenues (Rundlauf).
  add_executable(menuetest tests/menuetest.cpp)
  target_link_libraries(menuetest PRIVATE bhed_core)
  add_test(NAME menue_parser COMMAND menuetest)
  # Punkt 2: Layout-Rechnungen der Vorschau (Schrift, Text, Rahmen, Slider, Cvars)
  add_executable(menuevorschau tests/menuevorschau.cpp)
  target_link_libraries(menuevorschau PRIVATE bhed_core)
  add_test(NAME menue_vorschau COMMAND menuevorschau)
  # Punkt 3: Textpuffer (Mehrfachcursor, Undo, Suchen/Ersetzen, Klammern, Falten, Rand, Farben)
  add_executable(befehlszeile tests/befehlszeile.cpp)
  target_link_libraries(befehlszeile PRIVATE bhed_core)
  add_test(NAME befehlszeile COMMAND befehlszeile)
  add_executable(menuetext tests/menuetext.cpp)
  target_link_libraries(menuetext PRIVATE bhed_core)
  add_test(NAME menue_text COMMAND menuetext)
  # Punkt 5/6: Seiten, gefundene Cvars, Skripte und Klicks wie im Spiel
  add_executable(menueskript tests/menueskript.cpp)
  target_link_libraries(menueskript PRIVATE bhed_core)
  add_test(NAME menue_skript COMMAND menueskript)
  # Punkt 4: Einrasten, Ausrichten, Verteilen, Einfuegen/Kopieren/Loeschen/Ebenen
  add_executable(menuewerkzeug tests/menuewerkzeug.cpp)
  target_link_libraries(menuewerkzeug PRIVATE bhed_core)
  add_test(NAME menue_werkzeug COMMAND menuewerkzeug)
  add_executable(menuelayout tests/menuelayout.cpp)
  target_link_libraries(menuelayout PRIVATE bhed_core)
  add_test(NAME menue_layout COMMAND menuelayout)
  add_executable(menueereignisse tests/menueereignisse.cpp)
  target_link_libraries(menueereignisse PRIVATE bhed_core)
  add_test(NAME menue_ereignisse COMMAND menueereignisse)
  add_executable(menuefluss tests/menuefluss.cpp)
  target_link_libraries(menuefluss PRIVATE bhed_core)
  add_test(NAME menue_fluss COMMAND menuefluss)
  # M7 Punkt 14: UI_OwnerDraw je Nummer (MP-Kraefte, Server, GL-Treiber, Datapad, Pazaak)
  # M7: Tastenbelegung wie im Spiel (ITEM_TYPE_BIND)
  add_executable(menuetasten tests/menuetasten.cpp)
  target_link_libraries(menuetasten PRIVATE bhed_core)
  add_test(NAME menue_tasten COMMAND menuetasten)
  # M7 Punkt 11: Lade- und Verbindungsbild
  add_executable(menueladebild tests/menueladebild.cpp)
  target_link_libraries(menueladebild PRIVATE bhed_core)
  add_test(NAME menue_ladebild COMMAND menueladebild)
  # M7 Punkt 3: Komponenten
  add_executable(menuekomponenten tests/menuekomponenten.cpp)
  target_link_libraries(menuekomponenten PRIVATE bhed_core)
  add_test(NAME menue_komponenten COMMAND menuekomponenten)
  add_executable(menueownerdraw tests/menueownerdraw.cpp)
  target_link_libraries(menueownerdraw PRIVATE bhed_core)
  add_test(NAME menue_ownerdraw COMMAND menueownerdraw)
  add_executable(menuefokus tests/menuefokus.cpp)
  target_link_libraries(menuefokus PRIVATE bhed_core)
  add_test(NAME menue_fokus COMMAND menuefokus)
  add_executable(menuestile tests/menuestile.cpp)
  target_link_libraries(menuestile PRIVATE bhed_core)
  add_test(NAME menue_stile COMMAND menuestile)
  # rc610 F46: Maus (Menu_HandleMouseMove), Item_SetTextExtents, Item_TextColor gegen die Engine
  add_executable(menuef46 tests/menuef46.cpp)
  target_link_libraries(menuef46 PRIVATE bhed_core)
  add_test(NAME menue_f46 COMMAND menuef46)
  add_executable(menuef6b tests/menuef6b.cpp)
  target_link_libraries(menuef6b PRIVATE bhed_core)
  add_test(NAME menue_f6b COMMAND menuef6b)
  # MD9OD: Menue-Vorschau unter Movie Duels 9 (ownerdraws 340-351, disabled, Listbox/Textscroll unter der Maus, MD-MP-Listen)
  add_executable(menuemd9od tests/menuemd9od.cpp)
  target_link_libraries(menuemd9od PRIVATE bhed_core)
  add_test(NAME menue_md9od COMMAND menuemd9od)
  # MD9OD: Pruefsumme der Zeichenbefehle aller Menues eines Spiels (Gegenprobe "zeichnet wie vorher"); der ctest ist die
  # Aufrufprobe mit den Daten dieses Rechners, verglichen wird von Hand (docs/intern/NOTIZEN_md9od_1811.md)
  add_executable(menuezeichenliste tests/menuezeichenliste.cpp)
  target_link_libraries(menuezeichenliste PRIVATE bhed_core)
  add_test(NAME menue_zeichenliste COMMAND menuezeichenliste ja "${BEHAVED_KARTE_JA}")
  # MD9OD: Spieldaten::liesAnfang gegen die ganzen Dateien, mit den gepackten Archiven dieses Rechners (model.glm und .gla)
  add_test(NAME menue_dateianfang COMMAND menuezeichenliste kopf "${BEHAVED_KARTE_JA}")
  add_executable(menueseiten tests/menueseiten.cpp)
  target_link_libraries(menueseiten PRIVATE bhed_core)
  add_test(NAME menue_seiten COMMAND menueseiten)
  add_executable(menuelesbar tests/menuelesbar.cpp)
  target_link_libraries(menuelesbar PRIVATE bhed_core)
  add_test(NAME menue_lesbar COMMAND menuelesbar)
  add_executable(menueprojekt tests/menueprojekt.cpp)
  target_link_libraries(menueprojekt PRIVATE bhed_core)
  add_test(NAME menue_projekt COMMAND menueprojekt)
  add_executable(menueprofil tests/menueprofil.cpp)
  target_link_libraries(menueprofil PRIVATE bhed_core)
  add_test(NAME menue_profil COMMAND menueprofil)
  # M2 Punkt 2: RoQ-Kodierer und -Spieler im Rundlauf (mit Spielordnern auch ein Original-Video)
  # M2 Punkt 7: Pruefungen vor dem Export
  add_executable(menuepruefung tests/menuepruefung.cpp)
  target_link_libraries(menuepruefung PRIVATE bhed_core)
  add_test(NAME menue_pruefung COMMAND menuepruefung)
  add_executable(menuediagnose tests/menuediagnose.cpp)
  target_link_libraries(menuediagnose PRIVATE bhed_core)
  add_test(NAME menue_diagnose COMMAND menuediagnose)
  # M2: zufaellige, selbst gebaute Menues (Lesen, Vorschau, Diagnose, Korrekturen)
  add_executable(menuezufall tests/menuezufall.cpp)
  target_link_libraries(menuezufall PRIVATE bhed_core)
  add_test(NAME menue_zufall COMMAND menuezufall)
  # M2 Punkt 8/9: Befehlszeile fuer den Test im Spiel, Schrift im Rundlauf
  add_executable(menuespieldaten tests/menuespieldaten.cpp)
  target_link_libraries(menuespieldaten PRIVATE bhed_core)
  add_test(NAME menue_spieldaten COMMAND menuespieldaten)
  add_executable(shadervorrang tests/shadervorrang.cpp)
  target_link_libraries(shadervorrang PRIVATE bhed_core)
  add_test(NAME shadervorrang COMMAND shadervorrang)
  add_executable(menuepaket tests/menuepaket.cpp)
  target_link_libraries(menuepaket PRIVATE bhed_core)
  add_test(NAME menue_paket COMMAND menuepaket)
  add_executable(menuebauteile tests/menuebauteile.cpp)
  target_link_libraries(menuebauteile PRIVATE bhed_core)
  add_test(NAME menue_bauteile COMMAND menuebauteile)
  add_executable(menueroq tests/menueroq.cpp)
  target_link_libraries(menueroq PRIVATE bhed_core)
  add_test(NAME menue_roq COMMAND menueroq ${BEHAVED_KARTE_MD})
  add_executable(menuerundlauf tests/menuerundlauf.cpp)
  target_link_libraries(menuerundlauf PRIVATE bhed_core)
  add_test(NAME menue_rundlauf COMMAND menuerundlauf "${BEHAVED_KARTE_JA}" "${BEHAVED_KARTE_JK2}" ${BEHAVED_KARTE_MD})
  add_executable(kartetexturen tests/kartetexturen.cpp)
  target_link_libraries(kartetexturen PRIVATE bhed_core)
  add_test(NAME karte_texturen COMMAND kartetexturen "${BEHAVED_KARTE_JA}" "${BEHAVED_KARTE_JK2}" ${BEHAVED_KARTE_MD})
  # Punkt 3: Geometrie und st gegen das echte q3map2 (BSPs in tests/karte,
  # erzeugt ohne -meta, siehe tools/gen_karte_vergleich.py).
  add_executable(kartevergleich tests/kartevergleich.cpp)
  target_link_libraries(kartevergleich PRIVATE bhed_core)
  add_test(NAME karte_vergleich COMMAND kartevergleich ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte)
  # Punkt 3: Massenlast - alle mit q3map2 -convert dekompilierten Original-BSPs
  # (<wurzel>/<spiel>/bp und /q3). Ohne -DBEHAVED_KARTE_DEKOMP=<wurzel>
  # uebersprungen; die Karten gehoeren nicht ins Repo.
  set(BEHAVED_KARTE_DEKOMP "" CACHE PATH "Ordner mit dekompilierten Karten (<spiel>/bp, <spiel>/q3)")
  add_executable(kartemassenlast tests/kartemassenlast.cpp)
  target_link_libraries(kartemassenlast PRIVATE bhed_core)
  if(WIN32)
    target_link_libraries(kartemassenlast PRIVATE psapi)
  endif()
  add_test(NAME karte_massenlast COMMAND kartemassenlast "${BEHAVED_KARTE_DEKOMP}")
  # Stufe 1b: was die Oberflaeche aus dem Kern braucht und ohne Fenster
  # pruefbar ist (Punkt 2: zuletzt geoeffnete Karten, "Karte geaendert").
  add_executable(karteeditor tests/karteeditor.cpp)
  target_link_libraries(karteeditor PRIVATE bhed_core)
  add_test(NAME karte_editor COMMAND karteeditor)
  # Feldgroessen wie NRC: Qts QSplitter/QStatusBar-Rechnung gegen die am
  # Foto von NRC gemessenen Bildpunkte.
  add_executable(karteteiler tests/karteteiler.cpp)
  target_link_libraries(karteteiler PRIVATE bhed_core)
  add_test(NAME karte_teiler COMMAND karteteiler)
  # Punkt 5: 2D-Ansichten rechnen wie NRC (Raster, Zoom, Kanten, Entities).
  add_executable(kartexyansicht tests/kartexyansicht.cpp)
  target_link_libraries(kartexyansicht PRIVATE bhed_core)
  add_test(NAME karte_xyansicht COMMAND kartexyansicht)
  # Punkt 6: die 3D-Kamera (Projektion, Freelook, Tasten, Fokus, Etagen, Szene)
  add_executable(kartekamera tests/kartekamera.cpp)
  target_link_libraries(kartekamera PRIVATE bhed_core)
  add_test(NAME karte_kamera COMMAND kartekamera)
  # Punkt 7: Auswaehlen (Treffer, Tunnel, Rechteck, Flaechen, Malen)
  # Stufe 7 Punkt 5: Echtzeit-Licht - Lichter wie q3map2, Formeln von LightContributionToSample
  add_executable(karteechtlicht tests/karteechtlicht.cpp)
  target_link_libraries(karteechtlicht PRIVATE bhed_core)
  add_test(NAME karte_echtlicht COMMAND karteechtlicht)
  # TESTER1811: bewegte Entities der Karte des Editors (func_bobbing, func_rotating, func_pendulum, func_train)
  add_executable(kartebewegung tests/kartebewegung.cpp)
  target_link_libraries(kartebewegung PRIVATE bhed_core)
  add_test(NAME karte_bewegung COMMAND kartebewegung)
  # rc610 LICHT1: Plaetze der Schattenwuerfel (Atlas, Groessen im Budget)
  add_executable(schattenatlas tests/schattenatlas.cpp)
  target_link_libraries(schattenatlas PRIVATE bhed_core)
  add_test(NAME schattenatlas COMMAND schattenatlas)
  add_executable(karteauswahl tests/karteauswahl.cpp)
  target_link_libraries(karteauswahl PRIVATE bhed_core)
  add_test(NAME karte_auswahl COMMAND karteauswahl)
  # Punkt 7: Manipulatoren (Verschieben, Drehen, Skalieren, Transform, Ziehen, neue Pinsel)
  add_executable(kartebearbeitung tests/kartebearbeitung.cpp)
  target_link_libraries(kartebearbeitung PRIVATE bhed_core)
  add_test(NAME karte_bearbeitung COMMAND kartebearbeitung)
  # Punkt 8: Texturbrowser (Lagen, Schalter, Verzeichnisse, Fokus) und Shader-Befehle
  add_executable(kartetexturbrowser tests/kartetexturbrowser.cpp)
  target_link_libraries(kartetexturbrowser PRIVATE bhed_core)
  add_test(NAME karte_texturbrowser COMMAND kartetexturbrowser)
  # rc609 K: Texturen der Karte - Liste wie die .map, Ersetzen auf Brushes und Patches, Weltgroesse, Undo Byte fuer Byte
  add_executable(texturlistetest tests/texturlistetest.cpp)
  target_link_libraries(texturlistetest PRIVATE bhed_core)
  add_test(NAME texturliste COMMAND texturlistetest)
  # Punkt 9: Entitaeten (Inspector, Erzeugen, Klasse wechseln, Verbinden, Farbe, Auswahl)
  add_executable(karteentitaeten tests/karteentitaeten.cpp)
  target_link_libraries(karteentitaeten PRIVATE bhed_core)
  add_test(NAME karte_entitaeten COMMAND karteentitaeten)
  # Stufe 2, Punkt 1: Komponenten (Ecken, Kanten, Flaechen, Patch-Punkte) waehlen,
  # ziehen, einfuegen, loeschen; Texture Vertex Lock; Build-Werkzeug
  add_executable(kartekomponenten tests/kartekomponenten.cpp)
  target_link_libraries(kartekomponenten PRIVATE bhed_core)
  add_test(NAME karte_komponenten COMMAND kartekomponenten)
  # Stufe 2, Punkte 2 und 3: Clipper und CSG
  add_executable(kartecsg tests/kartecsg.cpp)
  target_link_libraries(kartecsg PRIVATE bhed_core)
  add_test(NAME karte_csg COMMAND kartecsg)
  add_executable(kartegrundformen tests/kartegrundformen.cpp)
  target_link_libraries(kartegrundformen PRIVATE bhed_core)
  add_test(NAME karte_grundformen COMMAND kartegrundformen)
  add_executable(kartetransform tests/kartetransform.cpp)
  target_link_libraries(kartetransform PRIVATE bhed_core)
  add_test(NAME karte_transform COMMAND kartetransform)
  add_executable(kartepatchwerkzeuge tests/kartepatchwerkzeuge.cpp)
  target_link_libraries(kartepatchwerkzeuge PRIVATE bhed_core)
  add_test(NAME karte_patchwerkzeuge COMMAND kartepatchwerkzeuge)
  add_executable(kartetexturbefehle tests/kartetexturbefehle.cpp)
  target_link_libraries(kartetexturbefehle PRIVATE bhed_core)
  add_test(NAME karte_texturbefehle COMMAND kartetexturbefehle)
  add_executable(kartetexturtags tests/kartetexturtags.cpp)
  target_link_libraries(kartetexturtags PRIVATE bhed_core)
  add_test(NAME karte_texturtags COMMAND kartetexturtags)
  add_executable(karteregion tests/karteregion.cpp)
  target_link_libraries(karteregion PRIVATE bhed_core)
  add_test(NAME karte_region COMMAND karteregion)
  add_executable(kartefilter tests/kartefilter.cpp)
  target_link_libraries(kartefilter PRIVATE bhed_core)
  add_test(NAME karte_filter COMMAND kartefilter)
  add_executable(karteebenen tests/karteebenen.cpp)
  target_link_libraries(karteebenen PRIVATE bhed_core)
  add_test(NAME karte_ebenen COMMAND karteebenen)
  add_executable(kartemodell tests/kartemodell.cpp)
  target_link_libraries(kartemodell PRIVATE bhed_core)
  add_test(NAME karte_modell COMMAND kartemodell)
  add_executable(kartemodellbrowser tests/kartemodellbrowser.cpp)
  target_link_libraries(kartemodellbrowser PRIVATE bhed_core)
  add_test(NAME karte_modellbrowser COMMAND kartemodellbrowser)
  add_executable(kartespiel tests/kartespiel.cpp)
  target_link_libraries(kartespiel PRIVATE bhed_core)
  add_test(NAME karte_spiel COMMAND kartespiel)
  # Stufe 3, Punkt 0: Textbreiten wie Qt 5 bei NRC (DirectWrite in Entwurfsmassen
  # mit Unterschneidung statt GDI) - Erwartungen aus den Schriftdateien gerechnet.
  if(WIN32)
    add_executable(karteqttext tests/karteqttext.cpp gui/qttext_win32.cpp)
    target_include_directories(karteqttext PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui)
    add_test(NAME karte_qttext COMMAND karteqttext)
  endif()
  # Punkte 3 und 4: die Befehlstabelle gegen die Checkliste (jeder Befehl mit
  # NRCs Taste, jeder Menuepunkt und Knopf), Uebersetzungen = NRC-Englisch,
  # Tastenkuerzel wie Qt (Text, possibleKeys, deutsche Tastatur).
  # Stufe 3 Punkt 3: Build-Menue lesen, schreiben, auswerten (build.cpp) und
  # der XML-Leser.
  # Auftrag vis2c: Bauen anhalten und fortsetzen mit den Dateischritten des Editors (bhed/karte/baupause.h) - VIS
  # mitten im Fluss angehalten, LIGHT nach zwei fertigen Durchgaengen beendet; "Karte wie angehalten" und "aktuelle
  # Karte" gleich dem Bau ohne Pause, der Licht-Cache der fertigen Durchgaenge bleibt
  if(TARGET bhed_q3map2 AND Python3_Interpreter_FOUND)
    add_executable(kartepause tests/kartepause.cpp)
    target_link_libraries(kartepause PRIVATE bhed_core)
    add_test(NAME q3map2_baupause
             COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_baupause.py ctest
                     $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe $<TARGET_FILE:kartepause> ${CMAKE_CURRENT_BINARY_DIR}/q3map2_baupause)
    set_tests_properties(q3map2_baupause PROPERTIES TIMEOUT 1800)
  endif()
  add_executable(kartebau tests/kartebau.cpp)
  target_link_libraries(kartebau PRIVATE bhed_core)
  add_test(NAME karte_bau COMMAND kartebau ${CMAKE_CURRENT_SOURCE_DIR}/data/karte ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
  # Stufe 8d Punkt 1b: "GPU bake: Auto" - Entscheidungstabelle, Befehl, gemerkte Zeiten
  add_executable(kartegpuwahl tests/kartegpuwahl.cpp)
  target_link_libraries(kartegpuwahl PRIVATE bhed_core)
  add_test(NAME karte_gpuwahl COMMAND kartegpuwahl)
  # Stufe 9 Punkt 1: Im Spiel testen - Plan und Befehlszeile je Engine (nie gestartet)
  add_executable(kartespieltest tests/kartespieltest.cpp)
  target_link_libraries(kartespieltest PRIVATE bhed_core)
  add_test(NAME karte_spieltest COMMAND kartespieltest)
  # Stufe 9 Punkt 2: Geometrie zu Brushes (obj/gltf lesen, Zerlegung, UV, caulk, detail)
  add_executable(kartegeoimport tests/kartegeoimport.cpp)
  target_link_libraries(kartegeoimport PRIVATE bhed_core)
  add_test(NAME karte_geoimport COMMAND kartegeoimport)
  # OBJBRUSH: Import geometry as brushes an ganzen Karten (grosse Ebenen, Atlas-Texturen)
  add_executable(karteobjbrush tests/karteobjbrush.cpp)
  target_link_libraries(karteobjbrush PRIVATE bhed_core)
  add_test(NAME karte_objbrush COMMAND karteobjbrush)
  # Stufe 9 Punkt 3: Modell-Import - MD3 schreiben und mit readMd3 zurueck lesen, Shader, Texturen
  add_executable(kartemd3import tests/kartemd3import.cpp)
  target_link_libraries(kartemd3import PRIVATE bhed_core)
  add_test(NAME karte_md3import COMMAND kartemd3import)
  # Stufe 9 Punkt 4: Machtsprung im Spieler-Pmove, Sprungweite und Platz
  add_executable(kartesprung tests/kartesprung.cpp)
  target_link_libraries(kartesprung PRIVATE bhed_core)
  add_test(NAME karte_sprung COMMAND kartesprung)
  # Stufe 9 Punkt 5: NPC-Wege - Netz aus den Entities der Karte, Testlauf
  add_executable(kartenpcwege tests/kartenpcwege.cpp)
  target_link_libraries(kartenpcwege PRIVATE bhed_core)
  add_test(NAME karte_npcwege COMMAND kartenpcwege)
  # Stufe 9 Punkt 6: verknuepfte Prefabs
  add_executable(karteverbund tests/karteverbund.cpp)
  target_link_libraries(karteverbund PRIVATE bhed_core)
  add_test(NAME karte_verbund COMMAND karteverbund)
  # Stufe 9 Punkt 7: Kurven-Werkzeug
  add_executable(kartekurven tests/kartekurven.cpp)
  target_link_libraries(kartekurven PRIVATE bhed_core)
  add_test(NAME karte_kurven COMMAND kartekurven)
  # Stufe 9 Punkt 8: Modelle verteilen
  add_executable(kartestreuen tests/kartestreuen.cpp)
  target_link_libraries(kartestreuen PRIVATE bhed_core)
  add_test(NAME karte_streuen COMMAND kartestreuen)
  # Stufe 9 Punkt 9: Gelaende formen
  add_executable(karteformen tests/karteformen.cpp)
  target_link_libraries(karteformen PRIVATE bhed_core)
  add_test(NAME karte_formen COMMAND karteformen)
  # Stufe 9 Punkt 12: nach einem Absturz wiederherstellen
  add_executable(kartewiederherstellen tests/kartewiederherstellen.cpp)
  target_link_libraries(kartewiederherstellen PRIVATE bhed_core)
  add_test(NAME karte_wiederherstellen COMMAND kartewiederherstellen)
  # Stufe 9 Punkt 11: Asset-Browser
  add_executable(karteassets tests/karteassets.cpp)
  target_link_libraries(karteassets PRIVATE bhed_core)
  add_test(NAME karte_assets COMMAND karteassets)
  # rc609 KEMD: .obj im Karten-Editor (assimp wie NRCs assmodel) gegen q3map2 -bhedmodels (Shader, Ecken, Dreiecke)
  if(TARGET bhed_q3map2)
    add_executable(karteobj tests/karteobj.cpp)
    target_link_libraries(karteobj PRIVATE bhed_core)
    add_test(NAME karte_obj COMMAND karteobj $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe)
  endif()
  # Fund md_rev_TarisUpper2: "Fix all safe" aendert nichts Sichtbares (Glas, Werkzeug-Seiten)
  add_executable(karteoptsicher tests/karteoptsicher.cpp)
  target_link_libraries(karteoptsicher PRIVATE bhed_core)
  add_test(NAME karte_optsicher COMMAND karteoptsicher)
  # Stufe 9 Punkt 9: Texturen ueberblenden - Index-Karte, TGA, Shader; mit bhed_q3map2 siehe q3map2_ueberblenden
  add_executable(karteueberblenden tests/karteueberblenden.cpp)
  target_link_libraries(karteueberblenden PRIVATE bhed_core)
  add_test(NAME karte_ueberblenden COMMAND karteueberblenden)
  # Stufe 8d Punkt 4: alle Datei-Leser mit 300 Mutanten je Leser (unter ASan/UBSan in eigenen Bauordnern)
  add_executable(leserfuzz tests/leserfuzz.cpp)
  target_link_libraries(leserfuzz PRIVATE bhed_core)
  add_test(NAME leser_fuzz COMMAND leserfuzz ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2 300)
  set_tests_properties(leser_fuzz PROPERTIES TIMEOUT 1800)
  # Stufe 8a Punkt 3: misc_model aus der Geometrie (Lage-Rechnung, Kandidaten, Dump; mit Argumenten: Messung)
  add_executable(kartemodellrueck tests/kartemodellrueck.cpp)
  target_link_libraries(kartemodellrueck PRIVATE bhed_core)
  add_test(NAME karte_modellrueck COMMAND kartemodellrueck)
  # Stufe 8a Punkt 5c: Zur fertigen Karte hinzufuegen (Pruefungen, Kollision; gerufen von tools/karte/q3map2_zusammen.py)
  add_executable(kartezusammen tests/kartezusammen.cpp)
  target_link_libraries(kartezusammen PRIVATE bhed_core)
  # rc609 B1: Brush-Entities in fertige Karten einfuegen (gerufen von tools/karte/bspmerge_test.py)
  add_executable(bspmergetest tests/bspmergetest.cpp)
  target_link_libraries(bspmergetest PRIVATE bhed_core)
  # Stufe 8a Punkt 4: Lichter schaetzen (raum_licht.bsp; mit Argumenten: Messung)
  add_executable(kartelichtschaetzung tests/kartelichtschaetzung.cpp)
  target_link_libraries(kartelichtschaetzung PRIVATE bhed_core)
  add_test(NAME karte_lichtschaetzung COMMAND kartelichtschaetzung ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
  # Stufe 3 Punkt 5: Portaldatei lesen, prtview.ini (contrib/prtview)
  add_executable(karteportale tests/karteportale.cpp)
  target_link_libraries(karteportale PRIVATE bhed_core)
  add_test(NAME karte_portale COMMAND karteportale ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
  # Stufe 3 Punkt 6: AutoCaulk Selected (map_autocaulk_selected) ohne Oberflaeche
  add_executable(karteautocaulk tests/karteautocaulk.cpp)
  target_link_libraries(karteautocaulk PRIVATE bhed_core)
  add_test(NAME karte_autocaulk COMMAND karteautocaulk)
  # Stufe 4 Punkte 1/2: .bsp oeffnen (q3map2 -convert wie tryDecompile) und
  # das Originallicht behalten (-onlyents: jeder Lump ausser den Entities
  # Byte-gleich); mit -DBEHAVED_KARTE_DEKOMP und den Spielordnern auch je zwei
  # Originalkarten aus Jedi Academy, Jedi Outcast und Movie Duels.
  # Stufe 6 Punkt 5: kaputte .map/.bsp/.prt/.lin - kein Absturz, Festpunkt
  add_executable(kartefuzz tests/kartefuzz.cpp)
  target_link_libraries(kartefuzz PRIVATE bhed_core)
  add_test(NAME karte_fuzz COMMAND kartefuzz ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte 2000)
  add_executable(kartebspoeffnen tests/kartebspoeffnen.cpp)
  target_link_libraries(kartebspoeffnen PRIVATE bhed_core)
  if(TARGET bhed_q3map2)
    add_test(NAME karte_bspoeffnen COMMAND kartebspoeffnen $<TARGET_FILE:bhed_q3map2> ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2
             "${BEHAVED_KARTE_DEKOMP}" "${BEHAVED_KARTE_JA}" "${BEHAVED_KARTE_JK2}" "${BEHAVED_KARTE_MD}")
  else()
    add_test(NAME karte_bspoeffnen COMMAND kartebspoeffnen - ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
  endif()
  # rc609 J: Shader, Nebel und Flaechen fertiger Karten (IBSP 46 und RBSP 1, Gegenprobe an Spielkarten)
  add_executable(bsplumpstest tests/bsplumpstest.cpp)
  target_link_libraries(bsplumpstest PRIVATE bhed_core bhed_zlib)
  add_test(NAME bsplumps COMMAND bsplumpstest ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/lumps
           "${BEHAVED_KARTE_JA}" "${BEHAVED_KARTE_JK2}" "${BEHAVED_KARTE_MD}")
  # Stufe 4 Punkt 3: bobToolz - die Wirkung jedes Befehls (funchandlers-GTK.cpp)
  add_executable(kartebobtoolz tests/kartebobtoolz.cpp)
  target_link_libraries(kartebobtoolz PRIVATE bhed_core)
  add_test(NAME karte_bobtoolz COMMAND kartebobtoolz ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
  # Stufe 8b Punkt 1: Terrain Generator gegen NRCs eigenen Code (tests/karte/terrain_nrc,
  # NRC master unveraendert, Radiant-Schnittstellen ueber shim/nrc_shim.h)
  add_executable(karteterrain tests/karteterrain.cpp tests/karte/terrain_nrc/noise.cpp tests/karte/terrain_nrc/terrain_engine.cpp
                 tests/karte/terrain_nrc/brush_builder.cpp)
  target_include_directories(karteterrain PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/terrain_nrc/shim
                             ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/terrain_nrc)
  target_link_libraries(karteterrain PRIVATE bhed_core)
  add_test(NAME karte_terrain COMMAND karteterrain)
  # Stufe 8b Punkt 3: Im Editor spielen - Kollision aus den Brushes gegen die .bsp, der Spieler im Pmove-Port
  add_executable(kartespielen tests/kartespielen.cpp)
  target_link_libraries(kartespielen PRIVATE bhed_core)
  add_test(NAME karte_spielen COMMAND kartespielen ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
  # Liste reste1 Punkt 1: Marken (Decals) gegen die Brushes und Patches wie gegen die .bsp
  add_executable(kartenmarken tests/kartenmarken.cpp)
  target_link_libraries(kartenmarken PRIVATE bhed_core)
  add_test(NAME karte_marken COMMAND kartenmarken ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
  # Stufe 8b Punkt 4: der Graph der Logik-Ansicht
  add_executable(kartelogik tests/kartelogik.cpp)
  target_link_libraries(kartelogik PRIVATE bhed_core)
  add_test(NAME karte_logik COMMAND kartelogik)
  # Stufe 8b Punkt 6: der Spiegel-Modus
  add_executable(kartespiegel tests/kartespiegel.cpp)
  target_link_libraries(kartespiegel PRIVATE bhed_core)
  add_test(NAME karte_spiegel COMMAND kartespiegel)
  # Stufe 8b Punkt 7: der Undo-Verlauf als Liste
  add_executable(karteundoliste tests/karteundoliste.cpp)
  target_link_libraries(karteundoliste PRIVATE bhed_core)
  add_test(NAME karte_undoliste COMMAND karteundoliste)
  # Stufe 4 Punkt 3: brushexport2 - .obj / .mtl wie export.cpp
  add_executable(kartebrushexport tests/kartebrushexport.cpp)
  target_link_libraries(kartebrushexport PRIVATE bhed_core)
  add_test(NAME karte_brushexport COMMAND kartebrushexport)
  # Stufe 4 Punkt 3: ShaderPlug, SunPlug, UFO:AI
  add_executable(kartekleineplugins tests/kartekleineplugins.cpp)
  target_link_libraries(kartekleineplugins PRIVATE bhed_core)
  add_test(NAME karte_kleineplugins COMMAND kartekleineplugins)
  # Stufe 4 Punkt 3: MeshTex
  add_executable(kartemeshtex tests/kartemeshtex.cpp)
  target_link_libraries(kartemeshtex PRIVATE bhed_core)
  add_test(NAME karte_meshtex COMMAND kartemeshtex)
  # Stufe 5 Punkt 1: die Grenzen-Tabelle gegen die Quelltexte der Engines
  # (Wert und Zeile jedes #define/constexpr, JK2_MODE-Zweige, Pruefstellen).
  # Ohne -DBEHAVED_OPENJK_QUELLEN=<oj> / -DBEHAVED_MD_QUELLEN=<md9> werden
  # deren Stellen uebersprungen; q3map2 liegt unter third_party.
  set(BEHAVED_OPENJK_QUELLEN "" CACHE PATH "OpenJK-Quelltext (Ordner mit code/, codemp/, codeJK2/), nur lesen")
  set(BEHAVED_MD_QUELLEN "" CACHE PATH "Movie-Duels-Quelltext (Ordner mit code/), nur lesen")
  add_executable(kartegrenzen tests/kartegrenzen.cpp)
  target_link_libraries(kartegrenzen PRIVATE bhed_core)
  add_test(NAME karte_grenzen COMMAND kartegrenzen "${BEHAVED_OPENJK_QUELLEN}" "${BEHAVED_MD_QUELLEN}"
           ${CMAKE_CURRENT_SOURCE_DIR}/third_party/q3map2 ${CMAKE_CURRENT_SOURCE_DIR}/tools/handbuch/grenzen.json)
  # Stufe 5: der Optimierer - Testkarten an jeder Grenze, erzeugte RBSP, und
  # mit -DBEHAVED_KARTE_JA/JK2/MD der Abgleich gegen alle Originalkarten (nur lesen).
  add_executable(karteoptimierer tests/karteoptimierer.cpp)
  target_link_libraries(karteoptimierer PRIVATE bhed_core)
  add_test(NAME karte_optimierer COMMAND karteoptimierer "${BEHAVED_KARTE_JA}" "${BEHAVED_KARTE_JK2}" "${BEHAVED_KARTE_MD}"
           ${CMAKE_CURRENT_SOURCE_DIR}/tests/karte/q3map2)
  set_tests_properties(karte_optimierer PROPERTIES TIMEOUT 1800)
  # CW-PRUEF: die Pruefungen der Clone-Wars-Kette (Sicht gegen Kollision, Masse, Texturen, Modelle, Requisiten)
  add_executable(kartecwpruef tests/kartecwpruef.cpp)
  target_link_libraries(kartecwpruef PRIVATE bhed_core)
  add_test(NAME karte_cwpruef COMMAND kartecwpruef)
  # CW-IMPORT: Gegenprobe "drin, aber nicht Standard" - Befunde und gespeicherte Karte als Text, gegen den Kern von karte1 vergleichbar
  add_executable(kartecwvergleich tests/kartecwvergleich.cpp)
  target_link_libraries(kartecwvergleich PRIVATE bhed_core)
  add_test(NAME karte_cwvergleich COMMAND kartecwvergleich)
  # CW-IMPORT: Testfigur, Import mit Massstab und Achsen, Raumfaktor, Clip-Rampe, Clip-Wand, Ebene Collision
  add_executable(kartecwimport tests/kartecwimport.cpp)
  target_link_libraries(kartecwimport PRIVATE bhed_core)
  add_test(NAME karte_cwimport COMMAND kartecwimport)
  add_executable(kartebefehle tests/kartebefehle.cpp)
  target_link_libraries(kartebefehle PRIVATE bhed_core)
  add_test(NAME karte_befehle COMMAND kartebefehle ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/nrc_inventar.md)
  # Stufe 1b, Punkt 1: die Checkliste aller NRC-Menues, Knoepfe, Befehle,
  # Dialoge, Einstellungen und Plugins (tools/karte/nrc_inventar.md) - jeder
  # Eintrag hat einen Stand, ausgegraute nennen ihre Stufe.
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_Interpreter_FOUND)
    add_test(NAME karte_inventar
             COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/nrc_inventar.py pruefen
                     ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/nrc_inventar.md)
    # Stufe 6, Punkt 1: jeder Eintrag der Checkliste und jeder eigene Eintrag hat
    # eine Wirkungspruefung im Selbsttest (Protokoll des letzten vollen Laufs:
    # tools/karte/abdeckung_lauf.txt); die Tabelle tools/karte/abdeckung.md passt dazu.
    add_test(NAME karte_abdeckung
             COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/nrc_inventar.py abdeckung
                     ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/nrc_inventar.md ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/abdeckung_lauf.txt
                     --vergleich ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/abdeckung.md --pruefen)
  endif()
endif()

# AP12: Auto-Skin (Kern) - Gewichte eines Netzes aus dem Skelett seiner GLA (geodaetisch ueber Voxel, Huelle, von einem
# Original uebertragen), JKA-Grenzen; mit -DBEHAVED_KARTE_JA=<JA base> die Gegenprobe an Raven-Figuren (nur lesen)
target_sources(bhed_core PRIVATE src/modell/autoskin.cpp)
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_autoskin.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modellautoskintest tests/modell_autoskin.cpp)
  target_link_libraries(modellautoskintest PRIVATE bhed_core)
  add_test(NAME modell_autoskin COMMAND modellautoskintest "${BEHAVED_KARTE_JA}")
  set_tests_properties(modell_autoskin PROPERTIES TIMEOUT 900)
endif()

# AP3 (MBENTWURF Teil B): der Rollout-Baustein (Rahmen mit Reitern, Gruppen, Knopfraster, Werte, Regler - gui/ui_rollout.h)
# und das rechte Feld des Model-Tabs als Befehlsfeld (wie 3ds Max) bzw. Eigenschaften-Editor (wie Blender)
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/ui_rollout.cpp gui/app_modelltab_feld.cpp)
endif()

# KLEIN2: Menues im ganzen Programm - Esc schliesst die Menues des Model-Tabs an einer Stelle, Menues und Untermenues bleiben
# im Fenster, aus dem sie aufgehen (ui::menue statt ImGui::BeginMenu, tools/lint_menue.py) - gui/ui_menue.h
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/ui_menue.cpp)
endif()

# AP8 (MBENTWURF Teil B): der Bereich Weights nach dem Entwurf - Gruppen wie 3ds Max (Gewichts-Werkzeug, Spiegeln) und wie
# Blender (Pinsel, Optionen, Bereinigen, Spiegeln), Sperren je Knochen; die Werkzeuge stehen in bhed/modell/gewichte.h
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_gewichte.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modellgewichte2test tests/modell_gewichte2.cpp)
  target_link_libraries(modellgewichte2test PRIVATE bhed_core)
  add_test(NAME modell_gewichte2 COMMAND modellgewichte2test ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm "${BEHAVED_KARTE_JA}")
endif()

# AP10 (MBENTWURF Teil B): das rechte Feld des Model-Tabs im Bereich Animation nach dem Entwurf - Reihenfolge der Gruppen,
# Rig-Vorlagen, Wurzelweg, Anbauten und Vorschau
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_anim.cpp)
endif()

# AP4 (MBENTWURF Teil B): der Model-Tab im Bedienmodus wie Blender - Werkzeugleiste (T) links, Outliner oben rechts ueber dem
# Eigenschaften-Editor, Seitenleiste (N), der Modus im Kopf der Ansicht, das Werkzeug Messen
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_blender.cpp)
endif()

# AP5 (MBENTWURF Teil B): der Bereich Ansehen/Pruefen des Model-Tabs vollstaendig nach dem Entwurf - Gruppen Boden und Kamera,
# Auswahl, Szene (.mvs wie ModView: bhed/modell/szene.h), Skins zweispaltig, die fuenf fehlenden Anzeige-Schalter von ModView,
# Hinweis "LOD - Dreiecke", vier Ansichten je Bereich wie 3ds Max, Overlays und Schattierung wie Blender
target_sources(bhed_core PRIVATE src/modell/szene.cpp)
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_pruefen.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modellszenetest tests/modell_szene.cpp)
  target_link_libraries(modellszenetest PRIVATE bhed_core)
  add_test(NAME modell_szene COMMAND modellszenetest)
endif()

# AP13S (MBENTWURF Teil B): der Modifier-Stapel einer Flaeche (bhed/modell/stapel.h: Spiegeln, Glaetten nach Catmull-Clark,
# die Vorschau stimmt mit dem angewendeten Netz ueberein) und die Gruppe "Modifier-Stapel" (wie 3ds Max) bzw. "Modifier"
# (wie Blender) im rechten Feld des Model-Tabs
target_sources(bhed_core PRIVATE src/modell/stapel.cpp)
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_stapel.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modellstapeltest tests/modell_stapel.cpp)
  target_link_libraries(modellstapeltest PRIVATE bhed_core)
  add_test(NAME modell_stapel COMMAND modellstapeltest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
endif()

# AP13K (MBENTWURF Teil B): Knochen-Darstellung (R14: Bone-Kasten, Oktaeder, Stick, B-Bone, Huelle, Draht), Rig-Stile nach drei
# Vorbildern (Control Rig mit Ringen, CAT-Kaesten, Blender-Oktaeder - bhed/modell/rigformen.h), Durchsicht (Alt+X / Alt+Z),
# Knochen im Vordergrund; gezeichnet im Bild der Ansicht (gui/gpumap_formen.inc)
target_sources(bhed_core PRIVATE src/modell/rigformen.cpp)
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_knochen.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modellrigformentest tests/modell_rigformen.cpp)
  target_link_libraries(modellrigformentest PRIVATE bhed_core)
  add_test(NAME modell_rigformen COMMAND modellrigformentest)
endif()

# lcfix (Codepruefung seit rc611, Funde P4-1 bis P4-4): der Hash und die Schluessel des Licht-Caches ohne Karte
# (q3map2_lichthash); je Eingabe eines Lichtbaus der Teilbau mit Cache gegen den vollen Bau (q3map2_lichtabdruck); die
# Schluessel von VIS-Wiederverwendung und VIS-Zwischenstand (q3map2_visschluessel)
if(BEHAVED_TESTS)
  add_executable(lichthash tests/lichthash.cpp)
  add_test(NAME q3map2_lichthash COMMAND lichthash)
  if(Python3_Interpreter_FOUND AND TARGET bhed_q3map2)
    add_test(NAME q3map2_lichtabdruck
             COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_lichtabdruck.py
                     $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${CMAKE_CURRENT_BINARY_DIR}/q3map2_lichtabdruck)
    set_tests_properties(q3map2_lichtabdruck PROPERTIES TIMEOUT 1800)
    add_test(NAME q3map2_visschluessel
             COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/karte/q3map2_visschluessel.py ctest
                     $<TARGET_FILE_DIR:behaved>/bhed_q3map2.exe ${CMAKE_CURRENT_BINARY_DIR}/q3map2_visschluessel)
    set_tests_properties(q3map2_visschluessel PROPERTIES TIMEOUT 1200)
  endif()
endif()

# DXR (rc612): Schatten per Raytracing im Echtzeit-Licht des Karten-Editors (gui/karte_dxr.h) - nur unter Direct3D 12 mit
# DXR 1.1. Der Shader ist derselbe Text wie mit den Schattenkarten (kShader4 in gui/karte_gpu_win32.cpp); bhed_dxr_quelle
# schreibt ihn mit gui/karte_dxr.hlsl davor in eine Datei, dxc aus dem Windows SDK uebersetzt drei Einstiege zu DXIL
# (Shader Model 6.5, signiert mit dem dxil.dll daneben), die Header landen in der exe. Ohne dxc beim Bau gibt es die
# Schattenart nicht (der Menuepunkt ist dann ausgegraut und nennt den Grund); alle anderen Shader bleiben, wie sie sind.
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/karte_dxr_win32.cpp gui/app_karte_dxr.cpp)
  set(BHED_DXR_KITS "")
  get_filename_component(BHED_DXR_KITS "[HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows Kits\\Installed Roots;KitsRoot10]" ABSOLUTE)
  set(BHED_DXR_SDK_BIN "")
  if(BHED_DXR_KITS AND IS_DIRECTORY "${BHED_DXR_KITS}/bin")
    file(GLOB BHED_DXR_SDK_VERSIONEN LIST_DIRECTORIES true "${BHED_DXR_KITS}/bin/10.*")
    list(SORT BHED_DXR_SDK_VERSIONEN COMPARE NATURAL ORDER DESCENDING)
    foreach(v ${BHED_DXR_SDK_VERSIONEN})
      list(APPEND BHED_DXR_SDK_BIN "${v}/x64")
    endforeach()
  endif()
  find_program(BHED_DXR_DXC dxc PATHS ${BHED_DXR_SDK_BIN} NO_DEFAULT_PATH)
  if(BEHAVED_D3D11 AND BHED_DXR_DXC)
    add_executable(bhed_dxr_quelle tools/dxr/dxr_quelle.cpp)
    target_link_libraries(bhed_dxr_quelle PRIVATE bhed_core)
    set(BHED_DXR_AUS ${CMAKE_CURRENT_BINARY_DIR}/dxr)
    set(BHED_DXR_HLSL ${BHED_DXR_AUS}/karte_dxr_licht.hlsl)
    add_custom_command(OUTPUT ${BHED_DXR_HLSL}
      COMMAND ${CMAKE_COMMAND} -E make_directory ${BHED_DXR_AUS}
      COMMAND bhed_dxr_quelle ${CMAKE_CURRENT_SOURCE_DIR}/gui/karte_gpu_win32.cpp ${BHED_DXR_HLSL}
      DEPENDS bhed_dxr_quelle ${CMAKE_CURRENT_SOURCE_DIR}/gui/karte_gpu_win32.cpp
      COMMENT "dxr_quelle karte_dxr_licht.hlsl"
      VERBATIM)
    set(BHED_DXR_HEADER "")
    # bhed_dxr_dxc(<Name> <Einstieg> <Ziel>): ${BHED_DXR_AUS}/<Name>.h mit const unsigned char <Name>[]
    # NEBEL613: weitere Argumente gehen an dxc (-D NEBEL_ECKE=1: die Fassung mit s und t je Ecke fuer Karten mit Nebel)
    function(bhed_dxr_dxc name einstieg ziel)
      set(aus ${BHED_DXR_AUS}/${name}.h)
      add_custom_command(OUTPUT ${aus}
        COMMAND ${BHED_DXR_DXC} -nologo -T ${ziel} -E ${einstieg} -O3 -I ${CMAKE_CURRENT_SOURCE_DIR}/gui -Qstrip_reflect -Qstrip_debug
                ${ARGN} -Vn ${name} -Fh ${aus} ${BHED_DXR_HLSL}
        DEPENDS ${BHED_DXR_HLSL} ${CMAKE_CURRENT_SOURCE_DIR}/gui/karte_dxr.hlsl
        COMMENT "dxc ${name}"
        VERBATIM)
      set(BHED_DXR_HEADER ${BHED_DXR_HEADER} ${aus} PARENT_SCOPE)
    endfunction()
    bhed_dxr_dxc(g_karte_dxr_vs4 vs4 vs_6_5)
    bhed_dxr_dxc(g_karte_dxr_ps4 ps4 ps_6_5)
    bhed_dxr_dxc(g_karte_dxr_ps4nebel ps4Nebel ps_6_5)
    bhed_dxr_dxc(g_karte_dxr_vs4ecke vs4 vs_6_5 -D NEBEL_ECKE=1)
    bhed_dxr_dxc(g_karte_dxr_ps4ecke ps4 ps_6_5 -D NEBEL_ECKE=1)
    bhed_dxr_dxc(g_karte_dxr_ps4nebelecke ps4Nebel ps_6_5 -D NEBEL_ECKE=1)
    target_sources(behaved PRIVATE ${BHED_DXR_HEADER})
    target_include_directories(behaved PRIVATE ${BHED_DXR_AUS})
    target_compile_definitions(behaved PRIVATE BHED_DXR_SHADER)
    message(STATUS "Karten-Editor: Raytracing-Schatten (DXR) mit ${BHED_DXR_DXC}")
    if(BEHAVED_TESTS)
      # dxr_quelle findet kShader4 mit dem Haken DXR_SCHATTEN in der Quelle - und scheitert laut an einer Datei ohne ihn
      add_test(NAME dxr_quelle COMMAND bhed_dxr_quelle ${CMAKE_CURRENT_SOURCE_DIR}/gui/karte_gpu_win32.cpp ${BHED_DXR_AUS}/pruef_licht.hlsl)
      add_test(NAME dxr_quelle_fehlt COMMAND bhed_dxr_quelle ${CMAKE_CURRENT_SOURCE_DIR}/gui/karte_dxr_win32.cpp ${BHED_DXR_AUS}/pruef_fehlt.hlsl)
      set_tests_properties(dxr_quelle_fehlt PROPERTIES WILL_FAIL TRUE)
    endif()
  else()
    message(STATUS "Karten-Editor: kein dxc - ohne Raytracing-Schatten (DXR)")
  endif()
endif()

# KLEIN (rc612): src/modell/rig_vorlagen.inc ist genau das, was tools/modell/rig_vorlagen_gen.py erzeugt. Bis rc612 standen zwei
# Vorlagen (Unreal Mannequin, 100STYLE) nur in der erzeugten Datei - der naechste Lauf des Generators haette sie geloescht.
if(BEHAVED_TESTS)
  find_package(Python3 COMPONENTS Interpreter)
  if(Python3_Interpreter_FOUND)
    add_test(NAME rig_vorlagen_aktuell
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/modell/rig_vorlagen_gen.py --pruefen)
    # KLEIN (rc612): zwei Testrunden nebeneinander bekommen nie denselben Portbereich der Bau-Ueberwachung (tools/testrunde.py)
    add_test(NAME testrunde_ports COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/testrunde.py --pruefe-ports)
  endif()
endif()

# TEMPO (12.11.): stabile Reihenfolge nach einem float-Schluessel in O(n) fuer die Lichtliste des Echtzeit-Lichts
# (bhed/stabilsort.h, nur Kopfdatei) - der Test vergleicht mit std::stable_sort
if(BEHAVED_TESTS)
  add_executable(stabilsorttest tests/stabilsort.cpp)
  target_link_libraries(stabilsorttest PRIVATE bhed_core)
  add_test(NAME stabilsort COMMAND stabilsorttest)
  # Speicher nach Platz als Feld statt als Baum fuer die Bilder und Lightmaps des Kartenzeichners (bhed/nachplatz.h,
  # nur Kopfdatei) - der Test vergleicht mit std::map
  add_executable(nachplatztest tests/nachplatz.cpp)
  target_link_libraries(nachplatztest PRIVATE bhed_core)
  add_test(NAME nachplatz COMMAND nachplatztest)
endif()

# ENTSCHEID3B (plaene/entscheidungen_1211.md B14-B17, C1, C3): IK/FK-Spur je Glied wie CAT (ueberblenden, Dopesheet), Tempo des
# Generators als Faktor, der Bodenkreis als Griff der Wurzel (Plattform), Control Rig nach nur FK wieder IK, Rig-Vorlage im Dokument;
# ctest modell_ent3b: aeltere Missions-Daten (tests/figuranim/ent3b_figur_alt.txt) laden unveraendert, Ueberblenden, Plattform
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_ent3b.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modellent3btest tests/modell_ent3b.cpp)
  target_link_libraries(modellent3btest PRIVATE bhed_core)
  target_include_directories(modellent3btest PRIVATE tests)
  add_test(NAME modell_ent3b COMMAND modellent3btest ${CMAKE_CURRENT_SOURCE_DIR}/tests/figuranim/ent3b_figur_alt.txt)
endif()

# ENTSCHEID3A (12.11., Entscheidungen B7-B13, C4): Drehmodi eines Knochens wie Blender fuer die Seitenleiste (bhed/modell/drehmodus.h),
# der Modifier-Stapel in einer Begleitdatei neben der .glm (bhed/modell/stapelbegleit.h); Oberflaeche gui/app_modelltab_ent3a.cpp
target_sources(bhed_core PRIVATE src/modell/drehmodus.cpp src/modell/stapelbegleit.cpp)
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_ent3a.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modellent3atest tests/modell_ent3a.cpp)
  target_link_libraries(modellent3atest PRIVATE bhed_core)
  add_test(NAME modell_ent3a COMMAND modellent3atest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
endif()

# AP11 (MBENTWURF Teil B, 13.11.): mehrere Modelle in Reitern ueber der Ansicht (Abgleich R5, P1), Kopieren und Einfuegen von Flaechen
# zwischen den Modellen (X19): gui/app_modelltabs.cpp, der Rechenteil der Ablage bhed/modell/ablage.h (Gewichte nach Knochennamen,
# Detailstufen, Namen, Grenzen des Zielspiels); ctest modell_ablage an data/fixtures/model.glm
target_sources(bhed_core PRIVATE src/modell/ablage.cpp)
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltabs.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modellablagetest tests/modell_ablage.cpp)
  target_link_libraries(modellablagetest PRIVATE bhed_core)
  add_test(NAME modell_ablage COMMAND modellablagetest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
endif()

# CW-MODELL (15.11., Clone-Wars-Kette Teil 3): Speichern, Export und Laden mit den Vorgaben bytegleich wie auf karte1 13ea0a9bd
# (tests/modell_cwvergleich.cpp: nur Funktionen, die es dort schon gab; dasselbe Werkzeug gegen den Kern von 13ea0a9bd ergab das Soll)
if(BEHAVED_TESTS)
  add_executable(modellcwvergleich tests/modell_cwvergleich.cpp)
  target_link_libraries(modellcwvergleich PRIVATE bhed_core)
  add_test(NAME modell_cwvergleich COMMAND modellcwvergleich ${CMAKE_CURRENT_BINARY_DIR}/modell_cwvergleich.txt
           --soll ${CMAKE_CURRENT_SOURCE_DIR}/tests/modell/cwvergleich_soll.txt ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
endif()

# CW-MODELL (15.11., Clone-Wars-Kette Teil 3): Detailstufen erzeugen (bhed/modell/detailstufen.h, meshoptimizer), ctest
# modell_detailstufen (Gleichheit, Grenzen, unberuehrte Tags/_off/_cap_, UV-Naehte, Gewichte, Raender, .md3 mit Bildern)
target_sources(bhed_core PRIVATE src/modell/detailstufen.cpp)
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_lod.cpp gui/app_modelltab_cwskelett.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modelldetailstufentest tests/modell_detailstufen.cpp)
  target_link_libraries(modelldetailstufentest PRIVATE bhed_core)
  add_test(NAME modell_detailstufen COMMAND modelldetailstufentest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
endif()

# CW-MODELL (15.11.): Bolts fuer Sitze und Muendungen (bhed/modell/bolts.h), eigenes Skelett fuer Fahrzeuge (bhed/modell/skelett.h), die
# Namen der animTable je Zielspiel (bhed/modell/animnamen.h, erzeugt von tools/modell/gen_animnamen.py); ctest modell_cwskelett
target_sources(bhed_core PRIVATE src/modell/bolts.cpp src/modell/skelett.cpp src/modell/animnamen.cpp)
if(BEHAVED_TESTS)
  add_executable(modellcwskelettest tests/modell_cwskelett.cpp)
  target_link_libraries(modellcwskelettest PRIVATE bhed_core)
  add_test(NAME modell_cwskelett COMMAND modellcwskelettest ${CMAKE_CURRENT_SOURCE_DIR}/data/fixtures/model.glm)
endif()

# E2 (17.11.): die Werkzeugleiste im Bedienmodus wie Blender 5.0 - Form nach der Breite (eine Spalte, zwei Spalten, mit Namen),
# Einrasten beim Ziehen, Aufteilung in Zeilen mit Trennern, Kuerzen der Namen (bhed/modell/werkzeugleiste.h); ctest
# modell_werkzeugleiste ohne Fenster; Oberflaeche gui/app_modelltab_leiste.cpp (Kante, Ziehen) und gui/app_modelltab_blender.cpp
target_sources(bhed_core PRIVATE src/modell/werkzeugleiste.cpp)
if(TARGET behaved)
  target_sources(behaved PRIVATE gui/app_modelltab_leiste.cpp)
endif()
if(BEHAVED_TESTS)
  add_executable(modellwerkzeugleistetest tests/modell_werkzeugleiste.cpp)
  target_link_libraries(modellwerkzeugleistetest PRIVATE bhed_core)
  add_test(NAME modell_werkzeugleiste COMMAND modellwerkzeugleistetest)
endif()

# REL-TEMPO (15.11.): ctest -j im Runner startet die langen Tests zuerst. COST = Sekunden des Runners beim Release
# rc612 (Lauf 43587844560, seriell, ohne GPU) - ohne sie kaemen die vier langen q3map2-Tests in der Reihenfolge der
# Liste als letzte, und der Lauf dauerte am Ende so lange wie sie allein. Nur die Reihenfolge, kein Test faellt weg.
if(BEHAVED_TESTS)
  # q3map2_teilbau_geometrie (2237 s) ist seit REL-TEMPO in vier Reihen geteilt - je Reihe ein Viertel als Schaetzung.
  # rc614: gemessen im Runner (rc613/rc614) 31, 108, 140 und 3550 s - die Reihe 3 (GPU-Backen in Software) zuerst.
  # updater_uebergang hat seit REL-TEMPO den Updater von rc612 dazu (lokal allein 75 s statt 44 s): 72 x 75 / 44.
  foreach(bhed_kosten q3map2_teilbau_geometrie_0=31 q3map2_teilbau_geometrie_1=108 q3map2_teilbau_geometrie_2=140
                      q3map2_teilbau_geometrie_3=3550 q3map2_teilbau_bounce=724 q3map2_gpubake=571 q3map2_teilbau_offen=430
                      defgpu=77 defgpu_grafikkarte=74 updater_uebergang=123 hlsl=68 q3map2_baupause=56 q3map2_determinismus=31
                      turbgpu=24 bewegung=22 hilfe_orte=21)
    string(REPLACE "=" ";" bhed_kosten "${bhed_kosten}")
    list(GET bhed_kosten 0 bhed_kosten_test)
    list(GET bhed_kosten 1 bhed_kosten_sek)
    if(TEST ${bhed_kosten_test})
      set_tests_properties(${bhed_kosten_test} PROPERTIES COST ${bhed_kosten_sek})
    endif()
  endforeach()
endif()
