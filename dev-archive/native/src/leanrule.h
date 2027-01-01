// leanrule.h -- OUR OWN ROOMSCALE WALK: how far James goes towards the head at this frame (SH2-224, SH2-003; 2027-01-01).
// Tefa, real headset, b236: "when i try to look over the desk, like lean forward my whole vision gets stopped from going
// forwards, very uncofortable feeling", and: "the lean 25cm until body follows is a great idea".
// The injector's own roomscale moves James by the head's flat distance from the room's centre point and then puts the
// centre under the head whether or not he could move, so a blocked James pulls the view back. Ours (headwalk.cpp):
//   - the view is never touched: it is James's eyes plus the head's offset from the room's centre point, as always;
//   - James is moved towards the head only as far as he can go, and the centre point is moved by the SAME share of
//     the offset, so the picture does not change by the move; what he could not go stays as the head's free offset;
//   - the first FREE cm are a lean: James stands. Past them he follows until he is under the head and the head rests.
// Pure numbers, no game: tests/leanrule_test.cpp runs this very code.
#pragma once

#include <algorithm>
#include <cmath>

namespace sh2vr::leanrule {

struct Numbers {
    double free_cm = 25.0;       // a lean up to this moves only the head (Tefa's 25 cm)
    double rest_cm = 5.0;        // "under the head": closer than this ...
    double rest_speed = 8.0;     // ... with the head slower than this (cm/s) ...
    double rest_s = 0.5;         // ... for this long: James stands again and the next lean is free
    double walk_cm_s = 120.0;    // James catches up at this speed at least ...
    double walk_ahead = 1.5;     // ... or this many times the head's own speed, so a walking head is never outrun
};

struct State {
    bool following = false;      // James is walking after the head
    double rested_s = 0.0;       // how long the head has been resting over him
};

// The share (0 to 1) of the head's offset James should walk in this frame.
// offset_cm: the head's flat distance from James's own spot (the room's centre point); head_cm_s: the head's flat speed.
inline double step(State& s, double offset_cm, double head_cm_s, double dt, const Numbers& n = Numbers{}) {
    if (!(dt > 0.0) || !(offset_cm >= 0.0)) return 0.0;
    if (!s.following) {
        if (offset_cm <= n.free_cm) return 0.0;
        s.following = true; s.rested_s = 0.0;
    }
    if (offset_cm < n.rest_cm && head_cm_s < n.rest_speed) {
        s.rested_s += dt;
        if (s.rested_s >= n.rest_s) { s.following = false; s.rested_s = 0.0; return 0.0; }
    } else {
        s.rested_s = 0.0;
    }
    if (offset_cm < 0.05) return 0.0;   // nothing worth a move
    const double reach = (std::max)(n.walk_cm_s, head_cm_s * n.walk_ahead) * dt;
    return (std::min)(1.0, reach / offset_cm);
}

// James was asked to go wanted_cm and went moved_cm (a wall, a desk: less). The share of the head's offset the room's
// centre point takes with him: exactly what he went, never more (more is what held the view back), never backwards.
inline double centre_share(double share, double wanted_cm, double moved_cm) {
    if (!(wanted_cm > 1e-6) || !(share > 0.0)) return 0.0;
    return share * (moved_cm <= 0.0 ? 0.0 : moved_cm >= wanted_cm ? 1.0 : moved_cm / wanted_cm);
}

// The head's offset measured in the world (from the injector's own picture) against the same offset in the room's
// metres: they must be one length, else something else moved the view and James must not be walked by it.
inline bool agree(double world_cm, double room_cm, double loose = 0.35, double slack_cm = 3.0) {
    return std::fabs(world_cm - room_cm) <= slack_cm + loose * (std::max)(world_cm, room_cm);
}

} // namespace sh2vr::leanrule
