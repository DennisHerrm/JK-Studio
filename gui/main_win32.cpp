// main_win32.cpp - Fenster, Nachrichtenschleife, Schriften, Rueckfall
//
// Die DPI-Staffelung ist aus efxed uebernommen und dort hart erarbeitet:
// jede dieser Funktionen fehlt auf irgendeiner Windows-Fassung, und ein
// direkter Aufruf laesst das Programm nicht starten statt eine Meldung zu
// zeigen. Deshalb durchweg GetProcAddress mit Rueckfall.
//
// Die Schriftbehandlung ist dagegen NEU und viel kuerzer als bei efxed:
// Dear ImGui 1.92 laedt Glyphen bei Bedarf nach. Die Zwei-Stufen-Loesung
// (erst die Zeichen der Sprachnamen, dann der volle CJK-Bereich) und der
// beruehmte Zeiger auf den Glyphbereich, der zu frueh starb (imgui#2052),
// sind damit gegenstandslos.

#include "update.h"
#include "backend.h"
#include "fenster_dock.h"
#include "gpumap.h"
#include "karte_gpu.h"
#include "textumbruch.h"

#include "bhed/gpustate.h"
#include "bhed/diag.h"
#include "bhed/fassung.h"
#include "bhed/programmordner.h"   // OFFEN613: imOrdner
#include "bhed/befehlszeile.h"
#include "bhed/edit.h"
#include "bhed/i18n.h"
#include "bhed/theme.h"
// rc601 release: eingebaute Daten und --pruefe-daten.
#include "bhed/commands.h"
#include "bhed/eingebaut.h"

#include "imgui.h"
#include "imgui_impl_win32.h"

#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>

#include "platform.h"
#include "wache.h"
#include "bhed/messpunkt.h"

// Auf Laptops mit zwei Grafikchips (NVIDIA Optimus, AMD PowerXpress) um die
// leistungsstarke Karte bitten (rc596). Die Treiber lesen diese beiden
// exportierten Werte beim Start der .exe; auf allen anderen Rechnern sind
// sie bedeutungslos. Zusaetzlich waehlt initD3D11 die Karte ausdruecklich.
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <chrono>
#include <filesystem>
#include <functional>
#include <vector>
#include <algorithm>
#include <iterator>
#include <string>
#include "bhed/utf8pfad.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace bhed::gui {
void modellStiftDruck(float druck);   // Modell-Block 1c (app_modelltab_malen.cpp)
namespace karteneditor {
void texturBilderAnhalten();   // P56 (app_karte_cam.cpp)
}  // namespace karteneditor
struct App;
App* createApp();
void destroyApp(App* a);
void setApp(App* a);
void draw();
bool wantsQuit();
bool darfRuhen();
void ruheNachricht();
void grafikNeuAufgebaut();
bool confirmQuit();
void selbsttestVorBild();
void selbsttestVorBackend();
std::string windowTitle();
// Schreibt Geraet, Zustaende, Zaehler, Zeiten und die Meldungen der
// Debugschicht ins Protokoll. Ohne Zutun - beim Beenden und beim Absturz.
void schreibeBericht();
void loadSettings(App* a);
void resetIconTexture();
void setDpiScale(App* a, float s);
void reopenLastIfWanted(App* a, const std::string& kommandozeile);
// Nach einem Update: einmal zeigen, was neu ist.
void changelogZeigen();
// Eine Datei, die eine zweite Instanz weitergereicht hat (Doppelklick im
// Explorer, waehrend behaved schon laeuft). Leer = nur nach vorn holen.
void dateiVonAussen(const std::string& pfad);
// Stufe 9 Punkt 3: eine Datei aus dem Explorer aufs Fenster gezogen (x, y: Fensterpunkte)
void dateiAbgelegt(const std::string& pfad, float x, float y);
void defaultWindowSize(int* w, int* h);
// Lage und Zustand des Programmfensters, als "showCmd l t r b".
//
// Zwei schmale Funktionen statt `app_internal.h` hier einzubinden: dieser
// Uebersetzungsabschnitt kennt `App` absichtlich nicht, und ein ganzer
// Kopf mitsamt imgui_internal.h nur fuer zwei Zeichenketten waere zu viel.
std::string gemerkteFensterlage();
void merkeFensterlage(const std::string& wert);
// ZUSTAND Punkt 0: Windows meldet ab oder faehrt herunter - sichern, was sonst erst destroyApp schreibt (gui/app_ablage.inc)
void sitzungsEndeSichern();
bool grafikD3d12Gewuenscht();
void grafikRueckfallMelden();
bool grafikNachUpdateVersuchen();
void grafikStartWahlMerken(bool d3d12);
bool loadModel(App* a, const std::string& dataDir, std::string* error);
const theme::Theme* currentTheme(App* a);
void setThemeById(App* a, const char* id);
float uiScale(App* a);
void setUiScale(App* a, float s);
void setKartenSchrift(ImFont* schrift);
// Menue-Editor M2: Festbreitenschrift des Code-Editors
void setMenueCodeSchrift(ImFont* schrift);
void setKartenDialogSchrift(ImFont* normal, ImFont* fett);
std::string kartenGlSchriftDatei();
void setKartenGlSchrift(ImFont* schrift, const std::string& datei);
}  // namespace bhed::gui

void startmarkeBeiAbmeldenLoeschen();   // R5: Startmarke, weiter unten

namespace {

UINT windowDpi(HWND hwnd);

bool g_quit = false;
int g_width = 0;
int g_height = 0;
bool g_fontsDirty = true;

// --- Nur EIN behaved je Installation --------------------------------------
//
// Code-Pruefung zu shanks Datenverlust, 03.10.: ein Doppelklick auf ein Skript
// im Explorer startete ein ZWEITES behaved mit dem Stand von der Platte. Hatten
// beide dieselbe Datei offen, ueberschrieb das zuletzt gespeicherte still das
// andere - und die Pruefung "schon offen?" aus rc579 wirkt nur innerhalb eines
// Programms.
//
// Jetzt: laeuft behaved aus DIESEM Ordner schon, reicht der zweite Start die
// Datei per WM_COPYDATA an das laufende Fenster weiter, holt es nach vorn und
// endet - noch bevor er das Protokoll anfasst (sonst rotierte er das des
// ersten weg). Je INSTALLATIONSORDNER, damit eine zweite Fassung (etwa ein
// neuer Bau zum Ausprobieren) weiter eigenstaendig startet.
//
// Der Selbsttest ist ausgenommen - ausser BHED_EINZEL nennt einen eigenen
// Namen (Testmodus "einzel"); dann teilen sich nur Instanzen mit DIESEM
// Namen eine Kennung, nie der Test und ein echtes behaved.
// BHED_EINZEL_AUS schaltet es ab (Gegenprobe im Test, und als Notausgang).
constexpr ULONG_PTR kEinzelKennung = 0x42454844UL;   // 'BEHD'
constexpr const wchar_t* kEinzelEigenschaft = L"BehavEdEinzel";

const bhed::Befehl& befehl();

// H1: mit --mcp startet eine MCP-App (Claude Desktop, Cursor ...) das
// Programm und spricht ueber stdin/stdout mit ihm (gui/ki.cpp). Diese Instanz
// muss selbst laufen - sie gibt nichts an eine schon laufende ab.
bool mitMcp() { return befehl().mcp; }

bool einzelAktiv() {
    if (std::getenv("BHED_EINZEL_AUS") != nullptr || mitMcp()) {
        return false;
    }
    return std::getenv("BHED_EDITORTEST") == nullptr || std::getenv("BHED_EINZEL") != nullptr;
}

std::wstring einzelName() {
    if (const wchar_t* t = _wgetenv(L"BHED_EINZEL")) {
        return std::wstring(L"JK-Studio-Test-") + t;
    }
    wchar_t pfad[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, pfad, MAX_PATH);
    // ZUSTAND Teil 2 (K1): der Ordner ueber die eine Herleitung (bhed/programmordner.h) statt eines eigenen Schnitts am letzten
    // Trenner. Fuer jeden Ordner derselbe Text wie bisher; nur in der Wurzel eines Laufwerks "x:\" statt "x:".
    std::wstring ordner = bhed::ordnerVon(pfad);
    for (wchar_t& c : ordner) {
        c = static_cast<wchar_t>(towlower(c));
    }
    return L"JK-Studio-" + std::to_wstring(std::hash<std::wstring>{}(ordner));
}

struct EinzelSuche {
    ATOM atom = 0;
    HWND fenster = nullptr;
};

BOOL CALLBACK sucheEinzelFenster(HWND h, LPARAM lp) {
    auto* s = reinterpret_cast<EinzelSuche*>(lp);
    wchar_t klasse[32] = {};
    if (GetClassNameW(h, klasse, 32) > 0 && std::wcscmp(klasse, L"behaved") == 0 &&
        static_cast<ATOM>(reinterpret_cast<ULONG_PTR>(GetPropW(h, kEinzelEigenschaft))) == s->atom) {
        s->fenster = h;
        return FALSE;
    }
    return TRUE;
}

// true: an die laufende Instanz weitergereicht - dieses Programm soll enden.
// Das Fenster der anderen entsteht erst nach ihrer Kennung; ist es noch
// nicht da (beide fast gleichzeitig gestartet), wird bis zu 5 s gewartet.
// Findet sich keins (die andere haengt), startet diese hier normal.
bool anLaufendeWeitergeben(const std::wstring& name, const std::string& datei) {
    for (int versuch = 0; versuch < 50; ++versuch) {
        EinzelSuche suche;
        suche.atom = GlobalFindAtomW(name.c_str());
        if (suche.atom != 0) {
            EnumWindows(sucheEinzelFenster, reinterpret_cast<LPARAM>(&suche));
        }
        if (suche.fenster != nullptr) {
            DWORD pid = 0;
            GetWindowThreadProcessId(suche.fenster, &pid);
            // Die andere darf sich nach vorn holen - sonst blinkt nur die
            // Taskleiste (Windows laesst nur den Vordergrund das erlauben).
            AllowSetForegroundWindow(pid);
            COPYDATASTRUCT cds{};
            cds.dwData = kEinzelKennung;
            cds.cbData = static_cast<DWORD>(datei.size());
            cds.lpData = datei.empty() ? nullptr : const_cast<char*>(datei.data());
            DWORD_PTR antwort = 0;
            if (SendMessageTimeoutW(suche.fenster, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&cds),
                                    SMTO_ABORTIFHUNG, 5000, &antwort) != 0 &&
                antwort == TRUE) {
                return true;
            }
            return false;
        }
        Sleep(100);
    }
    return false;
}

HANDLE g_einzelMutex = nullptr;
ATOM g_einzelAtom = 0;

// Abgelegte Dateien (WM_DROPFILES) an das Programm - vom Hauptfenster und von
// eigenen Fenstern (dock3), mit der Stelle in ImGuis Punkten.
void dateienAusDrop(HWND hwnd, HDROP d) {
    POINT pt{};
    DragQueryPoint(d, &pt);
    // dock1: ImGui rechnet mit eigenen Fenstern in Bildschirmpunkten.
    if ((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0) { ClientToScreen(hwnd, &pt); }
    const UINT n = DragQueryFileW(d, 0xFFFFFFFF, nullptr, 0);
    for (UINT i = 0; i < n; ++i) {
        const UINT len = DragQueryFileW(d, i, nullptr, 0);
        std::wstring w(len + 1, L'\0');
        DragQueryFileW(d, i, w.data(), len + 1);
        w.resize(len);
        const int m = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
        std::string u(static_cast<std::size_t>(m > 0 ? m : 0), '\0');
        if (m > 0) { WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), u.data(), m, nullptr, nullptr); }
        bhed::gui::dateiAbgelegt(u, static_cast<float>(pt.x), static_cast<float>(pt.y));
    }
    DragFinish(d);
}

