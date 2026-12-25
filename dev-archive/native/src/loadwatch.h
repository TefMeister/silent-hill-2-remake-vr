// loadwatch.h -- when the black of a load begins and ends (loadblack.cpp), apart so a test can run it (tests/loadwatch_test.cpp).
// Pure: no game, no UEVR.
#pragma once

namespace sh2vr {

struct LoadWatch {
    enum class Say { NOTHING, CAME, WENT, TOO_LONG };
    static constexpr int NOT_LOOKED = -2;

    float look_s; int gone_looks; float max_s;
    float since = 1e9f, up_s = 0.0f;   // since: the first frame looks at once
    int gone = 0;
    bool on = false, let_go = false;

    LoadWatch(float look, int looks, float longest) : look_s(look), gone_looks(looks), max_s(longest) {}

    bool look_due(float delta) { since += delta; if (since < look_s) return false; since = 0.0f; return true; }
    bool up() const { return on; }
    bool black() const { return on && !let_go; }
    float seconds() const { return up_s; }

    // seen: 1 the load screen is on the screen, 0 it is not, NOT_LOOKED this frame did not look
    Say step(float delta, int seen) {
        if (!on) {
            if (seen != 1) return Say::NOTHING;
            on = true; let_go = false; up_s = 0.0f; gone = 0;
            return Say::CAME;
        }
        up_s += delta;
        if (seen == 1) gone = 0;
        else if (seen == 0 && ++gone >= gone_looks) {
            on = false;
            if (!let_go) return Say::WENT;
            let_go = false;
            return Say::NOTHING;   // let go by time before: the picture is back already
        }
        if (!let_go && up_s >= max_s) { let_go = true; return Say::TOO_LONG; }
        return Say::NOTHING;
    }
};

} // namespace sh2vr
