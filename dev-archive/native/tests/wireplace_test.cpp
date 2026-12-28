// wireplace_test.cpp -- a power line is laid where it really hangs, however late the game puts it into the world
// (src/wireplace.h, SH2-065). Run by tests/run.sh. No game.
#include <cstdio>

#include "../src/wireplace.h"

using namespace sh2vr::wireplace;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

struct Cable {   // one loaded cable as wirepaint.cpp keeps it, looked at once a scan
    bool known = false; int mesh = -1; Where was; int laid = 0;
    Do look(int m, const Where& now) {
        const Do d = step(known, mesh, was, m, now);
        if (d == Do::PLACE) { known = true; mesh = m; was = now; ++laid; }
        if (d == Do::WAIT) known = false;
        return d;
    }
};

int main() {
    const Where zero{}, street{{44956.5, 28585.7, 184.6}, {0, -44.91, 0}, {1, 1, 1}}, further{{26274.5, 26551.2, 103.8}, {0, 73.97, 8.92}, {1, 1, 1}};
    {   // the fault itself: found in the scan before the game puts the street into the world
        Cable c;
        check(c.look(3, zero) == Do::WAIT && c.laid == 0, "loaded, not in the world: not laid at the zero point");
        check(c.look(3, zero) == Do::WAIT && c.laid == 0, "still not: still waiting");
        check(c.look(3, street) == Do::PLACE && c.laid == 1, "in the world: laid");
        check(c.was.at[0] == street.at[0], "and laid where it hangs");
        check(c.look(3, street) == Do::KEEP && c.laid == 1, "then left alone");
    }
    { Cable c; check(c.look(3, street) == Do::PLACE, "the car park: in the world from the first look"); }
    { Cable c; c.look(3, street); check(c.look(3, further) == Do::PLACE && c.laid == 2, "moved, or another cable at the same address: laid again"); }
    { Cable c; c.look(3, street); check(c.look(4, street) == Do::PLACE, "another mesh at the same address and place: laid again"); }
    { Cable c; c.look(3, street); check(c.look(3, zero) == Do::WAIT && !c.known, "a new part at a kept address, not in the world yet: the old spans go"); }
    { Where w = street; w.at[2] += 0.2; Cable c; c.look(3, street); check(c.look(3, w) == Do::KEEP, "a hair's breadth is no move"); }
    { Where w{}; w.rot[1] = 90; check(in_world(w), "a turn alone counts as in the world"); }

    { Where w = street; w.at[1] += 0.1; check(twins(street, w), "the game's own second copy, a millimetre beside the first"); }
    check(!twins(street, further), "two cables of one kind at two places are two");
    { Where w = street; w.at[2] += 25; check(!twins(street, w), "a wire a hand's breadth higher is another wire"); }

    // the puddle that shows a wire: 170 cm eyes, a wire 680 cm up is seen a fifth of the way
    check(std::fabs(puddle_at(5000, 680, 170) - 1000) < 1e-9, "a wire 50 m off and 6.8 m up lies in the puddle 10 m ahead");
    check(puddle_at(300, -50, 170) < 300.0 && puddle_at(300, -50, 170) > 290.0, "a wire under the ground does not turn the sum over");
    {
        const double james[2] = {0, 0}, low_a[3] = {3000, 0, 100}, low_b[3] = {3000, 500, 100}, high_a[3] = {4500, 0, 900}, high_b[3] = {4500, 500, 900};
        check(span_puddle(high_a, high_b, james, 0, 170) < span_puddle(low_a, low_b, james, 0, 170), "a high wire far off goes before a low one nearer by");
        const double over_a[3] = {-2000, 0, 700}, over_b[3] = {2000, 0, 700};
        check(span_puddle(over_a, over_b, james, 0, 170) < 1.0, "a wire right overhead goes first");
    }
    std::printf("wireplace: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