LRESULT WINAPI wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Im Selbsttest die Fokusmeldungen NICHT an ImGui: ein kurzer
    // Fokusaussetzer (Fenster im Hintergrund, Klick woanders) setzt dort die
    // Maustasten zurueck und bricht einen simulierten Klick oder Zug ab. Der
    // Test speist Maus und Tasten selbst ein und braucht keinen Fokus.
    static const bool imSelbsttestFokus = std::getenv("BHED_EDITORTEST") != nullptr;
    if (imSelbsttestFokus && (msg == WM_SETFOCUS || msg == WM_KILLFOCUS)) {
        return ::DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    if (msg == WM_POINTERDOWN || msg == WM_POINTERUPDATE) {
        // Modell-Block 1c: der Druck eines Stifts fuer den Pinsel im Bereich Painting (0..1024, POINTER_PEN_INFO);
        // die Nachricht geht danach unveraendert weiter (Windows macht daraus wie bisher Mausnachrichten)
        POINTER_INPUT_TYPE art = PT_POINTER;
        const UINT32 id = GET_POINTERID_WPARAM(wParam);
        POINTER_PEN_INFO stift{};
        if (GetPointerType(id, &art) != FALSE && art == PT_PEN && GetPointerPenInfo(id, &stift) != FALSE && (stift.penMask & PEN_MASK_PRESSURE) != 0U) {
            bhed::gui::modellStiftDruck(static_cast<float>(stift.pressure) / 1024.0F);
        }
    }
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam) != 0) {
        return 1;
    }
    switch (msg) {
        case WM_DROPFILES:   // Stufe 9 Punkt 3: Modelle in den Karten-Editor ziehen
            dateienAusDrop(hwnd, reinterpret_cast<HDROP>(wParam));
            return 0;
        case WM_COPYDATA: {
            // Von einer zweiten Instanz: die Datei hier oeffnen.
            const auto* cds = reinterpret_cast<const COPYDATASTRUCT*>(lParam);
            if (cds != nullptr && cds->dwData == kEinzelKennung) {
                std::string pfad;
                if (cds->lpData != nullptr && cds->cbData > 0) {
                    pfad.assign(static_cast<const char*>(cds->lpData), cds->cbData);
                }
                bhed::gui::dateiVonAussen(pfad);
                // Nach vorn - aber nie im Selbsttest (kein Fokusdiebstahl).
                if (std::getenv("BHED_EDITORTEST") == nullptr) {
                    if (IsIconic(hwnd)) {
                        ShowWindow(hwnd, SW_RESTORE);
                    }
                    SetForegroundWindow(hwnd);
                }
                return TRUE;
            }
            break;
        }
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED) {
                g_width = LOWORD(lParam);
                g_height = HIWORD(lParam);
                bhed::render::resize(g_width, g_height);
            }
            return 0;
        case WM_DPICHANGED: {
            const RECT* r = reinterpret_cast<RECT*>(lParam);
            SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left,
                         r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
            // Kein Neubau der Schriften: seit 1.92 rastert ImGui dynamisch,
            // der neue Massstab wird im naechsten Bild uebernommen.
            return 0;
        }
        case WM_GETMINMAXINFO: {
            // Kleiner als das hat keinen Sinn: die Knopfspalte und die
            // Listen brauchen Platz, sonst ueberlappt alles.
            auto* mm = reinterpret_cast<MINMAXINFO*>(lParam);
            const float k = static_cast<float>(windowDpi(hwnd)) / 96.0F;
            mm->ptMinTrackSize.x = static_cast<LONG>(900.0F * k);
            mm->ptMinTrackSize.y = static_cast<LONG>(600.0F * k);
            // Groesser als der Schirm erlaubt: die Vergleichsbilder brauchen eine Kartenansicht von
            // 1920 x 1440 neben den Seitenleisten (hauptfensterGroesse im Selbsttest).
            mm->ptMaxTrackSize.x = 8192;
            mm->ptMaxTrackSize.y = 8192;
            return 0;
        }
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU) {
                return 0;   // Alt-Menue abschalten
            }
            break;
        case WM_ENDSESSION:
            // Windows meldet ab oder faehrt herunter und beendet den Prozess danach ohne Aufraeumen: kein abgestuerzter
            // Start mit Direct3D 12 (Codepruefung seit rc611, R5).
            // ZUSTAND Punkt 0 (Testermeldung 18.11.): und was der Nutzer in der Sitzung eingestellt und angelegt hat, kommt auf
            // die Platte - destroyApp laeuft auf diesem Weg nie (behaved.cfg, Build-Menue, Portal-Einstellungen).
            if (wParam != 0) {
                startmarkeBeiAbmeldenLoeschen();
                bhed::gui::sitzungsEndeSichern();
            }
            break;
        case WM_CLOSE:
            // Das Kreuz oben rechts. Vorher schloss es sofort - auch mit
            // ungesicherten Aenderungen. Jetzt fragt es dasselbe wie der
            // Beenden-Knopf; sagt der Anwender "Abbrechen", bleibt das
            // Fenster offen.
            if (!bhed::gui::confirmQuit()) {
                return 0;
            }
            // Lage und Zustand festhalten, SOLANGE es das Fenster noch gibt.
            //
            // Bei WM_DESTROY ist es dafuer zu spaet. Gespeichert wird die
            // Zeichenkette nur; die Datei schreibt `destroyApp` weiter unten
            // wie bisher.
            //
            // `length` MUSS gesetzt sein, sonst schlaegt der Aufruf fehl.
            {
                WINDOWPLACEMENT wp{};
                wp.length = sizeof(wp);
                if (GetWindowPlacement(hwnd, &wp) != 0) {
                    char zp[160];
                    std::snprintf(zp, sizeof(zp), "%u %ld %ld %ld %ld",
                                  wp.showCmd,
                                  static_cast<long>(wp.rcNormalPosition.left),
                                  static_cast<long>(wp.rcNormalPosition.top),
                                  static_cast<long>(wp.rcNormalPosition.right),
                                  static_cast<long>(wp.rcNormalPosition.bottom));
                    bhed::gui::merkeFensterlage(zp);
                    bhed::diag::detail(std::string("Fensterlage gesichert: \"") +
                                       zp + "\"");
                } else {
                    bhed::diag::detail(
                        "Fensterlage gesichert: GetWindowPlacement scheiterte");
                }
            }
            break;
        case WM_DESTROY:
            g_quit = true;
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

std::string toUtf8(const std::wstring& text) {
    if (text.empty()) {
        return {};
    }
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.c_str(),
                                      static_cast<int>(text.size()), nullptr, 0,
                                      nullptr, nullptr);
    std::string out(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                        out.data(), n, nullptr, nullptr);
    return out;
}

// ZUSTAND Teil 2 (K1): die eine Herleitung des Programmordners (platform::executableDirectory -> bhed::ordnerVon). Hier stand eine
// zweite, am letzten Trenner abgeschnitten: fuer X:\jkstudio.exe kam "X:" heraus, der Datenordner wurde "X:data\base" - relativ
// zum Arbeitsordner auf X:. Mit einem anderen Arbeitsordner auf demselben Laufwerk (Verknuepfung, Doppelklick auf eine zugeordnete
// Datei) fand das Programm data\base neben der .exe nicht und nahm die eingebauten Daten aus dem Einstellungsordner.
std::string exeDirectory() { return bhed::platform::executableDirectory(); }

// --- rc601 release: die .exe allein ---------------------------------------
//
// shank: "bei jedem Release sollte es auch eine .exe geben, die gebaut wird,
// dass die Leute sie runterladen und nutzen koennen". Bis rc600 lud behaved
// sein Befehlsmodell nur aus <exe>\data\base; fehlte der Ordner (die .exe
// allein aus dem Zip gezogen, oder heruntergeladen), kam das Meldungsfenster
// "behaved.bhc not found in ..." und das Programm endete mit 2.
//
// Jetzt: liegt data\base neben der .exe, gilt er wie bisher. Sonst packt
// behaved die eingebauten Daten (bhed/eingebaut.h) nach
// <Einstellungsordner>\data\base aus - %APPDATA%\behaved, mit
// BHED_EINSTELLUNGEN ein eigener - und laedt von dort.
std::wstring breitAusUtf8(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring out(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), out.data(), n);
    return out;
}

// `hinweis` (Durchsicht): scheiterte das Auspacken, die uebersetzte zweite
// Zeile fuer das Meldungsfenster (bhed::eingebaut::auspackHinweis), sonst leer.
std::string datenOrdnerFuerStart(std::string* bericht, std::string* hinweis = nullptr) {
    namespace fs = std::filesystem;
    const auto pfad = [](const std::string& s) {
        return fs::path(std::u8string(reinterpret_cast<const char8_t*>(s.data()), s.size()));
    };
    const std::string einst = bhed::platform::settingsDirectory();
    const bhed::eingebaut::Wahl w = bhed::eingebaut::datenOrdnerWaehlen(
        pfad(exeDirectory()), einst.empty() ? fs::path() : pfad(einst), bhed::kFassung);
    if (bericht != nullptr) {
        const std::u8string z = w.auspackZiel.u8string();
        const std::string ziel = z.empty() ? std::string() : " (" + std::string(z.begin(), z.end()) + ")";
        *bericht = w.eingebaut ? "eingebaute Daten, ausgepackt (" + std::to_string(w.geschrieben) +
                                     " Dateien neu geschrieben)"
                   : w.fehler.empty() ? std::string("neben der .exe")
                                      : "neben der .exe; eingebaute Daten nicht nutzbar" + ziel + ": " + w.fehler;
    }
    if (hinweis != nullptr) {
        *hinweis = bhed::eingebaut::auspackHinweis(w);
    }
    const std::u8string o = w.ordner.u8string();
    return std::string(o.begin(), o.end());
}

// Eine Zeile Text fuer den, der behaved aus der Konsole oder einem Skript
// startet: auf die umgeleitete Standardausgabe (CI, ctest), sonst in die
// Konsole des Aufrufers. Ein Fensterprogramm hat beides nicht von selbst.
void schreibeAusgabe(const std::string& text) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    bool eigene = false;
    if ((h == nullptr || h == INVALID_HANDLE_VALUE) && AttachConsole(ATTACH_PARENT_PROCESS)) {
        h = CreateFileW(L"CONOUT$", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                        0, nullptr);
        eigene = true;
    }
    if (h == nullptr || h == INVALID_HANDLE_VALUE) {
        return;
    }
    DWORD n = 0;
    WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &n, nullptr);
    if (eigene) {
        CloseHandle(h);
    }
}

