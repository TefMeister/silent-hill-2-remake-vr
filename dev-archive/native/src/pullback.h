// pullback.h -- a part pulled back by the hand and sent home (the tommy gun's bolt), pure numbers (2026-12-23, SH2-107;
// tests/pullback_test.cpp runs this very code). The same feel as the pistol's slide in rack.cpp: the part follows the hand
// a little softly, fully back counts once, then pushing it forward again or letting go sends it home. Let go before it was
// fully back = nothing happened.
#pragma once

#include <algorithm>

namespace sh2vr {

struct PullBack {
    enum What { NOTHING, FULLY_BACK, HOME };

    double travel = 0.0;     // 0 at rest .. 1 fully back
    bool pulled = false;     // it was fully back in this hold

    // one tick of a hold: the hand `hand_cm` back from where it took the part; `full_cm` = a full pull
    What hold(double hand_cm, double full_cm, double follow, double pulled_at, double home_at) {
        const double want = std::clamp(full_cm > 0.0 ? hand_cm / full_cm : 0.0, 0.0, 1.0);
        travel += (want - travel) * follow;
        if (!pulled && travel >= pulled_at) { pulled = true; return FULLY_BACK; }
        if (pulled && travel <= home_at) { pulled = false; return HOME; }
        return NOTHING;
    }
    What let_go() {
        const bool was = pulled;
        pulled = false;
        return was ? HOME : NOTHING;
    }
    void spring(double step) { travel = std::max(0.0, travel - step); }   // nobody holds it: it runs forward
    void reset() { travel = 0.0; pulled = false; }
};

} // namespace sh2vr
