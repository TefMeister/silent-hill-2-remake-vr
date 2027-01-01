// wallfade_rule.h -- THE HEAD PAST A WALL: how dark the picture is (SH2-235, 2027-01-01).
// Since our own roomscale walk (headwalk.cpp, SH2-224) the view is never held back: James stops at a wall, a desk or a
// locked door and the head goes on, so the head can stand INSIDE or BEHIND what stopped him. There the picture goes
// dark, by how far the head is through the surface, and comes back as the head returns.
// What must stay free is Tefa's own case (b236): "when i try to look over the desk, like lean forward": a desk stops
// James too, yet a head OVER it is in free air. So the darkness is not decided by the head's distance from James alone:
// a level line at the head's own height, from over James's spot to the head, is asked (the game's own line, the drawn
// triangles). Where it MEETS something the darkness goes by the head's way through that surface. Where it is free, James
// was stopped by something low or by something no line sees (measured 2027-01-01: the chain-link fence of the first
// street lets the line through): dark only from 60 to 100 cm, further than anyone leans over a desk. Where the line
// cannot be asked at all, the plain distance decides (40 to 70 cm).
// Pure numbers, no game: tests/wallfade_rule_test.cpp runs this very code.
#pragma once

#include <algorithm>

namespace sh2vr::wallfade_rule {

struct Numbers {
    double free_cm = 25.0;       // within the free lean nothing is ever darkened
    double before_cm = 12.0;     // the darkening starts this far in front of the surface (the picture's near cut is about there)
    double after_cm = 12.0;      // fully dark this far through it
    double blocked_s = 0.15;     // James must have been stopped for this long (a kerb stops him for a frame or two)
    double per_s = 6.0;          // the darkness changes at most this much a second (full in 1/6 s), never in one frame
    double plain_from_cm = 40.0; // no line to ask: dark from this distance of the head from James ...
    double plain_full_cm = 70.0; // ... to this
    int halvings = 5;            // how finely the surface's place on the line is found
    double far_from_cm = 60.0;   // the line is free, yet James is stopped (a chain-link fence, a barrier nobody sees, a desk):
    double far_full_cm = 100.0;  // dark from this distance to this; a lean over a desk ends before it
};

struct State {
    double blocked_s = 0.0;      // James has been stopped for this long, without a break
    double dark = 0.0;           // the darkness now, 0 to 1
};

inline double clamp01(double v) { return v < 0.0 ? 0.0 : v > 1.0 ? 1.0 : v; }

// Where on a line of `len` cm the first thing stands. `meets(cm)` says whether the line from its start to `cm` meets
// anything (true for every length past the first surface). Under 0: nothing on the whole line.
template <class F>
inline double first_hit(F&& meets, double len, int halvings) {
    if (!(len > 0.0) || !meets(len)) return -1.0;
    double lo = 0.0, hi = len;
    for (int i = 0; i < halvings; ++i) {
        const double mid = (lo + hi) * 0.5;
        if (meets(mid)) hi = mid; else lo = mid;
    }
    return (lo + hi) * 0.5;
}

// The darkness wanted for a head `offset_cm` from James on the level.
// line: 1 = the line could be asked (hit_cm = the surface's distance from James on it, under 0 = nothing there: far_from/far_full);
//       0 = it could not: the plain distance decides.
inline double wanted(int line, double offset_cm, double hit_cm, const Numbers& n = Numbers{}) {
    if (!(offset_cm > n.free_cm)) return 0.0;
    if (line == 0) return clamp01((offset_cm - n.plain_from_cm) / (n.plain_full_cm - n.plain_from_cm));
    // the darker of the two: what stopped him may be low or unseen and a wall may stand further on (measured: a surface
    // 110 cm on, James stopped before it: the darkness fell from 0.75 to 0.07 as the line first reached that surface)
    const double by_far = clamp01((offset_cm - n.far_from_cm) / (n.far_full_cm - n.far_from_cm));
    if (hit_cm < 0.0) return by_far;
    return (std::max)(by_far, clamp01((offset_cm - hit_cm + n.before_cm) / (n.before_cm + n.after_cm)));
}

// One view. walking: James is the player's and our walk is on; stopped: he was asked to go and could not;
// want: wanted() for this view (only looked at while he has been stopped long enough). Returns the darkness to show.
inline double step(State& s, bool walking, bool stopped, double want, double dt, const Numbers& n = Numbers{}) {
    if (!(dt > 0.0)) return s.dark;
    s.blocked_s = walking && stopped ? s.blocked_s + dt : 0.0;
    const double to = walking && s.blocked_s >= n.blocked_s ? clamp01(want) : 0.0;
    const double most = n.per_s * dt;
    s.dark += (std::max)(-most, (std::min)(most, to - s.dark));
    if (s.dark < 1e-4) s.dark = 0.0;
    return s.dark;
}

// Was James stopped in this move? He was asked `wanted_cm` and went `moved_cm`.
inline bool stopped(double wanted_cm, double moved_cm) { return wanted_cm > 0.2 && moved_cm < 0.5 * wanted_cm; }

} // namespace sh2vr::wallfade_rule
