// sleeve_math.h -- THE ELBOW VERSION OF THE SLEEVE RULE, pure numbers and nothing of the game's, so a test can run the
// shipped code itself (dev-archive/native/tests/sleeve_test.cpp). [ID SH2-034]; Tefa 2026-12-03: "... or his whole
// wrist turns with hand after a certain point".
//
// The arm: shoulder S and hand H are fixed by the controller. The elbow can sit anywhere on a circle about the line
// S -> H (its "swivel"); the IK picks one spot, `outward`, a unit vector square to that line. The forearm runs from the
// elbow to the hand, and the wrist's BEND is the angle between the forearm and the way the hand itself points along
// the arm (`hand_dir`, the forearm's direction as the hand bone carries it: equal to the forearm when the wrist is
// straight).
//
// Which swivel bends the wrist least: the forearm is  (reach - along) * r - R * outward  (r the unit line S -> H,
// `along` the elbow's distance down that line, R the circle's radius), so forearm . hand_dir is largest when `outward`
// points OPPOSITE to the part of hand_dir that is square to the line. The hand points left: the elbow goes right, and
// the forearm comes round to point the way the hand does. That is "the forearm turns with the hand".
//
// The rule: up to `from` degrees of bend nothing changes. From there to `to` degrees the elbow goes `share` of the
// way (by angle about the line, never more than `max_deg`) towards that least-bend side. The weight is taken from the
// bend the UNTURNED elbow would give, so turning the elbow cannot feed back into its own weight.
#pragma once

#include <algorithm>
#include <cmath>

namespace sh2vr::sleeve_math {

struct V3 { double x = 0, y = 0, z = 0; };
inline V3 add(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 mul(V3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double len(V3 v) { return std::sqrt(dot(v, v)); }
inline V3 unit(V3 v) { const double l = len(v); return l < 1e-9 ? V3{} : mul(v, 1.0 / l); }
constexpr double RAD2DEG = 180.0 / 3.14159265358979323846;
inline double angle_deg(V3 a, V3 b) { return std::acos(std::clamp(dot(unit(a), unit(b)), -1.0, 1.0)) * RAD2DEG; }
inline double smooth01(double t) { t = std::clamp(t, 0.0, 1.0); return t * t * (3.0 - 2.0 * t); }
// v turned by `deg` about the unit axis k, right-handed (Rodrigues)
inline V3 turn_about(V3 v, V3 k, double deg) {
    const double a = deg / RAD2DEG, c = std::cos(a), s = std::sin(a);
    return add(add(mul(v, c), mul(cross(k, v), s)), mul(k, dot(k, v) * (1.0 - c)));
}

constexpr double FLIP_FADE_FROM_DEG = 110.0;   // see elbow_swivel

struct Arm { double upper_len = 0, lower_len = 0; };
struct Rule { double from_deg = 0, to_deg = 0, share = 0, max_deg = 0, side_min = 0, side_full = 0; };
struct Result {
    double bend_deg = 0;      // the wrist's bend with the elbow where the IK put it
    double swivel_deg = 0;    // how far to turn `outward` about the line shoulder -> hand (0 = leave it)
    double bend_after_deg = 0;   // the bend that swivel would leave (the forecast; ik.cpp logs the real one beside it)
};

// the elbow's place for a swivel direction `outward` (unit, square to r)
inline V3 elbow_at(const Arm& arm, V3 shoulder, V3 r, double reach, V3 outward) {
    const double c = std::max(std::min(reach, arm.upper_len + arm.lower_len - 0.001), 0.001);
    const double along = std::clamp((arm.upper_len * arm.upper_len - arm.lower_len * arm.lower_len + c * c) / (2.0 * c), 0.0, arm.upper_len);
    const double radius = std::sqrt(std::max(arm.upper_len * arm.upper_len - along * along, 0.0));
    return add(shoulder, add(mul(r, along), mul(outward, radius)));
}

inline double bend_for(const Arm& arm, V3 shoulder, V3 hand, V3 outward, V3 hand_dir) {
    const V3 to_hand = sub(hand, shoulder);
    const double reach = len(to_hand);
    if (reach < 1e-6) return 0.0;
    return angle_deg(sub(hand, elbow_at(arm, shoulder, unit(to_hand), reach, outward)), hand_dir);
}

inline Result elbow_swivel(const Arm& arm, const Rule& rule, V3 shoulder, V3 hand, V3 outward, V3 hand_dir) {
    Result out;
    const V3 to_hand = sub(hand, shoulder);
    const double reach = len(to_hand);
    hand_dir = unit(hand_dir);
    if (reach < 1e-6 || len(hand_dir) < 0.5 || len(outward) < 0.5 || arm.upper_len <= 0 || arm.lower_len <= 0) return out;
    const V3 r = mul(to_hand, 1.0 / reach);
    out.bend_deg = out.bend_after_deg = bend_for(arm, shoulder, hand, outward, hand_dir);
    if (rule.share <= 0 || rule.to_deg <= rule.from_deg || rule.max_deg <= 0) return out;
    const V3 side = sub(hand_dir, mul(r, dot(hand_dir, r)));   // the part of the hand's direction square to the line
    const double side_len = len(side);
    // the hand pointing straight down the line shoulder -> hand has no side to prefer: fade the rule out there
    const double trust = rule.side_full > rule.side_min ? smooth01((side_len - rule.side_min) / (rule.side_full - rule.side_min)) : (side_len > rule.side_min ? 1.0 : 0.0);
    const double weight = smooth01((out.bend_deg - rule.from_deg) / (rule.to_deg - rule.from_deg)) * rule.share * trust;
    if (weight <= 0 || side_len < 1e-6) return out;
    const V3 best = mul(side, -1.0 / side_len);
    const double full = std::atan2(dot(r, cross(outward, best)), dot(outward, best)) * RAD2DEG;
    // the least-bend side nearly opposite the elbow's own side: left or right round is a coin toss there, and the
    // elbow would jump from one to the other. Fade the rule out towards that point instead.
    const double flip = 1.0 - smooth01((std::fabs(full) - FLIP_FADE_FROM_DEG) / (180.0 - FLIP_FADE_FROM_DEG));
    out.swivel_deg = std::clamp(full * weight * flip, -rule.max_deg, rule.max_deg);
    out.bend_after_deg = bend_for(arm, shoulder, hand, turn_about(outward, r, out.swivel_deg), hand_dir);
    return out;
}

} // namespace sh2vr::sleeve_math
