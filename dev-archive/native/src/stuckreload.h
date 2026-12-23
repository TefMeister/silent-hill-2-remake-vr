// stuckreload.h -- the game left "reloading" for good after a shot with its own shotgun or rifle (2026-12-23, F-554).
//
// The game follows such a shot with its own pump / bolt move and holds its combat state on RangedReload (14) meanwhile.
// The pack stops that move (the hand pumps instead) and blocks the call that would end the state, so 14 stays on, also
// after the pump is worked. While it is on, the game refuses every draw of a weapon of its own.
// [verified-live 2026-12-23, robot, b178: shotgun n=4, rifle n=1]
// The cure: 14 with no animation playing on James's body for STUCK_RELOAD_S = stuck, and the combat part's own
// InteruptCombat() ends it (the game's spelling): the gun stays in the hand, the pump stays owed.
// [verified-live 2026-12-23, robot, called by hand, n=6]
//
// The rule is pure (tests/stuckreload_test.cpp runs this very code); stuckreload.cpp asks the game and makes the call.
#pragma once

namespace sh2vr {

struct StuckReload {
    float still_s = 0.0f;   // how long the state has been on with nothing playing
    int tries = 0;          // calls made in this stuck state

    // one look; true = end it now. A call that did not help is tried again after the same wait, `most` times, then left
    bool look(bool reloading, bool animating, float delta, float limit_s, int most) {
        if (!reloading) { still_s = 0.0f; tries = 0; return false; }
        if (animating) { still_s = 0.0f; return false; }
        still_s += delta;
        if (still_s < limit_s || tries >= most) return false;
        still_s = 0.0f;
        ++tries;
        return true;
    }
};

namespace stuckreload {
void tick(float delta);   // once a frame, on the game thread, before the holsters (a draw asked this frame finds the state ended)
} // namespace stuckreload

} // namespace sh2vr
