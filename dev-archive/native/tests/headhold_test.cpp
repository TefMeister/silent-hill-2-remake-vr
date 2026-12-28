// headhold_test.cpp -- James's body is left alone behind the load screen and at a cutscene's start (src/headhold.h, SH2-142). No game.
#include <cstdio>

#include "../src/headhold.h"

using namespace sh2vr::headhold;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

// a New Game: the load screen from 0 to `screen_off`, the cutscene from `cut` on; the first moment the body may be touched
static float first_touch(float cut, float screen_off) {
    for (float t = 0.0f; t < 30.0f; t += 0.05f) if (!hold(t < screen_off ? 1 : 0, t >= cut, t - cut, 1.0f)) return t;
    return -1.0f;
}

int main() {
    check(first_touch(2.8f, 3.2f) >= 3.75f, "Tefa's crash of 2026-12-28: nothing touched before the cutscene is a second old");
    check(first_touch(8.5f, 9.0f) >= 9.45f, "the late key (8.5 s): the same");
    check(first_touch(1.6f, 1.7f) >= 2.55f, "the quick key: the same");
    check(first_touch(1000.0f, 5.1f) < 5.2f, "a save loaded into play: touched as soon as the load screen is gone");
    check(!hold(-1, false, 0.0f, 1.0f), "the load screen not known: nothing is held back");
    check(!hold(0, true, 1.0f, 1.0f), "a cutscene a second old: the head may come back");
    std::printf("headhold: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
