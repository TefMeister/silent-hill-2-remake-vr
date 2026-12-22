// armanchor.cpp -- see armanchor.h.
#include "armanchor.h"

#include "flyhold.h"

#include <cmath>

#include "arms.h"
#include "ikmath.h"

namespace sh2vr::armanchor {

using namespace ikmath;
using ue::Rot;
using ue::Transform;
using ue::Vec3;

namespace {
API::UObject* g_head = nullptr;
bool g_was_on = false;
double flat_angle(Vec3 v) { return std::atan2(v.y, v.x); }                       // about the up axis, the way a rotator's yaw counts
Vec3 turn_flat(Vec3 v, double a) { return Vec3{v.x * std::cos(a) - v.y * std::sin(a), v.x * std::sin(a) + v.y * std::cos(a), v.z}; }
} // namespace

bool head_world(Vec3& pos, Rot& rot) {
    if (!ue::alive(g_head)) {
        g_head = nullptr;
        API::UObject* pawn = API::get()->get_local_pawn(0);
        auto* statics = ue::cdo(L"Class /Script/Engine.GameplayStatics");
        auto* actor_class = ue::find_class(L"Class /Script/Engine.Actor");
        auto* comp_class = ue::find_class(L"Class /Script/Engine.SceneComponent");
        if (pawn == nullptr || statics == nullptr || actor_class == nullptr || comp_class == nullptr) return false;
        const Transform t{};
        API::UObject* actor = nullptr;
        if (!ue::call_ret(statics, L"BeginDeferredActorSpawnFromClass", {pawn, (API::UObject*)actor_class, t, (int32_t)1, (API::UObject*)nullptr}, actor) || actor == nullptr) return false;
        API::UObject* finished = nullptr;
        ue::call_ret(statics, L"FinishSpawningActor", {actor, t}, finished);
        API::UObject* comp = nullptr;
        if (!ue::call_ret(actor, L"AddComponentByClass", {(API::UObject*)comp_class, true, t, false}, comp) || comp == nullptr) return false;
        auto* state = API::UObjectHook::get_or_add_motion_controller_state(comp);
        if (state == nullptr) return false;
        state->set_hand(2);          // 2 = the headset
        state->set_permanent(true);
        g_head = comp;
        LOGI("%s armanchor: a follower is on the headset now", TAG);
        return false;                // placed from the next view on
    }
    if (!ue::call_ret(g_head, L"K2_GetComponentLocation", {}, pos) || !ue::call_ret(g_head, L"K2_GetComponentRotation", {}, rot)) return false;
    flyhold::head_world(pos, rot);   // 2026-12-22 (SH2-105): the kept head while the app's camera flies
    return true;
}

void apply(API::UObject* mesh, const Vec3& shoulder_l_ws, const Vec3& shoulder_r_ws) {
    double down = 0, back = 0, follow = 0;
    const bool on = arms::head_anchor(down, back, follow);
    if (on != g_was_on) { g_was_on = on; LOGI("%s armanchor: the shoulders %s", TAG, on ? "hang under the headset now" : "ride James's capsule again (as before)"); }
    if (!on) return;
    Vec3 head, origin; Rot head_rot, mesh_rot;
    if (!head_world(head, head_rot)) return;
    if (!ue::call_ret(mesh, L"K2_GetComponentLocation", {}, origin) || !ue::call_ret(mesh, L"K2_GetComponentRotation", {}, mesh_rot)) return;
    const double yaw = head_rot.yaw * DEG2RAD;
    const Vec3 fwd{std::cos(yaw), std::sin(yaw), 0.0}, right{-std::sin(yaw), std::cos(yaw), 0.0};
    Vec3 line = sub(shoulder_r_ws, shoulder_l_ws); line.z = 0.0;
    if (shorter_than(line, 1.0)) return;
    double turn = flat_angle(right) - flat_angle(line);                           // what squares the shoulder line with the headset
    while (turn > PI) turn -= 2.0 * PI;
    while (turn < -PI) turn += 2.0 * PI;
    turn *= follow;
    const Vec3 mid = mul(add(shoulder_l_ws, shoulder_r_ws), 0.5);
    const Vec3 mid_turned = add(origin, turn_flat(sub(mid, origin), turn));
    const Vec3 want = add(add(head, mul(fwd, -back)), Vec3{0.0, 0.0, -down});
    mesh_rot.yaw += turn * RAD2DEG;
    ue::call(mesh, L"K2_SetWorldLocationAndRotation", {add(origin, sub(want, mid_turned)), mesh_rot, false});   // no sweep; the hit result and teleport stay zero
}

} // namespace sh2vr::armanchor
