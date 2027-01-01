// sawnoff.h -- SH2-107 (2026-12-23): the lever-action sawn-off's own handling, only while newgun's "sawnoff" is in hand.
// Tefa, 2026-12-23: "4 shells"; "left hand LG on the lever, also LG+LT on the front handle to hold the weapon in left
// hand, then RG to flick the lever with right hand".
//   The lever is OWED after every shot (the trigger waits). Two ways to work it:
//     - the LEFT hand: a left grip pressed within reach of the lever, the hand moved LEVER_PULL_CM away and back (or
//       the grip let go after the full pull) = one cycle; the lever part swings with the hand;
//     - the RIGHT hand: with the left hand holding the gun's front (left grip + left trigger, twohand.cpp has it
//       two-handed) a right grip press flicks the lever by itself (FLICK_S). The right grip is ours then: holsters.cpp
//       asks claims_rg().
//   Shells, its OWN (20 gauge, the plugin's count in newgun): the left hand at the ammo spot (left hip) + a fresh left
//   grip = one shell in the hand; the grip let go within reach of the loading gate = one shell in (never past the
//   clip); let go elsewhere = not spent. Nothing opens first.
//   The pack's shotgun scripts stand down for this gun: the pack is told its name (event sh2vr_newgun) on a change and
//   once a second, and told "" when it is not in hand.
#pragma once

#include "common.h"
#include "ue.h"

namespace sh2vr::sawnoff {
void tick(float delta);   // after reload::tick
bool managed();           // the sawn-off is in hand, headset on
bool blocks_fire();       // the lever is owed or moving, or a shell is in the hand
bool claims_rg();         // the left hand holds the front with LG + LT: the right grip flicks the lever
bool lever_in_hand();     // b264: the left hand holds the lever (the game's own dock, told to Enhanced VR Presence)
double lever_pos();       // the lever: 0 shut .. 1 open (the hand's pull, or the right hand's flick)
bool lever_takes(const ue::Vec3& left);   // b178: a left grip with the hand there is the lever's: within reach of it and nearer to it than to the fore-end
} // namespace sh2vr::sawnoff
