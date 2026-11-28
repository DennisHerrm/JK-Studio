#include "platform.h"
#include "wache.h"

#include "bhed/diag.h"
#include "bhed/programmordner.h"
#include "bhed/umzug.h"

#include <mutex>
#include <cstdlib>

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <psapi.h>

#include <commdlg.h>
#include <shlobj.h>

#include <algorithm>
#include <filesystem>
#include <cctype>
#include <cwchar>
#include <cstring>
#include <string>
#include <vector>

namespace bhed::platform {
namespace {

std::wstring toWide(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
                                      static_cast<int>(text.size()), nullptr, 0);
    std::wstring out(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                        out.data(), n);
    return out;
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

// Die Dateidialoge - ueber den Common Item Dialog, nicht ueber
// GetOpenFileNameW.
//
// Microsoft sagt es deutlich: "Starting with Windows Vista, the Open and Save
// As common dialog boxes have been superseded by the Common Item Dialog. We
// recommended that you use the Common Item Dialog API instead."
//
// Drei Gruende, die hier zaehlen:
//
//   * Es gibt einen echten ORDNERDIALOG (FOS_PICKFOLDERS). Vorher musste man
//     eine .pk3 im gewuenschten Ordner auswaehlen, damit das Programm den
//     Ordner davon nehmen konnte - eine Kruecke, die im Quelltext auch so
//     kommentiert war.
//   * Der Dialog ist der, den der Benutzer aus jedem anderen Programm kennt:
//     groessenveraenderlich, mit Seitenleiste und zuletzt benutzten Orten.
//   * Der Startordner ist nur ein VORSCHLAG (SetDefaultFolder). Windows merkt
//     sich je Programm, wo man zuletzt war, und das ist meistens nuetzlicher.
//
// COM muss angemeldet sein, bevor das hier laeuft - CoInitializeEx steht in
// wWinMain. Fehlt es, gibt CoCreateInstance CO_E_NOTINITIALIZED zurueck und
// der Dialog geht stillschweigend gar nicht auf.

// Aus "Scripts (*.icarus)|*.icarus|All files (*.*)|*.*" die Paare bauen, die
// SetFileTypes erwartet. Die Zeichenketten muessen leben, solange der Dialog
// laeuft - deshalb bleiben sie im Aufrufer stehen.
struct FilterSpec {
    std::vector<std::wstring> texts;
    std::vector<COMDLG_FILTERSPEC> specs;
};

FilterSpec buildFilter(const char* filter) {
    FilterSpec out;
    if (filter == nullptr) {
        return out;
    }
    std::vector<std::string> parts;
    std::string cur;
    for (const char* p = filter; *p != '\0'; ++p) {
        if (*p == '|') {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur += *p;
        }
    }
    if (!cur.empty()) {
        parts.push_back(cur);
    }
    // Paarweise: Name, Muster.
    out.texts.reserve(parts.size());
    for (const std::string& part : parts) {
        out.texts.push_back(toWide(part));
    }
    for (std::size_t i = 0; i + 1 < out.texts.size(); i += 2) {
        out.specs.push_back(COMDLG_FILTERSPEC{out.texts[i].c_str(),
                                              out.texts[i + 1].c_str()});
    }
    return out;
}

// rc609 Endrunde 1: die Antwort, die der Selbsttest fuer den naechsten Dateidialog
// vorgibt (einmal), und der Name, den der letzte Dialog vorgeschlagen haette.
std::string g_selbsttestAntwort;
std::string g_selbsttestVorschlag;

std::string runDialog(const char* title, const char* filter,
                      const std::string& startDir, const std::string& suggested,
                      bool save, bool folder) {
    // Im Selbsttest KEIN Dialog: er hielte den Lauf an (unsichtbar hinter
    // dem Testfenster). Wie "Abbrechen" behandeln und ins Protokoll - oder
    // die Antwort, die der Selbsttest vorgegeben hat.
    if (std::getenv("BHED_EDITORTEST") != nullptr) {
        std::string antwort;
        antwort.swap(g_selbsttestAntwort);
        g_selbsttestVorschlag = suggested;
        diag::detail(std::string("Selbsttest: Dateidialog \"") + (title != nullptr ? title : "") + "\" (Vorschlag \"" + suggested + "\") " +
                     (antwort.empty() ? std::string("unterdrueckt (wie Abbrechen)") : "beantwortet: " + antwort));
        return antwort;
    }
    IFileDialog* dialog = nullptr;
    const CLSID clsid = save ? CLSID_FileSaveDialog : CLSID_FileOpenDialog;
    const IID iid = save ? IID_IFileSaveDialog : IID_IFileOpenDialog;
    if (FAILED(CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER, iid,
                                reinterpret_cast<void**>(&dialog))) ||
        dialog == nullptr) {
        return {};
    }

    DWORD options = 0;
    if (SUCCEEDED(dialog->GetOptions(&options))) {
        options |= FOS_FORCEFILESYSTEM;   // keine virtuellen Orte
        if (folder) {
            options |= FOS_PICKFOLDERS;
        } else if (!save) {
            options |= FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST;
        } else {
            options |= FOS_OVERWRITEPROMPT;
        }
        dialog->SetOptions(options);
    }

    const std::wstring wtitle = toWide(title);
    dialog->SetTitle(wtitle.c_str());

    FilterSpec spec;
    if (!folder && filter != nullptr) {
        spec = buildFilter(filter);
        if (!spec.specs.empty()) {
            dialog->SetFileTypes(static_cast<UINT>(spec.specs.size()),
                                 spec.specs.data());
        }
    }

    if (!suggested.empty()) {
        dialog->SetFileName(toWide(suggested).c_str());
    }

