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

// ---- brightness by place (mode 3; Tefa's yes of 2027-01-01) ----
// Where the view is: under a roof or under the sky. Asked with a handful of lines upwards from the view (steadyroof.cpp);
// here only what the answers mean.
enum class Place { UNKNOWN, INSIDE, OUTSIDE };

// One look: `hits` of `rays` lines upwards met something. Nearly all = a roof; nearly none = the sky; in between (a porch,
// a doorway, beside a wall) the look decides nothing and the place stays what it was. The very first look has to decide:
// more than half = inside.
// b236 (Tefa on b235: "it actually changes even outside sometimes, when under a rooftop or something"): a roof alone is
// not a room: a shop's awning or a porch has one too. A room also has WALLS: `walls` of the level lines sent out at head
// height met something close by. A roof with open sides decides nothing (the place stays; the very first look: outside).
inline Place read_place(int hits, int rays, int walls, Place before, int inside_from, int outside_to, int walls_from) {
    if (rays <= 0) return before;
    if (hits <= outside_to) return Place::OUTSIDE;
    if (hits >= inside_from && walls >= walls_from) return Place::INSIDE;
    if (before == Place::UNKNOWN) return hits * 2 > rays && walls >= walls_from ? Place::INSIDE : Place::OUTSIDE;
    return before;
}

// The place changes only after the looks have said the same new thing for `hold_s` running: one look through a window
// frame or under a sign changes nothing. The first place is taken at once. True when the place changed.
struct PlaceState { Place now = Place::UNKNOWN; Place leaning = Place::UNKNOWN; float leaning_s = 0.0f; };
inline bool place_step(PlaceState& s, Place reading, float dt, float hold_s) {
    if (reading == Place::UNKNOWN) return false;
    if (s.now == Place::UNKNOWN) { s.now = reading; s.leaning = reading; s.leaning_s = 0.0f; return true; }
    if (reading == s.now) { s.leaning = s.now; s.leaning_s = 0.0f; return false; }
    if (s.leaning != reading) { s.leaning = reading; s.leaning_s = 0.0f; }
    s.leaning_s += dt;
    if (s.leaning_s < hold_s) return false;
    s.now = reading; s.leaning_s = 0.0f;
    return true;
}

// the held point slides to the new place's point, the whole way from 0 to 1 in `full_s`; never past it
inline float slide(float now, float want, float dt, float full_s) {
    if (full_s <= 0.0f) return want;
    const float step = dt / full_s;
    if (now < want) return now + step > want ? want : now + step;
    return now - step < want ? want : now - step;
}

// b237 (Tefa on b236: "street is way too bright looking out from inside"): the room's exposure is right for the room, so the
// street through the window is drawn about 3 steps too bright. The engine's local exposure pulls only the BRIGHT parts of
// the picture down (its highlight contrast: 1 = untouched, 0.5 = a bright part half as many steps over). It works on the
// picture, place by place, not on where the head points. Under a roof it goes to `target`, under the sky back to the
// volume's own; in between along the same slide as the held point.
inline float inside_fraction(float point, float sky, float roof) {   // 0 under the sky .. 1 under a roof
    if (std::fabs(sky - roof) < 1e-6f) return 0.0f;
    const float f = (sky - point) / (sky - roof);
    return f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
}
inline float window_scale(float own, float target, float fraction) {
    if (fraction <= 0.0f) return own;
    if (fraction >= 1.0f) return target;
    return own + (target - own) * fraction;
}

// does the picture's exposure stand where our held value puts it? Both in steps; the area's bias moves the picture by
// that many steps (a bias of -2 = 2 steps more halving: street 7.6 held, bias -2, exposure 9.6).
inline float wanted_exposure_steps(float held_step, float bias) { return held_step - bias; }
inline bool holds(float exposure_steps_read, float held_step, float bias, float within) {
    return std::fabs(exposure_steps_read - wanted_exposure_steps(held_step, bias)) <= within;
}

// the switch file's text: "<mode> [<point>] [<inside point>]". mode 0 off, 1 log only, 2 hold at one point, 3 by place
// (point = under the sky, inside point = under a roof). Anything unreadable = off.
struct Wanted { int mode = 0; float point = 0.5f; float inside = 0.5f; };
struct Defaults { int mode; float hold_point, outside, inside; };
inline Wanted parse(const char* text, const Defaults& d, bool file_there) {
    Wanted w{d.mode, d.mode == 3 ? d.outside : d.hold_point, d.inside};
    if (!file_there || text == nullptr) return w;
    int m = 0; float p = 0.0f, in = 0.0f;
    const int n = sscanf_s(text, "%d %f %f", &m, &p, &in);
    if (n < 1 || m < 0 || m > 3) { w.mode = 0; return w; }
    w.mode = m;
    w.point = m == 3 ? d.outside : d.hold_point;
    if (n >= 2 && p >= 0.0f && p <= 1.0f) w.point = p;
    if (n >= 3 && in >= 0.0f && in <= 1.0f) w.inside = in;
    return w;
}

} // namespace sh2vr::steadylight