// "behaved.exe --pruefe-daten": fuer die CI (.github/workflows/release.yml,
// die eigenstaendige .exe allein in einem leeren Ordner) und den Selbsttest
// "eigenstaendig". Waehlt den Datenordner wie beim Start, laedt das
// Befehlsmodell wie loadModel und endet - ohne Fenster, Ton, Protokoll und
// ohne Meldungsfenster (das hielte einen CI-Lauf bis zur Zeitgrenze an).
// Rueckgabe -1: nicht verlangt; 0: geladen; 3: nicht geladen.
int pruefeDatenAufruf() {
    if (befehl().art != bhed::Befehl::Art::PruefeDaten) {
        return -1;
    }
    std::string bericht;
    const std::string ordner = datenOrdnerFuerStart(&bericht);
    bhed::CommandDb db;
    std::vector<bhed::LoadDiag> meldungen;
    const bool geladen = bhed::loadCommandDb(ordner + "/behaved.bhc", ordner, db, meldungen);
    if (geladen) {
        (void)bhed::loadCommandDb(ordner + "/supplement.bhc", ordner, db, meldungen);
    }
    const bool ok = geladen && !db.commands.empty();
    // Stufe 8c: mit dem Dateinamen der laufenden .exe (die Pruefung des Uebergangs
    // behaved.exe -> jkstudio.exe liest ihn, tools/karte/updater_uebergang.py)
    wchar_t eigen[MAX_PATH * 2] = {};
    const DWORD n = GetModuleFileNameW(nullptr, eigen, static_cast<DWORD>(std::size(eigen)));
    const std::string programm = n > 0 ? toUtf8(std::filesystem::path(eigen).filename().wstring()) : std::string("?");
    schreibeAusgabe(std::string("JK Studio 1.0.0-") + bhed::kFassung + " --pruefe-daten\r\n" + "Programm: " + programm + "\r\n" + "Daten: " + ordner +
                    " (" + bericht + ")\r\n" + "Befehlsmodell: " + std::to_string(db.commands.size()) +
                    " Befehle, " + std::to_string(db.typesets.size()) + " Typmengen, " +
                    std::to_string(db.macros.size()) + " Makros, " + std::to_string(meldungen.size()) +
                    " Meldungen\r\n" + (ok ? "ok" : "FEHLER: Befehlsmodell nicht geladen") + "\r\n");
    return ok ? 0 : 3;
}

// --- rc601 release (Durchsicht): Startmeldung ohne Meldungsfenster ---------
//
// Nur fuer den Selbsttest "eigenstaendig": er startet eine Kopie dieser exe
// OHNE BHED_EDITORTEST, also nicht stumm. Ging dort etwas schief (etwa wenn
// --pruefe-daten einmal nicht mehr erkannt wird), stand bisher ein modales
// Meldungsfenster mit dem Windows-Klang "Kritischer Abbruch" acht Sekunden
// auf dem Schirm des Maintainers, bis der Schritt die Kopie beendete. Mit
// BHED_KEIN_MELDUNGSFENSTER steht die Meldung nur im Protokoll, und der Start
// endet gleich mit 2 - ein Rueckschritt faellt leise und sofort auf.
bool keinMeldungsfenster() {
    const char* wert = std::getenv("BHED_KEIN_MELDUNGSFENSTER");
    return wert != nullptr && wert[0] != '\0';
}

std::string systemLocale() {
    wchar_t name[LOCALE_NAME_MAX_LENGTH]{};
    if (GetUserDefaultLocaleName(name, LOCALE_NAME_MAX_LENGTH) > 0) {
        return toUtf8(name);
    }
    return "en";
}

// rc608: die Befehlszeile, einmal ausgewertet (bhed/befehlszeile.h, dort der ctest)
const bhed::Befehl& befehl() {
    static const bhed::Befehl b = [] {
        std::vector<std::string> argumente;
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        for (int i = 1; argv != nullptr && i < argc; ++i) { argumente.push_back(toUtf8(argv[i])); }
        if (argv != nullptr) { LocalFree(argv); }
        return bhed::werteBefehlszeileAus(argumente);
    }();
    return b;
}

// In eine Umleitung (> datei, Pipe), sonst in die Konsole, aus der gestartet wurde; ohne beides ein Fenster.
void befehlAusgeben(const std::string& text, bool fehler) {
    const HANDLE h = GetStdHandle(fehler ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
    const DWORD art = (h != nullptr && h != INVALID_HANDLE_VALUE) ? GetFileType(h) : FILE_TYPE_UNKNOWN;
    if (art == FILE_TYPE_DISK || art == FILE_TYPE_PIPE) {
        DWORD geschrieben = 0;
        (void)WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &geschrieben, nullptr);
        return;
    }
    if (AttachConsole(ATTACH_PARENT_PROCESS) != 0) {
        const HANDLE c = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (c != INVALID_HANDLE_VALUE) {
            const std::wstring w = breitAusUtf8(text);
            DWORD geschrieben = 0;
            (void)WriteConsoleW(c, w.data(), static_cast<DWORD>(w.size()), &geschrieben, nullptr);
            CloseHandle(c);
        }
        FreeConsole();
        return;
    }
    if (!keinMeldungsfenster()) {
        MessageBoxW(nullptr, breitAusUtf8(text).c_str(), L"JK Studio", fehler ? MB_ICONERROR : MB_ICONINFORMATION);
    }
}

// --version und unbekannte Schalter: eine Antwort statt des Programms. Rueckgabe: Ende mit diesem Wert, -1: weiter.
int befehlBeantworten() {
    const bhed::Befehl& b = befehl();
    if (b.art == bhed::Befehl::Art::Version) {
        befehlAusgeben(std::string("JK Studio 1.0.0-") + bhed::kFassung + "\n", false);
        return 0;
    }
    if (b.art != bhed::Befehl::Art::Unbekannt) { return -1; }
    bhed::i18n::setLanguage(bhed::i18n::fromSystemLocale(systemLocale()));
    std::vector<char> text(b.wert.size() * 2 + 1024);
    std::snprintf(text.data(), text.size(), bhed::i18n::tr(bhed::i18n::Str::CliUnbekannt), b.wert.c_str(), b.wert.c_str());
    befehlAusgeben(std::string(text.data()) + "\n", true);
    return 2;
}

// GetDpiForWindow gibt es erst seit Windows 10. Direkt aufgerufen waere es
// derselbe harte Ausfall wie bei SetProcessDpiAwarenessContext: das Programm
// laedt nicht. Der Rueckfall ueber GetDeviceCaps kennt nur den Hauptbildschirm,
// aber besser als gar nicht starten.
UINT windowDpi(HWND hwnd) {
    if (HMODULE user32 = GetModuleHandleW(L"user32.dll")) {
        using GetDpi = UINT(WINAPI*)(HWND);
        if (auto fn = reinterpret_cast<GetDpi>(
                reinterpret_cast<void*>(GetProcAddress(user32, "GetDpiForWindow")))) {
            const UINT dpi = fn(hwnd);
            if (dpi > 0) {
                return dpi;
            }
        }
    }
    const HDC dc = GetDC(nullptr);
    const int dpi = (dc != nullptr) ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc != nullptr) {
        ReleaseDC(nullptr, dc);
    }
    return dpi > 0 ? static_cast<UINT>(dpi) : 96U;
}

void announceDpiAwareness() {
    if (HMODULE user32 = GetModuleHandleW(L"user32.dll")) {
        using SetContext = BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT);
        if (auto fn = reinterpret_cast<SetContext>(reinterpret_cast<void*>(
                GetProcAddress(user32, "SetProcessDpiAwarenessContext")))) {
            if (fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2) != 0) {
                return;                      // Windows 10 1703 und neuer
            }
        }
    }
    if (HMODULE shcore = LoadLibraryW(L"shcore.dll")) {
        using SetAwareness = HRESULT(WINAPI*)(int);
        if (auto fn = reinterpret_cast<SetAwareness>(reinterpret_cast<void*>(
                GetProcAddress(shcore, "SetProcessDpiAwareness")))) {
            fn(2);                           // Windows 8.1
            FreeLibrary(shcore);
            return;
        }
        FreeLibrary(shcore);
    }
    if (HMODULE user32 = GetModuleHandleW(L"user32.dll")) {
        using SetAware = BOOL(WINAPI*)();
        if (auto fn = reinterpret_cast<SetAware>(reinterpret_cast<void*>(
                GetProcAddress(user32, "SetProcessDPIAware")))) {
            fn();                            // Windows Vista
        }
    }
}

bool addFontIfPresent(ImGuiIO& io, const char* path, float size, bool merge) {
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
        return false;
    }
    ImFontConfig config;
    config.MergeMode = merge;
    return io.Fonts->AddFontFromFileTTF(path, size, &config) != nullptr;
}

