# SH2VR launcher

One program for the Silent Hill 2 VR mod: installs or updates it, puts the game's controls back to their defaults,
starts the game through Steam and loads UEVR into it. `uninstall` takes everything out again, exactly as it was.

Build: `cmake -S . -B build -G "Visual Studio 17 2022" -A x64` then `cmake --build build --config Release`.

Layout beside `SH2VR.exe`: `package\profile\` (the UEVR profile), `package\paks\` (pak mods), `uevr\` (UEVR's own files).

Commands: `play` (default), `attach`, `install`, `uninstall`, `status`. Options: `--game <folder>`, `--uevr <folder>`,
`--sim` (the OpenXR Simulator), `--runtime-json <file>`, `--no-install` (a test run with a freshly built plugin), `--openvr`, `--nullify`, `--delay <ms>`, `--test-root <folder>` (every destination goes into that folder; nothing real
is touched and nothing is launched).

`--weaker-pc on|off` (fewer shadows). `--older-card page|off|<folder>` (2026-12-25, SH2-076): puts the player's own download of
[dlssg_for_sm86](https://github.com/sdli1995/dlssg_for_sm86) beside the game on an RTX 20/30, or takes it out; nothing of it is in our package
(`src/oldercard.h`). Tests: `bash ../native/tests/run.sh`, `bash tests/oldercard_files.sh`.

The injection steps follow praydog's [uevr-frontend](https://github.com/praydog/uevr-frontend) (MIT). Notes and the
full list of what it places: `modding-notes/2026-11-05-uevr-inside-our-mod-and-the-launcher.md`.

## The window and the player's choices (2026-12-27, the basic version; SH2-171 to SH2-175, SH2-146, SH2-167)

A double-click on `SH2VR.exe` (nothing typed) or `SH2VR.exe menu` opens one still window, three columns:
**How to play** (The Twisted Nightmare = our own changes included, or Vanilla = no new guns, none of our additions),
**PC strength** (Weak, Mid-tier, Strong, Beefy, Max: the five files of `presets/`), **Extras** (OFXR-Bridge, AFW,
Cheeky Foveated DLSS), and the buttons PLAY, "Open my settings file", Close. `play` typed out starts as before, with no window.

The same from the command line (each alone: remembered, applied, nothing started):
`--mode vanilla|nightmare`, `--strength weak|mid-tier|strong|beefy|max`, `--ofxr on|off|<folder>`, `--afw on|off`,
`--cheeky on|off|<folder>`. `status` says what is chosen.

What each does (`src/choices.h`): the way to play goes into `<profile>\sh2vr_profile.txt`, which the mod reads once at the
start (`native/src/gameprofile.h`); a strength copies its preset to `<profile>\sh2vr_devcvars.txt`, THE SETTINGS FILE the
button opens in Notepad, and only when the strength changes (the replaced file is kept beside it as `.before-<time>`), so
the player's own edits survive every start; AFW is `<profile>\sh2vr_warp.txt` there or not; OFXR-Bridge's tray program is
started before the game from the player's own unpacked download; Cheeky's plugin files are placed from the player's own
unpacked UEVR zip (and taken out again when unticked), its PC-wide VR layer is installed by its own setup program, which
the window offers to run once. Nothing of OFXR-Bridge or Cheeky is in our package. Never chosen = none of this touches
anything. Everything placed is in the install record: `uninstall` takes it out (the `.before-` copies of the settings
file stay: they are the player's).

Tests: `tests/choices_test.cpp` (the choices as text); by hand with `--test-root <folder>` (every choice, `play`,
`uninstall`: 2026-12-27, all as wanted). Not yet: the game's own quality menu (GameUserSettings.ini's GFXSettings line)
as part of a strength; a picture or logo in the window; the window through the headset.
