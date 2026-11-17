// programmordner.h - OFFEN613: der Ordner einer Datei aus ihrem vollen Pfad (platform::executableDirectory)
//
// Herkunft: eigener Code.
//
// Wozu: platform::executableDirectory() nimmt den Pfad der laufenden .exe (GetModuleFileNameW) und liefert ihren Ordner. Die
// Aufrufer haengen "\\datei" an oder verbinden mit std::filesystem ("ordner / datei"). Die Regel steht hier ohne Windows-Aufruf,
// damit der ctest programmordner sie pruefen kann (Wurzel eines Laufwerks, normaler Ordner, langer Pfad, UNC).
//
// Bis OFFEN613 schnitt executableDirectory() beim letzten Trenner ab. Fuer X:\jkstudio.exe (JK Studio direkt auf einen USB-Stick
// oder in die Wurzel eines Laufwerks entpackt; die Bildlaeufe des Handbuchs starten so) kam "X:" heraus - ohne Trenner der aktuelle
// Ordner auf X:, und std::filesystem machte aus "X:" / "datei" den Pfad "X:datei" relativ zu ihm: ke::ordnerAbsolut einen relativen
// Spielordner "X:../../Academy", main_win32.cpp die Marke "X:neustart_angekommen.txt", der Selbsttest M5b das Projekt
// "X:projekt_probe" (REST613).
#ifndef BHED_PROGRAMMORDNER_H
#define BHED_PROGRAMMORDNER_H

#include <cstddef>
#include <string>
#include <string_view>

namespace bhed {

// Der Ordner der Datei `datei` (voller Pfad, Trenner \ oder /): alles vor dem letzten Trenner. Bleibt davor nur eine
// Laufwerksangabe ("X:", "\\?\X:") oder nichts, gehoert der Trenner dazu: "X:\" ist die Wurzel des Laufwerks (wie
// std::filesystem::path::parent_path), "\\?\X:\" ebenso ("\\?\X:" allein waere das Geraet). Sonst ohne Trenner am Ende
// ("C:\Programme\JK Studio", "\\server\freigabe"). Ohne Trenner: "".
[[nodiscard]] inline std::wstring ordnerVon(std::wstring_view datei) {
    const std::size_t t = datei.find_last_of(L"\\/");
    if (t == std::wstring_view::npos) { return {}; }
    const bool wurzel = t == 0 || datei[t - 1] == L':';
    return std::wstring(datei.substr(0, wurzel ? t + 1 : t));
}

// `name` im Ordner `ordner` als Text, mit genau einem Trenner dazwischen: "C:\JK Studio" + "handbuch" = "C:\JK Studio\handbuch",
// "X:\" + "handbuch" = "X:\handbuch" (nicht "X:\\handbuch"). Fuer Aufrufer, die Text verbinden statt std::filesystem (Protokoll,
// Handbuch, Sicherungen) - ihr Pfad steht in Meldungen oder geht an andere Programme. Leerer Ordner: `name` allein.
[[nodiscard]] inline std::string imOrdner(std::string_view ordner, std::string_view name) {
    std::string s(ordner);
    if (!s.empty() && s.back() != '\\' && s.back() != '/') { s += '\\'; }
    s += name;
    return s;
}

}  // namespace bhed

#endif  // BHED_PROGRAMMORDNER_H
