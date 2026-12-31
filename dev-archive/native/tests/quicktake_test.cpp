// quicktake_test.cpp -- whose A press is it: ours (a placed gun is offered) or the game's (src/quicktake.h; SH2-206). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/quicktake.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    bool fresh = false;
    {
        sh2vr::KeptPress p;
        check(!p.poll(false, true, fresh) && !fresh, "offered, nothing pressed");
        check(p.poll(true, true, fresh) && fresh, "pressed at the gun: ours, the game does not see it");
        check(p.poll(true, true, fresh) && !fresh, "still down: one take only");
        check(p.poll(true, false, fresh) && !fresh, "the gun is gone from the desk, the button still down: the game does not get the rest of it");
        check(!p.poll(false, false, fresh), "let go");
        check(!p.poll(true, false, fresh) && !fresh, "the next press is the game's");
    }
    {
        sh2vr::KeptPress p;
        check(!p.poll(true, false, fresh) && !fresh, "pressed elsewhere: the game's");
        check(!p.poll(true, true, fresh) && !fresh, "held while the look comes to the gun: still the game's, no take by itself");
        p.poll(false, true, fresh);
        check(p.poll(true, true, fresh) && fresh, "a new press takes it");
    }
    std::printf("quicktake: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
