// oldercard.h -- FASTER DLSS ON RTX 20 AND 30 CARDS (2026-12-25, row SH2-076).
// Tefa, 2026-12-19, on dlssg_for_sm86: "this is something to add to the launcher though and i have someone who can test
// the functionality later when the mod is out".
//
// The tool (sdli1995/dlssg_for_sm86) makes DLSS cheaper on those cards at the Performance and Ultra Performance
// settings; its own figure is about 10 % more frames. Its own code is MIT, but its download carries NVIDIA files that
// may not be passed on, so nothing of it is in our package: the player fetches it from its own page, the launcher only
// puts the unpacked files in place and takes them out again. Off unless the player does this.
//
//   SH2VR.exe --older-card page        opens the tool's download page
//   SH2VR.exe --older-card <folder>    places the unpacked download beside the game's exe
//   SH2VR.exe --older-card off         takes it out again, and stops the launcher from mentioning it
//   SH2VR.exe status                  says which card this is and whether the tool is in
// ("RTX 20-30 faster DLSS.bat" in the package does the first two: double-click it, or drop the folder on it.)
//
// What it changes in the tool's settings: frame generation off (it is for a flat screen), DLSS speed-up on.
// Every file goes into the install record, so uninstall takes it out too. A version.dll that is already there
// (the 21 Sacraments patch has one) is left alone: the tool then goes in under another of its names.
#pragma once
#include "common.h"

// `what` = page, off or a folder. test_card: a made-up card name, only taken with a test root.
int older_card(const Places& pl, const std::wstring& what, const std::wstring& test_card);
void offer_older_card(const Places& pl, const std::wstring& test_card);   // before a start: one line, only on an RTX 20/30 without the tool
void say_older_card(const Places& pl, const std::wstring& test_card);     // one status line
void clean_older_card(const Places& pl);   // before an uninstall: the log and cache the tool wrote into the folder we made
