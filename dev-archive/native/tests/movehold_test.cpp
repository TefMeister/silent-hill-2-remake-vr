// movehold_test.cpp -- when the weapon in James's hand is seen around a move (src/movehold.h, SH2-097). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/movehold.h"

using sh2vr::MoveHold;
using Do = MoveHold::Do;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

struct World {   // the weapon as the game holds it: driven the way moveweapon.cpp drives it, 72 frames a second
    MoveHold h{1.0f};
    bool on_arms = true, seen = true, arms = true, body = false, move = false;
    int switches = 0;
    void frame() {
        const Do d = h.look(move, body, on_arms, arms, seen, 1 / 72.0f);
        if (d == Do::SHOW) { seen = true; ++switches; }
        if (d == Do::HIDE) { seen = false; ++switches; }
    }
    void go(float s) { for (float t = 0; t < s; t += 1 / 72.0f) frame(); }
};

int main() {
    { World w; w.go(5); check(w.switches == 0 && w.seen, "no move: never touched"); }
    {   // a squeeze: the pack hands over at once, the body comes after 0.1 s, the weapon is back at once
        World w; w.move = true; w.on_arms = false; w.arms = false;
        w.go(0.1f); check(!w.seen, "hidden with the body for the first tenth of a second");
        w.body = true; w.go(2); check(w.seen && w.switches == 2, "then seen for the whole move, switched twice only");
        w.move = false; w.arms = true; w.on_arms = true; w.frame(); check(w.seen && !w.h.managing, "back on the arms: seen, and let go of");
        w.seen = false; w.go(1); check(!w.seen, "after that it is nobody's business here");
    }
    {   // a vault: the pack is late at both ends
        World w; w.move = true; w.arms = false; w.seen = false; w.body = true;   // still on the arms, hidden with them
        w.go(0.2f); check(!w.seen && w.switches == 0, "not handed over yet: left alone");
        w.on_arms = false; w.frame(); check(w.seen, "handed over: seen in the same look");
        w.move = false; w.frame(); check(!w.seen && w.h.managing, "the move is over, not on the arms yet: hidden");
        w.go(0.3f); check(!w.seen, "and stays hidden");
        w.on_arms = true; w.arms = true; w.frame(); check(w.seen && !w.h.managing, "on the arms: seen");
    }
    {   // back on the arms while the pack keeps the arms hidden (a menu): shown later, with them
        World w; w.move = true; w.on_arms = false; w.body = true; w.go(1); w.move = false; w.arms = false; w.frame();
        w.on_arms = true; w.frame(); check(!w.seen && !w.h.managing, "arms hidden: not shown on them");
    }
    {   // it never comes back
        World w; w.move = true; w.on_arms = false; w.body = true; w.go(1); w.move = false; w.go(0.9f); check(!w.seen, "waits");
        w.go(0.2f); check(w.seen && w.h.timed_out && !w.h.managing, "after the longest wait: shown where it is, never lost");
        w.move = true; w.frame(); check(!w.h.timed_out, "the next move starts afresh");
    }
    {   // a second move before the weapon is back
        World w; w.move = true; w.on_arms = false; w.body = true; w.go(1); w.move = false; w.go(0.1f); w.move = true; w.frame();
        check(w.seen && w.h.managing, "a move right behind the first: seen again at once");
    }
    std::printf("movehold: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
