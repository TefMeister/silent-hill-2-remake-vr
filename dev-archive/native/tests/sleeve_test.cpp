// sleeve_test.cpp -- runs the shipped elbow rule (src/sleeve_math.h, [ID SH2-034]) on a made-up arm and checks what it
// is for: a straight wrist is left alone, a bent wrist gets less bent, never more, never past the largest swivel, and
// the elbow does not jump as the hand turns. Build and run: bash dev-archive/native/tests/run.sh
#include <cstdio>

#include "../src/sleeve_math.h"

using namespace sh2vr::sleeve_math;

namespace {
int g_fail = 0;
void check(bool ok, const char* what, double got) { std::printf("%s  %-70s %.2f\n", ok ? "PASS" : "FAIL", what, got); if (!ok) ++g_fail; }

const Arm ARM{28.0, 26.0};                                  // cm, about James's
const Rule RULE{35.0, 75.0, 0.8, 60.0, 0.15, 0.35};
const V3 S{0, 0, 0}, H{35, 0, -10};                          // the hand forward and a little down of the shoulder
V3 outward0() { const V3 r = unit(sub(H, S)); return unit(cross(r, cross(V3{0, 1, -0.6}, r))); }   // right and down, as a right elbow sits
V3 forearm0() { return unit(sub(H, elbow_at(ARM, S, unit(sub(H, S)), len(sub(H, S)), outward0()))); }
// the hand's direction: the forearm's, bent by `deg` about `axis`
V3 bent(V3 axis, double deg) { return turn_about(forearm0(), unit(axis), deg); }
} // namespace

int main() {
    const V3 o = outward0(), f = forearm0();
    const V3 up = unit(cross(f, cross(V3{0, 0, 1}, f))), side = unit(cross(f, up));

    Result r = elbow_swivel(ARM, RULE, S, H, o, f);
    check(r.bend_deg < 0.01 && r.swivel_deg == 0.0, "a straight wrist: no bend, the elbow left alone", r.swivel_deg);
    r = elbow_swivel(ARM, RULE, S, H, o, bent(up, 25));
    check(std::fabs(r.bend_deg - 25) < 0.01 && r.swivel_deg == 0.0, "25 degrees of bend (under 'from'): the elbow left alone", r.swivel_deg);

    double worst_gain = 1e9, best_gain = 0, most = 0, biggest_step = 0, last = 0;
    bool never_worse = true;
    for (const V3 axis : {up, mul(up, -1), side, mul(side, -1), unit(add(up, side)), unit(sub(up, side))}) {
        last = 0;
        for (double deg = 0; deg <= 120; deg += 1) {
            r = elbow_swivel(ARM, RULE, S, H, o, bent(axis, deg));
            if (r.bend_after_deg > r.bend_deg + 1e-6) never_worse = false;
            if (deg >= 75 && deg <= 100) worst_gain = std::min(worst_gain, r.bend_deg - r.bend_after_deg);
            if (deg >= 75 && deg <= 100) best_gain = std::max(best_gain, r.bend_deg - r.bend_after_deg);
            most = std::max(most, std::fabs(r.swivel_deg));
            biggest_step = std::max(biggest_step, std::fabs(r.swivel_deg - last));
            last = r.swivel_deg;
        }
    }
    check(never_worse, "the swivel never makes the bend larger (6 directions, 0 to 120 degrees)", never_worse ? 1 : 0);
    check(worst_gain >= 0.0, "past 'to': the least the bend comes down by, over the 6 directions (for the record)", worst_gain);
    check(best_gain > 15.0, "past 'to': the most the bend comes down by is over 15 degrees", best_gain);
    check(most <= RULE.max_deg + 1e-9, "never past the largest swivel", most);
    check(biggest_step < 6.0, "no jump: the swivel moves under 6 degrees for 1 degree of hand turn", biggest_step);

    r = elbow_swivel(ARM, RULE, S, H, o, unit(sub(H, S)));
    check(r.swivel_deg == 0.0, "the hand pointing down the line shoulder -> hand: no side to prefer, left alone", r.swivel_deg);
    Rule off = RULE; off.share = 0;
    r = elbow_swivel(ARM, off, S, H, o, bent(up, 90));
    check(r.swivel_deg == 0.0 && std::fabs(r.bend_deg - 90) < 0.01, "share 0: only measured, the elbow left alone", r.bend_deg);
    // the forecast is the real thing: turn the elbow by the answer and measure again
    r = elbow_swivel(ARM, RULE, S, H, o, bent(side, 90));
    const double real = bend_for(ARM, S, H, turn_about(o, unit(sub(H, S)), r.swivel_deg), bent(side, 90));
    check(std::fabs(real - r.bend_after_deg) < 1e-6, "the forecast bend equals the bend measured after the turn", real);
    std::printf("for the record: 90 degrees sideways -> swivel %.1f, bend %.1f -> %.1f\n", r.swivel_deg, r.bend_deg, r.bend_after_deg);
    return g_fail == 0 ? 0 : 1;
}
