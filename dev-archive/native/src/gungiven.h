// gungiven.h -- a gun James has just been given goes into the hand (SH2-206, b226, 2026-12-31).
// Pure: tests/gungiven_test.cpp runs this very code; holsters.cpp asks it once a look.
#pragma once

namespace sh2vr {

// How many of each gun he carries, look by look: -1 = it could not be asked. The first answer for a James is only taken down:
// what a save brings is not a gift.
struct GunGiven {
    static constexpr int GUNS = 3;
    int had[GUNS] = {-1, -1, -1};

    void new_player() { for (int& h : had) h = -1; }
    int look(const int (&now)[GUNS]) {   // the gun that is new since the last look, or -1
        int fresh = -1;
        for (int i = 0; i < GUNS; ++i) {
            if (now[i] < 0) continue;
            if (had[i] == 0 && now[i] > 0 && fresh < 0) fresh = i;
            had[i] = now[i];
        }
        return fresh;
    }
};

} // namespace sh2vr
