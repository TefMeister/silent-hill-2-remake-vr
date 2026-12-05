// dlssprobe.h -- A PROBE: HOW THE GAME CALLS DLSS WITH BOTH EYES IN ONE PICTURE (2026-12-05, per-eye DLSS research).
// Question it answers: with the injector's native stereo fix OFF, does the engine run DLSS once over the double-wide
// picture, or once per eye, and with which feature handle, which input/output sub-rectangles, jitter, motion-vector
// scale and reset flag? (SH2-017 / SH2-042: the faint second copy and the hard edge about seven-eighths across the eye,
// cured by r.ScreenPercentage 100 or by the stereo fix's second full render.)
//
// How: the game's NGX library (linked into the exe) looks up the driver core's (_nvngx.dll) CreateFeature,
// EvaluateFeature and ReleaseFeature once and keeps the addresses in its own data. This probe finds those three
// words in the exe's writable sections and stands in them; each call is passed on unchanged (through the injector's
// own hooks on the core, which stay where they are). Nothing is changed in any call.
//
// OFF unless the profile has sh2vr_dlssprobe.txt. Its first number = how many evaluate calls to describe in full
// (default 16); saving the file again (a new modification time) describes that many again. While the file exists a
// summary line comes once a second (calls a second, per handle). Probe only: never shipped switched on.
#pragma once

namespace sh2vr::dlssprobe {

void tick(float delta);

} // namespace sh2vr::dlssprobe
