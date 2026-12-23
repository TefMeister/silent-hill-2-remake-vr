// handspot.h -- where the left HAND BONE sits on the front handle of a gun of ours, pure numbers (2026-12-23, SH2-107;
// tests/handspot_test.cpp runs this very code). newgun_hold.cpp feeds it the parts file's numbers.
//
// The start is the game's own hold on its shotgun's pump, measured live 2026-12-23 in that mesh's frame (note 2026-12-23a,
// the `sawnoff sockets` print): the pump bone_forearm at 0 / 23.25 / 1.29 cm, the hand's spot Holder_L at 5.73 / 26.14 /
// -1.42, pitch -3.3 yaw 149.3 roll -46.8. So "the hand against the handle" is known, and a handle somewhere else gets
// the hand at the same place against IT. Everything is kept in one frame: x forward along the barrel, y right, z up (the
// pistol mesh's own). The shotgun's mesh is that frame turned 90 degrees about up (barrel +Y, the gun's left +X).
//
// In that frame the hand bone's axes read: X 0.51 / 0.86 / -0.06, Y -0.57 / 0.39 / 0.73, Z 0.65 / -0.34 / 0.68: X runs
// under the pump to the right, so most likely the fingers; Y up, the palm; Z the thumb [hypothesis: not looked at].
#pragma once

#include <cmath>

namespace sh2vr::handspot {

struct V3 { double x = 0, y = 0, z = 0; };
struct Q4 { double x = 0, y = 0, z = 0, w = 1; };

inline Q4 mul(Q4 a, Q4 b) {   // Unreal's order: b first, then a
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline V3 turn(Q4 q, V3 v) {
    const V3 t{2 * (q.y * v.z - q.z * v.y), 2 * (q.z * v.x - q.x * v.z), 2 * (q.x * v.y - q.y * v.x)};
    return {v.x + q.w * t.x + (q.y * t.z - q.z * t.y), v.y + q.w * t.y + (q.z * t.x - q.x * t.z), v.z + q.w * t.z + (q.x * t.y - q.y * t.x)};
}
inline Q4 from_deg(double pitch, double yaw, double roll) {   // FRotator::Quaternion()
    constexpr double H = 3.14159265358979323846 / 360.0;
    const double sp = std::sin(pitch * H), cp = std::cos(pitch * H), sy = std::sin(yaw * H), cy = std::cos(yaw * H), sr = std::sin(roll * H), cr = std::cos(roll * H);
    return {cr * sp * sy - sr * cp * cy, -cr * sp * cy - sr * cp * sy, cr * cp * sy - sr * sp * cy, cr * cp * cy + sr * sp * sy};
}

// the parts file's `set hand_...` lines: added to the game's hold (cm forward / right / up of the gun; degrees about the
// gun's own axes, the hand bone staying where it is)
struct Adjust { double fwd = 0, right = 0, up = 0, pitch = 0, yaw = 0, roll = 0; };
struct Spot { V3 pos; Q4 rot; };

// `handle`: the front part's place in the mesh's own frame; `barrel_y`: the mesh's barrel runs along its +Y (the shotgun's
// class), else along +X (the pistol's). The answer is in the mesh's own frame too.
inline Spot spot(V3 handle, bool barrel_y, const Adjust& a) {
    const Q4 to_common = from_deg(0, -90, 0);
    const V3 game_off = turn(to_common, {5.73 - 0.0, 26.14 - 23.25, -1.42 - 1.29});   // Holder_L against bone_forearm
    const Q4 game_rot = mul(to_common, from_deg(-3.3, 149.3, -46.8));
    const V3 off{game_off.x + a.fwd, game_off.y + a.right, game_off.z + a.up};
    const Q4 rot = mul(from_deg(a.pitch, a.yaw, a.roll), game_rot);
    const Q4 back = barrel_y ? from_deg(0, 90, 0) : Q4{};   // the common frame into this mesh's
    const V3 o = turn(back, off);
    return {{handle.x + o.x, handle.y + o.y, handle.z + o.z}, mul(back, rot)};
}

} // namespace sh2vr::handspot
