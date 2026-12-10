// rdgworkers.h -- THE RENDER GRAPH'S DRAWING COMMANDS REPLAYED BY WORKER THREADS (2026-12-10, b086, row SH2-049).
// A TEST SWITCH, OFF BY DEFAULT. Never a default before Tefa has worn it.
//
// The RHI thread (the one thread that hands every drawing command to Direct3D) is the frame's limit in heavy places.
// Unreal 5.1 can replay a pass's command list on a worker thread, and the switch for that is ON in this game, but
// the render graph asks for the one-thread way by a constant: `xor r8d, r8d` (priority Disabled) at its call of
// QueueAsyncCommandListSubmit (exe + 0x3FEA038, inside FRDGBuilder::Execute). With `mov r8d, eax` there (eax is 1 =
// priority Normal) every render-graph pass list is replayed by a worker with its own Direct3D list.
// Measured on the pretend headset at the prison armory, the fuller drawing level (modding-notes/2026-12-10i):
// the RHI thread 13.4 -> 10.0 ms of work a frame, its own draws 2,356 -> 51, the frame 0.25 to 0.67 ms shorter
// (another thread is the limit after that), the picture the same, 10 minutes held without a crash.
//
// Switch file sh2vr_rdgworkers.txt in the profile, one number, looked for every 2 s:
//   no file or 0   the game's own bytes (put back if we had changed them)
//   1              the worker way
// The two bytes are changed only when the 31 bytes around them are the ones this was found in (another game version:
// a log line, nothing touched), and in one 16-bit store, so the render thread never reads half a change.
#pragma once

namespace sh2vr::rdgworkers {

void tick(float delta);   // game thread

} // namespace sh2vr::rdgworkers
