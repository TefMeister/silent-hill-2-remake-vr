// armanchor.h -- the shoulders hang under the HEADSET, not on James's capsule (2026-12-22, rows SH2-080 c/d, SH2-104).
// Measured on the pretend headset with b159: the arm copy rides James's capsule, so its shoulders sat 80 cm below the
// headset and their line was turned 90 degrees from it; a hand held 45 cm ahead was "out of reach" by 24 cm for one
// arm and 3 cm for the other. A real shoulder is about 22 cm below the eyes and a little behind them.
// `headanchor <down cm> <back cm> <follow 0..1>` in sh2vr_arms.txt: each tick the arm copy is turned about the up
// axis until its shoulder line squares with the headset's (by `follow` of what is left, so it glides) and moved so the
// shoulders' middle sits <down> below and <back> behind the headset. No key = the copy stays on the capsule.
// Which step runs last: apply() runs before the two-bone solves of the same tick; the solves then read the shoulders
// where this put them. ik.cpp's own write of the copy's place (the capsule height) runs before this and is overruled.
// Proof: arms.cpp's probe line "the shoulders' middle sits ..." must read 0 right, -<back> ahead, -<down> above, 0 degrees.
#pragma once

#include "common.h"
#include "ue.h"

namespace sh2vr::armanchor {

// the headset's own place in the world (a bare component the injector keeps on it; made on first use). False until placed.
bool head_world(ue::Vec3& pos, ue::Rot& rot);
// ik.cpp, each tick before the solves: the arm copy and its two shoulder bones' places (world)
void apply(API::UObject* mesh, const ue::Vec3& shoulder_l_ws, const ue::Vec3& shoulder_r_ws);

} // namespace sh2vr::armanchor