    // Der Startordner ist ein VORSCHLAG: SetDefaultFolder statt
    // SetFolder. Damit hat der Ort, an dem der Benutzer zuletzt war, Vorrang
    // - so verhaelt sich jedes andere Programm auch.
    if (!startDir.empty()) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(SHCreateItemFromParsingName(
                toWide(startDir).c_str(), nullptr, IID_PPV_ARGS(&item))) &&
            item != nullptr) {
            dialog->SetDefaultFolder(item);
            item->Release();
        }
    }

    std::string result;
    // Der Dialog haelt die Hauptschleife an - das ist kein Haenger (rc596,
    // gui/wache.h).
    bhed::gui::wache::modalBeginn();
    const HRESULT gezeigt = dialog->Show(nullptr);
    bhed::gui::wache::modalEnde();
    if (SUCCEEDED(gezeigt)) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item)) && item != nullptr) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) &&
                path != nullptr) {
                result = toUtf8(path);
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    dialog->Release();
    return result;
}

}  // namespace

std::string openFileDialog(const char* title, const char* filter,
                           const std::string& startDir) {
    return runDialog(title, filter, startDir, {}, false, false);
}

std::string pickFolder(const char* title, const std::string& startDir) {
    return runDialog(title, nullptr, startDir, {}, false, true);
}

std::string saveFileDialog(const char* title, const char* filter,
                           const std::string& startDir,
                           const std::string& suggestedName) {
    return runDialog(title, filter, startDir, suggestedName, true, false);
}

void dialogAntwortImSelbsttest(const std::string& pfad) { g_selbsttestAntwort = pfad; }

std::string dialogVorschlagImSelbsttest() { return g_selbsttestVorschlag; }

Answer askSaveChanges(const std::string& question, const char* title) {
    const int r = MessageBoxW(nullptr, toWide(question).c_str(), toWide(title).c_str(),
                              MB_YESNOCANCEL | MB_ICONQUESTION);
    if (r == IDYES) {
        return Answer::Yes;
    }
    if (r == IDNO) {
        return Answer::No;
    }
    return Answer::Cancel;
}

void showError(const std::string& message, const char* title) {
    // Im Selbsttest KEIN Fenster: es hielte den Lauf an, und shank saesse
    // davor. Stattdessen ins Protokoll - der Test sieht es dort.
    if (std::getenv("BHED_EDITORTEST") != nullptr) {
        diag::detail("Selbsttest: Fehlermeldung statt Dialog: " + message);
        return;
    }
    MessageBoxW(nullptr, toWide(message).c_str(), toWide(title).c_str(), MB_ICONERROR);
}

void openWithDefaultApp(const std::string& path) {
    // "open" statt eines festen Programms: welcher Editor eingestellt ist,
    // entscheidet Windows.
    ShellExecuteW(nullptr, L"open", toWide(path).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

bool startBehavedWith(const std::string& datei) {
    std::vector<wchar_t> exe(MAX_PATH);
    for (;;) {
        const DWORD n = GetModuleFileNameW(nullptr, exe.data(),
                                           static_cast<DWORD>(exe.size()));
        if (n == 0) {
            return false;
        }
        if (n < exe.size()) {
            break;
        }
        exe.resize(exe.size() * 2);
    }
    const std::wstring arg = L"\"" + toWide(datei) + L"\"";
    const HINSTANCE r = ShellExecuteW(nullptr, L"open", exe.data(), arg.c_str(),
                                      nullptr, SW_SHOWNORMAL);
    // ShellExecute meldet Erfolg mit einem Wert ueber 32.
    return reinterpret_cast<INT_PTR>(r) > 32;
}

std::string settingsDirectory() {
    // Selbsttests, die gleichzeitig laufen, bekommen je einen eigenen Ordner
    // (rc601): sonst schreiben sie sich gegenseitig - und dem Anwender - die
    // behaved.cfg ueber.
    // TEMPO (12.11.2026): je Ordner einmal anlegen und umwandeln. Vorher lief CreateDirectoryW bei jedem Aufruf - der
    // Karten-Editor fragt je Bild (spielPruefen -> importOrdner), das waren im Selbsttest 5 bis 8 % des Hauptfadens und
    // verfaelschte jede Bildzeit-Messung gegenueber dem Anwender (der diesen Zweig nicht nimmt).
    if (const wchar_t* eigen = _wgetenv(L"BHED_EINSTELLUNGEN"); eigen != nullptr && eigen[0] != L'\0') {
        static std::mutex sperre;   // gefragt wird auch aus Hintergrundfaeden
        static std::wstring angelegt;
        static std::string angelegtUtf8;
        const std::lock_guard<std::mutex> halt(sperre);
        if (angelegt != eigen) {
            CreateDirectoryW(eigen, nullptr);
            angelegt = eigen;
            angelegtUtf8 = toUtf8(eigen);
        }
        return angelegtUtf8;
    }
    // Stufe 8c (Umbenennung in JK Studio): %APPDATA%\jkstudio statt %APPDATA%\behaved.
    // Beim ersten Start wird der alte Ordner kopiert (bhed/umzug.h), das Original
    // bleibt. BHED_APPDATA ersetzt im Test den Ordner %APPDATA% (der echte des
    // Anwenders wird dann nicht angefasst). Einmal je Sitzung gewaehlt (gefragt
    // wird auch aus Hintergrundfaeden, etwa vom Schnell-Backen).
    static const std::string gewaehlt = [] {
        std::wstring basis;
        if (const wchar_t* test = _wgetenv(L"BHED_APPDATA"); test != nullptr && test[0] != L'\0') {
            basis = test;
        } else {
            wchar_t* appdata = nullptr;
            if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appdata))) {
                basis = appdata;
                CoTaskMemFree(appdata);
            }
        }
        if (basis.empty()) { return std::string(); }
        // rc610 F78 (Fund B8-1): scheitert das Kopieren, entsteht kein leerer neuer
        // Ordner mehr - diese Sitzung bleibt im alten, der naechste Start versucht es wieder.
        const umzug::Wahl w = umzug::ordnerWaehlen(std::filesystem::path(basis));
        const umzug::Ergebnis& e = w.umzug;
        if (e.uebernommen || !e.fehler.empty()) {
            diag::detail("Einstellungen: " + std::string(umzug::kAlterOrdner) + " -> " + umzug::kNeuerOrdner + ": " +
                         (e.uebernommen ? std::to_string(e.dateien) + " Dateien kopiert, " + std::to_string(e.ausgelassen) +
                                              " ausgelassen (das Original bleibt)"
                                        : "Fehler: " + e.fehler + " - diese Sitzung nutzt " + umzug::kAlterOrdner +
                                              ", der naechste Start versucht es wieder"));
        }
        return toUtf8(w.ordner.wstring());
    }();
    return gewaehlt;
}


