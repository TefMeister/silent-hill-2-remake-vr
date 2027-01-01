// twohand.h -- two hands on one thing (2026-10-31, Tefa: "move the map to the right hip, LG to take it out, right hand
// with RG held to two hand the map" and "use whatever you need for two handing the map and long weapons" from praydog's
// original SH2 profile, camera.lua). See twohand.cpp.
#pragma once

#include "common.h"

namespace sh2vr::twohand {

// Once a frame on the game thread (pre engine tick): the grips' edges, what is in hand, start / stop.
void tick(float delta);

// After UEVR has placed the held things on the controllers for this view (post calculate stereo view offset):
// turn the long gun toward the left hand, put the map in the left hand or between both hands.
void on_view();

// The gun put back where it sat in the right hand before the last two-handed hold (false: still held in two hands, or this
// is not the gun of that hold). rhbolt.cpp's hand-over eases toward it (DC-006).
bool put_in_place(API::UObject* mesh);

// The long gun is held with both hands right now (rack / fire may ask).
bool gun_two_handed();

// b266: how far the left hand has the shotgun's pump back, cm (0 = at rest, or no pump in hand)
double pump_slide_cm();

} // namespace sh2vr::twohand
