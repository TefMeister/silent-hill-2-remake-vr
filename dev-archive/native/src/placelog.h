// placelog.h -- WHERE THE PLAYER STANDS AND LOOKS, ONCE A SECOND, FOR MATCHING HEADSET SCREENSHOTS (2026-12-18, b101,
// row SH2-045). A MEASURING SWITCH, OFF BY DEFAULT: with no switch file nothing is read and nothing is logged.
//
// Tefa, 2026-12-18 19:1x, /ms: the right eye's double picture "only shows up sometimes and as far as i can tell, in
// certain places in the game"; "go through the game and tell you when it happens, so you can log it down by player
// position ... and maybe camera position and angle". Tefa's Virtual Desktop screenshots carry the time to the second
// in their file name (VirtualDesktop.Android-YYYYMMDD-HHMMSS.jpg), so a line every second is all that is needed: each
// screenshot marks a place, the log line of that second says where it is.
//
// One line per second while sh2vr_placelog.txt is in the profile:
//   place: James at X Y Z; camera at X Y Z, yaw Y pitch P; reflections: Allow A, DownsampleFactor D,
//   MaxRoughnessToTrace R, Temporal T; post-process volumes around the camera: N (names when the set changes); map ...
// The post-process volumes are listed by name only when the set around the camera changes (the game sets reflection
// values per area: modding-notes/2026-12-18e section 1, "the two loose ends").
#pragma once

namespace sh2vr::placelog {

void tick(float delta);   // game thread

} // namespace sh2vr::placelog
