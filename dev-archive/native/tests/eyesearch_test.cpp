// eyesearch_test.cpp -- the search for the eye's place never ends for good (src/eyesearch.h, SH2-065, F-759). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/eyesearch.h"

using namespace sh2vr::eyesearch;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

int main() {
    {   // Tefa's evening of 2026-12-28: the eye far from James for two minutes, then near him again
        Search s; uint64_t t = 1000; int looked = 0, said = 0;
        for (int f = 0; f < 8640; ++f, t += 14) if (s.due(t)) { ++looked; said += s.miss(t); }
        check(looked >= EAGER + 400 && looked <= EAGER + 490, "two minutes without the eye: 200 quick tries, then four a second");
        check(said == 2, "and two lines in the log, not hundreds");
        const uint64_t back = t; while (!s.due(t)) t += 14;
        check(t - back <= SLOW_MS, "the eye is back: looked for within a quarter of a second");
        s.found(); check(!s.slow() && s.due(t), "found: the next loss starts with quick tries again");
    }
    {   // a long evening: a hundred short losses of five misses each, found again every time
        Search s; uint64_t t = 0; bool ever_slow = false;
        for (int k = 0; k < 100; ++k) { for (int f = 0; f < 5; ++f, t += 14) { s.miss(t); ever_slow |= s.slow(); } s.found(); }
        check(!ever_slow, "short losses do not add up over a run");
    }
    std::printf("eyesearch: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
