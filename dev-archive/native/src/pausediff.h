// pausediff.h -- WHAT THE ENGINE CHANGES IN THE RIGHT EYE'S VIEW WHEN THE GAME IS PAUSED (2026-12-18, b102, row SH2-045).
// Tefa, 2026-12-18 /ms: "the messy double picture only comes back when the game is paused" (his screenshots match the
// game's own IsGamePaused to the second, 4 of 6; the other two: a squeeze, and one unexplained). The reflections' blend
// step is fed correct rectangles all the while (modding-notes/2026-12-18f), so the pause changes something else the
// renderer reads. This finds it without reading the exe: at every run of the blend step for the right eye the view's
// first bytes and its view family's are copied; a byte that holds ONE value in every look while not paused and ANOTHER
// in every look while paused is a pause flag (matrices and counters vary inside a state and drop out).
// Runs only while the reflections probe is on (sh2vr_reflprobe.txt); reads only, every read fault-proof.
#pragma once
#include <cstdint>

namespace sh2vr::pausediff {

void sample(uintptr_t view, int eye = 1);              // render thread, from reflprobe's look, the right eye only
void tick(float delta, bool probe_on);    // game thread

} // namespace sh2vr::pausediff
