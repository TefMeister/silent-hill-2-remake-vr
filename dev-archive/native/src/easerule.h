// easerule.h -- THE VIEW NEVER JUMPS AROUND A VAULT: the numbers (SH2-231, F-803; 2027-01-01). Used by viewease.cpp.
// Tefa, real headset, b240: "vaulting over a window sill, there is a little jerk just a few frames where the picture
// pulls back and forth". Recorded frame by frame on the pretend headset (b242, viewtrace): when a vault begins the
// game's eye goes 14 cm BACK for one frame, 30 cm forward in the next, 9 more in the third (the pack's view switches
// from James's middle to the place between his eyes, with one frame of the game's own camera in between); when it ends
// the eye goes 19 cm back and 8 up in ONE frame (the pack switches back); in between one frame drops 6 cm (he lands).
// The cure is at the last step before the injector: whatever the game's eye does, the eye handed on may not jump. A
// frame that is out of line starts a short glide: the eye shown goes towards the eye wanted, slowly at first, and is
// exactly on it when the glide is over (the pull grows as the time runs out), so a moving eye is met too.
// Pure numbers, no game: tests/easerule_test.cpp runs this very code on the recorded frames.
#pragma once

#include <cmath>

namespace sh2vr::easerule {

struct Numbers {
    double jump_cm = 4.0;      // a frame whose step differs from the step before it by more than this is a jump
    double glide_s = 0.40;     // the glide's length
    double soft_s = 0.12;      // how soft it starts (the pull's time at the glide's start; it shrinks to nought at its end)
};

struct State {
    bool have = false;         // a frame has been seen
    double in[3]{};            // the eye wanted at the last frame
    double step[3]{};          // its step at the last frame
    double shown[3]{};         // the eye handed on at the last frame
    double left = 0.0;         // seconds of glide left (0 = none: the eye shown is the eye wanted)
    int glides = 0;            // glides begun (for the log)
};

inline void start(State& s, const Numbers& n) { s.left = n.glide_s; ++s.glides; }

// One frame. `in` = the eye the game wants now; `out` = the eye to hand on. dt in seconds.
inline void frame(State& s, const double in[3], double dt, double out[3], const Numbers& n = Numbers{}) {
    if (!s.have) {
        for (int i = 0; i < 3; ++i) { s.in[i] = s.shown[i] = out[i] = in[i]; s.step[i] = 0.0; }
        s.have = true; s.left = 0.0;
        return;
    }
    double step[3], d2 = 0.0;
    for (int i = 0; i < 3; ++i) { step[i] = in[i] - s.in[i]; const double d = step[i] - s.step[i]; d2 += d * d; }
    if (d2 > n.jump_cm * n.jump_cm) start(s, n);
    if (s.left > 0.0) {
        const double tau = n.soft_s * (s.left / n.glide_s);
        const double k = tau > 1e-6 && dt > 0.0 ? 1.0 - std::exp(-dt / tau) : 1.0;
        for (int i = 0; i < 3; ++i) s.shown[i] += (in[i] - s.shown[i]) * k;
        s.left -= dt;
        if (s.left <= 0.0) { s.left = 0.0; for (int i = 0; i < 3; ++i) s.shown[i] = in[i]; }
    } else {
        for (int i = 0; i < 3; ++i) s.shown[i] = in[i];
    }
    for (int i = 0; i < 3; ++i) { s.in[i] = in[i]; s.step[i] = step[i]; out[i] = s.shown[i]; }
}

} // namespace sh2vr::easerule
