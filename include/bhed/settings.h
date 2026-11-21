// settings.h - Einstellungen, wie Dialog 131 des Originals sie kennt
//
// Aus der Ressource von BehavEd.exe (DIALOG 131 "Preferences"):
//   Skriptpfad, Ort von IBIZE.EXE, Command Description File, Quelldateipfad,
//   "Re-open last file at startup", "Alpha-sort edit pulldowns"
// Dazu kommen bei uns Sprache, Farbgebung und die Liste zuletzt geoeffneter
// Dateien (der MRU-Knopf).
//
// Bewusst ohne Windows: eine schlichte Textdatei mit Schluessel=Wert. Damit
// ist das Lesen und Schreiben ohne Oberflaeche pruefbar, und die Datei
// laesst sich von Hand reparieren, wenn etwas schiefgeht.
#ifndef BHED_SETTINGS_H
#define BHED_SETTINGS_H

#include <map>
#include <cstddef>
#include <string>
#include <vector>

namespace bhed {

struct Settings {
    // Dialog 131
    std::string scriptPath;        // wo die .icarus liegen
    std::string ibizePath;         // IBIZE.EXE, falls extern uebersetzt wird
    std::string commandFile;       // die .bhc
    std::string sourcePath;        // Quelldateien (Kopfdateien der Engine)
    bool reopenLastFile = false;
    // Wurde das Programm zuletzt sauber beendet? Beim Start auf false
    // gesetzt und sofort gespeichert, beim Beenden wieder true - wie
    // `legal_exit` in der Registry des Originals. Steht es beim naechsten
    // Start noch auf false, ist das Programm abgestuerzt.
    bool legalExit = true;
    bool alphaSortPulldowns = false;
    // "Use Alternative Coloured Icons" (id 1052 in Dialog 131). Der
    // Symbolstreifen enthaelt jedes Symbol zweimal, hell und dunkel - das
    // ist ein zweiter Farbsatz zum Umschalten, keine Auswahlfassung.
    bool alternativeIcons = false;
    // "Yes/No query on Open/New/Exit" (id 1058)
    bool queryOnDiscard = true;
    // "File-Open dialog defaults to last dir" (id 1065)
    bool dialogUsesLastDir = true;
    std::string lastDir;
    std::string mapPath;   // zuletzt geladene .bsp
    std::vector<std::string> gamePaths;   // Ordner mit .pk3, z. B. GameData/base
    // rc604: die Spielordner von Jedi Outcast - getrennt, damit gleich
    // benannte Dateien beider Spiele (_humanoid.gla: JK2 72 Knochen, JKA 53)
    // sich nie ueberdecken. Es gilt die Liste des Regelwerks.
    std::vector<std::string> gamePathsJk2;

