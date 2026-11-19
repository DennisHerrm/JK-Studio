# JK Studio

<img src="res/jkstudio_logo.png" alt="JK Studio" width="360">

**Mod tools for Jedi Knight: Jedi Academy and Jedi Outcast.**
Not affiliated with Lucasfilm, Disney or Raven Software.

JK Studio was called *BehavEd-Remake* up to rc605. It has three parts:

- **BehavEd** (scripts) – a remake of BehavEd, the ICARUS script editor from
  Raven's Jedi Academy SDK: open, edit and compile scripts (`.txt` / `.ibi`) –
  commands, macros and dialogs as in the original.
- **Preview** – BSP maps straight from the game archives, characters with
  animations, effects (`.efx`), sound, camera moves and an editable timeline;
  an ICARUS re-implementation (`src/ablauf.cpp`) plays cutscenes on the
  engine's 50 ms tick, the way the game does (Jedi Academy, Movie Duels,
  Jedi Outcast).
- **Map Editor** – menus, tools and shortcuts of NetRadiant-Custom, with the
  map compiler q3map2 built in (`bhed_q3map2.exe`), a build progress window,
  an optimizer for the game's limits, playing in the editor and a tutorial
  "Your first map".

Also: undo history, rolling backups, a built-in updater, English, German,
Chinese and Japanese, and a full guide with pictures, tutorials and search in
all four languages (Help → *Guide and tutorials*).

## Download

