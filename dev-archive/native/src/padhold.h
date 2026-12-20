// padhold.h -- no "Your controller has been disconnected" box in VR [ID SH2-062], fault F-350 (b126, 2026-12-20).
//
// With no real pad plugged in, the game's only pad is a pretence UEVR keeps up, and (in praydog's mainline source)
// only while a VR button or stick was used in the last 5 minutes and the hands are tracked. When that lapses XInput
// answers "not connected" for the slot, the game sees the slot flip and raises the box and pauses
// (inbox/2026-12-17-reader-pad-box.md: [read, mainline] for the mechanism, [hypothesis] that it is the whole cause;
// PureDark's fork, the one we run, has no source on disk).
//
// Two parts:
//  1. THE HOLD (the cure). In our XInput callback: UEVR's lowest slot, the headset up, the answer NOT success ->
//     an empty pad (no buttons, sticks centred) and the answer success. A real pad or UEVR's own pretence (already
//     success) passes untouched. Runs FIRST in the callback, so our button layer and the hand modules see the empty pad.
//     Which step runs last: UEVR's VR part runs before us (it decides the pretence), then us, then uevr_mcp,
//     uevr_utils and the Lua pack (dossier 3b). A later one could put "not connected" back; we cannot see that, so
//     the hold counts what it did and the box watch counts the boxes: held > 0 and boxes still coming = a later step
//     undoes us (then the hold moves into the pack's Lua callback, which runs last) or the game has a second route.
//     Cannot help before UEVR's first spoof (until the game asks about the slot, no callback runs).
//  2. THE BOX WATCH (the safety net, after the fact). The headset up and the box visible (native
//     /Script/GameBase.LostPadWidget, its blueprint LostPadWidget_BP_C is a child): a log line (State-o-matiC's "pad
//     box up"), then pad A pressed through our callback (the box takes Enter / pad A, KNOWN.md), up to 3 tries; once
//     the box is gone, the pause menu's ReturnToGame, then the engine's SetGamePaused(false) only if still paused,
//     both only within a few seconds of a box we saw (never Tefa's own pause). The box is never hidden and the
//     game's pause is never blocked: a real pad whose batteries die still gets it, flat play is untouched.
//
// Switch files in the profile folder: sh2vr_padhold_off.txt = no hold (to compare); sh2vr_padbox_off.txt = the box
// only logged, not dismissed.
#pragma once

#include <cstdint>

#include <windows.h>
#include <Xinput.h>

namespace sh2vr::padhold {

void on_state(uint32_t* retval, uint32_t user_index, XINPUT_STATE* state);   // first in the XInput callback
void press_out(uint32_t user_index, XINPUT_STATE* state);                    // last in it: the box watch's A press
void tick(float delta);                                                     // pre-engine tick: switch files, the box watch

} // namespace sh2vr::padhold
