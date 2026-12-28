// torchdim_test.cpp -- the flashlight is never DRAWN brighter than its share of the game's (src/torchdim.h, SH2-183). No game.
#include <cstdio>

#include "../src/torchdim.h"

using namespace sh2vr::torchdim;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

// the game's own values from the log of 2026-12-29 00:14: on in 2 frames, steady (it writes nothing), off frame by frame
static const float ON[] = {14.9f, 67.2f}, OFF[] = {62.5f, 58.2f, 54.2f, 49.5f, 45.3f, 40.8f, 36.0f, 31.9f, 27.8f, 23.1f, 18.9f, 14.9f, 10.0f, 6.0f, 2.0f, 0.0f};
struct Run { float highest = 0.0f, steady = 0.0f, last = 0.0f; };

// one frame: our step before the tick, the game's tick, (our step before the picture), the picture
static Run play(bool before_picture, float share) {
    Lamp l; float light = 0.0f; Run r;
    auto frame = [&](const float* writes) {
        if (step(l, light, share)) light = l.ours;
        if (writes != nullptr) light = *writes;
        if (before_picture && step(l, light, share)) light = l.ours;
        if (light > r.highest) r.highest = light;
        r.last = light;
    };
    for (int k = 0; k < 5; ++k) frame(nullptr);
    for (const float& v : ON) frame(&v);
    for (int k = 0; k < 60; ++k) frame(nullptr);
    r.steady = r.last;
    for (const float& v : OFF) frame(&v);
    for (int k = 0; k < 5; ++k) frame(nullptr);
    return r;
}

int main() {
    const Run was = play(false, 0.2f), is = play(true, 0.2f), own = play(true, 1.0f);
    check(was.highest > 60.0f, "the old order shows the flash (the fault is in this test at all)");
    check(is.highest <= 67.2f * 0.2f + 0.01f, "never drawn above 20 % of the game's brightest");
    check(is.steady > 13.4f && is.steady < 13.5f, "steady at 20 %");
    check(is.last < 0.001f, "off is off");
    check(own.highest > 67.1f && own.last < 0.001f, "a share of 1 = the game's own lamp, untouched");
    std::printf("torchdim: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
