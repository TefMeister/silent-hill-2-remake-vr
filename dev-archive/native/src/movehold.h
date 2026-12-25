// movehold.h -- when the weapon in James's own hand is to be seen, around a vault, squeeze, crawl or climb (pure logic, no
// game: tests/movehold_test.cpp). Used by moveweapon.cpp ([ID SH2-097]).
#pragma once

namespace sh2vr {

struct MoveHold {
    enum class Do { NOTHING, SHOW, HIDE };
    float max_after_s;          // after the move the pack has this long to hang the weapon back on the VR arms
    bool managing = false;      // a move began and the weapon is not back on the arms yet
    bool timed_out = false;     // the last move ended by time: the weapon never came back to the arms
    float after_s = 0.0f;

    // in_move: a move plays in James's own body. body_drawn: his body is on show (it is hidden for the first tenth of a second).
    // on_arms: the weapon hangs on our VR arms. arms_shown: the arms are on show. seen: the weapon's own visible switch.
    Do look(bool in_move, bool body_drawn, bool on_arms, bool arms_shown, bool seen, float dt) {
        if (in_move) {
            managing = true; timed_out = false; after_s = 0.0f;
            if (on_arms) return Do::NOTHING;   // not handed over yet: it goes with the arms
            return body_drawn == seen ? Do::NOTHING : body_drawn ? Do::SHOW : Do::HIDE;
        }
        if (!managing) return Do::NOTHING;
        after_s += dt;
        if (on_arms) { managing = false; return arms_shown && !seen ? Do::SHOW : Do::NOTHING; }   // arms hidden: it is shown with them
        if (after_s >= max_after_s) { managing = false; timed_out = true; return seen ? Do::NOTHING : Do::SHOW; }
        return seen ? Do::HIDE : Do::NOTHING;   // James's arms are folded away again: a weapon there would hang at his shoulder
    }
};

} // namespace sh2vr