std::string ressource(const wchar_t* name) {
    HRSRC r = FindResourceW(nullptr, name, MAKEINTRESOURCEW(10));   // RT_RCDATA
    if (r == nullptr) { return {}; }
    HGLOBAL g = LoadResource(nullptr, r);
    const DWORD n = SizeofResource(nullptr, r);
    const void* p = g != nullptr ? LockResource(g) : nullptr;
    if (p == nullptr || n == 0) { return {}; }
    return std::string(static_cast<const char*>(p), n);
}


std::string dokumenteOrdner() {
    wchar_t* docs = nullptr;
    std::string dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs))) {
        dir = toUtf8(docs);
        CoTaskMemFree(docs);
    }
    return dir;
}

void openInExplorer(const std::string& folder) {
    ShellExecuteW(nullptr, L"open", toWide(folder).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

std::pair<int, int> hauptfensterGroesse(int breite, int hoehe) {
    // Das sichtbare Hauptfenster DIESES Fadens (die Oberflaeche laeuft im
    // Hauptfaden, der Selbsttest auch).
    HWND fenster = nullptr;
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND h, LPARAM l) -> BOOL {
            if (IsWindowVisible(h) != 0 && GetWindow(h, GW_OWNER) == nullptr) {
                *reinterpret_cast<HWND*>(l) = h;
                return FALSE;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&fenster));
    if (fenster == nullptr) {
        return {0, 0};
    }
    RECT r{};
    GetWindowRect(fenster, &r);
    const std::pair<int, int> vorher{r.right - r.left, r.bottom - r.top};
    if (breite <= 0 || hoehe <= 0) {
        return vorher;
    }
    if (IsZoomed(fenster) != 0) {
        ShowWindow(fenster, SW_SHOWNOACTIVATE);
    }
    SetWindowPos(fenster, nullptr, 0, 0, breite, hoehe, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    return vorher;
}

std::uintptr_t starteZweiteInstanz(const std::string& argument) {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring zeile = L"\"" + std::wstring(exe) + L"\"";
    if (!argument.empty()) {
        zeile += L" \"" + toWide(argument) + L"\"";
    }
    // Die Umgebung ohne BHED_EDITORTEST.
    std::wstring umgebung;
    if (wchar_t* alle = GetEnvironmentStringsW()) {
        for (const wchar_t* e = alle; *e != L'\0'; e += std::wcslen(e) + 1) {
            if (std::wcsncmp(e, L"BHED_EDITORTEST=", 16) == 0) {
                continue;
            }
            umgebung.append(e);
            umgebung.push_back(L'\0');
        }
        FreeEnvironmentStringsW(alle);
    }
    umgebung.push_back(L'\0');
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_SHOWMINNOACTIVE;   // kein Fokusdiebstahl
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(nullptr, zeile.data(), nullptr, nullptr, FALSE, CREATE_UNICODE_ENVIRONMENT,
                       umgebung.data(), nullptr, &si, &pi) == 0) {
        return 0;
    }
    CloseHandle(pi.hThread);
    return reinterpret_cast<std::uintptr_t>(pi.hProcess);
}

long zweiteInstanzStand(std::uintptr_t griff) {
    if (griff == 0) {
        return -2;
    }
    const HANDLE h = reinterpret_cast<HANDLE>(griff);
    if (WaitForSingleObject(h, 0) != WAIT_OBJECT_0) {
        return -1;
    }
    DWORD code = 0;
    GetExitCodeProcess(h, &code);
    return static_cast<long>(code);
}

void zweiteInstanzSchliessen(std::uintptr_t griff, bool beenden) {
    if (griff == 0) {
        return;
    }
    const HANDLE h = reinterpret_cast<HANDLE>(griff);
    if (beenden && WaitForSingleObject(h, 0) != WAIT_OBJECT_0) {
        TerminateProcess(h, 99);
        WaitForSingleObject(h, 5000);
    }
    CloseHandle(h);
}

// --- rc601 release: ein anderes Programm starten (Selbsttest) -----------
//
// Wie starteZweiteInstanz, aber fuer eine andere Datei (die Kopie der exe im
// Ordner ohne data\base) und mit eigenen Variablen - der Selbsttest gibt der
// Kopie einen eigenen Einstellungsordner (BHED_EINSTELLUNGEN), damit sie
// weder den des Laufs noch %APPDATA%\behaved anfasst.
std::uintptr_t starteProgramm(const std::string& exe, const std::string& argumente,
                              const std::vector<std::string>& setzen) {
    const std::wstring pfad = toWide(exe);
    std::wstring zeile = L"\"" + pfad + L"\"";
    if (!argumente.empty()) {
        zeile += L" " + toWide(argumente);
    }
    std::vector<std::wstring> neu;
    for (const std::string& v : setzen) {
        neu.push_back(toWide(v));
    }
    // Die eigene Umgebung ohne BHED_EDITORTEST und ohne die Namen aus
    // `setzen`; danach die neuen Werte. Sortiert (ohne Ruecksicht auf
    // Gross-/Kleinschreibung), so wie Windows einen Umgebungsblock erwartet.
    std::vector<std::wstring> alle;
    if (wchar_t* block = GetEnvironmentStringsW()) {
        for (const wchar_t* e = block; *e != L'\0'; e += std::wcslen(e) + 1) {
            bool weg = std::wcsncmp(e, L"BHED_EDITORTEST=", 16) == 0;
            for (const std::wstring& n : neu) {
                const std::size_t gleich = n.find(L'=');
                if (gleich != std::wstring::npos && _wcsnicmp(e, n.c_str(), gleich + 1) == 0) {
                    weg = true;
                }
            }
            if (!weg) {
                alle.emplace_back(e);
            }
        }
        FreeEnvironmentStringsW(block);
    }
    for (const std::wstring& n : neu) {
        alle.push_back(n);
    }
    std::sort(alle.begin(), alle.end(),
              [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
    std::wstring umgebung;
    for (const std::wstring& e : alle) {
        umgebung.append(e);
        umgebung.push_back(L'\0');
    }
    umgebung.push_back(L'\0');
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_SHOWMINNOACTIVE;   // kein Fokusdiebstahl
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(pfad.c_str(), zeile.data(), nullptr, nullptr, FALSE, CREATE_UNICODE_ENVIRONMENT,
                       umgebung.data(), nullptr, &si, &pi) == 0) {
        return 0;
    }
    CloseHandle(pi.hThread);
    return reinterpret_cast<std::uintptr_t>(pi.hProcess);
}

std::string executableDirectory() {
    // GetModuleFileNameW mit wachsendem Puffer: der Pfad kann laenger als
    // MAX_PATH sein, und die Funktion sagt das nur durch Abschneiden.
    std::wstring buf(MAX_PATH, L'\0');
    for (int attempt = 0; attempt < 5; ++attempt) {
        const DWORD n = GetModuleFileNameW(nullptr, buf.data(),
                                           static_cast<DWORD>(buf.size()));
        if (n == 0) {
            return {};
        }
        if (n < buf.size()) {
            buf.resize(n);
            break;
        }
        buf.resize(buf.size() * 2);
    }
    return toUtf8(bhed::ordnerVon(buf));   // OFFEN613: die Regel steht in bhed/programmordner.h (ctest programmordner)
}

std::string executablePath() {
    const std::string ordner = executableDirectory();
    std::wstring buf(32768, L'\0');
    const DWORD n = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
    if (n == 0 || n >= buf.size()) { return ordner; }
    buf.resize(n);
    return toUtf8(buf);
}

bool schreibeBenutzerRegistry(const std::vector<RegWert>& werte) {
    bool ok = true;
    for (const RegWert& w : werte) {
        const std::wstring wert = toWide(w.wert);
        const LSTATUS r = RegSetKeyValueW(HKEY_CURRENT_USER, toWide(w.schluessel).c_str(), w.name.empty() ? nullptr : toWide(w.name).c_str(), REG_SZ,
                                          wert.c_str(), static_cast<DWORD>((wert.size() + 1) * sizeof(wchar_t)));
        ok = ok && r == ERROR_SUCCESS;
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return ok;
}

std::string liesBenutzerRegistry(const std::string& schluessel) {
    wchar_t buf[2048] = {};
    DWORD groesse = sizeof(buf);
    if (RegGetValueW(HKEY_CURRENT_USER, toWide(schluessel).c_str(), nullptr, RRF_RT_REG_SZ, nullptr, buf, &groesse) != ERROR_SUCCESS) { return {}; }
    return toUtf8(buf);
}

std::vector<std::string> listDirectory(const std::string& dir) {
    std::vector<std::string> out;
    if (dir.empty()) {
        return out;
    }
    // FindFirstFileW mit Sternchen. Unterordner werden uebersprungen: es geht
    // um Dateien NEBEN dem Modell, nicht um einen Baum.
    const std::wstring pattern = toWide(dir) + L"\\*";
    WIN32_FIND_DATAW data{};
    HANDLE h = FindFirstFileW(pattern.c_str(), &data);
    if (h == INVALID_HANDLE_VALUE) {
        return out;
    }
    do {
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            continue;
        }
        out.push_back(toUtf8(data.cFileName));
    } while (FindNextFileW(h, &data) != 0);
    FindClose(h);
    return out;
}


// --- RenderDoc ---------------------------------------------------------
//
// Nur die eine Funktion von Hand erklaert, statt renderdoc_app.h
// mitzuliefern. Die Fassungsnummer 1.0.0 ist die aelteste, die
// `TriggerCapture` kennt; RenderDoc gibt auch bei neueren Fassungen eine
// abwaertsvertraegliche Tabelle zurueck.
namespace {

struct RenderDocApi110 {
    void* rest1[6];
    void (*TriggerCapture)();
    // Der Rest der Tabelle wird nicht angefasst.
};

using GetApiFn = int (*)(int version, void** outAPIPointers);

RenderDocApi110* holeRenderDoc() {
    static RenderDocApi110* api = nullptr;
    static bool versucht = false;
    if (versucht) {
        return api;
    }
    versucht = true;
    // GetModuleHandle, NICHT LoadLibrary: wir wollen RenderDoc nicht
    // nachtraeglich hineinladen - das ginge ohnehin nicht -, sondern nur
    // wissen, ob es schon da ist.
    HMODULE m = GetModuleHandleA("renderdoc.dll");
    if (m == nullptr) {
        return nullptr;
    }
    auto* hole = reinterpret_cast<GetApiFn>(
        reinterpret_cast<void*>(GetProcAddress(m, "RENDERDOC_GetAPI")));
    if (hole == nullptr) {
        return nullptr;
    }
    void* p = nullptr;
    // 10100 = eRENDERDOC_API_Version_1_1_0
    if (hole(10100, &p) != 1) {
        return nullptr;
    }
    api = static_cast<RenderDocApi110*>(p);
    return api;
}

}  // namespace

bool renderDocDa() { return holeRenderDoc() != nullptr; }

void renderDocAufnehmen() {
    RenderDocApi110* api = holeRenderDoc();
    if (api != nullptr && api->TriggerCapture != nullptr) {
        api->TriggerCapture();
    }
}

// --- Paket kamera, rc601 -------------------------------------------------
//
// SM_CXSCREEN/SM_CYSCREEN: Breite und Hoehe des HAUPTbildschirms - der, den
// SDL als Bildschirm 0 meldet und dessen Desktopaufloesung Movie Duels bei
// r_mode -2 nimmt. Ohne DPI-Bewusstsein liefert Windows skalierte Werte, das
// Seitenverhaeltnis bleibt dabei dasselbe.
float hauptBildschirmSeiten() {
    const int b = GetSystemMetrics(SM_CXSCREEN);
    const int h = GetSystemMetrics(SM_CYSCREEN);
    return (b > 0 && h > 0) ? static_cast<float>(b) / static_cast<float>(h) : 0.0F;
}

bool zeigerLage(int& x, int& y) {
    POINT p{};
    if (GetCursorPos(&p) == 0) { return false; }
    x = p.x;
    y = p.y;
    return true;
}

bool zeigerImFenster(void* fenster, int& x, int& y) {
    POINT p{};
    if (fenster == nullptr || GetCursorPos(&p) == 0 || ScreenToClient(static_cast<HWND>(fenster), &p) == 0) { return false; }
    x = p.x;
    y = p.y;
    return true;
}

bool zeigerSetzen(int x, int y) { return SetCursorPos(x, y) != 0; }

bool fensterSchliessenSenden(void* fenster) {
    const auto h = static_cast<HWND>(fenster);
    return h != nullptr && IsWindow(h) != FALSE && PostMessageW(h, WM_CLOSE, 0, 0) != FALSE;
}

bool dateiAblegen(void* fenster, const std::string& pfad, int x, int y) {
    const auto h = static_cast<HWND>(fenster);
    if (h == nullptr || IsWindow(h) == FALSE) { return false; }
    const int n = MultiByteToWideChar(CP_UTF8, 0, pfad.c_str(), -1, nullptr, 0);   // mit Endnull
    if (n <= 0) { return false; }
    // DROPFILES, dahinter die Namen (UTF-16), mit einer zweiten Null abgeschlossen (GHND: genullt).
    HGLOBAL g = GlobalAlloc(GHND, sizeof(DROPFILES) + (static_cast<SIZE_T>(n) + 1U) * sizeof(wchar_t));
    if (g == nullptr) { return false; }
    auto* df = static_cast<DROPFILES*>(GlobalLock(g));
    if (df == nullptr) {
        GlobalFree(g);
        return false;
    }
    df->pFiles = sizeof(DROPFILES);
    df->pt = POINT{x, y};
    df->fNC = FALSE;
    df->fWide = TRUE;
    MultiByteToWideChar(CP_UTF8, 0, pfad.c_str(), -1, reinterpret_cast<wchar_t*>(reinterpret_cast<char*>(df) + sizeof(DROPFILES)), n);
    GlobalUnlock(g);
    // Wie beim Ziehen gibt die Fensterprozedur den Block mit DragFinish frei.
    SendMessageW(h, WM_DROPFILES, reinterpret_cast<WPARAM>(g), 0);
    return true;
}

bool nimmtDateien(void* fenster) {
    const auto h = static_cast<HWND>(fenster);
    return h != nullptr && IsWindow(h) != FALSE && (GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_ACCEPTFILES) != 0;
}

bool fensterSichtbar(void* fenster) {
    const auto h = static_cast<HWND>(fenster);
    return h != nullptr && IsWindow(h) != FALSE && IsWindowVisible(h) != FALSE;
}

bool fensterLage(void* fenster, int& x, int& y, int& b, int& h) {
    RECT r{};
    if (fenster == nullptr || GetWindowRect(static_cast<HWND>(fenster), &r) == 0) { return false; }
    x = r.left;
    y = r.top;
    b = r.right - r.left;
    h = r.bottom - r.top;
    return true;
}

namespace {
HANDLE g_ablageSperre = nullptr;   // Local\\JKStudio.Selbsttest.Zwischenablage
}

bool zwischenablageSperren() {
    if (g_ablageSperre == nullptr) { g_ablageSperre = CreateMutexW(nullptr, FALSE, L"Local\\JKStudio.Selbsttest.Zwischenablage"); }
    if (g_ablageSperre == nullptr) { return true; }   // ohne Sperre wie bisher
    const DWORD r = WaitForSingleObject(g_ablageSperre, 0);
    return r == WAIT_OBJECT_0 || r == WAIT_ABANDONED;   // abgebrochen: der andere Test ist beendet
}

void zwischenablageFreigeben() {
    if (g_ablageSperre != nullptr) { (void)ReleaseMutex(g_ablageSperre); }
}

namespace {
// Ein anderes Programm kann sie gerade offen haben (nur Millisekunden).
bool ablageOeffnen() {
    for (int versuch = 0; versuch < 50; ++versuch) {
        if (OpenClipboard(nullptr) != 0) { return true; }
        Sleep(10);
    }
    return false;
}
}  // namespace

void zwischenablageStoererRufen() {
    const HANDLE frage = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"Local\\JKStudio.Selbsttest.AblageFrage");
    if (frage == nullptr) { return; }
    const HANDLE offen = OpenEventW(SYNCHRONIZE, FALSE, L"Local\\JKStudio.Selbsttest.AblageOffen");
    SetEvent(frage);
    if (offen != nullptr) {
        WaitForSingleObject(offen, 500);
        CloseHandle(offen);
    }
    CloseHandle(frage);
}

bool zwischenablageHatText() { return IsClipboardFormatAvailable(CF_UNICODETEXT) != 0; }

bool zwischenablageSichern(ZwischenablageSicherung& s) {
    s.formate.clear();
    if (!ablageOeffnen()) { return false; }
    for (UINT f = EnumClipboardFormats(0); f != 0; f = EnumClipboardFormats(f)) {
        ZwischenablageSicherung::Format z;
        z.format = f;
        if (f == CF_BITMAP) {
            z.gdi = CopyImage(GetClipboardData(f), IMAGE_BITMAP, 0, 0, 0);
            if (z.gdi == nullptr) { continue; }
        } else if (f == CF_ENHMETAFILE) {
            z.gdi = CopyEnhMetaFileW(static_cast<HENHMETAFILE>(GetClipboardData(f)), nullptr);
            if (z.gdi == nullptr) { continue; }
        } else if (f == CF_PALETTE || f == CF_METAFILEPICT || f == CF_OWNERDISPLAY || f == CF_DSPBITMAP || f == CF_DSPMETAFILEPICT ||
                   f == CF_DSPENHMETAFILE) {
            continue;   // keine einfachen Speicherbloecke; Windows leitet sie aus den uebrigen Formaten ab
        } else {
            HANDLE h = GetClipboardData(f);
            const void* p = h != nullptr ? GlobalLock(h) : nullptr;
            if (p == nullptr) { continue; }
            z.daten.resize(GlobalSize(h));
            std::memcpy(z.daten.data(), p, z.daten.size());
            GlobalUnlock(h);
        }
        s.formate.push_back(std::move(z));
    }
    CloseClipboard();
    return true;
}

bool zwischenablageZurueck(ZwischenablageSicherung& s) {
    if (!ablageOeffnen()) { return false; }
    EmptyClipboard();
    bool gut = true;
    for (ZwischenablageSicherung::Format& z : s.formate) {
        if (z.gdi != nullptr) {
            if (SetClipboardData(z.format, z.gdi) != nullptr) {
                z.gdi = nullptr;   // gehoert jetzt der Zwischenablage
            } else {
                gut = false;
            }
            continue;
        }
        HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, z.daten.size());
        void* p = g != nullptr ? GlobalLock(g) : nullptr;
        if (p == nullptr) {
            if (g != nullptr) { GlobalFree(g); }
            gut = false;
            continue;
        }
        std::memcpy(p, z.daten.data(), z.daten.size());
        GlobalUnlock(g);
        if (SetClipboardData(z.format, g) == nullptr) {
            GlobalFree(g);
            gut = false;
        }
    }
    // Das Zurueckschreiben ist nichts Neues fuer den Verlauf (Win+V) und die Cloud
    for (const wchar_t* name : {L"CanIncludeInClipboardHistory", L"CanUploadToCloudClipboard"}) {
        const UINT f = RegisterClipboardFormatW(name);
        HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, sizeof(DWORD));
        void* p = g != nullptr ? GlobalLock(g) : nullptr;
        if (p != nullptr) {
            *static_cast<DWORD*>(p) = 0;
            GlobalUnlock(g);
            if (SetClipboardData(f, g) == nullptr) { GlobalFree(g); }
        }
    }
    CloseClipboard();
    return gut;
}

