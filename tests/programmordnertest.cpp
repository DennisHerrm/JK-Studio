// programmordnertest.cpp - OFFEN613 Punkt 2: der Ordner des Programms aus dem Pfad der .exe (bhed/programmordner.h).
//
// Liegt jkstudio.exe in der Wurzel eines Laufwerks (auf einen USB-Stick entpackt, oder ein Bildlauf mit seinem Laufordner als
// Laufwerk), muss der Ordner "X:\" sein: "X:" allein ist der aktuelle Ordner auf X:, und std::filesystem macht aus "X:" / "datei"
// den Pfad "X:datei" relativ zu ihm (ke::ordnerAbsolut: "X:../../Academy", die Marke neustart_angekommen.txt in main_win32.cpp,
// tempOrdner in app_karte_echtlicht.cpp). Die Faelle: Wurzel, normaler Ordner, langer Pfad (\\?\, ueber MAX_PATH), UNC.
// Fuer jeden Fall: der Ordner, "ordner / datei" ist ein absoluter Pfad im Ordner, und "ordner + \\datei" (so verbinden die meisten
// Aufrufer) meint dieselbe Datei.

#include "bhed/programmordner.h"
#include "bhed/utf8pfad.h"

#include <cstddef>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

namespace {

namespace fs = std::filesystem;

int g_fehler = 0;
int g_ok = 0;

std::string schmal(std::wstring_view w) {
    std::string s;
    for (const wchar_t c : w) { s += c < 128 ? static_cast<char>(c) : '?'; }
    return s;
}

void pruefe(bool ok, const std::string& was) {
    if (ok) {
        ++g_ok;
        return;
    }
    std::printf("FEHLER: %s\n", was.c_str());
    ++g_fehler;
}

// `datei` -> `soll`; dazu die Verbindungen der Aufrufer.
void fall(const char* name, const std::wstring& datei, const std::wstring& soll) {
    const std::wstring ordner = bhed::ordnerVon(datei);
    const std::string kopf = std::string(name) + ": " + schmal(datei);
    pruefe(ordner == soll, kopf + " -> \"" + schmal(ordner) + "\", erwartet \"" + schmal(soll) + "\"");
    if (soll.empty()) { return; }
    // std::filesystem: ordner / datei (ke::ordnerAbsolut, die Neustart-Marke, tempOrdner, die Selbsttests des Menue-Editors)
    const fs::path neben = fs::path(ordner) / L"neustart_angekommen.txt";
    pruefe(neben.is_absolute(), kopf + ": \"" + schmal(neben.native()) + "\" ist absolut");
    pruefe(neben.parent_path().lexically_normal() == fs::path(datei).parent_path().lexically_normal(),
           kopf + ": \"" + schmal(neben.native()) + "\" liegt neben der .exe");
    // ke::ordnerAbsolut: ein relativer Spielordner der Einstellungen gilt zum Programmordner
    const fs::path spiel = (fs::path(ordner) / L"../../Academy").lexically_normal();
    pruefe(spiel.is_absolute(), kopf + ": Spielordner ../../Academy -> \"" + schmal(spiel.native()) + "\" ist absolut");
    // Text: ordner + "\\datei" (handbuchOeffnen, das Protokoll, die meisten Selbsttests) - dieselbe Datei. In der Wurzel steht dann
    // ein doppelter Trenner ("X:\\datei"); Windows liest ihn als einen (Normalisierung der Pfade), lexically_normal ebenso.
    const fs::path text = fs::path(ordner + L"\\neustart_angekommen.txt");
    pruefe(text.lexically_normal() == neben.lexically_normal(),
           kopf + ": \"" + schmal(text.native()) + "\" ist dieselbe Datei wie \"" + schmal(neben.native()) + "\"");
}

// ZUSTAND Teil 2 (K1): es gibt EINE Herleitung des Programmordners (ordnerVon). OFFEN613 stellte platform::executableDirectory
// um; gui/main_win32.cpp hatte daneben eine zweite (exeDirectory: abgeschnitten am letzten Trenner) - fuer X:\jkstudio.exe kam
// "X:" heraus, der Datenordner wurde "X:data\base" (relativ zum Arbeitsordner auf X:), und mit einem anderen Arbeitsordner auf
// demselben Laufwerk fand das Programm data\base nicht. Die Probe liest die Quellen: wer den Pfad eines Moduls selbst am letzten
// Trenner abschneidet (find_last_of auf einem breiten Text), hat eine eigene Herleitung.
void eigeneHerleitungen(const fs::path& wurzel) {
    int dateien = 0;
    for (const char* ordner : {"gui", "starter", "src"}) {
        std::error_code ec;
        for (fs::recursive_directory_iterator it(wurzel / ordner, ec), ende; !ec && it != ende; it.increment(ec)) {
            const std::string endung = it->path().extension().string();
            if (!it->is_regular_file() || (endung != ".cpp" && endung != ".inc" && endung != ".h")) { continue; }
            ++dateien;
            std::ifstream f(it->path(), std::ios::binary);
            std::string zeile;
            for (int nr = 1; std::getline(f, zeile); ++nr) {
                const std::size_t kommentar = zeile.find("//");
                const std::string code = zeile.substr(0, kommentar);
                if (code.find("find_last_of(L\"\\\\/\")") != std::string::npos || code.find("find_last_of(L\"/\\\\\")") != std::string::npos) {
                    pruefe(false, "eigene Herleitung eines Ordners aus einem Modulpfad: " + it->path().generic_string() + ":" + std::to_string(nr) +
                                      " - bhed::ordnerVon nehmen (bhed/programmordner.h)");
                }
            }
        }
    }
    pruefe(dateien > 300, "Quellen gelesen (" + std::to_string(dateien) + " Dateien unter gui, starter, src)");
}

}  // namespace

