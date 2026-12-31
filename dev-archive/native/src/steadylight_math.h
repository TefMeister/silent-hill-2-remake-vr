// steadylight_math.h -- the pure numbers of steadylight.cpp (SH2-160), tested by tests/steadylight_test.cpp. No game.
#pragma once

#include <cmath>
#include <cstdio>

namespace sh2vr::steadylight {

// The ONE brightness a volume is held at, between the lowest and highest its own settings let the picture adapt to.
// `point` 0 = the volume's lowest, 1 = its highest, in between along the scale the eye reads evenly:
// with the engine's extended range the two numbers are already exposure steps (EV100), so a straight line;
// otherwise they are light levels, so the line runs between their logarithms (the halfway point of 1 and 100 is 10).
inline float held_point(float lo, float hi, float point, bool exposure_steps) {
    if (point < 0.0f) point = 0.0f;
    if (point > 1.0f) point = 1.0f;
    if (hi < lo) { const float t = lo; lo = hi; hi = t; }
    if (exposure_steps || lo <= 0.0f) return lo + (hi - lo) * point;
    return lo * std::pow(hi / lo, point);
}

// The exposure a picture was drawn with, as steps: how many times the light was halved. It is the area's brightness step
// minus its bias: 0.00129 on the street = 9.6 = 7.6 + 2, 0.03125 in the mannequin room = 5.0 = 3 + 2, the two ends of
// that area's range of 3 to 7.6 with bias -2 [measured 2026-12-05 and 2026-12-31]. Nought or less = not a reading.
inline float exposure_steps(float exposure) { return exposure > 0.0f ? -std::log2(exposure) : 0.0f; }

// a volume's range already is one point (the game holds it still itself, or we did): nothing to do
inline bool already_still(float lo, float hi) { return std::fabs(hi - lo) <= 1e-4f * (std::fabs(hi) > 1.0f ? std::fabs(hi) : 1.0f); }

// the switch file's text: "<mode> [<point>]". mode 0 off, 1 log only, 2 hold. Anything unreadable = off.
struct Wanted { int mode = 0; float point = 0.5f; };
inline Wanted parse(const char* text, int default_mode, float default_point) {
    Wanted w{default_mode, default_point};
    if (text == nullptr) return w;
    int m = 0; float p = 0.0f;
    const int n = sscanf_s(text, "%d %f", &m, &p);
    if (n < 1 || m < 0 || m > 2) { w.mode = 0; return w; }
    w.mode = m;
    if (n >= 2 && p >= 0.0f && p <= 1.0f) w.point = p;
    return w;
}

} // namespace sh2vr::steadylight
