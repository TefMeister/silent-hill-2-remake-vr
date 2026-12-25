// loadblack.h -- BLACK ALL ROUND WHILE THE LOAD SCREEN IS UP, THEN A FADE IN (b196, 2026-12-25; SH2-073, SH2-089).
// Tefa: "i hope you can just make the loading screen background completely black, until in the game actually, and if possible fade in"
// (the world behind the load screen was seen spinning), and "we have to get the whole background black".
//
// How: the game's own camera fade, as in the cutscenes (cutevents.cpp manual_fade: black in both eyes, the flat panels stay lit), set
// again every frame while the load screen is on the screen, with or without a player there; gone = the game's own timed fade back in.
// Which step runs last: the camera manager's fade is read when the view is drawn; ours is set in the same frame before that, and
// a new camera manager (the new world's) gets it in its first frame. cutscreen.cpp uses the same fade: while it holds a black of its own
// the fade back in is left to it.
// The proof: the log line with what the camera manager says of its fade after ours was set.
// sh2vr_noloadblack.txt in the profile = off.
// NOT known until worn: whether the menu's own fade at Continue now starts together with the world's (the log lists what is on the
// screen when the load screen comes), and how 1.5 s feels.
#pragma once

namespace sh2vr::loadblack {

void tick(float delta);   // game thread, every frame, BEFORE cutscreen::tick

} // namespace sh2vr::loadblack
