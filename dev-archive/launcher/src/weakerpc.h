// weakerpc.h -- THE WEAKER-PC SETTING (2026-12-18, row SH2-070).
// Tefa, 2026-12-18: "i think the game has to have those shadows, but, this is one setting that we need for the
// launcher to be ticked on or off for weaker pc's, so please save it as a mod setting".
//
// On: hands, gun, enemies and doors cast no shadows from fixed lamps and the extra per-object shadow pass is off
// (about 1 ms of 13.5 at the prison armory, where the processor is the limit). Off: the build's own picture.
//
//   SH2VR.exe --weaker-pc on        remember it, write the plugin's switch file, exit
//   SH2VR.exe --weaker-pc off       the same, back to the full picture
//   SH2VR.exe play --weaker-pc on   remember it, then start the game
//   SH2VR.exe status                says which it is
//
// The choice is remembered in %LOCALAPPDATA%\SH2VR\weaker-pc.txt and put into <profile>\sh2vr_lessdraw.txt (2 or 1)
// before every start. Never chosen = the switch file is left alone (a test value put there by hand stays). The plugin
// reads the switch file every few seconds, so a change while the game runs shows without a restart. The switch file
// goes into the install record: uninstall takes it out.
#pragma once
#include "common.h"
#include "weakerpc_text.h"

bool set_weaker_pc(const Places& pl, bool on);   // remember + write the switch file; false when a file could not be written
void apply_weaker_pc(const Places& pl);          // before a start: the switch file made to agree with the remembered choice
void say_weaker_pc(const Places& pl);            // one status line
