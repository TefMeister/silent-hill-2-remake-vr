// ikstretch.cpp -- see ikstretch.h.
#include "ikstretch.h"

#include <algorithm>

#include "ikmath.h"

namespace sh2vr::ikstretch {

using namespace ikmath;
using ue::Quat;
using ue::Rot;
using ue::Vec3;

namespace {
constexpr int WS = 0, CS = 1;   // EBoneSpaces::WorldSpace, ComponentSpace
Vec3 loc(API::UObject* m, const API::FName& b, int space) { Vec3 o; ue::call_ret(m, L"GetBoneLocationByName", {b, (int32_t)space}, o); return o; }
void set_loc(API::UObject* m, const API::FName& b, Vec3 v, int space) { ue::call(m, L"SetBoneLocationByName", {b, v, (int32_t)space}); }   // the bone's turn in that space is kept
Quat conj(Quat q) { return Quat{-q.x, -q.y, -q.z, q.w}; }

// is `bone` below `above` and not below `stop`? (a bone hung on the hand moves with the hand already)
bool hangs_on(API::UObject* m, API::FName bone, const API::FName& above, const API::FName& stop) {
    const std::wstring a = ue::str(above), s = ue::str(stop);
    for (int i = 0; i < 12; ++i) {
        API::FName p{};
        if (!ue::call_ret(m, L"GetParentBone", {bone}, p) || ue::is_none(p)) return false;
        const std::wstring n = ue::str(p);
        if (n == s) return false;
        if (n == a) return true;
        bone = p;
    }
    return false;
}

// the forearm's own bones where the elbow's turn and the forearm's extra length put them; twice, so a bone hung on
// another of the list lands right whatever their order
void place_forearm(API::UObject* m, Arm& arm, const Rot& elbow_rot_cs, const Vec3& lower_dir_cs, double extra_lower) {
    const Vec3 joint_cs = loc(m, arm.joint, CS);
    const Quat q = quat_from_euler(elbow_rot_cs);
    for (int pass = 0; pass < 2; ++pass)
        for (const Bone& b : arm.forearm)
            if (b.moves) set_loc(m, b.name, add(add(joint_cs, rotate_quat(b.rest_local, q)), mul(lower_dir_cs, extra_lower * b.along - b.back)), CS);
}
} // namespace

void learn(API::UObject* mesh, Arm& arm, const std::vector<API::FName>& forearm_bones, const Rot& elbow_rot_cs) {
    arm.forearm.clear();
    const Vec3 joint = loc(mesh, arm.joint, CS), end = loc(mesh, arm.end, CS);
    const Vec3 lower = sub(end, joint);
    const double len = size(lower);
    const Quat inv = conj(quat_from_euler(elbow_rot_cs));
    for (const API::FName& n : forearm_bones) {
        Bone b;
        b.name = n;
        const Vec3 off = sub(loc(mesh, n, CS), joint);
        b.rest_local = rotate_quat(off, inv);
        b.along = len > 0.001 ? std::clamp(dot(off, lower) / (len * len), 0.0, 1.0) : 0.0;
        b.moves = hangs_on(mesh, n, arm.joint, arm.end);
        arm.forearm.push_back(b);
    }
}

void slip_back(API::UObject* mesh, Arm& arm, size_t index, double cm, const Vec3& lower_dir_cs, const Rot& elbow_rot_cs) {
    if (index >= arm.forearm.size()) return;
    Bone& b = arm.forearm[index];
    if (!b.moves || (cm == 0.0 && b.back == 0.0)) return;
    b.back = cm;
    set_loc(mesh, b.name, add(add(loc(mesh, arm.joint, CS), rotate_quat(b.rest_local, quat_from_euler(elbow_rot_cs))), mul(lower_dir_cs, -cm)), CS);
}

void restore(API::UObject* mesh, Arm& arm, const Vec3& shoulder_ws, double upper_len, double lower_len, const Rot& elbow_rot_cs) {
    if (!arm.stretched) return;
    arm.stretched = false;
    const Vec3 joint = add(shoulder_ws, mul(safe_normalize(sub(loc(mesh, arm.joint, WS), shoulder_ws)), upper_len));
    set_loc(mesh, arm.joint, joint, WS);
    set_loc(mesh, arm.end, add(joint, mul(safe_normalize(sub(loc(mesh, arm.end, WS), joint)), lower_len)), WS);
    place_forearm(mesh, arm, elbow_rot_cs, Vec3{}, 0.0);
}

double apply(API::UObject* mesh, Arm& arm, const Vec3& shoulder_ws, const Vec3& reach_dir_ws, double reach_len, double upper_len, double lower_len,
             double cap_cm, const Vec3& lower_dir_cs, const Rot& elbow_rot_cs) {
    const double total = upper_len + lower_len;
    const double extra = std::min(reach_len - total, cap_cm);
    if (cap_cm <= 0.0 || total < 1.0 || extra <= 0.0) return 0.0;
    const double extra_upper = extra * upper_len / total, extra_lower = extra - extra_upper;
    set_loc(mesh, arm.joint, add(loc(mesh, arm.joint, WS), mul(reach_dir_ws, extra_upper)), WS);
    set_loc(mesh, arm.end, add(shoulder_ws, mul(reach_dir_ws, total + extra)), WS);
    place_forearm(mesh, arm, elbow_rot_cs, lower_dir_cs, extra_lower);
    arm.stretched = true;
    return extra;
}

} // namespace sh2vr::ikstretch
