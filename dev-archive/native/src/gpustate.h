// gpustate.h -- A SHADOW OF A COMMAND LIST'S COMPUTE STATE, so a pass of ours can run in the middle of one of the
// ENGINE'S lists and leave it exactly as it was (2026-12-22, row SH2-065, note modding-notes/2026-12-22 section 3).
//
// Why: DirectX 12 cannot be asked what is set on a command list. A compute pass of ours needs its own pipeline,
// descriptor heaps and compute root signature; setting another root signature throws away every argument the engine
// had bound, and the engine's own state cache would not know. So the list's functions that set those things are stood
// in (the function table every command list shares, the way deband.cpp stands in CopyTextureRegion): each call is
// noted per list, and put_back() replays the lot after our pass.
//
// What is noted, from the list's Reset on: the pipeline (25), the descriptor heaps (28), the compute root signature
// (29) and its arguments: descriptor tables (31), constant buffers (37), buffers read (39) and written (41). Root
// CONSTANTS (33, 35) cannot be replayed from here: a list that used them is marked not known until its next root
// signature. A list first seen without its Reset (made before the stand-ins went in) is not known until it is Reset.
// Nothing of the graphics side is noted: a compute pass does not touch it.
//
// Which step runs last: ours never is. put_back() is the last thing our pass does, and the engine carries on.
#pragma once

struct ID3D12GraphicsCommandList;

namespace sh2vr::gpustate {

void install();                                   // once, any thread with the device at hand (the presenting thread); safe to call again
bool installed();
bool known(ID3D12GraphicsCommandList* list);      // everything set on this list's compute side since its Reset is noted
void put_back(ID3D12GraphicsCommandList* list);   // heaps, compute root signature and arguments, pipeline: as the engine left them

// while one of these lives on a thread, that thread's calls are OURS: passed through, not noted
struct Ours { Ours(); ~Ours(); Ours(const Ours&) = delete; Ours& operator=(const Ours&) = delete; };

unsigned long long calls_noted();                 // for the count line

} // namespace sh2vr::gpustate
