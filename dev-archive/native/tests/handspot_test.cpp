// handspot_test.cpp -- the shipped src/handspot.h against what was MEASURED in the game (note 2026-12-23a): the hand's
// spot on the game's own pump must come back exactly, and the guns of ours must get the hand on the right side of the
// right handle. The expected axes were worked out apart from this code (a few lines of Python with the rotator formula).
// Build and run: bash dev-archive/native/tests/run.sh
#include <cstdio>
#include <initializer_list>

#include "../src/handspot.h"

using namespace sh2vr::handspot;

namespace {
int g_fail = 0;
void check(bool ok, const char* what, double got) { std::printf("%s  %-78s %.3f\n", ok ? "PASS" : "FAIL", what, got); if (!ok) ++g_fail; }
double off(V3 a, V3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }
} // namespace

int main() {
    // 1. the game's own shotgun: the handle is its pump bone -> the hand must land on the measured Holder_L, turned as measured
    const Spot game = spot({0, 23.25, 1.29}, true, {});
    check(off(game.pos, {5.73, 26.14, -1.42}) < 1e-6, "the game's pump: the hand on the measured spot (cm off)", off(game.pos, {5.73, 26.14, -1.42}));
    const Q4 want = from_deg(-3.3, 149.3, -46.8);
    double worst = 0;
    for (V3 v : {V3{1, 0, 0}, V3{0, 1, 0}, V3{0, 0, 1}}) worst = std::fmax(worst, off(turn(game.rot, v), turn(want, v)));
    check(worst < 1e-6, "the game's pump: turned as measured (worst axis)", worst);

    // 2. the sawn-off as installed: its fore-end at 0 / 18.55 / 2.27, 13.2 cm long: the hand bone level with it, on its left (+X)
    const Spot saw = spot({0, 18.55, 2.27}, true, {});
    check(saw.pos.y > 18.55 - 6.6 && saw.pos.y < 18.55 + 6.6, "sawn-off: the hand is level with the fore-end, not past it (cm up the gun)", saw.pos.y);
    check(saw.pos.x > 4 && saw.pos.x < 8, "sawn-off: on the gun's left (its mesh's +X)", saw.pos.x);
    check(26.14 > 18.55 + 6.6, "sawn-off: the old spot WAS past the fore-end's end (cm past)", 26.14 - (18.55 + 6.6));

    // 3. the pistol's frame (x forward, y right): the same hold, the axes the Python lines gave
    const Spot flat = spot({25, 0, 2.3}, false, {});
    check(off(flat.pos, {25 + 2.89, -5.73, 2.3 - 2.71}) < 1e-6, "pistol frame: the hand on the left (-Y) of the handle (cm off)", off(flat.pos, {27.89, -5.73, -0.41}));
    check(off(turn(flat.rot, {1, 0, 0}), {0.51, 0.858, -0.058}) < 0.002, "pistol frame: the hand's X as worked out apart", off(turn(flat.rot, {1, 0, 0}), {0.51, 0.858, -0.058}));
    check(off(turn(flat.rot, {0, 1, 0}), {-0.567, 0.386, 0.728}) < 0.002, "pistol frame: the hand's Y as worked out apart", off(turn(flat.rot, {0, 1, 0}), {-0.567, 0.386, 0.728}));

    // 4. the two frames are one hold: the pistol-frame answer turned 90 degrees about up is the shotgun-frame answer
    const Adjust a{-6.5, -0.7, -2.1, 10, -35, 50};
    const Spot p = spot({0, 0, 0}, false, a), s = spot({0, 0, 0}, true, a);
    const Q4 yaw90 = from_deg(0, 90, 0);
    check(off(turn(yaw90, p.pos), s.pos) < 1e-9, "both frames: the same place", off(turn(yaw90, p.pos), s.pos));
    check(off(turn(yaw90, turn(p.rot, {0, 0, 1})), turn(s.rot, {0, 0, 1})) < 1e-9, "both frames: the same turn", off(turn(yaw90, turn(p.rot, {0, 0, 1})), turn(s.rot, {0, 0, 1})));

    // 5. the six numbers do what their names say: place only moves, turn only turns
    const Spot moved = spot({0, 0, 0}, false, {3, 0, 0, 0, 0, 0}), base = spot({0, 0, 0}, false, {});
    check(std::fabs(moved.pos.x - base.pos.x - 3) < 1e-9 && off(turn(moved.rot, {1, 0, 0}), turn(base.rot, {1, 0, 0})) < 1e-9, "hand_fwd 3: 3 cm toward the muzzle, no turn", moved.pos.x - base.pos.x);
    const Spot moved_y = spot({0, 0, 0}, true, {3, 0, 0, 0, 0, 0}), base_y = spot({0, 0, 0}, true, {});
    check(std::fabs(moved_y.pos.y - base_y.pos.y - 3) < 1e-9, "hand_fwd 3 on the shotgun's mesh: along ITS barrel (+Y)", moved_y.pos.y - base_y.pos.y);

    // 6. the tommy gun's lines (recon .../tommy/sh2vr_newgun_tommy_parts.txt): a handle hanging down, so the hand's X
    //    forward, its Z up, its Y to the right; the bone left of and behind the handle, at the height of its middle
    const Spot tom = spot({25, 0, 2.3}, false, {-6.5, -0.7, -2.1, 40.3, -23.1, 26.3});
    check(turn(tom.rot, {1, 0, 0}).x > 0.85, "tommy gun: the hand's X points forward", turn(tom.rot, {1, 0, 0}).x);
    check(turn(tom.rot, {0, 0, 1}).z > 0.95, "tommy gun: the hand's Z points up", turn(tom.rot, {0, 0, 1}).z);
    check(turn(tom.rot, {0, 1, 0}).y > 0.85, "tommy gun: the hand's Y points right, at the handle", turn(tom.rot, {0, 1, 0}).y);
    check(tom.pos.x < 25 && tom.pos.y < -4 && tom.pos.z < 0 && tom.pos.z > -7, "tommy gun: behind, left of and level with the handle (cm up)", tom.pos.z);

    std::printf("%s\n", g_fail == 0 ? "ALL PASS" : "SOME FAILED");
    return g_fail == 0 ? 0 : 1;
}
