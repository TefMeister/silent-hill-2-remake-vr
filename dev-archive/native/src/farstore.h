// farstore.h -- THE BOUNCE LIGHT'S FAR STORE REBUILT ONLY EVERY Nth FRAME (2026-12-27, row SH2-168). OFF unless asked.
//
// Tefa, 2026-12-27: "let's try the half size - every other frame, wouldn't that introduce like flickering?"
// Found with the step timer the same night (note 2026-12-27 section 4): the bounce light (Lumen) keeps a store of far
// light around the player (its radiance cache) and brings it up to date EVERY frame; that update alone is 1.4 of the
// card's 11.6 ms at the car park on the pretend headset (`r.Lumen.RadianceCache.Update 0`: 11.59 -> 10.21). Switching
// the store off saves less (0.4: a fallback takes over) and none of its own size settings saves more than 0.2.
// So: the engine's own on/off for the update, flipped by us: on for one frame in N, off for the others. The store is
// still read every frame; it is only refreshed less often. With N = 2 the far light is at most one frame older.
//
// Which step runs last: nothing else writes that setting (the game's own value is 1; tuning.cpp does not touch it).
// lightfresh.cpp's full refresh after a load uses another setting of the same store; while that one is on, this
// module keeps the update on, so the refresh is never swallowed.
// What it could cost the eye (NOT looked at): far light that follows a frame or three late when the flashlight comes
// on or a door opens; frames of two lengths in turn (one with the update, one without).
//
// sh2vr_farstore.txt in the profile: one number N (1 = every frame = the game's own; 2, 3, 4 ...), read every second,
// live both ways. No file: STEADY default settings::FARSTORE_EVERY (1 until Tefa has worn it).
#pragma once

namespace sh2vr::farstore {

void tick(float delta);   // game thread, every frame

} // namespace sh2vr::farstore
