// ownmask.h -- OUR OWN "what moves" picture for the frame warp's both mode (2026-12-03).
//
// Why: the warp decides what is "moving" from the game's motion vectors with ONE bar for every distance (3.1 px a
// tick at 2688; ENGINE-DOSSIER section 24). Hands need that bar low; a walking enemy a few metres off then sits right
// on it, limbs over and trunk under, flipping every other picture (Tefa, b045: "enemies and other moving things do have
// that shimmer around them"). The call carries a motion-vector TYPE; with type 2 ("object only") the warp's program
// takes the picture's two numbers raw, no scale and no camera part [inferred-static, the reader, not proven live
// before this file]. So: right before the warp's call we paint the picture ourselves (0,0 = still, 1,0 = moving),
// copy it over the motion-vector picture the call carries, and the stand-in makes the call with type 2.
//
// WHICH STEP RUNS LAST: DLSS has read the game's own motion vectors long before (the injector's DLSS hook); the
// picture the call carries is the injector's private copy, read only by this call (public source: D3D12Component.cpp).
// We write it on the injector's open list immediately before the warp records its own passes on the same list, so
// the warp reads ours. It is refilled by the injector every frame, so nothing of ours outlives the call.
//
// Proof of effect: mode 1 ("nothing moves") must take the green out of the warp's debug tint and leave the hands one
// tick behind; mode 2 ("everything moves") must do the opposite. If neither changes the picture, the warp does not
// obey type 2 and this file is a dead end to be written down as one.
#pragma once

#include <cstdint>

struct ID3D12GraphicsCommandList;
struct ID3D12Resource;

namespace sh2vr::ownmask {

struct Tex { ID3D12Resource* r = nullptr; uint32_t state = 0; };

// 0 off (the default: the call is left as the injector made it); 1 nothing moves; 2 everything moves;
// 3 moving = nearer than the near line AND drawn by the game as a moving object (hands, weapon, a thing at arm's length)
// 4 (b049) THE GRADED BAR: nearer than the near line as 3 (drawn as a moving object = moving, the whole thing). Beyond it
//   a thing is still unless its own motion in the picture, the camera's taken out (worked out as the hand test of
//   handpaste.cpp does), beats a bar: a multiple of the hand test's bar right beyond the line, growing with every metre
//   up to a cap. So a walking enemy a few metres off stands still on made-up pictures (no cut-out, no shimmer) and
//   only a really fast thing is carried. A call without that eye's earlier view uses 3's rule.
//   Measured 2026-12-03 (simulator): a per-pixel bar NEAR the eye cut hands and arms into moving and still parts and
//   read worse than both 0 and 3, so near things are taken whole.
void set_mode(int mode);
void set_near(float metres);
void set_bar(float hand_bar, float first, float grow_per_m, float cap);   // mode 4: the hand test's bar (picture units, 2 wide); the far bar = first times it at the near line, growing by grow_per_m a metre, to at most cap times
// Right before the warp's call in its both mode. true = `mv` now holds our picture: make the call with type 2.
// src_w2v / src_v2c: the drawn eye's view of this call; eye: which eye that is (0 / 1).
bool before_warp(ID3D12GraphicsCommandList* list, const Tex& mv, const Tex& depth, const Tex& velocity, const float* src_w2v, const float* src_v2c, int eye);
void report();   // one log line now and then (the game thread)

} // namespace sh2vr::ownmask
