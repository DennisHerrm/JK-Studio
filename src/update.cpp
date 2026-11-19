// update.cpp - siehe update.h
#include "bhed/update.h"
#include "bhed/json.h"

#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>

namespace bhed::update {
namespace {

// --- Der JSON-Leser ---------------------------------------------------------
//
// Gebraucht werden nur ein paar Felder einer GitHub-Antwort. Der Leser stand
// bis rc600 hier; seit rc601 (Paket tour) liegt er in bhed/json.h, weil auch
// die Tutorials im Programm JSON lesen.
using Wert = ::bhed::json::Wert;

std::string klein(std::string s) {
    for (char& c : s) { c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    return s;
}

}  // namespace

bool parseRelease(const std::string& json, Release& out, std::string* fehler) {
    out = Release{};
    Wert w;
    if (!::bhed::json::lies(json, w) || w.art != Wert::Art::Objekt) {
        if (fehler != nullptr) { *fehler = "Antwort ist kein gueltiges JSON-Objekt"; }
        return false;
    }
    out.tag = w.textVon("tag_name");
    out.name = w.textVon("name");
    out.body = w.textVon("body");
    out.htmlUrl = w.textVon("html_url");
    if (const Wert* a = w.feld("assets"); a != nullptr && a->art == Wert::Art::Liste) {
        for (const Wert& e : a->liste) {
            if (e.art != Wert::Art::Objekt) { continue; }
            Asset as;
            as.name = e.textVon("name");
            as.apiUrl = e.textVon("url");
            as.downloadUrl = e.textVon("browser_download_url");
            if (const Wert* g = e.feld("size"); g != nullptr && g->art == Wert::Art::Zahl) {
                as.size = static_cast<long long>(g->zahl);
            }
            out.assets.push_back(std::move(as));
        }
    }
    if (out.tag.empty()) {
        if (fehler != nullptr) {
            // GitHub schickt bei Fehlern {"message": "..."} - das ist die beste Auskunft.
            const std::string m = w.textVon("message");
            *fehler = m.empty() ? std::string("Antwort ohne tag_name") : m;
        }
        return false;
    }
    return true;
}

int rcNummer(const std::string& s) {
    const std::string k = klein(s);
    const std::size_t p = k.rfind("rc");
    if (p == std::string::npos) { return -1; }
    std::size_t i = p + 2;
    if (i >= k.size() || std::isdigit(static_cast<unsigned char>(k[i])) == 0) { return -1; }
    int n = 0;
    while (i < k.size() && std::isdigit(static_cast<unsigned char>(k[i])) != 0 && n < 100000000) {
        n = n * 10 + (k[i] - '0');
        ++i;
    }
    return n;
}

bool istNeuer(const std::string& tag, const std::string& lokal) {
    const int a = rcNummer(tag);
    const int b = rcNummer(lokal);
    return a >= 0 && b >= 0 && a > b;
}

const Asset* zipAsset(const Release& r) {
    for (const Asset& a : r.assets) {
        const std::string n = klein(a.name);
        if (n.size() > 4 && n.compare(n.size() - 4, 4, ".zip") == 0) { return &a; }
    }
    return nullptr;
}

std::string gemeinsamerOrdner(const std::vector<std::string>& eintraege) {
    std::string ober;
    for (const std::string& e : eintraege) {
        const std::size_t s = e.find('/');
        if (s == std::string::npos) { return {}; }   // eine Datei ganz oben: kein gemeinsamer Ordner
        const std::string o = e.substr(0, s + 1);
        if (ober.empty()) {
            ober = o;
        } else if (o != ober) {
            return {};
        }
    }
    return ober;
}

// --- P4 (Codepruefung 19.11.): Namen, bevor sie Pfade werden -----------------
//
// Streng wie MultiByteToWideChar mit MB_ERR_INVALID_CHARS, damit ein Name, der
// hier durchgeht, beim Umwandeln in einen Pfad (fs::path aus std::u8string)
// nicht mehr werfen kann.
bool nameSauber(const std::string& s) {
    if (s.empty()) { return false; }
    const std::size_t n = s.size();
    std::size_t i = 0;
    while (i < n) {
        const unsigned c = static_cast<unsigned char>(s[i]);
        if (c < 0x20U || c == 0x7FU || c == 0x3AU) { return false; }   // Steuerzeichen; ':' = Laufwerk oder Datenstrom
        if (c < 0x80U) {
            ++i;
            continue;
        }
        std::size_t folge = 0;
        unsigned zeichen = 0;
        if (c >= 0xC2U && c <= 0xDFU) {
            folge = 1;
            zeichen = c & 0x1FU;
        } else if (c >= 0xE0U && c <= 0xEFU) {
            folge = 2;
            zeichen = c & 0x0FU;
        } else if (c >= 0xF0U && c <= 0xF4U) {
            folge = 3;
            zeichen = c & 0x07U;
        } else {
            return false;   // Folgebyte ohne Anfang, ueberlange Form (C0, C1), ueber U+10FFFF (F5 bis FF)
        }
        if (n - i <= folge) { return false; }   // abgeschnitten
        for (std::size_t k = 1; k <= folge; ++k) {
            const unsigned f = static_cast<unsigned char>(s[i + k]);
            if ((f & 0xC0U) != 0x80U) { return false; }
            zeichen = (zeichen << 6U) | (f & 0x3FU);
        }
        if ((folge == 2 && zeichen < 0x800U) || (folge == 3 && zeichen < 0x10000U) || zeichen > 0x10FFFFU ||
            (zeichen >= 0xD800U && zeichen <= 0xDFFFU) || zeichen < 0xA0U) {
            return false;   // ueberlang, ausserhalb, Haelfte eines Ersatzpaars, Steuerzeichen U+0080 bis U+009F
        }
        i += folge + 1;
    }
    return true;
}

bool istDateiName(const std::string& s) {
    return nameSauber(s) && s.find_first_of("/\\") == std::string::npos && s != "." && s != "..";
}

std::string nameZumZeigen(const std::string& s) {
    std::string aus;
    for (std::size_t i = 0; i < s.size() && i < 120; ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        aus.push_back(c >= 0x20U && c < 0x7FU ? s[i] : '?');
    }
    return aus;
}

std::string zielImOrdner(const std::string& eintrag, const std::string& oberOrdner) {
    std::string p = eintrag;
    for (char& c : p) {
        if (c == '\\') { c = '/'; }
    }
    if (!oberOrdner.empty() && p.compare(0, oberOrdner.size(), oberOrdner) == 0) {
        p = p.substr(oberOrdner.size());
    }
    if (p.empty() || p.back() == '/') { return {}; }                    // ein Ordner
    if (p.front() == '/' || (p.size() > 1 && p[1] == ':')) { return {}; }   // absolut
    // P4: nur, was sicher ein Pfad wird - gueltiges UTF-8, keine Steuerzeichen, kein ':' (auch weiter hinten nicht:
    // "x.txt:strom" schriebe einen Datenstrom).
    if (!nameSauber(p)) { return {}; }
    // Kein ".." als Teil: ein Archiv darf nichts ausserhalb anfassen. P4: auch kein "." als Teil.
    std::size_t a = 0;
    while (a <= p.size()) {
        const std::size_t b = p.find('/', a);
        const std::string teil = p.substr(a, (b == std::string::npos ? p.size() : b) - a);
        if (teil == ".." || teil == "." || teil.empty()) { return {}; }
        if (b == std::string::npos) { break; }
        a = b + 1;
    }
    return p;
}

// --- rc601 release: was das Update mit einem Eintrag tut ------------------
//
// Bis rc600 stand in gui/update_win32.cpp: die laufende .exe ist der Eintrag,
// dessen DATEINAME ihrem gleicht - in welchem Ordner des Archivs auch immer.
// Das ging schief, sobald die .exe anders heisst als die im Zip: die
// eigenstaendige BehavEd-Remake-rcNNN-windows-x64.exe blieb alt, daneben lag
// eine neue behaved.exe, der Neustart (neustartWennVorgemerkt) startete die
// alte Datei, und das Update bot sich beim naechsten Start wieder an. Und
// eine behaved.exe in einem Unterordner des Zips haette die laufende ersetzt.
//
// Jetzt: das Programm des Zips ist "behaved.exe" ganz oben (oder ein Eintrag
// mit dem Namen der laufenden .exe, wie bisher) - es kommt an die Stelle der
// LAUFENDEN .exe, wie immer sie heisst. Laeuft sie eigenstaendig (kein
// data\base daneben), kommt nur sie: ihre Daten stecken im Programm
// (bhed/eingebaut.h), und data/ und handbuch/ - fast 600 Dateien - sollen
// nicht ungefragt neben einer .exe in "Downloads" landen.
Einspielen einspielenAls(const std::string& rel, const std::string& laufenderName, bool nurProgramm) {
    if (rel.empty()) { return Einspielen::Ueberspringen; }
    const bool obenAuf = rel.find('/') == std::string::npos;
    const std::string k = klein(rel);
    const std::string lauf = klein(laufenderName);
    const std::string neu = kProgramm;
    const std::string alt = kAltesProgramm;
    if (obenAuf && k == lauf) { return Einspielen::Programm; }
    // Stufe 8c: eine eigenstaendige .exe mit eigenem Namen bekommt jkstudio.exe;
    // die zweite Programmdatei ist dort nicht noetig.
    const bool eigenerName = lauf != neu && lauf != alt;
    if (obenAuf && k == neu && eigenerName) { return Einspielen::Programm; }
    if (obenAuf && k == alt && eigenerName) { return Einspielen::Ueberspringen; }
    return nurProgramm ? Einspielen::Ueberspringen : Einspielen::Datei;
}

}  // namespace bhed::update