    // unsere Zutaten
    // LEER heisst "der Benutzer hat noch nichts gewaehlt - nimm das
    // Gebietsschema des Rechners".
    //
    // Hier stand `"en"`. Damit war "nichts gewaehlt" nicht von "Englisch
    // gewaehlt" zu unterscheiden, und der Start ueberschrieb die
    // Gebietserkennung sofort wieder:
    //
    //     setLanguage(fromSystemLocale("de-DE"))   -> Deutsch
    //     loadSettingsFile(...)                    -> language == "en"
    //     findLanguage("en") -> Englisch           -> Deutsch weg
    //
    // Fehlt der Schluessel in der Einstellungsdatei - etwa weil sie aus
    // einer Fassung stammt, die ihn noch nicht geschrieben hat -, blieb
    // die Vorgabe stehen und gewann. `fromSystemLocale` war damit ohne
    // Wirkung.
    //
    // shank arbeitet auf `Gebiet de-DE`, und in seinem rc539-Protokoll
    // steht die Statuszeile trotzdem auf Englisch:
    //
    //     Statuszeile: Dropped where it already was - nothing to do
    //
    // `findLanguage("")` liefert nullptr, also bleibt das Gebietsschema
    // stehen. Waehlt jemand ausdruecklich eine Sprache, schreibt
    // saveSettings() ihren Code hierher, und der gewinnt wieder.
    std::string language;
    std::string theme = "windows";
    float uiScale = 1.0F;
    // Anteil der Ereignisliste an der Breite von Ereignissen + Skriptablauf.
    // Vorgabe aus Dialog 102: 191 / (191 + 372) = 0,339.
    // Die Helferzeilen des Ereigniseditors, je Befehl UND Feld.
    //
    // Schluessel: "if/0", "set/1" ... Wert: Typ|Name|Marke|Art|von|bis
    //
    // Warum in den Einstellungen und nicht im Skript: die vier Zeilen sind
    // ein BAUHELFER. Erst wer Get, Tag oder Rnd drueckt, schreibt einen
    // Ausdruck ins Feld - und nur der gehoert in die Datei. Wer nur die
    // Klappliste umstellt, hat das Skript nicht geaendert und will trotzdem,
    // dass seine Wahl beim naechsten Oeffnen noch dasteht.
    //
    // shank zu rc554: "dann werden die Werte bei IF nicht gespeichert, also
    // die Helferzeilen ... es muss fuer alle die Werte speichern, jedes
    // command." Auf seinem Bild stehen SET_PARM5, SET_PARM9 und SET_PARM16
    // in den drei Spalten eines `if`, waehrend die Felder noch `exp1`,
    // `< > ! =` und `exp2` sagen - also gar keinen Ausdruck enthalten. Ins
    // Skript kann das nicht, in die Einstellungen schon.
    // Lage und Zustand des PROGRAMMFENSTERS, als "showCmd l t r b".
    //
    // Das ist keine ImGui-Sache: ImGui zeichnet IN das Fenster, das Fenster
    // selbst gehoert Win32. Die richtige Stelle ist `WINDOWPLACEMENT`, und
    // laut Microsoft liefert sie beides auf einmal:
    //
    //   showCmd            SW_SHOWMAXIMIZED / SW_SHOWMINIMIZED / SW_SHOWNORMAL
    //   rcNormalPosition   die Groesse im WIEDERHERGESTELLTEN Zustand
    //
    // Also auch dann die richtige Groesse, wenn beim Beenden maximiert war.
    // Und `SetWindowPlacement` rueckt ein Fenster selbst zurecht, das sonst
    // ganz ausserhalb des Bildschirms laege - nach einem Monitorwechsel
    // oder einer anderen Aufloesung.
    //
    // Leer heisst "noch nie gespeichert": dann bleibt es beim Vorgabewert
    // des Systems, wie bisher.
    std::string windowPlacement;
    std::map<std::string, std::string> helfer;
    // Lesezeichen je Datei: Pfad -> Nummern der Zeilen in Dateireihenfolge
    // ("3,17,42"). Wie in Notepad++ bleiben sie ueber einen Neustart.
    std::map<std::string, std::string> lesezeichen;
    // rc601 tour: Fortschritt der Tutorials im Programm, je Tour
    // "<naechster Schritt>/<Anzahl>" oder "fertig" (bhed/tour.h, standText).
    std::map<std::string, std::string> tourStand;
    // H1: "Was willst du zuerst tun?" kam schon (nur beim allerersten Start).
    bool ersteSchritteGezeigt = false;
    // H1: KI-Anbindung - alles ab Werk aus (Sicherheitskonzept in
    // docs/intern/NOTIZEN_hilfe1.md). Der API-Schluessel und das MCP-Token
    // stehen NICHT hier, sondern DPAPI-verschluesselt in eigenen Dateien.
    bool kiChat = false;            // In-App-Chat mit eigenem Schluessel
    std::string kiModell = "claude-sonnet-5-5";
    bool kiOhneNachfrage = false;   // aendernde Auftraege ohne Rueckfrage (Speichern/Loeschen fragen immer)
    bool mcpHttp = false;           // lokale Verbindung (nur 127.0.0.1) fuer MCP-Apps
    int mcpPort = 8765;
    // Den Aenderungsrand (orange/gruen/blassblau) zeigen.
    bool changeHistory = true;
    // Beim Start im Hintergrund auf GitHub nach einer neueren Fassung sehen
    // (gui/update_win32.cpp). Gefunden wird nur angezeigt - installiert wird
    // erst auf Klick.
    bool updateCheck = true;
    // rc612: Grafikschnittstelle beim naechsten Start - true Direct3D 12 (Vorgabe: Oberflaeche und 3D-Ansichten ueber den
    // nativen Abgeber, gui/abgeber12.h), false Direct3D 11. BHED_D3D12=0/1 geht vor. Direct3D 11 ist der Rueckfall: ohne
    // D3D12-Geraet, wenn der Start scheitert, wenn der letzte Start mit Direct3D 12 abstuerzte (Startmarke, main_win32.cpp)
    // und wenn nach einem Geraeteverlust kein neues D3D12-Geraet kommt.
    bool grafikD3d12 = true;
    // B1 (Entscheidung 12.11.): die Programmfassung (kFassung), unter der zuletzt ein Start mit Direct3D 12 nicht fertig wurde
    // (Startmarke); leer, wenn kein solcher Rueckfall offen ist. Solange sie gesetzt und grafikD3d12 aus ist, zeigt Ansicht >
    // Grafikschnittstelle den Hinweis und "Direct3D 12 wieder versuchen"; startet eine neue Programmfassung, versucht sie
    // Direct3D 12 einmal von selbst. Waehlt der Nutzer selbst Direct3D 11 oder 12, ist sie leer.
    std::string grafikRueckfallFassung;
    // REST9: "Diese Fassung ueberspringen" in der Update-Leiste - der Tag dieses
    // Releases ("v1.0.0-rc612"). Die Leiste meldet erst wieder eine neuere Fassung.
    std::string updateUebersprungen;
    // Befehle, die GENAU so aussehen wie der ausgewaehlte, schwach
    // hervorheben (View-Menue). Vorgabe aus - shank: "I probably won't want
    // it on all the time".
    bool highlightSame = false;
    float splitEvents = 0.339F;
    // Derselbe Anteil, aber fuer die Kartenansicht. Eine 3D-Ansicht braucht
    // mehr Platz als eine Befehlsliste.
    float splitMap = 0.55F;
    // Eigener Wert fuer die MODELLANSICHT.
    //
    // Vorher teilte sie sich `splitMap` mit der Karte: `leftMode != 0 ?
    // splitMap : splitEvents`. Wer im Modus Map zog und dann auf Model
    // wechselte, fand dort dieselbe Stellung - und beim Zurueckwechseln war
    // die eigene ueberschrieben.
    //
    // shank: "die Position von Script Flow teilt sich mit allen 3 Modi eine
    // Position, und das ist das Problem. Jedes muss seine eigene haben."
    // Modell-Block 1a-1: 0.72 - der Model-Tab hat Explorer, Ansicht(en) und Befehlsfeld links vom Skript.
    float splitModel = 0.72F;
    // --- Was der Anwender eingestellt hat, bleibt eingestellt -------------
    //
    // Gemeldet: "kann er nicht speichern wie weit ich was gezogen habe beim
    // naechsten oeffnen". Zu Recht - die Spaltenanteile lagen schon hier,
    // die neueren Masse aber nur im Programmzustand und waren nach jedem
    // Start wieder auf Vorgabe.
    //
    // Hoehe der Zeitleiste, als Anteil der Kartenspalte.
    float timelineFrac = 0.22F;
    // Zeitleiste in Bildern statt Sekunden?
    bool timelineFrames = false;
    // Die Einstellungen rechts neben der Ansicht: auf oder zu?
    bool mapSidebar = true;
    // Kartenansicht: Schattenart wie cg_shadows (0..3), Nebel (r_drawfog),
    // dynamisches Licht (r_dynamiclight). Vorgaben wie im Spiel.
    int schattenArt = 1;
    bool nebel = true;
    bool dynLicht = true;
    // rc608: In Szenen mit Kameraspur die Spielerfigur zeichnen wie im Spiel (Vorgabe aus).
    bool spielerInCutscene = false;
    // EFXGRENZE: Effekte wie im Spiel - Vorrat MAX_EFFECTS 1200, ein fx_runner nur im PVS, cullrange (Mission-Vorschau, Spielbild,
    // Hinweis im Karten-Editor). Aus: alle Laeufer, kein Vorrat (wie bis rc613).
    bool effekteWieImSpiel = true;
    // rc608: die Figuren-Einstellungen des Spiels, Vorgaben wie dort (cg_main.cpp:445-446 OJ,
    // :654-655 MD; g_main.cpp:990 MD). Sie aendern nur das Bild der Vorschau.
    int cgMotionBoneComp = 2;
    // KAMPF (19.11.2026): die Saat der Kaempfe in Zwischensequenzen (bhed/kampf.h) - gleiche Szene und gleiche
    // Saat geben denselben Kampf. Der Knopf "Andere Variante" der Vorschau zaehlt sie weiter.
    int kampfSaat = 0;
    bool cgTurnAnims = false;
    bool gActivateAnimationStyle = false;
    // rc608 Teil 10b: nur Movie Duels (Update 9), nicht in SP/mdgit: Licht und Reichweite des Schwertlichts.
    // Vorgaben wie bei einer frischen Installation (cvarTable der MovieDuels-gamex86_64.dll, im Spiel mit leerem
    // fs_homepath gelesen: "1.070312" und "0.703125"); das Einstellungsmenue des Spiels bietet 0,5 bis 1,5 und
    // 0,5 bis 2,5 an (ui/setup.menu, z_zzzz_MD_Jace-Update-9.pk3).
    float cgSaberLightIntensity = 1.070312F;
    float cgSaberLightRadius = 0.703125F;
    // Zielspiel: true = Multiplayer. Dann prueft der Pruefer zusaetzlich die
    // MP-Regeln (validate(..., mp), Codes M001...).
    bool mpZiel = false;
    // --- Das Spielfenster (Paket kamera, rc601) -------------------------
    //
    // Seitenverhaeltnis des Spielfensters (vidWidth / vidHeight), fuer den
    // Bildwinkel der Kameras wie in CG_CalcFOVFromX. 0 = wie der
    // Hauptbildschirm: Movie Duels startet mit r_mode -2, der
    // Desktopaufloesung (sdl_window.cpp:779 im Movie-Duels-Quelltext).
    float spielSeiten = 0.0F;
    // cg_fovAspectAdjust: -1 automatisch (ein Movie-Duels-Ordner unter den
    // Spielordnern: 1, sonst 0), 0 aus, 1 an.
    int fovAspectAdjust = -1;
    // Den Rahmen des Spielbilds auch in der freien Ansicht zeigen
    // (halbdurchsichtig; beim Blick durch die Kamera immer, dort deckend).
    bool spielRahmenFrei = true;
    // rc601 (bewegung, Durchsicht 2): die Schwierigkeit der Vorschau wie
    // g_spskill - 0 Padawan, 1 Jedi, 2 Jedi Knight, 3 Jedi Master. Sie aendert,
    // wie schnell manche NPCs drehen und laufen (bhed/scene.h,
    // npcWerteBeimSpawnen). rc601 integ: -1 = nie gewaehlt - dann gilt die
    // Vorgabe des Regelwerks (schwierigkeitWirksam: Movie Duels 2, g_main.cpp:752;
    // OpenJK 0, g_main.cpp:631). Eine Wahl im Einstellungsfenster bleibt.
    int schwierigkeit = -1;
    // rc608 Teil 7: r_picmip der Vorschau, 0 wie OpenJK und Movie Duels (tr_init.cpp). Jede Stufe halbiert die Bilder.
    int bildPicmip = 0;
    // Modell-Block 1a-1: Bedienmodus des Model-Tabs - 0 wie 3ds Max (Vorgabe, shank 04.11.), 1 wie Blender
    // (Belegung kommt in 1a-2). Knochen als Bone-Kasten, mit Flossen schaltbar.
    int modellBedienung = 0;
    // AP1: die Zeitleiste des Model-Tabs - Spuren offen, Hoehe des Spurbereichs je Bedienmodus (in Schrifthoehen),
    // Zeitanzeige (0 Frames, 1 Sekunden)
    bool modellZeitSpuren = true;
    // ENTSCHEID1 (shank 11.11.: "Aus man kann es an machen"): Auto Key / Auto-Keying ab Werk aus wie in 3ds Max und Blender;
    // die Wahl des Anwenders bleibt.
    bool modellZeitAutoKey = false;
    // TEST1411 G (shank 14.11.: "den ganzen Text nicht unter der Timeline"): die Tastenzeile unter der Zeitleiste des Model-Tabs wie 3ds Max
    // ab Werk aus - an nur auf Wunsch (Menue der Zeitleiste)
    bool modellTastenzeile = false;
    // ENTSCHEID1: Werkzeugleiste wie Blender mit den Namen der Werkzeuge (Rechtsklick "Werkzeugnamen zeigen").
    bool modellBlWerkzeugnamen = false;
    // ENTSCHEID3A (B8): die Breite der Werkzeugleiste wie Blender in Punkten (Bildpunkte / Oberflaeche), gezogen an ihrer Kante;
    // ueber 120 zeigt sie die Werkzeugnamen. 0: die schmale Vorgabe.
    float modellBlLeisteBreite = 0.0F;
    float modellZeitSpurHoeheMax = 8.0F;
    float modellZeitSpurHoeheBlender = 8.0F;
    int modellZeitAnzeige = 0;
    bool modellFlossen = false;
    // AP13K (R14, Wunsch shank 12.11.): Knochen-Darstellung wie Blenders "Display As" (0 Oktaeder, 1 Stick, 2 B-Bone, 3 Huelle, 4 Draht),
    // der Stil des Rigs (0 Standard nach dem Entwurf, 1 Control Rig mit Ringen, 2 CAT-Kaesten, 3 Blender-Oktaeder - nur das Aussehen)
    // und Knochen/Griffe im Vordergrund (Blender "In Front"; aus: die Figur verdeckt sie wie in 3ds Max).
    int modellKnochenArt = 0;
    int modellRigStil = 0;
    bool modellKnochenVorn = true;
    // rc608 Teil 9b: r_ext_multisample der Vorschau (MSAA). -1 wie das Spiel (rExtMultisampleVorgabe), sonst 0, 2, 4, 8.
    int rExtMultisample = -1;
    // rc601 integ: das Regelwerk der Vorschau (bhed/regelwerk.h) -
    // kRegelwerkAuto (0, nach den Spielordnern), kRegelwerkOpenJK (1),
    // kRegelwerkMovieDuels (2). Schluessel "regelwerk": auto/openjk/movieduels.
    int regelwerk = 0;
    // Script Flow: 0 Classic (der Baum), 1 Graph (Missionsfluss), 2 Spuren.
    int flussAnsicht = 0;
    // Die Trennlinien im Raster der geteilten Ansicht.
    float splitFracX = 0.5F;
    float splitFracY = 0.5F;
    // Anteil der Fensterhoehe fuer die Statusliste. Vorher waren es feste
    // sechs Zeilen - wer Pruefmeldungen liest, braucht mehr, wer an der
    // Karte arbeitet, weniger.
    float splitStatus = 0.18F;
    // Anteil der Aktionen-Spalte an der Fensterbreite.
    // Vorgabe aus Dialog 102: 71 / 663 = 0,107. Der gemessene Textbedarf ist
    // die Untergrenze; darunter wird sie nicht schmaler.
    float splitButtons = 0.107F;
    // Menue-Editor M2: rechte Spalte mit Reitern (0 Hierarchie, 1 Text, 2 Eigenschaften,
    // 3 Probleme), ihre Breite in Schriftgroessen (0 = Vorgabe), das alte Layout mit dem
    // Text unten ueber die ganze Breite, und ob lange Zeilen umbrechen (sonst seitwaerts).
    int menueReiter = 0;
    float menueRechtsBreite = 0.0F;
    bool menueTextUnten = false;
    int menueTextZoom = 100;             // rc608 Teil 3a: Schriftgroesse des Text-Editors in Prozent (50 bis 300), nur Ansicht
    bool menueTeileHinweisWeg = false;   // rc608 Teil 3a: der Hinweis zum Ziehen verschwindet nach dem ersten Einfuegen
    bool menueDateiSchluessel = false;   // rc608 Teil 3a: Properties zeigt zu jedem Feld den Schluessel der Datei
    std::string menueLetzteFarben;       // rc608 Teil 3a: zuletzt benutzte Farben, "r g b a;r g b a"
    bool menueGanzeDatei = false;   // rc608: Hierarchie zeigt alle menuDef der Datei statt nur die offene Seite
    bool menueUmbruch = true;   // rc608 Punkt 2: an, das zeigt mehr (gemessen); neuer Schluessel, damit alte Einstellungen ihn nicht abschalten
    bool menueTon = true;       // Menue-Editor M4: Klaenge der Vorschau (Fokus, Klick, Musik) an
    bool menueLeisteText = false;   // Menue-Editor M4: Leistenknoepfe mit Beschriftung
    // rc609 W2a Punkt 3: Datei aus einer .pk3 speichern - 0 fragen, 1 in der .pk3
    // aendern, 2 lose Datei im Mod-Ordner, 3 Speichern unter, 4 Missionsordner + neue .pk3
    int pk3SpeicherWeg = 0;
    bool missionsordnerAblauf = false;   // bisheriger Ablauf: Kopien im Missionsordner + neue .pk3
    bool skriptVorlage = false;          // neues Skript mit "//Generated by BehavEd" + rem
    // rc609 W2b: fs_dirbeforepak wie im Spiel (files.cpp:2895, Vorgabe 0) und das Panel "Entity-Text"
    bool fsDirBeforePak = false;
    bool entTextOffen = false;
    bool insSkriptOffen = false;   // mb1a2: das Fenster "Ins Skript" des Model-Tabs (ab Werk zu)
    // mb1a2: Hintergrund der Modellansicht - -1 der Verlauf, sonst 0xRRGGBB (ModView: AppVars._R/_G/_B, 256/5 = 51)
    int modellHintergrund = -1;
    // MBKOPF: ViewCube (wie 3ds Max) bzw. Navigations-Gizmo (wie Blender) - an (Max "Show the ViewCube", Blender
    // show_gizmo_navigate), Vorgabe wie Max nur in der aktiven Ansicht; der Hinweis, dass die Anzeige-Optionen aus dem
    // rechten Feld in die Kopfzeile gewandert sind, einmal
    bool modellNavigation = true;
    bool modellNavigationAlle = false;
    // Kompass unter dem ViewCube (3ds Max: ViewCube-Konfiguration "Show the compass below the ViewCube", "Angle of north");
    // 0 Grad: Norden liegt hinter der Flaeche Vorne (Welt +Y) wie in 3ds Max, im Uhrzeigersinn von oben
    bool modellKompass = true;
    int modellKompassNord = 0;
    // MBNAV: Navigation der Ansichten. 3ds Max: worum Alt+Mitteltaste kreist (Orbit-Flyout: 0 Orbit = Ansichtsmitte,
    // 1 Orbit Selected, 2 Orbit SubObject, 3 Orbit Point of Interest; ohne Auswahl immer die Ansichtsmitte) und "Zoom About
    // Mouse Point" fuer Ortho und Perspektive (Customize > Mouse, beide ab Werk an). Blender: Preferences > Navigation
    // "Orbit Around Selection" und "Zoom to Mouse Position" (userdef_default.c: beide aus).
    int modellOrbitArt = 2;
    bool modellZoomMausOrtho = true;
    bool modellZoomMausPersp = true;
    bool modellBlOrbitAuswahl = false;
    bool modellBlZoomMaus = false;
    // MBRASTER: das Bodenraster des Model-Tabs - Abstand in JKA-Einheiten (3ds Max Grid Spacing, Blender Scale; 8 wie das Raster des
    // Karten-Editors), jede wievielte Linie eine Hauptlinie ist (3ds Max Major Lines every Nth, Blender Subdivisions; 8: alle 64
    // Einheiten, die Hoehe eines Spielers von -24 bis +40) und die halbe Groesse in der Perspektive in Linien (3ds Max Perspective
    // View Grid Extent, Vorgabe 7)
    float modellRasterAbstand = 8.0F;
    int modellRasterHaupt = 8;
    int modellRasterAusdehnung = 7;
    bool modellAnzeigeUmzugGesehen = false;
    // AP3: Breite des rechten Felds des Model-Tabs in Zeichenhoehen (0: Vorgabe 22), mit der Trennkante gezogen
    float modellFeldBreite = 0.0F;
    // KLEIN (rc612): ViewCube "Aktuelle Ansicht als Home setzen" je Figur, die zuletzt gesetzte zuerst (hoechstens kMaxModellHome,
    // aeltere fallen heraus): "<Neigung> <Gier> <Rollen> <Abstand> <Drehpunkt x y z>|<Pfad des Modells>" (Schluessel modelHome)
    std::vector<std::string> modellHome;
    static constexpr std::size_t kMaxModellHome = 64;
    // rc609 J: das Fenster "Shader und Flaechen" im Mission-Tab und im Karten-Editor
    bool lumpEditOffen = false;
    bool lumpEditKarteOffen = false;
    bool texListeOffen = false;          // rc609 K: Fenster "Texturen der Karte" (Karten-Editor)
    bool showTypes = false;
    bool gFloats = false;
    bool foldMacros = true;
    std::vector<std::string> recent;   // zuletzt geoeffnet, neueste zuerst
    // Zuletzt geoeffnete Missionen (rc599), neueste zuerst - ein ganzes
    // Projekt statt einer Datei: "ordner|<Missionsordner>" oder
    // "pk3|<Archiv>|<Name der Mission>" ('|' kommt in Windows-Pfaden nicht vor).
    std::vector<std::string> recentMissions;

