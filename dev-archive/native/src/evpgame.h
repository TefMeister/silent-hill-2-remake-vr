// evpgame.h -- what Silent Hill 2 fills in for Enhanced VR Presence's SHARED game half (evphalf/evp_half.h, an unchanged
// copy of enhanced-vr-presence gamehalf/; row SH2-105, 2027-01-01). The link itself (the folder, freshness, the state
// file, zones, moves, pose files, the spots) is the shared half's; this is only "where things are and how a hand, a part
// and a finger are placed" in THIS game. Three files share this header:
//   evplink.cpp   the half and its Game class, the world <-> room map, the two calls a frame
//   evpgun.cpp    the gun in hand: its number and name, its own axes, its rows, its moving parts, the game's own docks
//   evphand.cpp   a hand held on the gun or shifted (into ik.cpp), the finger joints read and written
//
// Axes. The half wants metres, a room with +Y up, and a gun's own axes +x = to the gun's LEFT, y = up, z = forward.
// The game has centimetres, +Z up, X forward / Y right (left-handed), and a gun mesh whose barrel is its own +Y
// (settings::TWO_HAND_BARREL_AXIS), so the mesh's +X is the gun's left and its +Z is up: gun (x, y, z) = mesh (X, Z, Y).
// "The room" given to the half is the game's world turned about the up axis and shifted so that the two controllers
// stand where the headset runtime has them (evplink.cpp's map): one frame for the gun, its rows and both hands.
#pragma once

#include <cmath>
#include <string>
#include <vector>

#include "common.h"
#include "evphalf/evp_half.h"
#include "ue.h"

namespace sh2vr::evpgame {

// ---- small turn maths (doubles, the engine's own quaternion formula) -------------------------------------------------
inline ue::Quat qmul(const ue::Quat& a, const ue::Quat& b) {   // a after b
    return ue::Quat{a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                    a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline ue::Quat qconj(const ue::Quat& q) { return ue::Quat{-q.x, -q.y, -q.z, q.w}; }
inline ue::Vec3 qrot(const ue::Quat& q, const ue::Vec3& v) {
    const double tx = 2 * (q.y * v.z - q.z * v.y), ty = 2 * (q.z * v.x - q.x * v.z), tz = 2 * (q.x * v.y - q.y * v.x);
    return {v.x + q.w * tx + (q.y * tz - q.z * ty), v.y + q.w * ty + (q.z * tx - q.x * tz), v.z + q.w * tz + (q.x * ty - q.y * tx)};
}
inline ue::Quat qaxis(const ue::Vec3& unit_axis, double degrees) {
    const double h = degrees * 3.14159265358979323846 / 360.0, s = std::sin(h);
    return ue::Quat{unit_axis.x * s, unit_axis.y * s, unit_axis.z * s, std::cos(h)};
}
inline ue::Quat qfrom_axes(const ue::Vec3& x, const ue::Vec3& y, const ue::Vec3& z) {   // the turn whose own X, Y, Z are these world axes (twohand.cpp's from_axes)
    const double m00 = x.x, m11 = y.y, m22 = z.z, tr = m00 + m11 + m22;
    if (tr > 0) { const double s = std::sqrt(tr + 1.0) * 2; return ue::Quat{(y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, 0.25 * s}; }
    if (m00 > m11 && m00 > m22) { const double s = std::sqrt(1.0 + m00 - m11 - m22) * 2; return ue::Quat{0.25 * s, (y.x + x.y) / s, (z.x + x.z) / s, (y.z - z.y) / s}; }
    if (m11 > m22) { const double s = std::sqrt(1.0 + m11 - m00 - m22) * 2; return ue::Quat{(y.x + x.y) / s, 0.25 * s, (z.y + y.z) / s, (z.x - x.z) / s}; }
    const double s = std::sqrt(1.0 + m22 - m00 - m11) * 2;
    return ue::Quat{(z.x + x.z) / s, (z.y + y.z) / s, 0.25 * s, (x.y - y.x) / s};
}
inline ue::Quat qunit(ue::Quat q) {
    const double n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (n < 1e-12) return ue::Quat{};
    q.x /= n; q.y /= n; q.z /= n; q.w /= n;
    return q;
}

// ---- the gun in hand (evpgun.cpp) -----------------------------------------------------------------------------------
struct GunNow {
    unsigned number = 0;             // 0 none; settings::EVP_GUNS' order from 1
    const char* name = "";           // as the pose files are named
    API::UObject* weapon = nullptr;
    API::UObject* mesh = nullptr;
    bool placed = false;             // the mesh's place in the world was read this tick
    ue::Vec3 at;                     // the mesh's origin, world (cm)
    ue::Quat rot;                    // the mesh's turn in the world
    ue::Vec3 left, up, fwd;          // the gun's own axes, world, unit
    double cm = 100.0;               // world centimetres to one metre of the room (100 x UEVR's world scale)
};
const GunNow& gun_tick(float delta);                     // once a tick, before the half's own
const GunNow& gun();
void gun_rows(std::vector<evph::ZoneDef>* out);          // the rows of the gun in hand
bool gun_part(const std::string& part, evph::Pose* in_gun, double* pulled);
bool gun_docked(int side, std::string* row);             // the game's own hand-on-gun code has that hand on that row
void gun_pull(const std::string& part, bool on, double pulled);
ue::Vec3 gun_to_world(const evph::Vec3& in_gun);         // a place in the gun's axes (metres) out into the world (cm)
evph::Vec3 world_to_gun(const ue::Vec3& world);
void gun_row_turn(const std::string& row, double deg[3]);   // the row's built-in turn of a held hand (settings::EVP_ROWS); zeros when it has none

// ---- the hands (evphand.cpp) ----------------------------------------------------------------------------------------
bool hand_natural(int side, ue::Vec3& pos_ws, ue::Quat& rot_ws);   // from the controller alone (ik.cpp's last solve)
void hand_hold(int side, const evph::Hold* hold);                  // null = back to its controller
void hand_nudge(int side, const evph::Hold* shift);
void gun_kick(const evph::ShotNow& now);                           // a shot's kick this frame, laid on the gun hand (the gun hangs on it)
bool hand_off_cm(int side, double out[3]);                         // the drawn hand from where its controller alone has it: left / up / forward cm in the gun's axes
bool hand_axes(int side, double out[6]);                           // the DRAWN hand in the gun's axes: where its fingers point, where its palm faces (unit, from the bones)
bool fingers_read(int side, double out[45]);
void fingers_set(int side, const double* a45, const bool* has15);
void hands_late();                                                 // after the game's own finger poses: ours are written last
double held_reach(int side);                                       // a held hand's hold from its shoulder, in arm lengths (over 1 = beyond the arm); -1 = not held
double held_off_cm(int side);                                      // a held hand's distance from its hold after the solve, cm; -1 = not held
bool right_hold_refused();                                         // the app asked for the right hand on its own gun: not placed (the state file says so)
int fingers_written();                                             // joints written in the last tick (the bridge shows it)

// ---- the map (evplink.cpp) ------------------------------------------------------------------------------------------
evph::Pose to_room(const ue::Vec3& pos_ws, const ue::Quat& rot_ws);

} // namespace sh2vr::evpgame
