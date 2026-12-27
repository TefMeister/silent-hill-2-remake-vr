// choices.h -- WHAT THE PLAYER CHOOSES IN THE LAUNCHER (2026-12-27; rows SH2-171 to SH2-174, SH2-146, SH2-167).
// Tefa, 2026-12-27: "make the basic version of it that has the option to run the game as Vanilla, which will have no
// new guns, or... The twisted nightmare - won't call it Visceral, that is for RE games only - which will have our own
// changes included. then add the 5 pc strength options, loosely for now taking into account how the game runs on our
// settings. then add OFXR and AFW as optional. and a separate button that opens a txt file so people can tweak their
// own settings."
//
//   mode      vanilla | nightmare    -> <profile>\sh2vr_profile.txt, which the mod reads once at the start
//   strength  weak | mid-tier | strong | beefy | max
//                                    -> that preset file copied to <profile>\sh2vr_devcvars.txt (THE SETTINGS FILE: the
//                                       one the "open my settings" button opens). Copied only when the strength
//                                       CHANGES or the file is missing, so the player's own edits survive every
//                                       start; the file it replaces is kept beside it (.before-<time>).
//   ofxr      on | off               -> OFXR-Bridge's tray program started before the game, from the player's own
//                                       download (remembered folder; nothing of it is in our package)
//   cheeky    on | off               -> Cheeky Foveated DLSS's plugin files in the profile or not (the player's own download)
//   afw       on | off               -> <profile>\sh2vr_warp.txt there or not (native/src/warp.h: the alternate-eye
//                                       frame warp of PureDark's UEVR build, switched on a few seconds into the run)
//
// Remembered in %LOCALAPPDATA%\SH2VR\choices.txt. NEVER CHOSEN (no such file) = nothing here touches anything: a dev
// run and every install made before this stay exactly as they were.
// Command line: --mode <m>  --strength <s>  --ofxr on|off|<folder>  --afw on|off  --cheeky on|off|<folder>  (given alone: remembered, applied,
// nothing started).  `SH2VR.exe menu` (or a double-click with nothing typed) = the window (menu.h).
#pragma once
#include "choices_text.h"
#include "common.h"

bool have_choices(const Places& pl);                       // the player has chosen at least once
choices_text::Choices load_choices(const Places& pl);      // the defaults when never chosen
// remember them and make the files agree; `was` = what stood before (decides whether the preset is copied anew)
bool save_and_apply_choices(const Places& pl, const choices_text::Choices& now, const choices_text::Choices& was, bool first_time);
void apply_choices_before_start(const Places& pl);         // play: the switch files made to agree; OFXR-Bridge started if chosen
void say_choices(const Places& pl);                        // status lines
fs::path settings_file(const Places& pl);                  // <profile>\sh2vr_devcvars.txt
bool ensure_settings_file(const Places& pl);               // there, made from the chosen strength's preset if missing
fs::path ofxr_folder(const Places& pl);                    // the remembered OFXR-Bridge folder (may be empty)
bool set_ofxr_folder(const Places& pl, const fs::path& folder);   // false when OFXRBridgeTray.exe is not in it
// Cheeky Foveated DLSS (SH2-175; Tefa 2026-12-27: "even if there is no gain, please add the cheeky foviated dlss to the
// installer as well, it is a well known thing that people will ask for"): the player's own unpacked UEVR zip of it.
// On = its plugin files placed in the profile (recorded: uninstall takes them out) and its per-game switch set; off =
// taken out again. Its OpenXR layer is installed by ITS OWN setup program, which the player runs once (a Yes click).
fs::path cheeky_folder(const Places& pl);
bool set_cheeky_folder(const Places& pl, const fs::path& folder);   // false when its UEVR plugin is not in it
fs::path cheeky_setup(const Places& pl);                            // its OpenXR setup program, or empty