    // Eigene Tastenbelegungen.
    //
    // Gespeichert wird die ZAHL eines ImGuiKeyChord, nicht der Name.
    // imgui.h sagt zu GetKeyName ausdruecklich: "These names are provided
    // for debugging purposes and are not meant to be saved persistently nor
    // compared." Ein Name aus einer anderen Fassung oder einem anderen
    // Tastaturlayout waere also nicht verlaesslich zurueckzulesen.
    //
    // Der Aktionsname dagegen ist unsere eigene, feste Kennung
    // (keys::bindable()). Steht eine Aktion NICHT in dieser Liste, gilt die
    // Vorgabe - so bleibt die Datei klein und eine neue Aktion bekommt
    // automatisch ihre Vorgabe.
    //
    // Ein Eintrag mit chord 0 heisst ausdruecklich "gar keine Taste".
    struct KeyBinding {
        std::string action;   // "MoveUp"
        int chord = 0;        // ImGuiKeyChord
    };
    std::vector<KeyBinding> keyBindings;

    // --- rc601 ton: die Mischpegel der Vorschau ----------------------------
    //
    // Wie die Klang-Cvars der Engine, mit deren Vorgaben (Movie Duels
    // code/client/snd_dma.cpp:455 ff.): s_volume 0.5 fuer alles ausser
    // Stimmen, s_volumeVoice 1.0, s_musicvolume 0.25. Vorher mischte die
    // Vorschau alles mit 1.0 - Effekte 6 dB, Musik 12 dB zu laut gegen die
    // Saetze. Einstellbar unter Einstellungen, 0 bis 1.
    float tonEffekte = 0.5F;
    float tonStimmen = 1.0F;
    float tonMusik = 0.25F;

