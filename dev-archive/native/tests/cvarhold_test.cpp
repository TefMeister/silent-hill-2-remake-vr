// cvarhold_test.cpp -- a chosen engine value stays in force after the game puts its own back (src/cvarhold.h, SH2-182 / F-760).
// Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/cvarhold.h"

using sh2vr::CvarHold;
using Do = sh2vr::CvarHold::Do;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    {   // the fault itself, from the log of 2026-12-29 19:03: 67 at the menu, the game writes 58 once before the load screen
        CvarHold h; h.arm(67.0f);
        float cvar = 67.0f; int puts = 0, at58 = 0;
        for (int s = 0; s < 300; ++s) {
            if (s == 48) cvar = 58.0f;
            if (h.look(cvar, 1.0f) == Do::PUT) { cvar = 67.0f; ++puts; }
            if (cvar < 60.0f) ++at58;
        }
        check(puts == 1, "the game's one write is answered once"); check(at58 == 0, "no second is left at 58"); check(cvar == 67.0f, "play runs at 67");
    }
    {   // two loads in one run, minutes apart: each is answered, neither counts as a fight
        CvarHold h; h.arm(67.0f); int puts = 0; float cvar = 67.0f;
        for (int s = 0; s < 3600; ++s) { if (s % 120 == 60) cvar = 58.0f; const Do d = h.look(cvar, 1.0f); if (d == Do::PUT) { cvar = 67.0f; ++puts; } check(d != Do::GIVE_UP, "loads far apart never end the hold"); }
        check(puts == 30, "thirty loads in an hour, thirty answers");
    }
    {   // something that writes its own value all the time: a few tries, then left alone, said once
        CvarHold h; h.arm(67.0f); int puts = 0, gave = 0;
        for (int s = 0; s < 600; ++s) { const Do d = h.look(58.0f, 1.0f); puts += d == Do::PUT; gave += d == Do::GIVE_UP; }
        check(puts == CvarHold::MAX_PUTS, "a fight ends after a few tries"); check(gave == 1, "and is said once");
        h.arm(67.0f); check(h.look(58.0f, 1.0f) == Do::PUT, "the file written again: tried again");
    }
    { CvarHold h; check(h.look(58.0f, 1.0f) == Do::NOTHING, "no line in the file: the game's value stays"); }
    { CvarHold h; h.arm(67.0f); h.release(); check(h.look(58.0f, 1.0f) == Do::NOTHING, "line or file taken away: the game's value stays"); }
    { CvarHold h; h.arm(67.0f); check(h.look(67.0002f, 1.0f) == Do::NOTHING, "rounding is not a change"); }
    std::printf("cvarhold: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
