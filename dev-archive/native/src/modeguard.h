// modeguard.h -- THE CRASH AT exe + 0xB8574F (SH2-145, F-668), three times 2026-12-26 to 28, 136 to 139 s after the start: the same
// event as the crash volumeguard.h stands against, one step further on. Read from the exe and three crash reports 2026-12-29.
//
// A part of a character's combat component (its tick: exe + 0x2AD2A80) asks the game mode for a manager (exe + 0x2AE8D70: the game
// mode's field + 0x400, null when there is no game mode) four times a frame and tests the answer only twice:
//     exe + 0x2AD5270  tested          exe + 0x2AD52A2  NOT: reads (null + 0xC8) + 8 = address 0xD0, the crash
//     exe + 0x2AD2B4B  NOT, the same read, right after it
// Until b196 the sister question (volumeguard.h) crashed first, in the same component's tick; since that one is guarded, this one does.
//
// Which step runs last: ours IS the question at those two calls. A manager: handed on, untouched. None: counted, and a block of zeros is
// handed back instead: the read finds an empty list whose answer is "no", which is what the game itself concludes at its tested call.
// The proof: "modeguard: ... nobody to ask" in the log is one crash that did not happen; it names WHO asked and which world it is in,
// because why a character has no game mode for a moment is not known yet.
//
// Written over only when both calls are the ones this was found in; sh2vr_nomodeguard.txt in the profile = not installed at the next start.
#pragma once

namespace sh2vr::modeguard {

void tick(float delta);   // game thread, before the engine's tick

} // namespace sh2vr::modeguard
