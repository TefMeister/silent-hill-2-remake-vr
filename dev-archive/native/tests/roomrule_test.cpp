// roomrule_test.cpp -- when the roomscale setting is written, and when the room is centred first (src/roomrule.h; SH2-003). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/roomrule.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    using namespace sh2vr::roomrule;
    check(must_write(true, "false"), "James is the player's, the file kept an old off: put on (the fault of 2026-11)");
    check(must_write(true, ""), "nothing known yet: put on");
    check(!must_write(true, "true"), "on and wanted on: left alone");
    check(must_write(false, "true"), "the game steers James, still on: put off");
    check(must_write(false, "true\n"), "a line end behind the value changes nothing");
    check(!must_write(false, "false"), "off and wanted off: left alone");
    check(!centre_first(0.0, 0.0, 50.0), "the head has not moved");
    check(!centre_first(0.3, 0.3, 50.0), "42 cm: James steps under the head");
    check(centre_first(0.4, 0.4, 50.0), "57 cm: the room is centred, James stays");
    check(centre_first(-2.0, 0.0, 50.0), "two metres the other way: the same");
    std::printf("roomrule: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