// PRUEF2111: bhed::utf8Pfad (utf8pfad.h) nimmt jeden Text - kein gueltiges UTF-8 gilt Byte fuer Byte als Latin-1 (rc608 Teil 3b). Die
// Pruefung liess Folgen durch, die nur wie UTF-8 aussehen: ein halbes Ersatzpaar (ED A0 80, so schreibt src/json.cpp "\ud800"),
// ueberlange Formen (E0 80 AF, F0 80 80 AF), ueber U+10FFFF (F4 90 80 80). Daraus baute sie den Pfad als UTF-8, und std::filesystem
// warf std::system_error - an 377 Stellen, auch mit Namen aus Archiven und Dateien.
void utf8PfadFaelle() {
    struct Fall {
        const char* name;
        std::string text;
        std::wstring soll;
    };
    const Fall faelle[] = {
        {"gueltig (ae, Euro, Emoji)", "\xC3\xA4\xE2\x82\xAC\xF0\x9F\x98\x80", L"\u00E4\u20AC\U0001F600"},
        {"halbes Ersatzpaar ED A0 80", "a\xED\xA0\x80", L"a\u00ED\u00A0\u0080"},
        {"ueberlang E0 80 AF", "\xE0\x80\xAF", L"\u00E0\u0080\u00AF"},
        {"ueberlang F0 80 80 AF", "\xF0\x80\x80\xAF", L"\u00F0\u0080\u0080\u00AF"},
        {"ueber U+10FFFF F4 90 80 80", "\xF4\x90\x80\x80", L"\u00F4\u0090\u0080\u0080"},
        {"abgeschnitten E2 82", "\xE2\x82", L"\u00E2\u0082"},
    };
    for (const Fall& f : faelle) {
        try {
            const fs::path p = bhed::utf8Pfad(f.text);
            pruefe(p.wstring() == f.soll, std::string("utf8Pfad ") + f.name + ": " + schmal(p.wstring()));
        } catch (const std::exception& e) {
            pruefe(false, std::string("utf8Pfad ") + f.name + " warf: " + e.what());
        }
    }
}

int main(int argc, char** argv) {
    if (argc > 1) { eigeneHerleitungen(fs::path(argv[1])); }
    utf8PfadFaelle();
    // Wurzel eines Laufwerks (der Fund aus REST613: Bildlauf von X:\jkstudio.exe, M5b "X:projekt_probe")
    fall("Wurzel", L"X:\\jkstudio.exe", L"X:\\");
    fall("Wurzel mit /", L"X:/jkstudio.exe", L"X:/");
    // normaler Ordner
    fall("Ordner", L"C:\\Programme\\JK Studio\\jkstudio.exe", L"C:\\Programme\\JK Studio");
    fall("Ordner tief", L"D:\\a\\b\\c\\jkstudio.exe", L"D:\\a\\b\\c");
    // langer Pfad: GetModuleFileNameW liefert ihn mit \\?\ (ueber MAX_PATH), auch in der Wurzel
    std::wstring lang = L"\\\\?\\C:";
    for (int i = 0; i < 30; ++i) { lang += L"\\ordner_mit_langem_namen_" + std::to_wstring(i); }
    pruefe(lang.size() > 260, "langer Pfad ueber MAX_PATH");
    fall("lang", lang + L"\\jkstudio.exe", lang);
    fall("lang Wurzel", L"\\\\?\\X:\\jkstudio.exe", L"\\\\?\\X:\\");
    // UNC: die Freigabe ist ein Ordner wie jeder andere ("\\server\freigabe" / datei = "\\server\freigabe\datei")
    fall("UNC", L"\\\\server\\freigabe\\jkstudio.exe", L"\\\\server\\freigabe");
    fall("UNC Ordner", L"\\\\server\\freigabe\\JK Studio\\jkstudio.exe", L"\\\\server\\freigabe\\JK Studio");
    fall("UNC lang", L"\\\\?\\UNC\\server\\freigabe\\jkstudio.exe", L"\\\\?\\UNC\\server\\freigabe");
    // ohne Trenner (kommt von GetModuleFileNameW nicht vor): kein Ordner
    fall("ohne Trenner", L"jkstudio.exe", L"");
    // imOrdner: Text-Verbindung mit genau einem Trenner (handbuchOeffnen, das Protokoll, die Sicherungen, tour.cpp)
    const auto im = [](const char* ordner, const char* name, const char* soll) {
        const std::string ist = bhed::imOrdner(ordner, name);
        pruefe(ist == soll, std::string("imOrdner(\"") + ordner + "\", \"" + name + "\") = \"" + ist + "\", erwartet \"" + soll + "\"");
    };
    im("X:\\", "handbuch", "X:\\handbuch");
    im("X:/", "jkstudio.log", "X:/jkstudio.log");
    im("C:\\Programme\\JK Studio", "handbuch", "C:\\Programme\\JK Studio\\handbuch");
    im("C:\\Programme\\JK Studio\\", "backup/probe", "C:\\Programme\\JK Studio\\backup/probe");
    im("\\\\server\\freigabe", "zweite", "\\\\server\\freigabe\\zweite");
    im("", "handbuch", "handbuch");
    std::printf("programmordner: %d OK, %d FEHLER\n", g_ok, g_fehler);
    return g_fehler == 0 ? 0 : 1;
}
