// heldover_test.cpp -- the picked-up gun never leaves the hand: when the copy comes, goes on, is given back and goes (src/heldover.h; SH2-206).
// Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/heldover.h"

using sh2vr::HeldOver;
using Do = HeldOver::Do;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static HeldOver fresh() { return HeldOver{1.0, 35.0, 1.0, 3.0f}; }

int main() {
    const float dt = 1.0f / 72.0f;
    const double lies[3] = {60, 0, 0}, held[3] = {8, 2, 1}, held2[3] = {8.3, 2, 1}, sliding[3] = {20, 2, 1};
    {   // the whole pick-up, as in Tefa's clip of b226
        HeldOver h = fresh();
        check(h.look(false, 0, 60, lies) == Do::NOTHING && !h.on, "it lies there: nothing");
        check(h.look(true, 0, 60, lies) == Do::NOTHING, "the hand reaches for it: nothing");
        check(h.look(true, 0, 8, held) == Do::NOTHING, "the hand is on it, it still lies there: nothing");
        check(h.look(true, 0, 8, held) == Do::NOTHING, "however long the hand rests on it");
        check(h.look(true, 5, 20, sliding) == Do::NOTHING, "it jumps towards the hand: not yet");
        check(h.look(true, 6, 8, held) == Do::NOTHING, "one look in the hand is not enough");
        check(h.look(true, 7, 8.3, held2) == Do::SWAP && h.on, "it rides with the hand: the copy takes its place");
        check(h.look(true, 9, 8, held) == Do::NOTHING, "only once");
        check(h.after(true, dt) == Do::NOTHING && h.on, "a gun in hand before it is in the bag changes nothing");
        check(h.taken() == Do::NOTHING && h.on && h.owned, "in the bag: the copy goes on");
        check(h.look(false, 9, 8, held) == Do::NOTHING && h.on, "the game's pick-up is over: the copy still goes on");
        for (int i = 0; i < 60; ++i) check(h.after(false, dt) == Do::NOTHING && h.on, "the hand is never empty while the real gun is on its way");
        check(h.after(true, dt) == Do::DROP && !h.on, "the real gun is there: the copy goes");
        check(h.after(true, dt) == Do::NOTHING, "once");
        check(h.t > 0.8f && h.t < 0.9f, "how long it took is kept for the log");
        check(h.look(true, 0, 60, lies) == Do::NOTHING && !h.on, "ready for the next gun");
    }
    {   // broken off
        HeldOver h = fresh();
        h.look(true, 5, 8, held); h.look(true, 6, 8, held);
        check(h.on, "in the hand");
        check(h.look(false, 6, 8, held) == Do::GIVE_BACK && !h.on, "the pick-up is broken off: the pickup shows itself again");
        check(h.look(false, 6, 8, held) == Do::NOTHING, "once");
    }
    {   // it goes into the bag before two looks agreed
        HeldOver h = fresh();
        h.look(true, 5, 8, held);
        check(h.taken() == Do::SWAP && h.on, "the last look had it at the hand: the copy comes now");
        HeldOver far = fresh();
        far.look(true, 0, 60, lies);
        check(far.taken() == Do::NOTHING && !far.on, "never at a hand: no copy, nothing floats");
        HeldOver none = fresh();
        check(none.taken() == Do::NOTHING && !none.on && none.after(true, dt) == Do::NOTHING, "a gun that came another way");
    }
    {   // the real gun never comes
        HeldOver h = fresh();
        h.look(true, 5, 8, held); h.look(true, 6, 8, held); h.taken();
        int n = 0;
        while (h.after(false, dt) == Do::NOTHING && n < 1000) ++n;
        check(n > 200 && n < 230 && !h.on, "after three seconds the copy goes");
    }
    std::printf("heldover: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
