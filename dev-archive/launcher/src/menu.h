// menu.h -- THE LAUNCHER'S WINDOW, the basic version (2026-12-27; SH2-171 to SH2-174).
// One still window (no animation: it may be looked at through the headset), wider than tall, three columns:
//   How to play          PC strength         Extras
//   (o) The Twisted      ( ) Weak            [ ] OFXR-Bridge (extra frames)
//       Nightmare        ( ) Mid-tier        [ ] AFW (frame warp)
//   ( ) Vanilla          ( ) Strong          [ ] Cheeky Foveated DLSS
//                        (o) Beefy           [OFXR folder...] [Cheeky folder...]
//                        ( ) Max             found / not found
//   [ PLAY ]   [ Open my settings file ]   [ Close ]
// PLAY remembers the choices, makes the files agree and tells the caller to start the game; "Open my settings file"
// does the same without starting and opens the settings file in Notepad; Close changes nothing.
#pragma once
#include "common.h"

enum class MenuResult { Closed, Play };
MenuResult show_menu(const Places& pl);