// Ab ImGui 1.92 braucht das weder Glyphbereiche noch einen Neubau bei
// Massstabsaenderungen.
//
// Bei efxed musste eine CJK-Schrift in zwei Stufen geladen werden: erst nur
// die Zeichen der Sprachnamen, damit das Sprachmenue ueberhaupt lesbar war,
// dann bei Bedarf der volle Bereich. Der Bereichsvektor musste dabei laenger
// leben als der Aufruf, weil ImGui ihn nicht kopiert - eine beliebte Falle.
// Beides faellt weg: 1.92 laedt jede Glyphe nach, wenn sie gebraucht wird.
//
// Und ganz wichtig: die Schrift wird in der GRUNDGROESSE geladen, nicht in
// der Zielgroesse. Der Massstab kommt ueber style.FontScaleDpi. Wer beides
// tut, multipliziert doppelt. Deshalb gibt es hier auch kein dpiScale mehr
// und keinen Neubau bei WM_DPICHANGED.
void buildFonts() {
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    bhed::gui::cjkSchriftenNeu();   // MR7 P41: alle ImFont neu, gemerkte Umbrueche der alten gelten nicht mehr
    const float size = 16.0F;

    // --- Die Schrift des Originals ----------------------------------------
    //
    // BehavEd.exe setzt nirgends eine eigene Schrift: alle acht
    // Dialogvorlagen geben "MS Sans Serif", 8 pt an (13 Pixel bei 100 %).
    // Das ist eine Bitmapschrift (SSERIFE.FON), die ImGui nicht laden kann;
    // Microsoft Sans Serif (micross.ttf) ist ihre TrueType-Fassung mit
    // denselben Formen. Gewuenscht von shank (11.10.) - Minus und Punkt sind
    // darin deutlich kraeftiger als in Segoe UI ("forgetting the '-' or '.'
    // ... they are very small").
    //
    // Die Zeilenhoehe bleibt 16 (alle Masse haengen daran); die Buchstaben
    // werden im Verhaeltnis des Originals kleiner gerastert: 13 Pixel Schrift
    // in 16 Pixel hohen Zeilen. Ohne das waere Microsoft Sans Serif bei
    // gleicher Groesse ein Fuenftel breiter als Segoe UI (kuerzere Ober- und
    // Unterlaengen), und die Reihen liefen ueber.
    bool original = false;
    // Komma, Minus, Punkt (U+002C..U+002E) - siehe unten.
    static const ImWchar kSatzzeichen[] = {0x002C, 0x002E, 0};
    if (GetFileAttributesA("C:\\Windows\\Fonts\\micross.ttf") != INVALID_FILE_ATTRIBUTES) {
        ImFontConfig config;
        config.ExtraSizeScale = 13.0F / 16.0F;
        // Ober- und Unterlaenge bleiben die der vollen Groesse (imgui_draw.cpp,
        // FontBakedInit teilt durch ExtraSizeScale) - die kleineren Buchstaben
        // stuenden sonst auf der alten Grundlinie, also zu tief.
        //
        // Wie weit nach oben, ist GEMESSEN (11.10., Foto schrift_100 gegen das
        // Symbol jeder Baumzeile, das mittig sitzt): mit -1,5 lag die Mitte der
        // Grossbuchstaben und Ziffern 4 Bildpunkte UEBER der Zeilenmitte, die der
        // Kleinbuchstaben 1,5 darunter - "the text is slightly off centre, like
        // it needs to be lower" (shanks Kumpel). Mit -0,5 liegen beide gleich
        // weit um die Mitte.
        config.GlyphOffset.y = -0.5F;
        // Komma, Minus und Punkt kommen aus Tahoma Bold (unten) - "Full stops
        // are still a little small" (shanks Kumpel, nach rc583).
        if (GetFileAttributesA("C:\\Windows\\Fonts\\tahomabd.ttf") != INVALID_FILE_ATTRIBUTES) {
            config.GlyphExcludeRanges = kSatzzeichen;
        }
        original = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\micross.ttf", size, &config) != nullptr;
        // Tahoma ist die Schwester von MS Sans Serif (derselbe Entwurf von
        // Matthew Carter); ihr fetter Schnitt hat deutlich kraeftigere Punkte
        // und Striche, passt aber in Form und Breite dazu.
        if (original && config.GlyphExcludeRanges != nullptr) {
            ImFontConfig fett;
            fett.MergeMode = true;
            fett.ExtraSizeScale = config.ExtraSizeScale;
            fett.GlyphOffset = config.GlyphOffset;
            fett.GlyphRanges = kSatzzeichen;
            io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\tahomabd.ttf", size, &fett);
        }
    }
    if (!original && !addFontIfPresent(io, "C:\\Windows\\Fonts\\segoeui.ttf", size, false)) {
        io.Fonts->AddFontDefault();
    }
    // Eine Schrift mit CJK-Zeichen dazumischen, damit 中文 und 日本語 im
    // Sprachmenue lesbar sind - unabhaengig davon, welche Sprache gerade
    // eingestellt ist.
    const char* cjk[] = {"C:\\Windows\\Fonts\\msyh.ttc",     // Microsoft YaHei
                         "C:\\Windows\\Fonts\\meiryo.ttc",   // Meiryo
                         "C:\\Windows\\Fonts\\msgothic.ttc"};
    for (const char* path : cjk) {
        if (addFontIfPresent(io, path, size, true)) {
            break;
        }
    }
    // --- Die Schrift von NetRadiant-Custom fuer den Karten-Editor ----------
    //
    // Qt 5 nimmt unter Windows fuer Menues und Statuszeile die Systemschrift
    // Segoe UI 9 pt (QWindowsTheme: lfMenuFont, lfStatusFont). Bei ImGui-
    // Groesse 16 hat sie (Ober- plus Unterlaenge 2724/2048 Geviert) genau 12
    // Punkte Geviert - wie Qts 9 pt. Mit derselben Schrift stehen die
    // Menuetitel und Felder an denselben Stellen wie im Original.
    ImFont* karte = nullptr;
    if (GetFileAttributesA("C:\\Windows\\Fonts\\segoeui.ttf") != INVALID_FILE_ATTRIBUTES) {
        karte = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", size);
        if (karte != nullptr) {
            for (const char* path : cjk) {
                if (addFontIfPresent(io, path, size, true)) {
                    break;
                }
            }
        }
    }
    bhed::gui::setKartenSchrift(karte);
    // --- Menue-Editor M2: Festbreitenschrift fuer den Code-Editor ------------
    // Consolas (Windows-Schrift seit Vista), sonst Courier New; die CJK-Schrift
    // wird dazugemischt wie oben (Texte in .menu-Kommentaren).
    ImFont* code = nullptr;
    for (const char* datei : {"C:\\Windows\\Fonts\\consola.ttf", "C:\\Windows\\Fonts\\cour.ttf"}) {
        if (GetFileAttributesA(datei) == INVALID_FILE_ATTRIBUTES) { continue; }
        code = io.Fonts->AddFontFromFileTTF(datei, size);
        if (code != nullptr) {
            for (const char* path : cjk) {
                if (addFontIfPresent(io, path, size, true)) { break; }
            }
            break;
        }
    }
    bhed::gui::setMenueCodeSchrift(code);
    // Die Grundschrift der Qt-Widgets in NRCs Dialogen: Qt 5 nimmt unter
    // Windows QWindowsFontDatabase::systemDefaultFont (DEFAULT_GUI_FONT =
    // MS Shell Dlg 2, also Tahoma 8 pt; fm.height() 13). Bei ImGui-Groesse 13
    // (Ober- plus Unterlaenge 2472/2048 Geviert) sind das 10,77 Punkte Geviert
    // wie Qts 8 pt. Fett fuer die Kommentare der Klassen (SetComment).
    ImFont* dialog = nullptr;
    ImFont* dialogFett = nullptr;
    if (GetFileAttributesA("C:\\Windows\\Fonts\\tahoma.ttf") != INVALID_FILE_ATTRIBUTES) {
        dialog = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\tahoma.ttf", size);
        if (dialog != nullptr) {
            for (const char* path : cjk) {
                if (addFontIfPresent(io, path, size, true)) {
                    break;
                }
            }
        }
    }
    if (GetFileAttributesA("C:\\Windows\\Fonts\\tahomabd.ttf") != INVALID_FILE_ATTRIBUTES) {
        dialogFett = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\tahomabd.ttf", size);
    }
    bhed::gui::setKartenDialogSchrift(dialog, dialogFett);
    // Karten-Editor: die OpenGL-Schrift (Misc > Theming > OpenGL Font..., g_OpenGLFont) -
    // glfont_create mit der Datei der Familie; ohne Datei (Myriad Pro gehoert nicht
    // zu Windows) bleibt es die Kartenschrift.
    ImFont* gl = nullptr;
    const std::string glDatei = bhed::gui::kartenGlSchriftDatei();
    if (!glDatei.empty() && GetFileAttributesA(glDatei.c_str()) != INVALID_FILE_ATTRIBUTES) {
        gl = io.Fonts->AddFontFromFileTTF(glDatei.c_str(), size);
    }
    bhed::gui::setKartenGlSchrift(gl, glDatei);
}

}  // namespace

namespace bhed::gui {
void schriftenNeuBauen() { g_fontsDirty = true; }
}  // namespace bhed::gui

namespace {

// --- dock1: ImGuis Win32-Anbindung, passend zur Grafikschnittstelle ------------
//
// Unter OpenGL braucht jedes eigene Fenster einen eigenen Geraetekontext
// (CS_OWNDC, ImGui_ImplWin32_InitForOpenGL) und die Kontextumschaltung aus
// render::plattformHakenSetzen. Im Selbsttest erscheinen eigene Fenster wie das
// Hauptfenster: nicht aktiviert, ganz hinten, ohne Knopf in der Taskleiste -
// der Test speist Maus und Tasten selbst ein und darf dem Anwender nicht den
// Fokus nehmen.
void (*g_zeigenOriginal)(ImGuiViewport*) = nullptr;

void zeigenImSelbsttest(ImGuiViewport* v) {
    v->Flags |= ImGuiViewportFlags_NoFocusOnAppearing;
    g_zeigenOriginal(v);
    const HWND h = static_cast<HWND>(v->PlatformHandle);
    // Abschluss rc607: ein neues eigenes Fenster (Menue, Dialog, Panel) kommt ueber die anderen eigenen
    // Fenster - wie beim Anwender, dem ein neues Fenster oben erscheint. Ganz hinten lag ein Menue unter einem
    // schwebenden Feld des Karten-Editors in eigenem Fenster, und der Klick auf "Preferences..." traf das Feld.
    // Vor fremde Fenster kommt es nicht: direkt unter das Fenster ueber dem obersten eigenen Fenster. Eigene
    // TopMost-Fenster (Tooltips) zaehlen dabei nicht - sie stehen ueber allem, und ein neues Fenster kaeme
    // sonst ganz nach oben (gemessen mit SP\zl6\vordergrund.py); ein Tooltip selbst kommt wie bisher ganz
    // nach hinten (HWND_BOTTOM nimmt ihm TopMost).
    HWND danach = HWND_BOTTOM;
    const auto topMost = [](HWND z) { return (GetWindowLongW(z, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0; };
    if (!topMost(h)) {
        const DWORD ich = GetCurrentProcessId();
        for (HWND z = GetTopWindow(nullptr); z != nullptr; z = GetWindow(z, GW_HWNDNEXT)) {
            DWORD pid = 0;
            GetWindowThreadProcessId(z, &pid);
            if (z == h || pid != ich || IsWindowVisible(z) == FALSE || topMost(z)) { continue; }
            const HWND davor = GetWindow(z, GW_HWNDPREV);
            if (davor != nullptr && !topMost(davor)) { danach = davor; }
            break;
        }
    }
    if (danach == h) { return; }
    SetWindowPos(h, danach, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void fokusImSelbsttest(ImGuiViewport*) {}

// dock3: Dateien auch auf eigene Fenster ziehen. ImGuis Fensterklasse der
// eigenen Fenster kennt WM_DROPFILES nicht: jedes neue eigene Fenster nimmt
// Dateien an und bekommt eine Fensterprozedur davor, die sie wie das
// Hauptfenster weitergibt (alles andere geht an ImGuis Prozedur).
void (*g_anlegenOriginal)(ImGuiViewport*) = nullptr;
WNDPROC g_eigenesFensterProc = nullptr;

LRESULT WINAPI eigenesFensterProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_DROPFILES) {
        dateienAusDrop(hwnd, reinterpret_cast<HDROP>(wParam));
        return 0;
    }
    return CallWindowProcW(g_eigenesFensterProc, hwnd, msg, wParam, lParam);
}

void eigenesFensterAnlegen(ImGuiViewport* v) {
    g_anlegenOriginal(v);
    HWND h = static_cast<HWND>(v->PlatformHandle);
    if (h == nullptr) { return; }
    DragAcceptFiles(h, TRUE);
    const auto alt = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(h, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(eigenesFensterProc)));
    if (g_eigenesFensterProc == nullptr) { g_eigenesFensterProc = alt; }
}

void imguiWin32Starten(HWND hwnd) {
    if (bhed::render::current() == bhed::render::Backend::OpenGL3) {
        ImGui_ImplWin32_InitForOpenGL(hwnd);
    } else {
        ImGui_ImplWin32_Init(hwnd);
    }
    bhed::render::plattformHakenSetzen();
    ImGuiPlatformIO& pio = ImGui::GetPlatformIO();
    g_anlegenOriginal = pio.Platform_CreateWindow;
    pio.Platform_CreateWindow = eigenesFensterAnlegen;
    if (std::getenv("BHED_EDITORTEST") != nullptr) {
        g_zeigenOriginal = pio.Platform_ShowWindow;
        pio.Platform_ShowWindow = zeigenImSelbsttest;
        pio.Platform_SetWindowFocus = fokusImSelbsttest;
        ImGui::GetIO().ConfigViewportsNoTaskBarIcon = true;
    }
}

// rc612: Startmarke fuer Direct3D 12. Vor dem Start mit Direct3D 12 angelegt, nach kStartmarkeBilder gezeigten Bildern
// geloescht (auch nach einem gescheiterten Start und beim geordneten Ende). Steht sie beim naechsten Start noch da, ist der
// letzte Start mit Direct3D 12 abgestuerzt oder haengen geblieben (ein Treiber, der Direct3D 12 nicht traegt) - dann startet
// das Programm mit Direct3D 11, ohne dass der Nutzer erst ein Menue erreichen muss.
// Codepruefung seit rc611, R5: geloescht wird sie nach kStartmarkeBilder Bildern ODER kStartmarkeSekunden nach dem ersten
// gezeigten Bild (im Leerlauf zeichnet das Programm nur vier Bilder je Sekunde - 60 Bilder dauerten bis 15 Sekunden), beim
// Abmelden oder Herunterfahren von Windows (WM_ENDSESSION) und bei jedem geordneten Prozessende (atexit). Stehen bleibt sie nur,
// wenn der Prozess vorher abstuerzt, haengt oder hart beendet wird.
constexpr int kStartmarkeBilder = 60;
constexpr int kStartmarkeSekunden = 2;
std::filesystem::path startmarkePfad() {
    const std::string einst = bhed::platform::settingsDirectory();
    if (einst.empty()) { return {}; }
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(einst.data()), einst.size())) / "d3d12_start.marke";
}
bool g_startmarke = false;   // diese Sitzung hat die Marke angelegt und noch nicht geloescht
void startmarkeLoeschen() {
    if (!g_startmarke) { return; }
    g_startmarke = false;
    std::error_code ec;
    std::filesystem::remove(startmarkePfad(), ec);
}
}  // namespace
void startmarkeBeiAbmeldenLoeschen() { startmarkeLoeschen(); }   // fuer die Fensterprozedur weiter oben
namespace {

bool runSession(bhed::render::Backend preferred, HWND hwnd, bhed::gui::App* app) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    // --- dock1: Panels andocken und als eigene Fenster herausnehmen ------------
    //
    // DockingEnable: Fenster lassen sich zu Reitern und Teilungen
    // zusammensetzen. ViewportsEnable: ein Fenster, das aus dem Hauptfenster
    // gezogen wird, wird ein eigenes Windows-Fenster (zweiter Bildschirm) -
    // ImGui rechnet dann in Bildschirmpunkten statt in Punkten des
    // Hauptfensters (ImGui::GetMainViewport()->Pos ist die Ecke des
    // Hauptfensters). Die Schrift folgt dem Massstab des Bildschirms, auf dem
    // ein Fenster steht (ConfigDpiScaleFonts; fuer das Hauptfenster derselbe
    // Wert wie dpiScale), und die Groesse eines Fensters beim Wechsel auf
    // einen Bildschirm mit anderem Massstab (ConfigDpiScaleViewports).
    // Die Fensterlagen haelt fenster_dock.cpp in den Einstellungen; ImGui
    // meldet Aenderungen nach einer Sekunde (IniSavingRate, ohne Datei:
    // io.WantSaveIniSettings).
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_ViewportsEnable;
    io.ConfigDpiScaleFonts = true;
    io.ConfigDpiScaleViewports = true;
    io.ConfigDockingTransparentPayload = true;
    io.IniSavingRate = 1.0F;
    // Stufe 7 Punkt 6d: ImGuis Warnung "Programmer error: N visible items with
    // conflicting ID!" ist fuer Entwickler (imgui.cpp: "Set
    // io.ConfigDebugHighlightIdConflicts=false to disable this warning in
    // non-programmers builds") - im Release aus, fuer Programm und Map-Editor
    // gleich. Der Selbsttest und Debug-Bauten behalten sie; der Selbsttest
    // prueft ausserdem jedes Bild auf doppelte Kennungen (elemente::idKonflikte).
#ifdef NDEBUG
    io.ConfigDebugHighlightIdConflicts = std::getenv("BHED_EDITORTEST") != nullptr;
#else
    io.ConfigDebugHighlightIdConflicts = true;
#endif

