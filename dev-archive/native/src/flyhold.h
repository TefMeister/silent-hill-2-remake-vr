// flyhold.h -- the fly camera's hold (2026-12-22, row SH2-105 step 4). Enhanced VR Presence's fly camera moves the
// (pretend) headset about so the hands and the gun can be looked at from outside. Everything in the game that
// follows the headset must then stay where it was when flying began:
//   the body spots (holsters, the map and flashlight spots, the pistol's ammo spot)   holsters.cpp head_pose -> head_room
//   the shoulders under the headset (`headanchor`)                                    armanchor.cpp head_world -> head_world
//   James walking after the head (UEVR's roomscale)                                   roomscale.cpp: one more reason to switch it off
//   James and the view turning with the head (the pack's main.lua)                    the Lua event "sh2vr_fly" 1 / 0
// The kept head is the headset as it was in the tick the app's `fly` came on (evplink::fly). It lets go when the
// app says so or its file goes stale (2 s). Off = nothing here does anything: every function hands back the real head.
// It proves itself: while flying, James's drift from where he stood and his turn are measured every tick and
// offered on the bridge (fly.drift, fly.turn, fly.hand) and logged once a second and at the end. The bridge's
// fly.hold = 0 flies WITHOUT holding anything, for the "what moves without it" measurement.
#pragma once

#include "common.h"
#include "ue.h"

namespace sh2vr::flyhold {

void start();              // once, at load: the bridge's values
void tick(float delta);    // game thread, first in the tick
bool holding();            // flying, and the hold is on
// the headset in the room (UEVR's tracking space): the real one, or the kept one while holding. False = no headset.
bool head_room(UEVR_Vector3f& pos, UEVR_Quaternionf& rot);
// the headset in the world, given the real one: handed back unchanged, or replaced by the kept one while holding
void head_world(ue::Vec3& pos, ue::Rot& rot);

} // namespace sh2vr::flyhold