unsigned zwischenablageNummer() { return GetClipboardSequenceNumber(); }

bool fensterLageSetzen(void* fenster, int x, int y, int b, int h) {
    return fenster != nullptr &&
           SetWindowPos(static_cast<HWND>(fenster), nullptr, x, y, b, h, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER) != 0;
}

bool zeigerImFensterSetzen(void* fenster, int x, int y) {
    POINT p{x, y};
    if (fenster == nullptr || ClientToScreen(static_cast<HWND>(fenster), &p) == 0) { return false; }
    return SetCursorPos(p.x, p.y) != 0;
}

int gdiTextBreite(const std::string& utf8, const wchar_t* schrift, int pixel, bool fett) {
    static HDC dc = CreateCompatibleDC(nullptr);
    struct Eintrag {
        std::wstring name;
        int pixel;
        bool fett;
        HFONT font;
    };
    static std::vector<Eintrag> schriften;
    if (dc == nullptr) { return -1; }
    HFONT font = nullptr;
    for (const Eintrag& e : schriften) {
        if (e.pixel == pixel && e.fett == fett && e.name == schrift) { font = e.font; }
    }
    if (font == nullptr) {
        font = CreateFontW(-pixel, 0, 0, 0, fett ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, schrift);
        if (font == nullptr) { return -1; }
        schriften.push_back({schrift, pixel, fett, font});
    }
    SelectObject(dc, font);
    const std::wstring w = toWide(utf8);
    SIZE s{};
    if (GetTextExtentPoint32W(dc, w.c_str(), static_cast<int>(w.size()), &s) == 0) { return -1; }
    return static_cast<int>(s.cx);
}

