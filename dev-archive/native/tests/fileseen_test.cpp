// fileseen_test.cpp -- a command file left from an earlier run is not run (src/fileseen.h, SH2-138 / F-606). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/fileseen.h"

static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    { sh2vr::FileSeen f; check(!f.changed(true, 100), "left from an earlier run: only remembered"); check(!f.changed(true, 100), "and still not run"); check(f.changed(true, 200), "written while the game runs: run"); check(!f.changed(true, 200), "once"); }
    { sh2vr::FileSeen f; check(!f.changed(false, 0), "no file at the start"); check(f.changed(true, 300), "made while the game runs: run"); }
    { sh2vr::FileSeen f; f.changed(true, 100); check(!f.changed(false, 0), "taken away: nothing"); check(!f.changed(true, 100), "the same one back: nothing"); check(f.changed(true, 50), "another one put there, an older one too: run"); }
    std::printf("fileseen: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
