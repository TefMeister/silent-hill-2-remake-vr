// revolver.h -- SH2-107 (2026-12-22): the stand-in revolver's reload by hand, rounds into the cylinder one by one
// (the rifle's shape: Tefa, "rounds into the cylinder one by one, like the rifle"). Only while newgun's gun is in hand.
//   B (right, upper): the cylinder swings out (the trigger waits); B again shuts it.
//   Open: the left hand at the ammo spot (left hip) + a fresh left grip = one round in the hand; the grip let go
//   within reach of the cylinder = one round in (never past six); let go elsewhere = the round is not spent.
// The rounds are the pistol's (the gun's inherited ammo row) until the revolver has an ammo kind of its own.
#pragma once

#include "common.h"

namespace sh2vr::revolver {
void tick(float delta);   // after reload::tick
bool managed();           // the revolver is in hand, headset on
bool blocks_fire();       // the cylinder is open
} // namespace sh2vr::revolver
