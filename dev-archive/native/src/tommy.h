// tommy.h -- SH2-107 (2026-12-23): the tommy gun's own handling, only while newgun's "tommy" is in hand.
// A second actor of the PISTOL's class (a magazine gun, one hand can hold it), with its own look, its own rounds and
// its own ammo count in newgun. First shape, nothing of it judged in a headset yet:
//   - the trigger HELD keeps firing (fire.cpp asks auto_fire(), the pace is settings::TOMMY_INTERVAL_S);
//   - B (right, upper): the magazine comes out; the rounds left in it go back to the carried count (the trigger waits);
//   - magazine out: the left hand at the ammo spot (left hip) + a fresh left grip = a magazine in the hand; the grip
//     let go within reach of the magazine well = it is in, filled from the carried count up to the clip; let go
//     elsewhere = nothing spent. No bolt to rack yet.
#pragma once

#include "common.h"

namespace sh2vr::tommy {
void tick(float delta);   // after reload::tick
bool managed();           // the tommy gun is in hand, headset on
bool blocks_fire();       // the magazine is out
bool auto_fire();         // in hand, magazine in, at least one round: a held trigger fires again
} // namespace sh2vr::tommy