long long heapBelegt() {
    HEAP_SUMMARY s{};
    s.cb = sizeof(s);
    if (HeapSummary(GetProcessHeap(), 0, &s) == 0) { return -1; }
    return static_cast<long long>(s.cbAllocated);
}

ProzessStand prozessStand() {
    ProzessStand st;
    FILETIME entstanden{};
    FILETIME beendet{};
    FILETIME kern{};
    FILETIME nutzer{};
    if (GetProcessTimes(GetCurrentProcess(), &entstanden, &beendet, &kern, &nutzer) != 0) {
        const auto zahl = [](const FILETIME& f) { return (static_cast<unsigned long long>(f.dwHighDateTime) << 32U) | f.dwLowDateTime; };
        st.cpuSekunden = static_cast<double>(zahl(kern) + zahl(nutzer)) / 1.0e7;
    }
    PROCESS_MEMORY_COUNTERS_EX pm{};
    if (K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm), sizeof(pm)) != 0) {
        st.spitzeBytes = static_cast<long long>(pm.PeakWorkingSetSize);
        st.arbeitBytes = static_cast<long long>(pm.WorkingSetSize);
        st.privatBytes = static_cast<long long>(pm.PrivateUsage);
    }
    return st;
}

bool bildschirmFarbe(int x, int y, unsigned char rgb[3]) {
    HDC dc = GetDC(nullptr);
    if (dc == nullptr) { return false; }
    const COLORREF c = GetPixel(dc, x, y);
    ReleaseDC(nullptr, dc);
    if (c == CLR_INVALID) { return false; }
    rgb[0] = GetRValue(c);
    rgb[1] = GetGValue(c);
    rgb[2] = GetBValue(c);
    return true;
}

