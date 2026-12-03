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
void set_mode(int mode);
void set_near(float metres);
// Right before the warp's call in its both mode. true = `mv` now holds our picture: make the call with type 2.
bool before_warp(ID3D12GraphicsCommandList* list, const Tex& mv, const Tex& depth, const Tex& velocity, const float* src_v2c);
void report();   // one log line now and then (the game thread)

} // namespace sh2vr::ownmask
