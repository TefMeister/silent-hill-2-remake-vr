// velstats.h -- A PROBE, not a feature (2026-12-03, the dark hand, [ID SH2-001]): what the game's velocity picture and
// the motion-vector picture say about NEAR things in every warp call, written to a table.
//
// Why: on about 2 made-up pictures in 100 of a quick hand swing the hand is covered by its own sleeve (note
// 2026-12-03b, section 5). The reader's suspect (dossier 24): the velocity picture the warp colours moving pixels by
// is wrong for that one call (re-packed in place, or one frame stale / filed under the other eye). This measures it
// instead of guessing: per call, over a grid of sample points, for pixels nearer than the near line:
//   how many are drawn as moving, how many are not; the summed length of their velocity; the summed length of their
//   motion vector. A call whose velocity is several times too long (or too short) against its motion vectors, or
//   whose moving pixels suddenly sit somewhere else, stands out of the table.
//
// ON only while a file `sh2vr_velstats.txt` holding `1` is in the profile. Output: `sh2vr_velstats.tsv` beside it,
// one line a call (written about three calls late: the numbers are read back from the graphics card).
// It runs before our own what-moves picture is written, so it sees the pictures as the injector handed them over.
#pragma once

#include "ownmask.h"

namespace sh2vr::velstats {

void tick(float delta);   // the game thread: is the probe asked for
void before_warp(ID3D12GraphicsCommandList* list, const ownmask::Tex& mv, const ownmask::Tex& depth, const ownmask::Tex& velocity, const float* src_v2c, int eye, int mode);

// File value 2 = the probe AND the candidate fix: a copy of the velocity picture in which a near pixel's velocity that
// is far longer than its motion vector is cut back to the motion vector's length. Null = hand the warp the original.
// The copy is in the pixel-shader-read state. Call after before_warp() of the same call.
ID3D12Resource* fixed_velocity(ID3D12GraphicsCommandList* list, const ownmask::Tex& mv, const ownmask::Tex& depth, const ownmask::Tex& velocity, const float* src_v2c);

} // namespace sh2vr::velstats
