// tommy.h -- SH2-107 (2026-12-23): the tommy gun's own handling, only while newgun's "tommy" is in hand.
// A second actor of the PISTOL's class (a magazine gun, one hand can hold it), with its own look, its own rounds and
// its own ammo count in newgun. First shape, nothing of it judged in a headset yet:
//   - the trigger HELD keeps firing (fire.cpp asks auto_fire(), the pace is settings::TOMMY_INTERVAL_S);
//   - B (right, upper): the magazine comes out; the rounds left in it go back to the carried count (the trigger waits);
//   - magazine out: the left hand at the ammo spot (left hip) + a fresh left grip = a magazine in the hand; the grip
//     let go within reach of the magazine well = it is in, filled from the carried count up to the clip; let go
//     elsewhere = nothing spent;
//   - b178, the bolt: owed only after a magazine went into a gun that had run dry (Tefa's rule for every game: a rack only
//     when it ran empty). A fresh left grip near the bolt's knob puts the hand on it, the hand and the bolt go back
//     together, forward again and let go (or just let go) and it fires; the trigger waits until then. As the pistol's slide (rack.cpp);
//   - b178: the left hand on the foregrip while the left grip is held (twohand.cpp, newgun_hold.cpp).
#pragma once

#include "common.h"
#include "ue.h"

namespace sh2vr::tommy {
void tick(float delta);   // after reload::tick
bool managed();           // the tommy gun is in hand, headset on
bool blocks_fire();       // the magazine is out, or the bolt is owed or in the hand
bool bolt_takes(const ue::Vec3& left);   // b178: a left grip with the hand there is the bolt's: it is owed, in reach and nearer than the foregrip
bool auto_fire();         // in hand, magazine in, at least one round: a held trigger fires again
bool bolt_in_hand();      // b264: the left hand is on the bolt's knob (the game's own dock, told to Enhanced VR Presence)
double bolt_travel();     // the bolt: 0 home .. 1 fully back
void owe_bolt();          // a TESTING AID (the bridge's evp.test_owe_bolt): the bolt is owed, as after a dry magazine, so a grip near the knob takes it
} // namespace sh2vr::tommy
