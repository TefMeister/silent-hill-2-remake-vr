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
bool fade(float from, float to, float seconds, bool hold);   // a timed fade (ours since b198, cutfade.cpp)
// 2027-01-01 (SH2-235), for wallfade.cpp: a darkness that gives way to all of the above and to the game's own fade
bool shade(float amount);   // asked last in the frame, every frame it is wanted; false = left to another fade, or no camera manager
void shade_end();           // once, when it is over

// b198 (SH2-092): cutfade.cpp and cutskip.cpp
void frame_begin(float delta);   // first in the frame, before anyone asks for a darkness
void fade_at_view();             // at the start of each view: this frame's darkness put back if the game changed it
bool skip_press();               // the pad's thread: hold the skip button for the game
bool skip_keep_out();            // the pad's thread: the game is not to see a press yet

} // namespace sh2vr::cutscreen