    // --- Karten-Editor (Stufe 1b) ------------------------------------------
    //
    // Zuletzt geoeffnete Karten wie NRC (radiant/mru.cpp: "Count", "File0" ..
    // "File8"), neueste zuerst. Schluessel "karteZuletzt", je Zeile einer.
    std::vector<std::string> karteZuletzt;
    // Die Einstellungen des Karten-Editors (NRCs Preferences: Layout,
    // Ansichtsschalter, Raster, Kamera ...) als Name -> Wert. Schluessel
    // "karte" mit "<name>=<wert>" - so muss nicht jede der vielen NRC-
    // Einstellungen ein eigenes Feld bekommen, und eine neue Fassung kann
    // weitere ergaenzen, ohne dass aeltere die Datei abweisen.
    std::map<std::string, std::string> karte;
    // Eigene Tastenbelegung des Karten-Editors wie NRCs shortcuts.ini
    // ("[Commands]" Name=Taste, commands.cpp SaveCommandMap): Schluessel
    // "karteTaste" mit "<Befehl>=<Tastenfolge>" in Qt-Schreibweise
    // ("Ctrl+Shift+P"); leer = ausdruecklich keine Taste. Fehlt ein Befehl,
    // gilt NRCs Vorgabe.
    std::map<std::string, std::string> karteTasten;
    // Stufe dock1: die Anordnung der Fenster je Bereich - herausgenommene und
    // ausgeblendete Panels, ihre Fensterlagen und gespeicherte Anordnungen
    // (bhed/fensteranordnung.h). Schluessel "fenster" mit "<name>=<wert>".
    std::map<std::string, std::string> fenster;

    // Wie das Original: MRU0 bis MRU19 in der Registry, also 20 Eintraege.
    static constexpr std::size_t kMaxRecent = 20;

    // Eine Datei in die Liste aufnehmen; Dubletten wandern nach vorn.
    void noteRecent(const std::string& path);
    static constexpr std::size_t kMaxRecentMissions = 12;
    void noteRecentMission(const std::string& eintrag);
};

// Text der Einstellungsdatei erzeugen und lesen. Unbekannte Schluessel
// bleiben beim Lesen unbeachtet, statt die Datei abzuweisen - eine aeltere
// Fassung des Programms soll eine neuere Datei ueberstehen.
[[nodiscard]] std::string writeSettings(const Settings& s);
[[nodiscard]] bool readSettings(const std::string& text, Settings& out);

[[nodiscard]] bool loadSettingsFile(const std::string& path, Settings& out);
[[nodiscard]] bool saveSettingsFile(const std::string& path, const Settings& s);

}  // namespace bhed
#endif
