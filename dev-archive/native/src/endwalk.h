// endwalk.h -- THE NEW GAME CRASH (SH2-142, F-665), exe + 0x4C60C37, at a cutscene's first frame. Read from the exe and eleven crash
// reports 2026-12-29 (dev-archive/recon/2026-12-29-b210-alone/dumpwalk.py).
//
// At the end of a frame the engine walks its list of components that still have something to finish (UWorld's end-of-frame updates) and
// lets each one finish. It notes the list's end BEFORE it starts and stops only when its place is exactly that number. A component that
// finishes can put another one on the list, and take entries off: the list then has more places than noted, none of them in use, the walk
// steps from the last entry straight to the NEW end, never meets the old one, and reads the memory behind the list as an entry.
// All eleven reports: noted end 2, place 3, no entry in use.
//
// Which step runs last: ours stands in the loop itself, at the read. Past the list's end as it is now = the walk is over, as the engine
// means it. The proof: "endwalk: ... walked past" in the log is one crash that did not happen.
//
// The engine's own fault, any component can meet it; our touching James's body (shadows.cpp) made it likelier, and since b209 waits there.
// Written over only when the loop is the one this was found in; sh2vr_noendwalk.txt in the profile = not installed at the next start.
#pragma once

namespace sh2vr::endwalk {

void tick(float delta);   // game thread, before the engine's tick (the loop runs on this thread, later in the same tick)

} // namespace sh2vr::endwalk