    // --- Die Klammer umschliesst den START, nicht die Sitzung ------------
    //
    // `Step` misst bis zu seinem Lebensende. Er stand hier im Rumpf von
    // `runSession` und lebte damit bis zum Beenden des Programms - die
    // Nachrichtenschleife inbegriffen. Im Protokoll stand deshalb
    //
    //     < Grafikschnittstelle starten: Direct3D 11 (91002.6 ms)
    //
    // und das waren 91 Sekunden Benutzung, nicht 91 Sekunden Start.
    //
    // Dieselbe Fehlerart wie eine Zahl, die etwas anderes misst als ihr
    // Name sagt - nur hier im Protokoll statt in der Seitenleiste. Wer die
    // Ladezeit sucht, findet sonst eine Zahl, die mit ihr nichts zu tun hat.
    {
        bhed::diag::Step step(std::string("Grafikschnittstelle starten: ") +
                              bhed::render::backendName(preferred));
        if (!bhed::render::init(preferred,
                                reinterpret_cast<HWNDHandle>(hwnd))) {
            step.fail("nicht verfuegbar");
            ImGui::DestroyContext();
            return false;
        }
        imguiWin32Starten(hwnd);
        g_fontsDirty = true;
        // Die Symboltextur gehoert der Grafikschnittstelle. Beim Wechsel von
        // Direct3D auf OpenGL ist die alte weg.
        bhed::gui::resetIconTexture();
    }
    // Was hier drunter im Protokoll steht - das Laden der Mission - gehoert
    // ohnehin nicht zum Starten der Schnittstelle. Es stand nur eingerueckt
    // darunter, weil die Klammer offen war.
    bhed::diag::info("Nachrichtenschleife laeuft");

    // --- Nur zeichnen, wenn sich etwas tut (rc596) ---------------------------
    //
    // Bis rc595 lief die Schleife ununterbrochen mit 60 Bildern je Sekunde,
    // auch wenn niemand etwas tat - die ganze Oberflaeche wurde neu gebaut
    // und gezeigt. Das kostet Akku und Waerme, und auf Laptops teilen sich
    // Prozessor und Grafik das Strombudget: was im Leerlauf verheizt wird,
    // fehlt beim Arbeiten (Intel, GDC 2015 "Power efficient programming").
    //
    // Nach einer Sekunde ohne Eingabe, und nur wenn darfRuhen() es erlaubt
    // (nichts spielt ab, kein Ton, kein Textfeld, keine Taste gedrueckt,
    // kein Selbsttest), wartet die Schleife auf die naechste Nachricht -
    // hoechstens 250 ms, damit Zeitanzeigen und Hintergrundergebnisse
    // trotzdem erscheinen. Jede Eingabe weckt sofort.
    // Eine echte Sekunde, nicht 60 Bilder: bei langsamen Bildern (ASan, ein
    // schwacher Rechner) waeren 60 Bilder mehrere Sekunden.
    constexpr auto kStille = std::chrono::seconds(1);
    auto letzteUnruhe = std::chrono::steady_clock::now();
    const bool imSelbsttestLauf = std::getenv("BHED_EDITORTEST") != nullptr;
    bool neuaufbauOffen = false;   // Geraet verloren, noch kein neues (rc596)
    int neuaufbauFehler = 0;
    while (!g_quit) {
        if (std::chrono::steady_clock::now() - letzteUnruhe > kStille) {
            MsgWaitForMultipleObjectsEx(0, nullptr, 250, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        }
        // Im Selbsttest das Fenster nie minimiert lassen (rc596): ein
        // "Desktop anzeigen" (Win+D) waehrend eines Laufs liess sonst alle
        // folgenden Klicks ins Leere gehen. Wiederhergestellt wird OHNE es zu
        // aktivieren - der Fokus bleibt, wo der Nutzer arbeitet.
        if (imSelbsttestLauf && IsIconic(hwnd) != FALSE) {
            ShowWindow(hwnd, SW_SHOWNOACTIVATE);
            bhed::diag::detail("Selbsttest: Fenster war minimiert - wiederhergestellt (nicht aktiviert)");
        }
        MSG msg;
        bool nachricht = false;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE) != 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            nachricht = true;
            if (msg.message == WM_QUIT) {
                g_quit = true;
            }
        }
        if (g_quit) {
            break;
        }
        // --- Verlorenes Geraet: neu aufbauen (rc596) ----------------------
        //
        // Abgebaut wird am Ende des Bildes, in dem Present den Verlust
        // meldete (unten). Hier ein neues Geraet - wieder auf der
        // gewuenschten Karte - und die ImGui-Teile dazu; Programmzustand und
        // Skript bleiben, die Karte wird beim naechsten Zeichnen neu
        // hochgeladen. Die Schriften NICHT neu bauen: ImGui legt Texturen,
        // die das Backend freigegeben hat, selbst neu an. Solange es nicht
        // geht, wird kein Bild gezeichnet; nach drei Fehlversuchen geordnet
        // beenden statt mit einem toten Geraet weiterzulaufen.
        if (neuaufbauOffen) {
            bool neu = bhed::render::init(preferred, reinterpret_cast<HWNDHandle>(hwnd));
            if (!neu && preferred == bhed::render::Backend::Direct3D12) {
                // rc612: Direct3D 11 ist der Rueckfall auch hier - kommt nach dem Verlust kein D3D12-Geraet, traegt Direct3D 11
                // (die Einstellung bleibt; der naechste Start versucht wieder Direct3D 12).
                bhed::diag::error("Grafik: nach dem Geraeteverlust kein Direct3D-12-Geraet - weiter mit Direct3D 11");
                neu = bhed::render::init(bhed::render::Backend::Direct3D11, reinterpret_cast<HWNDHandle>(hwnd));
                if (neu) { preferred = bhed::render::Backend::Direct3D11; }
            }
            if (neu) {
                imguiWin32Starten(hwnd);
                neuaufbauOffen = false;
                neuaufbauFehler = 0;
                bhed::gui::resetIconTexture();
                bhed::gui::grafikNeuAufgebaut();
                bhed::diag::info("Grafik neu aufgebaut");
            } else if (++neuaufbauFehler >= 3) {
                bhed::diag::error("Grafik: nach dem Geraeteverlust kein neues Geraet - Ende");
                bhed::gui::wache::modalBeginn();
                MessageBoxW(hwnd, L"Die Grafikkarte ist nicht mehr erreichbar. JK Studio wird beendet; "
                                  L"das Skript wurde nicht veraendert.",
                            L"JK Studio", MB_ICONERROR);
                bhed::gui::wache::modalEnde();
                break;
            } else {
                Sleep(500);
                continue;
            }
        }
        // Die wartbare Swapchain: erst zeichnen, wenn ein Puffer frei ist
        // (siehe render::warteAufBild).
        bhed::render::warteAufBild();
        bhed::gui::wache::lebenszeichen();
        if (g_fontsDirty) {
            bhed::diag::Step fontStep("Schriften bauen");
            buildFonts();
            g_fontsDirty = false;
        }
        // Der Bildschirmmassstab kann sich beim Verschieben auf einen anderen
        // Bildschirm aendern. Die Schrift wird deswegen NICHT neu gebaut -
        // ImGui rastert sie in der neuen Groesse selbst.
        bhed::gui::setDpiScale(app, static_cast<float>(windowDpi(hwnd)) / 96.0F);

        bhed::render::newFrame();
        // Nur im Selbsttest wirksam: der simulierte Zeiger statt des echten (Stufe 7 Punkt 6c).
        bhed::gui::selbsttestVorBackend();
        ImGui_ImplWin32_NewFrame();
        // Nur im Selbsttest wirksam: die simulierte Maus nach der echten.
        bhed::gui::selbsttestVorBild();
        // dock1: eine geladene Anordnung zwischen zwei Bildern uebernehmen.
        bhed::gui::dock::vorBild();
        ImGui::NewFrame();
        bhed::gui::draw();
        // Hat der Beenden-Knopf gedrueckt? Er kennt kein Fenster, deshalb
        // fragt die Fensterschicht nach.
        if (bhed::gui::wantsQuit()) {
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
        }

        // Den Titel nachfuehren - aber nur, wenn er sich geaendert hat.
        //
        // SetWindowTextW bei jedem Bild waere Verschwendung: es schickt
        // eine Nachricht und laesst die Taskleiste neu zeichnen.
        {
            static std::string letzterTitel;
            const std::string jetzt = bhed::gui::windowTitle();
            if (jetzt != letzterTitel) {
                letzterTitel = jetzt;
                // Nach UTF-16 wandeln - der Titel kann Umlaute aus einem
                // Dateinamen enthalten. toWide steht in platform_win32.cpp
                // und ist von hier nicht erreichbar; hier reicht der eine
                // Aufruf.
                const int n = MultiByteToWideChar(
                    CP_UTF8, 0, jetzt.c_str(),
                    static_cast<int>(jetzt.size()), nullptr, 0);
                std::wstring w(static_cast<std::size_t>(n), L'\0');
                MultiByteToWideChar(CP_UTF8, 0, jetzt.c_str(),
                                    static_cast<int>(jetzt.size()), w.data(), n);
                SetWindowTextW(hwnd, w.c_str());
            }
        }
        ImGui::Render();