namespace {

HWND hauptfenster() {
    HWND fenster = nullptr;
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND h, LPARAM l) -> BOOL {
            if (IsWindowVisible(h) != 0 && GetWindow(h, GW_OWNER) == nullptr) {
                *reinterpret_cast<HWND*>(l) = h;
                return FALSE;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&fenster));
    return fenster;
}

bool g_vollbild = false;
LONG g_stilVorher = 0;
WINDOWPLACEMENT g_lageVorher{};

}  // namespace

bool vollbildUmschalten() {
    HWND h = hauptfenster();
    if (h == nullptr) { return g_vollbild; }
    if (!g_vollbild) {
        g_stilVorher = GetWindowLongW(h, GWL_STYLE);
        g_lageVorher.length = sizeof(g_lageVorher);
        if (GetWindowPlacement(h, &g_lageVorher) == 0) { return false; }
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi) == 0) { return false; }
        // QWindowsWindow::setWindowState( Qt::WindowFullScreen ): WS_POPUP, Bildschirmgroesse;
        // setHasBorderInFullScreen: WS_BORDER
        SetWindowLongW(h, GWL_STYLE, (g_stilVorher & ~static_cast<LONG>(WS_OVERLAPPEDWINDOW)) | static_cast<LONG>(WS_POPUP | WS_BORDER));
        // Im Selbsttest ganz hinten (shank 30.10.: Testfenster nie im Vordergrund)
        const HWND lage = std::getenv("BHED_EDITORTEST") != nullptr ? HWND_BOTTOM : HWND_TOP;
        SetWindowPos(h, lage, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_NOOWNERZORDER | SWP_FRAMECHANGED | SWP_NOACTIVATE);
        g_vollbild = true;
    } else {
        SetWindowLongW(h, GWL_STYLE, g_stilVorher);
        WINDOWPLACEMENT wp = g_lageVorher;
        if (wp.showCmd == SW_SHOWNORMAL) { wp.showCmd = SW_SHOWNOACTIVATE; }
        SetWindowPlacement(h, &wp);
        SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED | SWP_NOACTIVATE);
        g_vollbild = false;
    }
    return g_vollbild;
}

