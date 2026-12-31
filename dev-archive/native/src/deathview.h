// deathview.h -- JAMES DIES IN FIRST PERSON, THE VIEW RIDES HIS FALL ([ID SH2-205], b226, 2026-12-31).
// Tefa, worn b225: "James death has to be from first person perspective, right now he dies in a 3rd person perspective and vr hands
// still show"; "first person all the way so the camera rides james fall down".
//
// What it was (his clip, every picture; note 2026-12-31c section 9): ONE picture from the game's own death camera, then James from behind,
// the view 1.45 m away from him (firstperson.cpp had given the view back to him, but his camera part hangs on its arm, as in a vault
// without traversalview.cpp), our two hands in the air for 0.19 s, and at the end the game's black with a lit strip at the left edge.
//
// What it does, from his health alone:
//  1. at 0 health traversalview.cpp plays a move of its own kind, "death": his camera part between his eyes, his own body and arms
//     shown, the VR arms gone in the same tick. The head's own turn stays the player's: only the PLACE rides the fall.
//  2. the picture drawn inside the very tick he dies in (the game's death camera has it, our next tick is too late) is drawn from the
//     last place he saw from: on_pre_view, before anyone else reads the place.
//  3. our own black over the whole view DEATH_BLACK_AT_S after, just before the game's begins, held until the load screen's black
//     (loadblack.cpp) takes it over, or until a living James is there without one.
// Which step runs last: the camera part is placed in our tick and read by the game's camera in the engine's tick after it, as in a vault
// (its proof line counts); the black is put back at the view by cutfade.cpp.
// Off: sh2vr_nodeathview.txt in the profile, or firstperson's own switch file.
// NOT known until it has run: whether the eye bones follow the fall to the floor, and whether DEATH_BLACK_AT_S fits every death.
#pragma once

#include "common.h"

namespace sh2vr::deathview {

void tick(float delta);   // game thread, after firstperson::tick, BEFORE traversalview::tick
API::UObject* health_part();   // the living or dying James's health part, or null until it is found (hurtfx.cpp)
bool dying();             // this James's health is gone and he is still there
void on_pre_view(int view_index, void* position, void* rotation, bool is_double);   // FIRST of the pre-view steps

} // namespace sh2vr::deathview