        const bhed::theme::Theme* t = bhed::gui::currentTheme(app);
        const bhed::theme::Color bg = (t != nullptr) ? t->window
                                                     : bhed::theme::Color{0.2F, 0.2F, 0.2F, 1.0F};
        bhed::render::present(bg.r, bg.g, bg.b);
        BHED_BILD();
        if (g_startmarke) {
            static const auto erstesBild = std::chrono::steady_clock::now();   // das erste gezeigte Bild
            if (ImGui::GetFrameCount() >= kStartmarkeBilder || std::chrono::steady_clock::now() - erstesBild >= std::chrono::seconds(kStartmarkeSekunden)) {
                startmarkeLoeschen();
            }
        }
        // Stufe 7 (tools/karte/tempo.py): Programmstart bis zum ersten
        // gezeigten Bild - ab der Entstehung des Prozesses (GetProcessTimes),
        // also mit dem Laden der .exe und allem vor wWinMain.
        static bool erstesBild = true;
        if (erstesBild) {
            erstesBild = false;
            FILETIME entstanden{};
            FILETIME beendet{};
            FILETIME kern{};
            FILETIME nutzer{};
            if (GetProcessTimes(GetCurrentProcess(), &entstanden, &beendet, &kern, &nutzer) != 0) {
                FILETIME jetzt{};
                GetSystemTimePreciseAsFileTime(&jetzt);
                const auto zahl = [](const FILETIME& f) {
                    return (static_cast<unsigned long long>(f.dwHighDateTime) << 32U) | f.dwLowDateTime;
                };
                char z[96];
                std::snprintf(z, sizeof(z), "Tempo: Programmstart bis erstes Bild = %.2f ms",
                              static_cast<double>(zahl(jetzt) - zahl(entstanden)) / 10000.0);
                bhed::diag::detail(z);
            }
        }
        if (nachricht) { bhed::gui::ruheNachricht(); }
        if (nachricht || !bhed::gui::darfRuhen()) {
            letzteUnruhe = std::chrono::steady_clock::now();
        }

        // --- Verlorenes Geraet: neu aufbauen (rc596) ----------------------
        //
        // Alles, was am alten Geraet hing, freigeben (GPU-Weg, Swapchain,
        // ImGui-Teil fuer Direct3D) und ein neues anlegen - wieder auf der
        // gewuenschten Karte. Programmzustand und Skript bleiben, wie sie
        // sind; die Karte wird neu hochgeladen, sobald sie gezeichnet wird.
        // Geht es dreimal hintereinander nicht, geordnet beenden statt mit
        // einem toten Geraet weiterzulaufen.
        if (bhed::render::geraetVerloren() && !neuaufbauOffen) {
            bhed::diag::info("Grafik nach Geraeteverlust abbauen");
            // Beide ImGui-Teile: der DX11-Teil raeumt beim Abbau auch die
            // Plattformfenster ab (DestroyPlatformWindows), darunter die
            // Daten des Hauptfensters, die dem Win32-Teil gehoeren - ohne
            // dessen Neustart stuerzte das naechste NewFrame in
            // ImGui_ImplWin32_GetWindowDpiScale ab (Kartentest).
            bhed::render::vorPlattformAbbau();   // D3D12 Stufe 1: imgui_impl_dx12 vor dem Win32-Teil
            ImGui_ImplWin32_Shutdown();
            bhed::gpu::shutdown();
            // Auch der Karten-Editor: er gaebe seine Objekte sonst erst beim naechsten Bild frei - an das NEUE Geraet
            // (Codepruefung seit rc611, R1).
            bhed::gui::kartegpu::freigeben();
            bhed::render::shutdown();
            neuaufbauOffen = true;
        }
    }

    // Der Bericht VOR dem Aufraeumen: danach gibt es kein Geraet mehr, und
    // Adaptername, Merkmalsstufe und die Warteschlange der Debugschicht
    // haengen daran. Ohne Zutun - es gibt keinen Knopf dafuer.
    bhed::gui::schreibeBericht();

    if (neuaufbauOffen) {
        // Nach einem Geraeteverlust ohne neues Geraet ist schon alles
        // abgebaut.
        ImGui::DestroyContext();
        return true;
    }
    bhed::render::vorPlattformAbbau();   // D3D12 Stufe 1: imgui_impl_dx12 vor dem Win32-Teil
    ImGui_ImplWin32_Shutdown();
    // VOR render::shutdown(): die Puffer und Texturen des GPU-Wegs gehoeren
    // dem Geraet. Wer sie danach freigibt, gibt sie an ein Geraet zurueck,
    // das es nicht mehr gibt.
    bhed::gpu::shutdown();
    bhed::gui::kartegpu::freigeben();
    bhed::render::shutdown();
    ImGui::DestroyContext();
    return true;
}

