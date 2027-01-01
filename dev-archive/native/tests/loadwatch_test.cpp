// loadwatch_test.cpp -- when the black of a load begins and ends (src/loadwatch.h, SH2-073 / SH2-089). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/loadwatch.h"

using sh2vr::LoadWatch;
using Say = LoadWatch::Say;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

struct Run {   // 60 frames a second, a look every 0.1 s, as loadblack.cpp drives it
    LoadWatch w{0.1f, 2, 300.0f};
    int came = 0, went = 0, late = 0, black = 0, frames = 0;
    void go(float seconds, int screen) {
        for (float t = 0; t < seconds; t += 1 / 60.0f) {
            const int seen = w.look_due(1 / 60.0f) ? screen : LoadWatch::NOT_LOOKED;
            const Say s = w.step(1 / 60.0f, seen);
            came += s == Say::CAME; went += s == Say::WENT; late += s == Say::TOO_LONG;
            black += w.black(); ++frames;
        }
    }
};

int main() {
    { Run r; r.go(5, 0); check(r.came == 0 && r.black == 0, "no load screen: never black"); }
    { Run r; r.go(0.02f, 1); check(r.came == 1 && r.black >= 1, "there in the first frame: black in the first frame"); }
    { Run r; r.go(1, 0); r.go(10, 1); r.go(3, 0); check(r.came == 1 && r.went == 1 && r.late == 0, "one load: came once, went once"); check(r.black > 9.8f * 60 && r.black < 10.4f * 60, "black for as long as it is up, to 0.3 s"); check(!r.w.black(), "and not after"); }
    { Run r; r.go(3, 1); r.go(0.1f, 0); r.go(3, 1); r.go(1, 0); check(r.came == 1 && r.went == 1, "one look without it is not the end"); }
    { Run r; r.go(2, 1); r.go(1, 0); r.go(2, 1); r.go(1, 0); check(r.came == 2 && r.went == 2, "two loads are two"); }
    { Run r; r.go(400, 1); check(r.late == 1 && !r.w.black(), "up for ever: let go by time, once"); check(r.black > 299 * 60 && r.black < 302 * 60, "after 300 s"); r.go(1, 0); check(r.went == 0, "its going is then nothing"); r.go(2, 1); check(r.came == 2 && r.w.black(), "and the next load is black again"); }
    {   // b240: the black stays until the light refresh has run
        sh2vr::AfterHold h{0.5f, 5.0f};
        check(!h.step(0.1f, true), "not started: nothing");
        h.start();
        int n = 0; bool out = false;
        for (; n < 1000 && !out; ++n) out = h.step(1 / 60.0f, n < 150);   // the refresh waits for 2.5 s
        check(out && n > 179 && n < 184 && !h.timed_out(), "the refresh ran after 2.5 s: the fade starts 0.5 s later");
        check(!h.step(1 / 60.0f, false), "and only once");
        h.start(); n = 0; out = false;
        for (; n < 1000 && !out; ++n) out = h.step(1 / 60.0f, true);
        check(out && n > 298 && n < 303 && h.timed_out(), "a refresh that never comes: let go after 5 s, never black for good");
        h.start(); n = 0; out = false;
        for (; n < 1000 && !out; ++n) out = h.step(1 / 60.0f, false);
        check(out && n > 28 && n < 33, "nothing waiting (the bounce light off here): only the settling time");
        h.start(); h.drop();
        check(!h.step(1.0f, false), "dropped (a new load screen, a cutscene's own black): no fade of ours");
    }
    std::printf("loadwatch: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
