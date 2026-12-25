// volumeguard.h -- THE CRASH AT exe + 0x2AE8984 (SH2-079, F-487), ten times between 2026-10-31 and 2026-12-19, seven of them 136 to
// 141 s after the start: the same moment of the opening cutscene. Read from the exe 2026-12-25 (note 2026-12-25b).
//
// An object that ticks with a component asks every frame "am I inside a streaming volume?":
//     manager = GetStreamingVolumeManager(this)        exe + 0x2AE8D50: the game mode's field + 0x408, null when there is no game mode
//     volume  = manager->FirstVolumeAround(point)      exe + 0x2AE8970: reads manager + 0xA0 at once
//     inside  = volume != null;  if it changed: tell   exe + 0x2AD1F22
// Two of the game's other three users of that manager test it for null, this one does not. With no manager the read of 0 + 0xA0 is the crash.
//
// Which step runs last: ours stands between the two calls, so it decides what the caller sees. The one call at exe + 0x2AD1F1D is
// pointed at a stub of ours: a manager = the real function, untouched; none = counted, and the object's last answer is handed back
// ("nothing changed"), asked again next frame. Nothing else of the game is changed.
// The proof: "volumeguard: ... the manager was missing" in the log is one crash that did not happen.
//
// Written over only when the bytes around the call are the ones this was found in; sh2vr_novolumeguard.txt in the profile = not
// installed at the next start.
#pragma once

namespace sh2vr::volumeguard {

void tick(float delta);   // game thread, before the engine's tick

} // namespace sh2vr::volumeguard
