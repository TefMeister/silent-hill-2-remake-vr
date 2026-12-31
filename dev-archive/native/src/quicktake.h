// quicktake.h -- A PLACED GUN IS TAKEN WITHOUT THE GAME'S REACH (SH2-206, b230, 2026-12-31).
// Tefa on b225: "guns need to be just picked up and ready to fire straight away"; on b228: "it looks fine for a second, then dissapears,
// then reappears". The game always takes a thing with James's LEFT hand: 0.4 s of reaching, 0.5 s until it is in the bag, 0.7 s until its
// move is over [measured 2026-12-31, pretend headset, n=2]; the real gun can only come after that, in the right hand. So while the game
// offers one of OUR guns (looked at, near), the A press is kept from the game and we put the gun into the bag ourselves: holsters.cpp
// draws a new gun at the next picture. Without the press layer (a keyboard) the game's own take runs as before, with heldover.cpp.
// This part is the press alone, pure: tests/quicktake_test.cpp. places_item.cpp does the taking.
#pragma once

namespace sh2vr {

struct KeptPress {
    bool was = false, kept = false;
    // one poll of the pad: is A down, does the game offer a gun of ours. fresh: this press is ours. True = the game must not see A
    bool poll(bool down, bool offered, bool& fresh) {
        fresh = down && !was && offered;
        if (fresh) kept = true;
        if (!down) kept = false;   // ours until it is let go: the held rest of it would be the game's next press
        was = down;
        return kept;
    }
};

} // namespace sh2vr
