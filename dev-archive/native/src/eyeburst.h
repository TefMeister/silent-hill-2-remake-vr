// eyeburst.h -- A TOOL, not a feature (2026-12-30, the shimmer, [ID SH2-082]): MANY FINISHED PICTURES OF THE LEFT EYE, ONE FRAME AFTER THE
// OTHER, SAVED TO A FILE ON ASK. eyeshot.h gives one picture every half second; a shimmer lives between two frames, and a video softens it.
//
// ASK: save `sh2vr_eyeburst.txt` in the profile: "<gain> <pictures> <x> <y> <width> <height>" (pixels of the finished eye picture; the width a
// multiple of 4). THE ANSWER: `sh2vr_eyeburst.raw` beside it: four numbers of 4 bytes ('EB01', width, height, pictures), then the brightness
// of every point, one byte, picture after picture. The same tone as eyeshot: c * gain, c / (1 + c), power 1 / 2.2.
//
// How: right AFTER the left eye's DLSS call on the same command list, so it is that frame's own fresh picture. One small compute step per
// frame writes into one long buffer on the card; it is read back once, after the last. It touches only what DLSS changes too (heaps, compute
// root signature, program), as eyeshot does since F-762. No file: nothing.
#pragma once

struct ID3D12GraphicsCommandList;
struct ID3D12Resource;

namespace sh2vr::eyeburst {

bool tick(float delta);   // the game thread; true while the ask file exists (dlssprobe installs its stand-in then)
void on_evaluated(ID3D12GraphicsCommandList* list, bool left_eye, ID3D12Resource* output);   // the render thread, after the DLSS call

} // namespace sh2vr::eyeburst
