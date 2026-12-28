// torchdim.h -- the flashlight held at a share of the game's own brightness, in numbers. No engine: tests/torchdim_test.cpp.
// (row SH2-183, F-761, 2026-12-29; Tefa: "i need it to be just a constant 20% strength if possible")
//
// The game fades the lamp on over 2 frames and off over 16, writing its own full value every frame in its tick. Dimmed only
// BEFORE that tick, those frames were drawn at the game's value: off went 13.4 -> 62.5 -> 0, the flash Tefa saw. So the
// same step runs once more after the game's tick and before the picture (torch::on_post_view): that one runs last.
#pragma once

#include <cmath>

namespace sh2vr::torchdim {

struct Lamp { float game = -1.0f, ours = -1.0f; };   // what the game last wrote, what we put in its place (-1: nothing yet)

// `now` = the brightness read from the light. True: write lamp.ours to it. False: it is ours already, or the share is 1.
inline bool step(Lamp& l, float now, float share) {
    if (l.ours >= 0.0f && std::fabs(now - l.ours) <= 0.002f * (l.ours > 1.0f ? l.ours : 1.0f)) return false;   // still ours
    if (l.ours < 0.0f && l.game >= 0.0f && std::fabs(now - l.game * share) <= 0.002f) { l.ours = now; return false; }
    l.game = now;
    if (std::fabs(share - 1.0f) < 0.0005f) { l.ours = now; return false; }
    l.ours = l.game * share;
    return true;
}

} // namespace sh2vr::torchdim
