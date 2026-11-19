// updatetest.cpp - der Auto-Updater ohne Netz (siehe update.h)
#include <cstdio>
#include <string>

#include "bhed/update.h"

void echtheitsproben(void (*expect)(const char*, bool));   // updatetest_echtheit.cpp (Stufe 8d)
void deltaproben(void (*expect)(const char*, bool));      // updatetest_delta.cpp (REL-TEMPO)
void namenproben(void (*expect)(const char*, bool));      // updatetest_delta.cpp (P4: Namen, bevor sie Pfade werden)

namespace {

int fehler = 0;

void expect(const char* was, bool ok) {
    std::printf("  %s  %s\n", ok ? "ok  " : "FEHL", was);
    if (!ok) { ++fehler; }
}

}  // namespace

int main() {
    using namespace bhed::update;

    // --- Eine Antwort, gebaut wie die von /releases/latest ---------------
    const std::string json = R"({
  "url": "https://api.github.com/repos/DennisHerrm/BehavEd-Remake/releases/1",
  "html_url": "https://github.com/DennisHerrm/BehavEd-Remake/releases/tag/v1.0.0-rc570",
  "tag_name": "v1.0.0-rc570",
  "name": "BehavEd-Remake 1.0.0-rc570",
  "draft": false, "prerelease": false, "id": 123456789,
  "author": {"login": "DennisHerrm", "site_admin": false, "nested": {"a": [1, 2, {"b": null}]}},
  "assets": [
    {"url": "https://api.github.com/repos/DennisHerrm/BehavEd-Remake/releases/assets/11",
     "name": "notes.txt", "size": 12, "browser_download_url": "https://github.com/x/notes.txt"},
    {"url": "https://api.github.com/repos/DennisHerrm/BehavEd-Remake/releases/assets/22",
     "name": "BehavEd-Remake-rc570.ZIP", "size": 2032686,
     "browser_download_url": "https://github.com/DennisHerrm/BehavEd-Remake/releases/download/v1.0.0-rc570/BehavEd-Remake-rc570.zip"}
  ],
  "body": "Neu:\r\n- \u00c4nderung \"mit\" Zeichen \\ und \ud83e\udd16\n"
})";
    Release r;
    std::string f;
    expect("JSON: gelesen", parseRelease(json, r, &f));
    expect("JSON: tag_name", r.tag == "v1.0.0-rc570");
    expect("JSON: name und html_url",
           r.name == "BehavEd-Remake 1.0.0-rc570" && r.htmlUrl.find("/tag/v1.0.0-rc570") != std::string::npos);
    expect("JSON: zwei Dateien, Groesse", r.assets.size() == 2 && r.assets[1].size == 2032686);
    expect("JSON: Notizen mit Escapes (Umlaut, Anfuehrung, Backslash, Emoji)",
           r.body.find("\xC3\x84nderung \"mit\" Zeichen \\ und \xF0\x9F\xA4\x96") != std::string::npos);
    const Asset* z = zipAsset(r);
    expect("zipAsset: das .zip (Grossschreibung egal), nicht die .txt",
           z != nullptr && z->name == "BehavEd-Remake-rc570.ZIP" && z->apiUrl.find("/assets/22") != std::string::npos);

    Release leer;
    std::string meldung;
    expect("JSON: GitHub-Fehler {message} -> false mit Meldung",
           !parseRelease(R"({"message": "Not Found", "documentation_url": "x"})", leer, &meldung) &&
               meldung == "Not Found");
    expect("JSON: kaputt -> false", !parseRelease(R"({"tag_name": "v1", )", leer));
    expect("JSON: Liste statt Objekt -> false", !parseRelease("[1,2]", leer));

    // --- Fassungen ---------------------------------------------------------
    expect("rcNummer: v1.0.0-rc568 -> 568", rcNummer("v1.0.0-rc568") == 568);
    expect("rcNummer: rc568 -> 568", rcNummer("rc568") == 568);
    expect("rcNummer: RC12 -> 12", rcNummer("RC12") == 12);
    expect("rcNummer: ohne rc -> -1", rcNummer("v1.0.0") == -1 && rcNummer("rcx") == -1);
    expect("istNeuer: rc570 > rc568", istNeuer("v1.0.0-rc570", "rc568"));
    expect("istNeuer: gleich ist nicht neuer", !istNeuer("v1.0.0-rc568", "rc568"));
    expect("istNeuer: aelter ist nicht neuer", !istNeuer("v1.0.0-rc500", "rc568"));
    expect("istNeuer: ohne Nummer nie", !istNeuer("latest", "rc568") && !istNeuer("v1.0.0-rc570", "dev"));

    // --- Wohin die Dateien gehoeren ---------------------------------------
    const std::string ober = gemeinsamerOrdner({"BehavEd-Remake/behaved.exe", "BehavEd-Remake/data/base/anims.h"});
    expect("gemeinsamerOrdner: BehavEd-Remake/", ober == "BehavEd-Remake/");
    expect("gemeinsamerOrdner: keiner, wenn eine Datei oben liegt",
           gemeinsamerOrdner({"behaved.exe", "data/x.h"}).empty());
    expect("zielImOrdner: Ordner abgestreift",
           zielImOrdner("BehavEd-Remake/data/base/anims.h", ober) == "data/base/anims.h" &&
               zielImOrdner("BehavEd-Remake/behaved.exe", ober) == "behaved.exe");
    expect("zielImOrdner: ein Ordnereintrag wird uebersprungen", zielImOrdner("BehavEd-Remake/data/", ober).empty());
    expect("zielImOrdner: .. wird abgewiesen",
           zielImOrdner("BehavEd-Remake/../evil.exe", ober).empty() &&
               zielImOrdner("data/../../x", "").empty());
    expect("zielImOrdner: absolute Pfade werden abgewiesen",
           zielImOrdner("/abs/x", "").empty() && zielImOrdner("C:/Windows/x.dll", "").empty());
    expect("zielImOrdner: Backslashes werden zu /", zielImOrdner("data\\base\\x.h", "") == "data/base/x.h");
    // P4 (Codepruefung 19.11.): was kein sicherer Pfad wird, ist kein Ziel - der Name wird geprueft, bevor er ein Pfad wird
    expect("zielImOrdner: kein UTF-8, halbe Ersatzpaare und ueberlange Formen werden abgewiesen",
           zielImOrdner(std::string("data/kein\xff") + "utf8.txt", "").empty() &&
               zielImOrdner(std::string("data/halb\xed\xa0\x80") + ".txt", "").empty() &&
               zielImOrdner(std::string("data/lang\xc0\xaf") + ".txt", "").empty());
    expect("zielImOrdner: Steuerzeichen, ':' (Laufwerk, Datenstrom) und '.' als Teil werden abgewiesen",
           zielImOrdner("data/steuer\x01.txt", "").empty() && zielImOrdner("data/x.txt:strom", "").empty() &&
               zielImOrdner("data/C:/x.txt", "").empty() && zielImOrdner("data/./x.txt", "").empty());
    expect("istDateiName: reine Dateinamen, auch mit Leerzeichen, Umlaut und CJK",
           istDateiName("JK-Studio-rc613-windows-x64.zip") && istDateiName("SHA256SUMS.txt.sig") &&
               istDateiName(std::string("JK Studio \xc3\xbc") + "ber.zip") && istDateiName(std::string("\xe6\x97\xa5\xe6\x9c\xac") + ".zip"));
    expect("istDateiName weist ab: leer, '.', '..', Trenner, Laufwerk, Datenstrom, Steuerzeichen, kein UTF-8",
           !istDateiName("") && !istDateiName(".") && !istDateiName("..") && !istDateiName("a/b.zip") && !istDateiName("a\\b.zip") &&
               !istDateiName("..\\b.zip") && !istDateiName("C:b.zip") && !istDateiName("b.zip:strom") && !istDateiName("b\n.zip") &&
               !istDateiName(std::string("b\x7f") + ".zip") && !istDateiName(std::string("b\xc2\x85") + ".zip") &&
               !istDateiName(std::string("b\xff") + ".zip") && !istDateiName(std::string("b\xed\xa0\x80") + ".zip") &&
               !istDateiName(std::string("b\xe2\x82")) && !istDateiName(std::string("b\xf4\x90\x80\x80") + ".zip"));
    expect("nameZumZeigen: nur druckbares ASCII, hoechstens 120 Zeichen",
           nameZumZeigen(std::string("a\x01") + "b\xff" + "c") == "a?b?c" && nameZumZeigen(std::string(300, 'x')).size() == 120);
    expect("zielImOrdner: Umlaute, CJK und Leerzeichen in gueltigem UTF-8 bleiben",
           zielImOrdner(std::string("data/\xc3\xbc") + "ber uns.txt", "") == std::string("data/\xc3\xbc") + "ber uns.txt" &&
               zielImOrdner(std::string("data/\xe6\x97\xa5\xe6\x9c\xac") + ".txt", "") == std::string("data/\xe6\x97\xa5\xe6\x9c\xac") + ".txt");

    // --- rc601 release: die Dateien eines Releases aus der CI -------------
    //
    // .github/workflows/release.yml haengt GENAU ein .zip an, dazu die
    // eigenstaendige .exe und SHA256SUMS.txt. Die installierten Updater
    // (rc570-rc600) nehmen das erste .zip - .exe und Pruefsummen duerfen sie
    // nicht verwirren, und die Marke muss weiter "rc" enthalten.
    const std::string ci = R"({"tag_name": "v1.0.0-rc601", "name": "BehavEd-Remake 1.0.0-rc601", "assets": [
    {"url": "https://api.github.com/repos/DennisHerrm/BehavEd-Remake/releases/assets/1",
     "name": "BehavEd-Remake-rc601-windows-x64.exe", "size": 9000000,
     "browser_download_url": "https://github.com/DennisHerrm/BehavEd-Remake/releases/download/v1.0.0-rc601/BehavEd-Remake-rc601-windows-x64.exe"},
    {"url": "https://api.github.com/repos/DennisHerrm/BehavEd-Remake/releases/assets/2",
     "name": "SHA256SUMS.txt", "size": 200,
     "browser_download_url": "https://github.com/DennisHerrm/BehavEd-Remake/releases/download/v1.0.0-rc601/SHA256SUMS.txt"},
    {"url": "https://api.github.com/repos/DennisHerrm/BehavEd-Remake/releases/assets/3",
     "name": "BehavEd-Remake-rc601-windows-x64.zip", "size": 14000000,
     "browser_download_url": "https://github.com/DennisHerrm/BehavEd-Remake/releases/download/v1.0.0-rc601/BehavEd-Remake-rc601-windows-x64.zip"}
  ]})";
    Release rc601;
    expect("CI-Release: gelesen, drei Dateien", parseRelease(ci, rc601) && rc601.assets.size() == 3);
    const Asset* z601 = zipAsset(rc601);
    expect("CI-Release: zipAsset nimmt das -windows-x64.zip, nicht die .exe",
           z601 != nullptr && z601->name == "BehavEd-Remake-rc601-windows-x64.zip");
    expect("CI-Release: rcNummer(v1.0.0-rc601) = 601, neuer als rc600",
           rcNummer(rc601.tag) == 601 && istNeuer(rc601.tag, "rc600"));

    // --- rc601 release: das Programm im Archiv auf die LAUFENDE .exe -------
    //
    // Bis rc600 war die laufende .exe der Eintrag mit IHREM Dateinamen. Die
    // eigenstaendige .exe heisst aber BehavEd-Remake-rcNNN-windows-x64.exe,
    // das Zip bringt behaved.exe: das Update legte eine zweite behaved.exe
    // daneben, startete die alte Datei neu und bot sich beim naechsten Start
    // wieder an. Und ohne data\base daneben schuettete es data/ und handbuch/
    // (fast 600 Dateien) neben die .exe - etwa in "Downloads".
    const std::string eigen = "BehavEd-Remake-rc600-windows-x64.exe";
    expect("einspielenAls: behaved.exe -> die laufende behaved.exe (wie bisher)",
           einspielenAls("behaved.exe", "behaved.exe", false) == Einspielen::Programm);
    expect("einspielenAls: Gross-/Kleinschreibung egal",
           einspielenAls("behaved.exe", "BehavEd.EXE", false) == Einspielen::Programm);
    // Stufe 8c: das Programm heisst jkstudio.exe; eine eigenstaendige .exe mit eigenem
    // Namen bekommt jkstudio.exe, behaved.exe (die Uebergangs-Kopie fuer die alten
    // Updater) entfaellt dort.
    expect("einspielenAls: eigenstaendige .exe -> jkstudio.exe an ihre Stelle",
           einspielenAls("jkstudio.exe", eigen, true) == Einspielen::Programm &&
               einspielenAls("JKStudio.EXE", eigen, false) == Einspielen::Programm);
    expect("einspielenAls: eigenstaendige .exe -> behaved.exe nicht (genau ein Programm)",
           einspielenAls("behaved.exe", eigen, true) == Einspielen::Ueberspringen &&
               einspielenAls("behaved.exe", eigen, false) == Einspielen::Ueberspringen);
    expect("einspielenAls: ein Eintrag mit dem Namen der laufenden .exe bleibt das Programm",
           einspielenAls(eigen, eigen, true) == Einspielen::Programm);
    expect("einspielenAls: eigenstaendig -> data/ und handbuch/ NICHT neben die .exe",
           einspielenAls("data/base/behaved.bhc", eigen, true) == Einspielen::Ueberspringen &&
               einspielenAls("handbuch/index.html", eigen, true) == Einspielen::Ueberspringen);
    expect("einspielenAls: mit data\\base daneben -> data/ und handbuch/ ersetzen",
           einspielenAls("data/base/behaved.bhc", "behaved.exe", false) == Einspielen::Datei &&
               einspielenAls("handbuch/index.html", eigen, false) == Einspielen::Datei);
    expect("einspielenAls: eine behaved.exe in einem Unterordner ist nicht das Programm",
           einspielenAls("tools/behaved.exe", "behaved.exe", false) == Einspielen::Datei);
    expect("einspielenAls: leer -> ueberspringen", einspielenAls("", "behaved.exe", false) == Einspielen::Ueberspringen);

    // --- Stufe 8c: Umbenennung in JK Studio ---------------------------------
    expect("kRepo: das umbenannte Repository DennisHerrm/JK-Studio", std::string(kRepo) == "DennisHerrm/JK-Studio");
    expect("jkstudio.exe laeuft (Ordner): jkstudio.exe ist das Programm, behaved.exe eine Datei daneben",
           einspielenAls("jkstudio.exe", "jkstudio.exe", false) == Einspielen::Programm &&
               einspielenAls("behaved.exe", "jkstudio.exe", false) == Einspielen::Datei);
    expect("behaved.exe laeuft (Ordner, nach dem Uebergang): behaved.exe ist das Programm, jkstudio.exe eine Datei daneben",
           einspielenAls("behaved.exe", "behaved.exe", false) == Einspielen::Programm &&
               einspielenAls("jkstudio.exe", "behaved.exe", false) == Einspielen::Datei);
    expect("jkstudio.exe eigenstaendig unter ihrem Namen: Programm, nichts daneben",
           einspielenAls("jkstudio.exe", "jkstudio.exe", true) == Einspielen::Programm &&
               einspielenAls("behaved.exe", "jkstudio.exe", true) == Einspielen::Ueberspringen &&
               einspielenAls("data/base/behaved.bhc", "jkstudio.exe", true) == Einspielen::Ueberspringen);
    expect("ein Paket-Ordner JK-Studio/ wird abgestreift",
           gemeinsamerOrdner({"JK-Studio/jkstudio.exe", "JK-Studio/behaved.exe", "JK-Studio/data/base/behaved.bhc"}) == "JK-Studio/" &&
               zielImOrdner("JK-Studio/behaved.exe", "JK-Studio/") == "behaved.exe");
    expect("Marke v1.0.0-rc606 ist neuer als rc605 (die alten Updater vergleichen nur die rc-Nummer)",
           istNeuer("v1.0.0-rc606", "rc605") && istNeuer("v1.0.0-rc606", "rc604"));

    echtheitsproben(expect);
    deltaproben(expect);
    namenproben(expect);

    std::printf(fehler == 0 ? "\nalle Updateproben bestanden\n" : "\nFEHLGESCHLAGEN (%d)\n", fehler);
    return fehler == 0 ? 0 : 1;
}
