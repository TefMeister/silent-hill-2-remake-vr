// farshare_test.cpp -- the pure part of farshare.cpp (SH2-091): the update's list with the right eye's stores swapped for the left eye's
// (entries inside the list and entries elsewhere), the "placed in this frame already" memory, and the frame-count rule.
// Run by tests/run.sh. No game.
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../src/farshare_core.h"

namespace c = sh2vr::farshare_core;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

struct List { uintptr_t inside[8]; uintptr_t* elsewhere; int32_t count; int32_t room; };   // four entries of two addresses, then the address, the count

int main() {
    check(offsetof(List, elsewhere) == c::LIST_ELSEWHERE && offsetof(List, count) == c::LIST_COUNT, "the test's list is laid out as the engine's");
    const uintptr_t L = 0x100000, R = 0x200000, OUT1 = 0x7001, OUT2 = 0x7002;

    // the bounce light's list for the RIGHT eye: its main store, then its second store
    List a{}; a.count = 2;
    a.inside[0] = R + c::STORE_MAIN; a.inside[1] = OUT1; a.inside[2] = R + c::STORE_SECOND; a.inside[3] = OUT2;
    List b = a;
    check(c::swap_stores(&b, L, R, 1) == 1 && b.inside[0] == L + c::STORE_MAIN && b.inside[2] == R + c::STORE_SECOND, "reach 1: the main store only");
    check(b.inside[1] == OUT1 && b.inside[3] == OUT2, "where the frame's values go is never touched");
    b = a;
    check(c::swap_stores(&b, L, R, 2) == 2 && b.inside[0] == L + c::STORE_MAIN && b.inside[2] == L + c::STORE_SECOND, "reach 2: both stores");

    // the LEFT eye's list: nothing to do
    List l{}; l.count = 2; l.inside[0] = L + c::STORE_MAIN; l.inside[2] = L + c::STORE_SECOND;
    check(c::swap_stores(&l, L, R, 2) == 0 && l.inside[0] == L + c::STORE_MAIN, "the left eye's own list is left alone");

    // a list that grew: its entries lie elsewhere
    uintptr_t far_[12] = {R + c::STORE_SECOND, OUT1, 0x999, OUT2, R + c::STORE_MAIN, 0};
    List g{}; g.count = 3; g.elsewhere = far_; g.inside[0] = R + c::STORE_MAIN;
    check(c::swap_stores(&g, L, R, 2) == 2 && far_[0] == L + c::STORE_SECOND && far_[4] == L + c::STORE_MAIN && far_[2] == 0x999, "entries elsewhere are the ones changed");
    check(g.inside[0] == R + c::STORE_MAIN, "and the unused room inside is not");

    // refusals
    b = a; check(c::swap_stores(&b, L, R, 0) == 0 && b.inside[0] == R + c::STORE_MAIN, "reach 0 = off");
    b = a; check(c::swap_stores(&b, 0, R, 2) == 0 && c::swap_stores(&b, L, 0, 2) == 0 && c::swap_stores(&b, L, L, 2) == 0, "no left, no right, or one record for both: nothing");
    b = a; b.count = 99; check(c::swap_stores(&b, L, R, 2) == 0, "a count no list of this kind has: nothing");
    b = a; b.count = 0; check(c::swap_stores(&b, L, R, 2) == 0, "an empty list: nothing");
    check(c::swap_stores(nullptr, L, R, 2) == 0, "no list: nothing");

    // placed in this frame already
    c::Placed p;
    check(!p.placed(L + c::STORE_MAIN, 100), "the first eye's update places the grids");
    check(p.placed(L + c::STORE_MAIN, 100), "the second update of the same store in the same frame keeps them");
    check(!p.placed(L + c::STORE_SECOND, 100), "another store has its own memory");
    check(p.placed(L + c::STORE_SECOND, 100), "and keeps its own");
    check(!p.placed(L + c::STORE_MAIN, 101) && p.placed(L + c::STORE_MAIN, 101), "the next frame places again, once");
    for (uintptr_t s = 1; s <= 20; ++s) p.placed(s, 5);
    check(!p.placed(L + c::STORE_MAIN, 101), "a store pushed out of the memory is simply placed again (the safe side)");

    check(c::counts_agree(500, 500) && c::counts_agree(500, 501) && c::counts_agree(501, 500), "the same count, or one apart while a frame is under way");
    check(!c::counts_agree(500, 502) && !c::counts_agree(0, 4000000000u), "two or more apart: not alike");

    std::printf("farshare_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