bool istVollbild() { return g_vollbild; }

bool hauptfensterRechteck(int& x, int& y, int& b, int& h) {
    HWND f = hauptfenster();
    RECT r{};
    if (f == nullptr || GetWindowRect(f, &r) == 0) { return false; }
    x = r.left;
    y = r.top;
    b = r.right - r.left;
    h = r.bottom - r.top;
    return true;
}

bool hauptfensterVorne() {
    HWND f = hauptfenster();
    return f != nullptr && GetForegroundWindow() == f;
}

void taskleisteBlinken() {
    HWND f = hauptfenster();
    if (f == nullptr) { return; }
    FLASHWINFO fi{};
    fi.cbSize = sizeof(fi);
    fi.hwnd = f;
    fi.dwFlags = FLASHW_TRAY | FLASHW_TIMERNOFG;
    fi.uCount = 0;
    fi.dwTimeout = 0;
    FlashWindowEx(&fi);
}

bool bildschirmRechteck(int& x, int& y, int& b, int& h) {
    HWND f = hauptfenster();
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (f == nullptr || GetMonitorInfoW(MonitorFromWindow(f, MONITOR_DEFAULTTONEAREST), &mi) == 0) { return false; }
    x = mi.rcMonitor.left;
    y = mi.rcMonitor.top;
    b = mi.rcMonitor.right - mi.rcMonitor.left;
    h = mi.rcMonitor.bottom - mi.rcMonitor.top;
    return true;
}

std::vector<std::string> schriftFamilien() {
    std::vector<std::string> namen;
    HDC dc = GetDC(nullptr);
    if (dc == nullptr) { return namen; }
    LOGFONTW lf{};
    lf.lfCharSet = DEFAULT_CHARSET;
    EnumFontFamiliesExW(
        dc, &lf,
        [](const LOGFONTW* l, const TEXTMETRICW*, DWORD, LPARAM p) -> int {
            if (l->lfFaceName[0] != L'@') { reinterpret_cast<std::vector<std::string>*>(p)->push_back(toUtf8(l->lfFaceName)); }
            return 1;
        },
        reinterpret_cast<LPARAM>(&namen), 0);
    ReleaseDC(nullptr, dc);
    std::sort(namen.begin(), namen.end(), [](const std::string& a, const std::string& b) {
        return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), [](char x, char y) {
            return std::tolower(static_cast<unsigned char>(x)) < std::tolower(static_cast<unsigned char>(y));
        });
    });
    namen.erase(std::unique(namen.begin(), namen.end()), namen.end());
    return namen;
}

