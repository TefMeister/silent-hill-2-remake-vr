// emptywatch.h -- the hand stays empty (2026-12-24; SH2-118 and SH2-117; tests/emptywatch_test.cpp runs this very code).
// Two moments, one watch: after a load the game puts a weapon in the hand by itself, up to 25 s later (the old check looked
// once, on the first tick, and never saw it: 0 of 91 kept runs); and after a put-away the game sometimes draws a weapon
// again by itself, 0.2 to 0.8 s later (cause not found). Whatever comes with no grip from the player goes back.
// A new squeeze of the player's grip, or a menu he opens, ends the watch at once: what comes then is his (`his`).
#pragma once

namespace sh2vr {

struct EmptyWatch {
    enum Do { NOTHING, PUT_BACK, GAVE_UP };
    static constexpr float AFTER_PUT_BACK_S = 1.5f;   // watched on this long after a weapon went back
    static constexpr float BETWEEN_S = 0.4f;          // a put-back gets this long to show before it is asked again
    static constexpr int TRIES = 4;

    float left_s = 0.0f, wait_s = 0.0f;
    bool until_empty = false;   // the player's put-away is still on its way: a full hand is no news until it was seen empty
    int tries = 0;

    void after_load(float s) { left_s = s; wait_s = 0.0f; until_empty = false; tries = 0; }
    void after_put_away() { left_s = AFTER_PUT_BACK_S; wait_s = 0.0f; until_empty = true; tries = 0; }
    void stop() { left_s = 0.0f; }
    bool on() const { return left_s > 0.0f; }

    Do tick(float delta, bool full, bool his) {
        if (!on()) return NOTHING;
        if (his) { stop(); return NOTHING; }
        if (until_empty) {
            left_s -= delta;
            if (!full) { until_empty = false; left_s = AFTER_PUT_BACK_S; }   // empty now: the time counts from here
            return NOTHING;
        }
        left_s -= delta;
        if (wait_s > 0.0f) { wait_s -= delta; return NOTHING; }
        if (!full) return NOTHING;
        if (tries >= TRIES) { stop(); return GAVE_UP; }
        ++tries;
        wait_s = BETWEEN_S;
        left_s = AFTER_PUT_BACK_S;
        return PUT_BACK;
    }
};

} // namespace sh2vr
