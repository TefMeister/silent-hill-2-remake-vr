// headhold.h -- when James's body must be left alone by shadows.cpp: the load screen is up, or a cutscene has just begun.
// No engine, no game: tests/headhold_test.cpp. (rows SH2-142, F-665, 2026-12-28)
//
// New Game crashed at the first frame of the opening cutscene, inside the game's own tick (exe + 0x4C60C37). Ten starts on file in
// which our head fix had run to its end BEFORE that frame (the 16 changes and, a second later, the 4 the game had made its own
// again): 4 crashed. Five starts in which only its first pass had run: 0 crashed. In every crash the load screen was still up.
// Tefa's crash of 2026-12-28 had none of our three guns in the level, so they are not needed for it.
#pragma once

namespace sh2vr::headhold {

// load_screen: 1 up, 0 not, -1 not known (then it holds nothing back). cut_for: seconds since the cutscene began.
inline bool hold(int load_screen, bool cutscene, float cut_for, float cut_delay) {
    if (load_screen == 1) return true;
    return cutscene && cut_for < cut_delay;
}

constexpr float LOOK_AGAIN_S = 0.2f;   // held: asked again this soon, so the head is gone before the picture has faded in

} // namespace sh2vr::headhold