std::string schriftDatei(const std::string& familie, bool fett, bool kursiv) {
    std::wstring name = toWide(familie);
    if (fett) { name += L" Bold"; }
    if (kursiv) { name += L" Italic"; }
    const std::wstring schluessel[2] = {name + L" (TrueType)", name + L" (OpenType)"};
    for (HKEY wurzel : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER}) {
        HKEY k = nullptr;
        if (RegOpenKeyExW(wurzel, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts", 0, KEY_READ, &k) != ERROR_SUCCESS) { continue; }
        for (const std::wstring& s : schluessel) {
            wchar_t wert[MAX_PATH] = {};
            DWORD groesse = sizeof(wert);
            DWORD typ = 0;
            if (RegQueryValueExW(k, s.c_str(), nullptr, &typ, reinterpret_cast<BYTE*>(wert), &groesse) == ERROR_SUCCESS && typ == REG_SZ) {
                RegCloseKey(k);
                std::wstring pfad = wert;
                if (pfad.find(L'\\') == std::wstring::npos) {   // nur der Dateiname: im Fonts-Ordner
                    wchar_t ordner[MAX_PATH] = {};
                    GetWindowsDirectoryW(ordner, MAX_PATH);
                    pfad = std::wstring(ordner) + L"\\Fonts\\" + pfad;
                }
                return toUtf8(pfad);
            }
        }
        RegCloseKey(k);
    }
    return {};
}

bool befehlStarten(const std::string& befehlszeile) {
    std::wstring zeile = toWide(befehlszeile);
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    // Q_Exec( 0, command, 0, bCreateConsole = true, waitfor = false )
    if (CreateProcessW(nullptr, zeile.data(), nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, nullptr, &si, &pi) == 0) { return false; }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

bool openGlTreiber(std::string& vendor, std::string& renderer, std::string& version, std::string& erweiterungen) {
    // opengl32.dll erst hier laden: das Programm selbst zeichnet mit Direct3D 11
    HMODULE gl = LoadLibraryW(L"opengl32.dll");
    if (gl == nullptr) { return false; }
    using CreateFn = HGLRC(WINAPI*)(HDC);
    using MakeFn = BOOL(WINAPI*)(HDC, HGLRC);
    using DeleteFn = BOOL(WINAPI*)(HGLRC);
    using StringFn = const unsigned char*(WINAPI*)(unsigned int);
    const auto erzeuge = reinterpret_cast<CreateFn>(reinterpret_cast<void*>(GetProcAddress(gl, "wglCreateContext")));
    const auto mache = reinterpret_cast<MakeFn>(reinterpret_cast<void*>(GetProcAddress(gl, "wglMakeCurrent")));
    const auto loesche = reinterpret_cast<DeleteFn>(reinterpret_cast<void*>(GetProcAddress(gl, "wglDeleteContext")));
    const auto text = reinterpret_cast<StringFn>(reinterpret_cast<void*>(GetProcAddress(gl, "glGetString")));
    bool ok = false;
    if (erzeuge != nullptr && mache != nullptr && loesche != nullptr && text != nullptr) {
        WNDCLASSW wc{};
        wc.style = CS_OWNDC;
        wc.lpfnWndProc = DefWindowProcW;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"jkstudio_glinfo";
        RegisterClassW(&wc);
        HWND w = CreateWindowExW(0, wc.lpszClassName, L"", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, wc.hInstance, nullptr);
        if (w != nullptr) {
            HDC dc = GetDC(w);
            PIXELFORMATDESCRIPTOR pfd{};
            pfd.nSize = sizeof(pfd);
            pfd.nVersion = 1;
            pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
            pfd.iPixelType = PFD_TYPE_RGBA;
            pfd.cColorBits = 32;
            pfd.cDepthBits = 24;
            pfd.cStencilBits = 8;
            const int fmt = ChoosePixelFormat(dc, &pfd);
            if (fmt != 0 && SetPixelFormat(dc, fmt, &pfd) != FALSE) {
                HGLRC rc = erzeuge(dc);
                if (rc != nullptr && mache(dc, rc) != FALSE) {
                    auto lies = [&](unsigned int name) {
                        const unsigned char* t = text(name);
                        return t != nullptr ? std::string(reinterpret_cast<const char*>(t)) : std::string();
                    };
                    vendor = lies(0x1F00);         // GL_VENDOR
                    renderer = lies(0x1F01);       // GL_RENDERER
                    version = lies(0x1F02);        // GL_VERSION
                    erweiterungen = lies(0x1F03);  // GL_EXTENSIONS
                    ok = !vendor.empty();
                    mache(nullptr, nullptr);
                }
                if (rc != nullptr) { loesche(rc); }
            }
            ReleaseDC(w, dc);
            DestroyWindow(w);
        }
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
    }
    FreeLibrary(gl);
    return ok;
}

namespace {
struct FensterSuche {
    DWORD pid = 0;
    HWND fenster = nullptr;
};
BOOL CALLBACK fensterDesProzesses(HWND w, LPARAM l) {
    auto* s = reinterpret_cast<FensterSuche*>(l);
    DWORD p = 0;
    GetWindowThreadProcessId(w, &p);
    if (p == s->pid && IsWindowVisible(w) != FALSE && GetWindow(w, GW_OWNER) == nullptr) {
        s->fenster = w;
        return FALSE;
    }
    return TRUE;
}
void tasteSenden(HWND w, UINT vk, bool runter) {
    const UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    LPARAM l = 1 | static_cast<LPARAM>(scan << 16);
    if (!runter) { l |= (1LL << 30) | (1LL << 31); }
    PostMessageW(w, runter ? WM_KEYDOWN : WM_KEYUP, vk, l);
}
}  // namespace

bool spielKonsolenBefehl(unsigned long pid, const std::string& befehl) {
    FensterSuche s;
    s.pid = static_cast<DWORD>(pid);
    EnumWindows(fensterDesProzesses, reinterpret_cast<LPARAM>(&s));
    if (s.fenster == nullptr) { return false; }
    auto konsole = [&] {   // Shift+Esc (OpenJK CL_KeyDownEvent)
        tasteSenden(s.fenster, VK_SHIFT, true);
        tasteSenden(s.fenster, VK_ESCAPE, true);
        tasteSenden(s.fenster, VK_ESCAPE, false);
        tasteSenden(s.fenster, VK_SHIFT, false);
    };
    konsole();
    for (const char c : std::string(1, static_cast<char>(92)) + befehl) {   // fuehrender Backslash: ausdruecklich ein Befehl (Console_Key), auch im MP
        PostMessageW(s.fenster, WM_CHAR, static_cast<WPARAM>(static_cast<unsigned char>(c)), 1);
    }
    tasteSenden(s.fenster, VK_RETURN, true);
    tasteSenden(s.fenster, VK_RETURN, false);
    konsole();
    return true;
}

bool prozessLaeuft(unsigned long pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
    if (h == nullptr) { return false; }
    DWORD code = 0;
    const bool laeuft = GetExitCodeProcess(h, &code) != FALSE && code == STILL_ACTIVE;
    CloseHandle(h);
    return laeuft;
}

// TEMPO8 (gui/karte_tempo8.h): der aufrufende Faden laeuft unter den anderen des Programms - Arbeitsfaeden, die im Hintergrund lesen,
// nehmen dem Hauptfaden (dem Fenster) keine Zeit
void fadenUnterNormal() { (void)SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); }

}  // namespace bhed::platform
