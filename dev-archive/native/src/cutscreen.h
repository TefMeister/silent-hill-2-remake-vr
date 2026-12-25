// cutscreen.h -- cutscenes on a flat screen in front of the player, no depth (2026-11-12, Tefa: "silent hill 2
// cutscenes in 2d screen in front of me without depth"). While the game says the player's character is in a cutscene
// (SHCharacterStatics::IsCharacterInCutscene, the game's own answer; NOT the pack's wider "cutscene" state, which is
// also on while vaulting and pushing), the VR injector's own flat-screen mode is on (VR_2DScreenMode); it goes back to
// what it was the moment the cutscene ends.
#pragma once

namespace sh2vr::cutscreen {

void tick(float delta);
bool active();   // a cutscene is on the flat screen right now (the head is shown for it: shadows.cpp)
// b124 (SH2-081, Tefa's clip "cutscene start 1"): the eye's base place and turn before UEVR adds the head, every view.
// Outside a freeze it is kept (the last gameplay eye); during a freeze the kept one is written back, so the frozen world
// is seen from exactly where the player was, whatever the cutscene does to James or the game's camera (the pack puts
// the eye at James's body, not at the game's camera, which stands about 1.45 m behind him). Doubles only (UE5).
void on_pre_view(int view_index, void* position, void* rotation, bool is_double);

// 2026-12-25 (b196), for loadblack.cpp: the same black
bool holds_black();   // a black of the cutscene screen's own is under way
bool black_now();     // black this frame, until the next fade; false = no camera manager
bool fade(float from, float to, float seconds, bool hold);   // the game's own timed fade

} // namespace sh2vr::cutscreen
