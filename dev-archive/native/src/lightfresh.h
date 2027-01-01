// lightfresh.h -- THE TWO EYES' LIGHT STORES REFRESHED AFTER A LOAD, A BIG JUMP, A NEW PART OF THE TOWN (b059, 2026-12-05).
// Tefa, worn on b057: "left eye is how the game should look, right eye is brighter and the fog is off as well in the
// right eye - not off as in gone, but way further and looks different" (board row SH2-035).
// Found on the pretend headset (modding-notes/2026-12-05, dev-archive/recon/2026-12-05-right-eye/):
// with both eyes drawn in one frame, each eye keeps its OWN copy of two things the bounce light (Lumen) reads:
//   - the coarse map of what blocks the light (the global distance field, r.AOGlobalDistanceField...);
//   - the store of far-away light (Lumen's radiance cache).
// After a load or a big jump one eye's copy is left as it was (the engine brings only one up to date): an eye whose
// blocking map is stale is lit as if under open sky (brighter, its fog brighter, puddles reflecting sky), an eye
// whose far-light store is stale is too dark near the ground. Neither heals by itself (watched 14 s). Which eye
// goes wrong differs from jump to jump. No engine setting prevented it (six tried, stalecheck.py).
// The cure, 8 of 8 on the pretend headset: the blocking map rebuilt whole (r.AOGlobalDistanceFieldForceFullUpdate 1
// for a frame), then, a moment later, the far-light store (r.Lumen.RadianceCache.ForceFullUpdate 1 for a frame).
// Held on, the first costs 10 ms a frame and the second 1.2 ms [measured, simulator]: so each is on for
// LIGHTFRESH_*_FRAMES frames only, at moments that hitch anyway (a load, a cut, a part of the town arriving).
// sh2vr_lightfresh.txt in the profile: one number. 0 = never, 1 = after loads and big jumps, 2 = also when a part
// of the world loads or unloads (the default); every refresh is logged with its reason.
// NOT known: whether walking alone (no jump, no load) leaves an eye behind; how it looks in the real headset.
#pragma once

namespace sh2vr::lightfresh {

void tick(float delta);   // the game thread, every frame
bool after_load_waiting();   // b240 (SH2-213): a load's first refresh has not run yet (the load screen is still taken as up, or the refresh is waiting or running); loadblack.cpp keeps its black that long
void request(float delay, const char* why);   // another part asks for one refresh in `delay` seconds (nothing in mode 0); `why` must be a literal

} // namespace sh2vr::lightfresh