// Wer einen Absturz aufschreibt.
//
// Ein Absturz ohne Spur ist nicht zu untersuchen; man kann nur raten. Der
// Filter schreibt Fehlercode, Adresse und den gerade laufenden Schritt und
// laesst den Absturz dann WEITERLAUFEN. Er repariert nichts und soll es auch
// nicht: ein Programm, das nach einem Speicherfehler weitermacht, richtet
// mehr Schaden an, als es verhindert.
//
// SetUnhandledExceptionFilter gibt es seit Windows XP.
LONG WINAPI logCrash(EXCEPTION_POINTERS* info) {
    if (info != nullptr && info->ExceptionRecord != nullptr) {
        char text[256];
        std::snprintf(text, sizeof(text), "ABSTURZ code 0x%08lX bei 0x%p",
                      static_cast<unsigned long>(info->ExceptionRecord->ExceptionCode),
                      info->ExceptionRecord->ExceptionAddress);
        bhed::diag::error(text);

        // Der Bericht auch beim ABSTURZ - dort braucht man ihn am meisten,
        // und dort kann niemand mehr etwas anklicken. Er kommt vor den
        // Einzelheiten, damit er im Protokoll oben steht, falls der Rest
        // nicht mehr geschrieben wird.
        bhed::gui::schreibeBericht();

        // Bei einem Speicherfehler steht in den Angaben, ob gelesen oder
        // geschrieben wurde und an welcher Adresse. Genau das braucht man.
        if (info->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
            info->ExceptionRecord->NumberParameters >= 2) {
            const ULONG_PTR kind = info->ExceptionRecord->ExceptionInformation[0];
            std::snprintf(text, sizeof(text), "  %s an Adresse 0x%p",
                          kind == 0 ? "lesend" : (kind == 1 ? "schreibend" : "ausfuehrend"),
                          reinterpret_cast<void*>(
                              info->ExceptionRecord->ExceptionInformation[1]));
            bhed::diag::error(text);
        }
        // Wo war der GPU-Weg? Siehe bhed::gpu::setzeSchritt.
        const char* gs = bhed::gpu::letzterSchritt();
        if (gs != nullptr && gs[0] != '\0') {
            std::snprintf(text, sizeof(text), "  GPU-Weg zuletzt: %s", gs);
            bhed::diag::error(text);
        }
        const std::string step = bhed::diag::currentStep();
        if (!step.empty()) {
            bhed::diag::error("  waehrend: " + step);
        }
        // Zuletzt das Abbild (rc596) - die Zeilen oben stehen dann schon im
        // Protokoll, auch wenn das Schreiben des Abbilds scheitert.
        bhed::gui::wache::absturz(info);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

std::string windowsVersion() {
    // GetVersionEx luegt seit Windows 8.1 ohne Manifest. Die Fassung steht
    // aber in der Dateiversion von kernel32.dll, und die luegt nicht.
    char text[64] = "unbekannt";
    const DWORD size = GetFileVersionInfoSizeA("kernel32.dll", nullptr);
    if (size != 0) {
        std::vector<unsigned char> buffer(size);
        if (GetFileVersionInfoA("kernel32.dll", 0, size, buffer.data()) != 0) {
            VS_FIXEDFILEINFO* fixed = nullptr;
            UINT len = 0;
            if (VerQueryValueA(buffer.data(), "\\", reinterpret_cast<void**>(&fixed), &len) != 0 &&
                fixed != nullptr) {
                std::snprintf(text, sizeof(text), "%u.%u.%u",
                              HIWORD(fixed->dwProductVersionMS),
                              LOWORD(fixed->dwProductVersionMS),
                              HIWORD(fixed->dwProductVersionLS));
            }
        }
    }
    return text;
}

// --- Stufe 8c: Uebergang behaved.exe -> jkstudio.exe ----------------------
//
// Seit der Umbenennung in JK Studio heisst die Programmdatei jkstudio.exe. Jedes
// Paket enthaelt behaved.exe als dieselbe Datei: die Updater bis rc605 setzen
// den Eintrag "behaved.exe" an die Stelle der laufenden .exe und starten ihn
// neu (src/update.cpp, einspielenAls). Startet diese Datei unter dem Namen
// behaved.exe und liegt jkstudio.exe daneben, reicht sie an jkstudio.exe weiter
// (dieselben Argumente, auch --nach-update=<pid>) und geht: es laeuft das
// Programm mit dem neuen Namen, Verknuepfungen auf behaved.exe bleiben gueltig.
// Eine eigenstaendige .exe mit eigenem Namen (ohne jkstudio.exe daneben) laeuft
// einfach weiter. Mit --pruefe-daten wartet sie auf jkstudio.exe und gibt deren
// Rueckgabe weiter (CI, Pruefung des Uebergangs). -1: nicht weitergereicht.
int uebergangsStart() {
    wchar_t eigen[MAX_PATH * 2] = {};
    const DWORD n = GetModuleFileNameW(nullptr, eigen, static_cast<DWORD>(std::size(eigen)));
    if (n == 0 || n >= std::size(eigen)) { return -1; }
    const std::filesystem::path exe(eigen);
    std::wstring name = exe.filename().wstring();
    std::transform(name.begin(), name.end(), name.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    if (name != L"behaved.exe") { return -1; }
    const std::filesystem::path neu = exe.parent_path() / L"jkstudio.exe";
    std::error_code ec;
    if (!std::filesystem::is_regular_file(neu, ec)) { return -1; }
    // Die Argumente unveraendert: alles hinter dem Programmnamen der Befehlszeile.
    const wchar_t* zeile = GetCommandLineW();
    const wchar_t* rest = zeile;
    if (*rest == L'"') {
        ++rest;
        while (*rest != 0 && *rest != L'"') { ++rest; }
        if (*rest == L'"') { ++rest; }
    } else {
        while (*rest != 0 && *rest != L' ' && *rest != L'\t') { ++rest; }
    }
    std::wstring neueZeile = L"\"" + neu.wstring() + L"\"" + rest;
    const bool warten = std::wcsstr(rest, L"--pruefe-daten") != nullptr;
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(neu.c_str(), neueZeile.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi)) {
        return -1;   // dann eben selbst laufen
    }
    DWORD code = 0;
    if (warten) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return static_cast<int>(code);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    // Stufe 8c: behaved.exe neben jkstudio.exe reicht weiter (siehe uebergangsStart)
    if (const int code = uebergangsStart(); code >= 0) {
        return code;
    }
    // rc601 release: --pruefe-daten vor allem anderen - kein Fenster, keine
    // Einzelinstanz-Weitergabe (sonst ginge das Argument als "Datei" an ein
    // laufendes behaved), kein Protokoll.
    if (const int code = pruefeDatenAufruf(); code >= 0) {
        return code;
    }

    // Skalierung anmelden, bevor irgendein Fenster entsteht. Danach ist es
    // zu spaet und alles erscheint verwaschen.
    announceDpiAwareness();

    // rc608: --version und unbekannte Schalter bekommen eine Antwort, das Programm geht nicht auf.
    if (const int antwort = befehlBeantworten(); antwort >= 0) {
        return antwort;
    }

    // Selbsttest "pruefung": der Neustart nach einem Update kommt an. Nur
    // eine Marke schreiben und gleich wieder gehen - ein zweiter Testlauf im
    // selben Ordner wuerde das Protokoll des ersten ueberschreiben.
    if (std::getenv("BHED_EDITORTEST") != nullptr) {
        const bool neustart = befehl().art == bhed::Befehl::Art::NachUpdate;
        if (neustart) {
            (void)bhed::gui::updater::warteAufVorgaenger(befehl().wert);
            const std::filesystem::path marke =
                ::bhed::utf8Pfad(bhed::platform::executableDirectory()) / "neustart_angekommen.txt";
            if (FILE* f = _wfopen(marke.c_str(), L"wb")) {
                std::fputs("ja\n", f);
                std::fclose(f);
            }
            return 0;
        }
    }

    // --- Laeuft behaved hier schon? Dann dorthin weiterreichen -------------
    //
    // VOR dem Protokoll (siehe einzelAktiv). Nach einem Update erst auf die
    // alte Instanz warten: sie haelt die Kennung, bis sie zu ist.
    const std::wstring einzelKennung = einzelAktiv() ? einzelName() : std::wstring();
    if (!einzelKennung.empty()) {
        std::string datei;
        if (befehl().art == bhed::Befehl::Art::Datei) {
            // Absolut machen: die laufende Instanz hat ein anderes Arbeitsverzeichnis.
            const std::wstring pfad = breitAusUtf8(befehl().wert);
            wchar_t voll[4096] = {};
            const DWORD n = GetFullPathNameW(pfad.c_str(), 4096, voll, nullptr);
            datei = (n > 0 && n < 4096) ? toUtf8(voll) : befehl().wert;
        } else if (befehl().art == bhed::Befehl::Art::NachUpdate) {
            (void)bhed::gui::updater::warteAufVorgaenger(befehl().wert);
        }
        g_einzelMutex = CreateMutexW(nullptr, FALSE, (L"Local\\" + einzelKennung).c_str());
        if (g_einzelMutex != nullptr && GetLastError() == ERROR_ALREADY_EXISTS &&
            anLaufendeWeitergeben(einzelKennung, datei)) {
            CloseHandle(g_einzelMutex);
            return 0;
        }
    }

    // COM anmelden, bevor irgendein Dateidialog aufgeht.
    //
    // Der Common Item Dialog ist ein COM-Objekt: ohne CoInitializeEx gibt
    // CoCreateInstance CO_E_NOTINITIALIZED zurueck, und der Dialog geht
    // stillschweigend gar nicht auf.
    //
    // APARTMENTTHREADED, weil es ein Bedienfaden ist - so steht es in der
    // Anleitung zum Common Item Dialog. DISABLE_OLE1DDE ist die uebliche
    // Beigabe; sie schaltet einen Rueckfall aus, den niemand mehr braucht.
    const HRESULT comInit = CoInitializeEx(
        nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    // Als Allererstes das Protokoll. Vor allem, was abstuerzen koennte.
    //
    // Es liegt NEBEN DER .EXE, nicht in %APPDATA%: wer es hinschicken soll,
    // findet es dort, ohne einen versteckten Ordner suchen zu muessen.
    //
    // Wenn das nicht geht - in "Programme" darf ein Programm nicht schreiben -
    // bleibt %APPDATA% als Rueckfall. Beides stumm scheitern zu lassen waere
    // schlecht: dann gaebe es bei einem Absturz gar nichts.
    std::string logDir = bhed::platform::executableDirectory();
    // Eine ZWEITE Instanz aus dem Testmodus "einzel" (BHED_EINZEL ohne
    // BHED_EDITORTEST) schreibt ihr Protokoll daneben - sonst rotierte sie das
    // des laufenden Tests weg.
    // OFFEN613: imOrdner - in der Wurzel eines Laufwerks ist der Programmordner "X:\" (das Protokoll nennt seinen Pfad)
    if (std::getenv("BHED_EINZEL") != nullptr && std::getenv("BHED_EDITORTEST") == nullptr) {
        logDir = ::bhed::imOrdner(logDir, "zweite");
        CreateDirectoryW(::bhed::utf8Pfad(logDir).wstring().c_str(), nullptr);
    }
    bool logging = !logDir.empty() &&
                   bhed::diag::open(::bhed::imOrdner(logDir, "jkstudio.log"));
    if (!logging) {
        logDir = bhed::platform::settingsDirectory();
        logging = !logDir.empty() &&
                  bhed::diag::open(::bhed::imOrdner(logDir, "jkstudio.log"));
    }
    // Das Detailprotokoll daneben, im selben Ordner.
    //
    // Es beantwortet die andere Frage: nicht "wo ist es steckengeblieben",
    // sondern "warum wurde diese eine Datei nicht gefunden". Dafuer
    // vermerkt es JEDEN Versuch - bei einer Karte mit hundert Texturen
    // mehrere hundert Zeilen. Deshalb eine eigene Datei; zwischen die
    // fuenfzig Zeilen des Ablaufprotokolls gemischt waere beides
    // unbrauchbar.
    if (logging) {
        (void)bhed::diag::openDetail(::bhed::imOrdner(logDir, "jkstudio-detail.log"));
    }
    SetUnhandledExceptionFilter(logCrash);
    if (logging) {
        bhed::gui::wache::starten(logDir);
    }

    {
        bhed::diag::Step step("Start");
        bhed::diag::writeHeader({
            {"behaved", std::string("1.0.0-") + bhed::kFassung},
            {"gebaut", std::string(__DATE__) + " " + __TIME__},
            {"Windows", windowsVersion()},
            {"DPI", std::to_string(windowDpi(nullptr))},
            {"Protokoll", logging ? ::bhed::imOrdner(logDir, "jkstudio.log") : std::string("nicht schreibbar")},
            // Damit man weiss, dass es die zweite Datei gibt.
            {"Detail", bhed::diag::detailOn()
                            ? ::bhed::imOrdner(logDir, "jkstudio-detail.log")
                            : std::string("aus")},
            {"Gebiet", systemLocale()},
        });
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    // Das Symbol MUSS an der Fensterklasse haengen, nicht nur in der .exe.
    //
    // Die erste ICON-Anweisung in behaved.rc bestimmt, was der Explorer an
    // der Datei zeigt - deshalb sah es dort richtig aus. Die TASKLEISTE und
    // die Titelzeile nehmen ihr Symbol aber vom FENSTER, und das hatte
    // keins: ohne hIcon/hIconSm setzt Windows sein Vorgabesymbol ein.
    //
    // Die Ressourcennummer ist 1, wie in behaved.rc. Zwei Groessen, weil
    // Windows sie an verschiedenen Stellen verlangt: hIconSm fuer die
    // Titelzeile, hIcon fuer Alt+Tab und die Taskleiste. LoadImage mit der
    // passenden Groesse liefert die richtige Stufe aus der .ico, statt eine
    // grosse herunterzurechnen.
    wc.hIcon = static_cast<HICON>(
        LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON,
                   GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON),
                   LR_DEFAULTCOLOR));
    wc.hIconSm = static_cast<HICON>(
        LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON,
                   GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
                   LR_DEFAULTCOLOR));
    wc.lpszClassName = L"behaved";
    RegisterClassExW(&wc);

    int w = 0;
    int h = 0;
    bhed::gui::defaultWindowSize(&w, &h);
    const float dpiScale = static_cast<float>(windowDpi(nullptr)) / 96.0F;
    w = static_cast<int>(static_cast<float>(w) * dpiScale) + 40;
    h = static_cast<int>(static_cast<float>(h) * dpiScale) + 60;

    bhed::diag::info("Fenster erstellen");
    const HWND hwnd = CreateWindowW(wc.lpszClassName, L"JK Studio", WS_OVERLAPPEDWINDOW,
                                    CW_USEDEFAULT, CW_USEDEFAULT, w, h, nullptr, nullptr,
                                    instance, nullptr);
    if (hwnd == nullptr) {
        MessageBoxW(nullptr, L"Fenster konnte nicht erstellt werden.", L"JK Studio",
                    MB_ICONERROR);
        return 1;
    }
    // Die Kennung ans Fenster: so findet ein zweiter Start GENAU dieses (und
    // nicht ein behaved aus einem anderen Ordner oder einen Testlauf).
    if (!einzelKennung.empty()) {
        g_einzelAtom = GlobalAddAtomW(einzelKennung.c_str());
        SetPropW(hwnd, kEinzelEigenschaft,
                 reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(g_einzelAtom)));
        bhed::diag::detail("Einzelinstanz: angemeldet");
    }

    bhed::diag::Step appStep("Programmzustand aufbauen");
    bhed::gui::App* app = bhed::gui::createApp();
    bhed::gui::setApp(app);
    // Gebietsvorgabe zuerst; die Einstellungen ueberschreiben sie gleich.
    bhed::i18n::setLanguage(bhed::i18n::fromSystemLocale(systemLocale()));
    // Einstellungen zuerst: dort kann eine eigene .bhc stehen, und die soll
    // beim Laden des Modells schon bekannt sein.
    bhed::gui::loadSettings(app);
#ifdef BHED_WITH_D3D11
    // Die Wahl der Grafikschnittstelle schon hier (Erklaerung unten, vor runSession): steht Direct3D 12 fest, entsteht sein
    // Geraet ab jetzt in einem eigenen Faden, waehrend Befehlsmodell und Spielordner geladen werden (gemessen 12.11.: der Start
    // der Schnittstelle kostete 292-310 ms gegen 174-179 ms unter Direct3D 11). Die Startmarke MUSS davor geprueft und
    // angelegt sein - ein Treiber, der beim Anlegen des Geraets abstuerzt, liesse das Programm sonst bei jedem Start abstuerzen.
    const char* d3d12Wahl = std::getenv("BHED_D3D12");
    // B1: ein Rueckfall aus einer frueheren Programmfassung - Direct3D 12 einmal wieder versuchen (die Startmarke unten faengt es,
    // wenn es wieder nicht fertig wird)
    if (d3d12Wahl == nullptr) { (void)bhed::gui::grafikNachUpdateVersuchen(); }
    bool d3d12Wunsch = d3d12Wahl != nullptr ? d3d12Wahl[0] == '1' : bhed::gui::grafikD3d12Gewuenscht();
    if (d3d12Wunsch && d3d12Wahl == nullptr && !startmarkePfad().empty()) {
        std::error_code ec;
        const char* f = std::getenv("BHED_D3D12_FEHLER");
        const bool gespielt = f != nullptr && std::strcmp(f, "absturz") == 0;
        if (gespielt || std::filesystem::exists(startmarkePfad(), ec)) {
            bhed::diag::error(std::string("Grafik: der letzte Start mit Direct3D 12 wurde nicht fertig (Startmarke") +
                              (gespielt ? ", gespielt mit BHED_D3D12_FEHLER=absturz" : "") + ") - diesmal Direct3D 11, Einstellung auf Direct3D 11");
            std::filesystem::remove(startmarkePfad(), ec);
            bhed::gui::grafikRueckfallMelden();
            d3d12Wunsch = false;
        } else {
            std::FILE* m = _wfopen(startmarkePfad().c_str(), L"wb");
            if (m != nullptr) {
                std::fputs("Direct3D 12 start\n", m);
                std::fclose(m);
                g_startmarke = true;
                std::atexit([] { startmarkeLoeschen(); });   // ein geordnetes Prozessende ist kein abgestuerzter Start
            }
        }
    }
    if (d3d12Wunsch && std::getenv("BHED_OPENGL") == nullptr) { bhed::render::grafikVorwaermen(); }
    bhed::gui::grafikStartWahlMerken(d3d12Wunsch);
#endif

    std::string error;
    // rc601 release: data\base neben der .exe oder die eingebauten Daten
    // (datenOrdnerFuerStart). Die Meldung kommt aus loadModel in der
    // eingestellten Sprache (Str::DataMissing) und ist UTF-8 - daher
    // MessageBoxW. MessageBoxA verliesse sich auf die UTF-8-Codepage aus dem
    // Manifest, und die kennt Windows erst ab 10 (1903).
    std::string datenBericht;
    std::string auspackHinweis;
    const std::string datenOrdner = datenOrdnerFuerStart(&datenBericht, &auspackHinweis);
    bhed::diag::info("Befehlsmodell aus " + datenOrdner + " (" + datenBericht + ")");
    if (!bhed::gui::loadModel(app, datenOrdner, &error)) {
        // rc601 release (Durchsicht): scheiterte das Auspacken der
        // eingebauten Daten (Platte voll, Einstellungsordner
        // schreibgeschuetzt oder umgeleitet), sagt eine zweite Zeile, wohin es
        // gehen sollte und warum es nicht ging - vorher stand nur "das ganze
        // Zip entpacken" mit dem Ordner neben der .exe da, irrefuehrend fuer
        // die eigenstaendige .exe, und der Grund nur im Protokoll.
        if (!auspackHinweis.empty()) {
            error += "\n\n" + auspackHinweis;
        }
        // Die ganze Meldung auch ins Protokoll; mit BHED_KEIN_MELDUNGSFENSTER
        // (Selbsttest) nur dorthin.
        bhed::diag::error("Startmeldung:\n" + error);
        if (keinMeldungsfenster()) {
            return 2;
        }
        MessageBoxW(hwnd, breitAusUtf8(error).c_str(), L"JK Studio", MB_ICONERROR);
        return 2;
    }
    // Sprache aus den Regionseinstellungen; der Nutzer kann sie im Menue
    // umstellen.
    // Eine Datei auf der Kommandozeile (Doppelklick, "Oeffnen mit", auf die
    // .exe gezogen, oder der "run"-Knopf einer anderen Instanz) geht vor
    // "Re-open last file" - wie im Original.
    std::string kommandozeile;
    if (befehl().art == bhed::Befehl::Art::Datei) {
        kommandozeile = befehl().wert;
    } else if (befehl().art == bhed::Befehl::Art::NachUpdate) {
        // Neustart nach einem Update: auf die alte Instanz warten - das ist keine Datei zum Oeffnen.
        (void)bhed::gui::updater::warteAufVorgaenger(befehl().wert);
        bhed::gui::changelogZeigen();   // was ist neu?
    }
    bhed::gui::reopenLastIfWanted(app, kommandozeile);

    // Lage und Zustand des Fensters wiederherstellen.
    //
    // `WINDOWPLACEMENT` ist die richtige Stelle: laut Microsoft liefert und
    // nimmt sie `showCmd` (maximiert/minimiert/normal) UND
    // `rcNormalPosition` - die Groesse im wiederhergestellten Zustand. Wer
    // maximiert beendet, bekommt beim naechsten Start ein maximiertes
    // Fenster, und beim Wiederherstellen die alte Groesse.
    //
    // `length` MUSS gesetzt sein, sonst schlaegt der Aufruf fehl - das steht
    // ausdruecklich in der Anleitung, und zwar bei beiden Funktionen.
    //
    // Liegt das Fenster nach einem Monitorwechsel ganz ausserhalb, rueckt
    // Windows es von selbst zurecht. Darum muss ich mich nicht kuemmern.
    //
    // Minimiert stellen wir NICHT wieder her: ein Programm, das beim Start
    // sofort in der Leiste verschwindet, sieht aus wie ein Absturz.
    bool wiederhergestellt = false;
    const std::string lage = bhed::gui::gemerkteFensterlage();
    // Im Selbsttest nicht: SetWindowPlacement mit "maximiert" aktiviert das
    // Fenster und holt es nach vorn (siehe unten).
    // Eine zweite Instanz aus dem Testmodus "einzel" ebenso im Hintergrund.
    const bool imSelbsttest = std::getenv("BHED_EDITORTEST") != nullptr ||
                              std::getenv("BHED_EINZEL") != nullptr;
    if (!lage.empty() && !imSelbsttest) {
        WINDOWPLACEMENT wp{};
        wp.length = sizeof(wp);
        int cmd = 0;
        int l = 0;
        int t = 0;
        int r = 0;
        int b = 0;
        if (std::sscanf(lage.c_str(),
                        "%d %d %d %d %d", &cmd, &l, &t, &r, &b) == 5 &&
            r > l && b > t) {
            wp.showCmd = (cmd == SW_SHOWMINIMIZED)
                             ? static_cast<UINT>(SW_SHOWNORMAL)
                             : static_cast<UINT>(cmd);
            wp.rcNormalPosition.left = l;
            wp.rcNormalPosition.top = t;
            wp.rcNormalPosition.right = r;
            wp.rcNormalPosition.bottom = b;
            wiederhergestellt = SetWindowPlacement(hwnd, &wp) != 0;
        }
        char zp[220];
        std::snprintf(zp, sizeof(zp),
                      "Fensterlage geladen: \"%s\" -> showCmd %d, %d/%d bis "
                      "%d/%d, gesetzt %s",
                      lage.c_str(), cmd, l, t, r, b,
                      wiederhergestellt ? "ja" : "NEIN");
        bhed::diag::detail(zp);
    } else {
        bhed::diag::detail("Fensterlage geladen: nichts gespeichert");
    }
    // --- Selbsttest im HINTERGRUND --------------------------------------
    //
    // shank, 27.09.: "Eventuell kannst du in zukunft bitte im hintergrund
    // alles testen ... so das mein browser tab nicht weg springt". Bisher
    // ging das Testfenster aktiviert nach vorn und nahm dem Browser den
    // Fokus; klickte er zurueck, verlor behaved ihn mitten im Test (ImGui
    // setzt dann die Maustasten zurueck, ein laufender Zug brach ab).
    //
    // Im Selbsttest also: gross wie der Arbeitsbereich, aber NICHT
    // aktiviert und ganz hinten. Der Test speist Maus und Tasten selbst
    // ein und braucht weder Fokus noch Sichtbarkeit; gezeichnet wird auch
    // verdeckt (nichts hier drosselt auf verdeckte Fenster).
    if (imSelbsttest) {
        RECT wa{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        SetWindowPos(hwnd, HWND_BOTTOM, wa.left, wa.top, wa.right - wa.left,
                     wa.bottom - wa.top, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        // dock1: mit eigenen Fenstern (ImGuiConfigFlags_ViewportsEnable)
        // rechnet ImGui in Bildschirmpunkten. Die Selbsttests und ihre
        // Fotoausschnitte rechnen in Punkten des Hauptfensters - also die
        // Innenflaeche auf den Bildschirmursprung legen, gleich gross wie
        // vorher. Der Selbsttest dock1 prueft die Anordnung auch mit
        // verschobenem Fenster (dort ist die Ecke nicht 0,0).
        POINT ecke{0, 0};
        if (ClientToScreen(hwnd, &ecke) != 0) {
            SetWindowPos(hwnd, HWND_BOTTOM, wa.left - ecke.x, wa.top - ecke.y, wa.right - wa.left, wa.bottom - wa.top,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW);
        }
        // Endrunde 4 (shank sah das Testfenster auf seinem Schirm): DWM verbirgt es (DWMWA_CLOAK). Lage, Groesse und
        // DPI bleiben dieselben - Klickstellen in Bildschirmpunkten, Fotoausschnitte und der Farbpuffer aendern sich
        // nicht. Ein Fenster rechts neben den Bildschirmen haette alle Bildschirmpunkte verschoben (Fenster der Fotos
        // stehen bei 0,0 und waeren als eigene Fenster sichtbar geworden).
        const BOOL verbergen = TRUE;
        const HRESULT dwm = DwmSetWindowAttribute(hwnd, DWMWA_CLOAK, &verbergen, sizeof(verbergen));
        bhed::diag::detail(std::string("Selbsttest: Fenster im Hintergrund, nicht aktiviert, verborgen ") + (SUCCEEDED(dwm) ? "ja" : "NEIN"));
    } else if (wiederhergestellt) {
        // SetWindowPlacement hat es schon gezeigt.
    } else {
        ShowWindow(hwnd, SW_SHOWDEFAULT);
    }
    DragAcceptFiles(hwnd, TRUE);   // Stufe 9 Punkt 3
    UpdateWindow(hwnd);

    // Erst Direct3D 11, dann OpenGL. Auf Rechnern ohne Hardware-Direct3D
    // faellt der erste Versuch durch, und der zweite traegt.
#ifdef BHED_WITH_D3D11
    // dock4: BHED_OPENGL=1 nimmt gleich den zweiten Weg (DEBUGGEN.md 3.5) - so laesst
    // er sich pruefen, ohne dass Direct3D 11 fehlen muss.
    // D3D12 Stufe 1: mit der Einstellung "Direct3D 12" (oder BHED_D3D12=1; BHED_D3D12=0 erzwingt Direct3D 11) zuerst
    // Direct3D 12; ohne D3D12-Geraet (Merkmalsstufe 11_0) weiter wie bisher mit Direct3D 11.
    // rc612: Direct3D 12 ist Vorgabe (Settings::grafikD3d12). Die Startmarke gilt fuer die Wahl aus der Einstellung - mit
    // BHED_D3D12 entscheidet der Aufrufer selbst. BHED_D3D12_FEHLER=absturz spielt eine liegen gebliebene Marke.
    // (Die Wahl - d3d12Wunsch - und die Startmarke stehen seit D3D12-3 weiter oben, gleich nach den Einstellungen: von dort an
    // entsteht das D3D12-Geraet in einem eigenen Faden, render::grafikVorwaermen.)
    bool first = false;
    if (std::getenv("BHED_OPENGL") == nullptr) {
        first = d3d12Wunsch && runSession(bhed::render::Backend::Direct3D12, hwnd, app);
        startmarkeLoeschen();   // gescheitert (Rueckfall) oder geordnet beendet
        if (!first) {
            g_quit = false;
            first = runSession(bhed::render::Backend::Direct3D11, hwnd, app);
        }
    }
#else
    const bool first = false;
#endif
    if (!first) {
        g_quit = false;
        if (!runSession(bhed::render::Backend::OpenGL3, hwnd, app)) {
            MessageBoxW(hwnd,
                        L"Weder Direct3D 11 noch OpenGL 3.3 stehen zur Verfuegung.",
                        L"JK Studio", MB_ICONERROR);
            bhed::gui::destroyApp(app);
            DestroyWindow(hwnd);
            UnregisterClassW(wc.lpszClassName, instance);
            return 3;
        }
    }

    bhed::gui::karteneditor::texturBilderAnhalten();   // P56: vor dem Abbau der App und der statischen Variablen
    bhed::gui::destroyApp(app);
    if (g_einzelAtom != 0) {
        RemovePropW(hwnd, kEinzelEigenschaft);
        GlobalDeleteAtom(g_einzelAtom);
    }
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, instance);
    if (g_einzelMutex != nullptr) {
        CloseHandle(g_einzelMutex);
    }
    // Ein laufendes Update: abbrechen oder den Tausch zu Ende bringen lassen.
    bhed::gui::updater::beimBeenden();
    // "Neu starten" nach einem Update: erst jetzt, wo alles gesichert und
    // die Kennung frei ist.
    bhed::gui::updater::neustartWennVorgemerkt();
    bhed::diag::closeDetail();
    bhed::diag::close();
    if (SUCCEEDED(comInit)) {
        CoUninitialize();
    }
    return 0;
}
