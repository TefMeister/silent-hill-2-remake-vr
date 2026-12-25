// emptywatch.h -- the hand stays empty (2026-12-24; SH2-118 and SH2-117; tests/emptywatch_test.cpp runs this very code).
// After a load, and after the player puts a weapon away, the hand is MEANT to be empty, for as long as he takes nothing. What
// comes into it with nothing done by him goes back. Until b180 the watch ended 25 s after a load and 1.5 s after a put-away;
// the game drew the shotgun 65 s after a load with nobody touching anything [verified-live 2026-12-25, real headset, n=1].
// `his` = the player did something a weapon may come from (a grip, a menu, the trigger, interact, a cutscene): for HIS_S after
// it a weapon that comes is his, and from then on the hand is his business until he puts it away again. So a gun the game
// takes and hands back by itself (a ladder, a vault) is never touched.
#pragma once

namespace sh2vr {

struct EmptyWatch {
    enum Do { NOTHING, PUT_BACK, GAVE_UP };
    static constexpr float HIS_S = 2.5f;              // a weapon may come this long after what the player did
    static constexpr float AWAY_SHOWS_S = 1.5f;       // a put-away that does not show within this did not happen
    static constexpr float BETWEEN_S = 0.4f;          // a put-back gets this long to show before it is asked again
    static constexpr float QUIET_S = 5.0f;            // empty this long: the tries count from nought again
    static constexpr int TRIES = 4;

    float his_s = 0.0f, wait_s = 0.0f, away_s = 0.0f, quiet_s = 0.0f;
    bool meant_empty = false;
    bool until_empty = false;   // the player's put-away is still on its way: a full hand is no news until it was seen empty
    int tries = 0;

    void after_load() { meant_empty = true; until_empty = false; his_s = wait_s = quiet_s = 0.0f; tries = 0; }
    void after_put_away() { after_load(); until_empty = true; away_s = AWAY_SHOWS_S; }   // the grip that did it is used up
    void stop() { meant_empty = false; }
    bool on() const { return meant_empty; }

    Do tick(float delta, bool full, bool his) {
        if (his) his_s = HIS_S; else if (his_s > 0.0f) his_s -= delta;
        if (!meant_empty) return NOTHING;
        if (until_empty) {
            if (!full) until_empty = false;
            else if ((away_s -= delta) <= 0.0f) stop();
            return NOTHING;
        }
        if (wait_s > 0.0f) wait_s -= delta;
        if (!full) {
            if ((quiet_s += delta) > QUIET_S) tries = 0;
            return NOTHING;
        }
        quiet_s = 0.0f;
        if (his_s > 0.0f) { stop(); return NOTHING; }
        if (wait_s > 0.0f) return NOTHING;
        if (tries >= TRIES) { stop(); return GAVE_UP; }
        ++tries;
        wait_s = BETWEEN_S;
        return PUT_BACK;
    }
};

} // namespace sh2vr
