// programmordnertest.cpp - OFFEN613 Punkt 2: der Ordner des Programms aus dem Pfad der .exe (bhed/programmordner.h).
//
// Liegt jkstudio.exe in der Wurzel eines Laufwerks (auf einen USB-Stick entpackt, oder ein Bildlauf mit seinem Laufordner als
// Laufwerk), muss der Ordner "X:\" sein: "X:" allein ist der aktuelle Ordner auf X:, und std::filesystem macht aus "X:" / "datei"
// den Pfad "X:datei" relativ zu ihm (ke::ordnerAbsolut: "X:../../Academy", die Marke neustart_angekommen.txt in main_win32.cpp,
// tempOrdner in app_karte_echtlicht.cpp). Die Faelle: Wurzel, normaler Ordner, langer Pfad (\\?\, ueber MAX_PATH), UNC.
// Fuer jeden Fall: der Ordner, "ordner / datei" ist ein absoluter Pfad im Ordner, und "ordner + \\datei" (so verbinden die meisten
// Aufrufer) meint dieselbe Datei.

#include "bhed/programmordner.h"

#include <cstdio>
#include <filesystem>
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

}  // namespace

int main() {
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