Download **[`JK-Studio-Starter.exe`](https://github.com/DennisHerrm/JK-Studio/releases/latest/download/JK-Studio-Starter.exe)**
(Windows 10/11, 64-bit, under **Assets** of the
[latest release](https://github.com/DennisHerrm/JK-Studio/releases/latest)),
put it into a folder of your own (for example *Documents*) and start it. It
downloads JK Studio into a `JK-Studio` folder next to it, checks the download,
starts the program and keeps it up to date – later updates load only what has
changed since your version. No administrator rights, nothing is installed
anywhere else. Start JK Studio with the starter or with `JK-Studio/jkstudio.exe`.

Without the starter: **`JK-Studio-rcNNN-windows-x64.zip`** from the same
release is the complete program. Unzip it (right-click → *Extract All…*) and
start `JK-Studio/jkstudio.exe`; keep it next to its `data` folder.
*Source code (zip)* and *Source code (tar.gz)* are for developers – they
contain no program.

Coming from BehavEd-Remake? It updates itself to JK Studio (Help → *Check for
updates…*). Your settings move along: on the first start JK Studio copies
`%APPDATA%\behaved` to `%APPDATA%\jkstudio` (the old folder stays). The zip
still contains `behaved.exe` – the same program – so old shortcuts keep working.

### Windows SmartScreen

JK Studio is **not code-signed** (a signing certificate costs several hundred
euros a year, which a free hobby project does not spend). Windows SmartScreen
therefore does not know the file yet and may warn the first time
("Windows protected your PC"). Click **More info → Run anyway** – but only for a
file you downloaded from the release page above and checked as described below.
The warning disappears by itself once enough people have started the same file.

### Verifying a download

Every release lists `SHA256SUMS.txt` with the checksums of all its files – the
starter, the zip, the manifest and the update deltas. In PowerShell, in the
folder with the download:

```
Get-FileHash .\JK-Studio-Starter.exe -Algorithm SHA256
```

The printed hash must equal the line for that file in `SHA256SUMS.txt`
(upper/lower case does not matter). The built-in updater does the same check
before it changes a single file, and refuses a download whose checksum does not
match (the starter too, and for an update delta also every single file against the
manifest, which is itself checked against `SHA256SUMS.txt`). Signatures are checked
only once a signing key is built into the program (`kSignaturSchluessel` in
`include/bhed/update.h`, empty so far); then the updater and the starter also require
`SHA256SUMS.txt.sig` and check it with that key. The releases are built from the
tagged source by GitHub Actions (`.github/workflows/release.yml`).

Add your Jedi Academy / Movie Duels / Jedi Outcast game folders under
**Edit → Game folders**. The program updates itself from here
(Help → *Check for updates…*).

The guide (`handbuch/` next to `jkstudio.exe`) explains every function and
walks through tutorials: a first cutscene, a walking figure, a ship on a ROFF
path, a mission of your own and your first map. It works offline; open it from
Help → *Guide and tutorials*. Its source is in `tools/handbuch/`.

## Building

Windows, Visual Studio 2026 (18) with C++, CMake.

```
git clone --recurse-submodules https://github.com/DennisHerrm/JK-Studio.git
cd JK-Studio
build.bat
```

Details and known pitfalls are in [BAUEN.md](BAUEN.md), the tests in
[TESTING.md](TESTING.md), the change log in [AENDERUNGEN.md](AENDERUNGEN.md)
(the developer documentation and code comments are in German).

Contributions: see [CONTRIBUTING.md](CONTRIBUTING.md). Security problems:
please report them privately as described in [SECURITY.md](SECURITY.md).

## Third-party content

The complete list with versions, licences and which program contains what is in
[THIRD-PARTY.md](THIRD-PARTY.md); the licence texts ship in `licenses/` of the zip.

- `imgui/` – [Dear ImGui](https://github.com/ocornut/imgui) (MIT), as a submodule.
- `third_party/minimp3.h` – minimp3 (CC0).
- `third_party/meshoptimizer/` – meshoptimizer 1.3 (MIT) by Arseny Kapoulkine,
  the simplifier behind *Generate detail levels* in the model tab.
- `third_party/xatlas/` – xatlas (MIT) by Jonathan Young, charts by shape for
  the UV tools.
- `third_party/g2c/` – an excerpt of G2C (GPL v2, `DennisHerrm/G2C-toolkit`):
  the dotXSI reader and the bone packing of a GLA.
- `third_party/quickhull/` – QuickHull by Antti Kuukka (public domain), unchanged
  from NetRadiant-Custom (`libs/quickhull`); the map editor uses it for
  Snap to Grid of brushes like NetRadiant-Custom.
- `third_party/q3map2/` – the map compiler q3map2 (GPL v2) from the
  NetRadiant-Custom tag 20260114, unchanged; built as `bhed_q3map2.exe` for the
  map editor's Build menu. Its libraries, unchanged release sources:
  `third_party/zlib/` zlib 1.3.1 (zlib), `third_party/libpng/` libpng 1.6.53
  (PNG Reference Library License v2), `third_party/libjpeg-turbo/`
  libjpeg-turbo 3.1.3 (IJG, BSD 3-clause, zlib), `third_party/libxml2/`
  libxml2 2.15.1 (MIT), `third_party/assimp/` assimp 6.0.2 (BSD 3-clause).
  Provenance, the licence of every part and what was left out are in
  [third_party/q3map2/README.md](third_party/q3map2/README.md).
- The JK Studio logo and icon (`res/jkstudio_logo.*`, `res/jkstudio_icon.svg`,
  `res/jkstudio.ico`) are shank's design; their lettering is made from the
  fonts Cinzel and Michroma (SIL Open Font License 1.1, texts in `licenses/`).
- `data/` contains files from the Jedi Academy SDK and from the original
  `BehavEd.exe` (images, the command description `behaved.bhc`, headers such as
  `Q3_Interface.h` and `anims.h`). These are the property of Raven Software /
  Activision.
- Code ported from [NetRadiant-Custom](https://github.com/Garux/netradiant-custom),
  GtkRadiant and q3map2 (GPL v2): the map editor core in `src/karte/` and
  `include/bhed/karte/`, and the map editor workspace in `gui/app_karte*.cpp`
  (menus, toolbars, shortcuts, layouts as NetRadiant-Custom). Each ported file
  names its NetRadiant-Custom source files and keeps their copyright lines (Id
  Software, Inc. and the GtkRadiant / NetRadiant contributors). The toolbar
  icons are our own drawings (`gui/karte_vektoricons.cpp`) that keep the
  meaning of NetRadiant-Custom's icons at the same places. The
  shortcut matching follows Qt 5 (QKeySequence, QWindowsKeyMapper::possibleKeys,
  LGPL), as NetRadiant-Custom uses it; the pane, toolbar and status bar sizes
  follow Qt 5.15's layout code (qGeomCalc, QSplitter, QToolBarLayout,
  QStatusBar; GPL v2/v3 or LGPL v3) in `src/karte/teiler.cpp`. The two
  placeholder textures `data/karte/bitmaps/notex.png` and `shadernotex.png`
  ("shader not found", "shader image missing") are NetRadiant-Custom's own
  (`setup/data/tools/bitmaps`, GPL v2). The Portal Viewer
  (`src/karte/portale.cpp`, `gui/app_karte_portale.cpp`) is ported from
  NetRadiant-Custom's prtview plugin (Geoffrey Dewan, Loki Software, LGPL 2.1
  or later), used here under GPL v2 as section 3 of the LGPL 2.1 allows.
- Code ported from [OpenJK](https://github.com/JACoders/OpenJK) (GPL v2): the
  engine behaviour reproduced in the preview (movement, collision, ICARUS,
  rendering rules) and the entity definitions generated from its QUAKED comments.
- Source text of [OpenJK](https://github.com/JACoders/OpenJK) (commit
  260c59c29071 of 2026-09-29) and of
  [Movie Duels](https://github.com/Jacesolaris/MovieDuels-SJE-SP-MP-master)
  (MovieDuels-SJE-SP-MP, Update 9, commit 03e8c88d137e of 2026-11-17; itself
  based on OpenJK), both GPL v2: the lightsaber move selection for fights in
  cutscenes is not rewritten but cut verbatim from their game code by
  `tools/kampf_scheibe.py` into `src/kampf/kampf_oj_scheibe.inc` and
  `src/kampf/kampf_md_scheibe.inc` (the pieces are listed in
  `src/kampf/kampf_oj_liste.txt` and `kampf_md_liste.txt`). Each piece names
  its file and line; the head of both files names project, state and licence
  and keeps the copyright lines and the licence notice of the source files
  (Id Software, Inc., Raven Software, Inc., Activision, Inc., OpenJK
  contributors, ioquake3 contributors). The preview under the Movie Duels rule
  set also follows rules ported from the same Movie Duels sources.

## License

The code of JK Studio is licensed under the GNU General Public License,
version 2 – see [LICENSE](LICENSE). It contains code ported from
NetRadiant-Custom / GtkRadiant / q3map2, from OpenJK and from Movie Duels, and
verbatim excerpts of OpenJK and Movie Duels (`src/kampf/`), which are GPL v2
as well. All third-party parts are listed in [THIRD-PARTY.md](THIRD-PARTY.md).

The game data from Raven Software / Activision in `data/` (see above) remains
their property and is not covered by this license. Star Wars, Jedi Knight and
related names are trademarks of Lucasfilm Ltd.; JK Studio is not affiliated
with Lucasfilm, Disney or Raven Software.
