// evphand.cpp -- see evpgame.h: a hand held on the gun or shifted, and the finger joints, for Enhanced VR Presence's
// shared half (SH2-105, 2027-01-01).
// Which step runs last: hand_hold / hand_nudge only set what ik.cpp's solve of the SAME tick reads (its last word on the
// hand's place, over rack.cpp, twohand.cpp, frontgrip.cpp and rhbolt.cpp); hands_late writes the finger joints after
// fingers::tick and frontgrip::tick of the same tick, so a pose of the app's is what is drawn.
#include "evpgame.h"

#include "animation.h"
#include "fingers.h"
#include "gun.h"
#include "ik.h"
#include "ikmath.h"
#include "rhbolt.h"
#include "settings_evp.h"
#include "settings_play.h"

namespace sh2vr::evpgame {

using namespace sh2vr::ikmath;
using ue::Quat;
using ue::Rot;
using ue::Transform;
using ue::Vec3;

namespace {

constexpr int JOINTS = 15;

struct Held {
    bool on = false;
    std::string row;
    Vec3 target;            // where this tick's hold wants the hand, world
};
Held g_hold[2];
bool g_fing_on[2] = {false, false}, g_fing_was[2] = {false, false};
double g_fing[2][JOINTS * 3] = {};
bool g_fing_has[2][JOINTS] = {};
API::FName g_bones[2][JOINTS];
bool g_bones_made = false;
API::FName g_roots[2][5];          // the bone each finger hangs on
bool g_roots_made[2][5] = {};
double g_last[2][JOINTS * 3] = {};   // what was last written, to write again only on a change
bool g_last_has[2][JOINTS] = {};
unsigned g_others_seen[2] = {0, 0};
int g_since[2] = {0, 0};
int g_written = 0;
bool g_said_right = false, g_refused = false;

controllers::Side side_of(int side) { return side == evph::Right ? controllers::RIGHT : controllers::LEFT; }

// turns about the gun's own x (left), then y (up), then z (forward), degrees, as one turn in the world. The shared half's
// sense is the right-hand rule in the gun's axes (+x: the top tips forward; +y: the front swings to the gun's left; +z: the
// top rolls to the right). The engine's world is left-handed, so each angle goes in with the other sign
// (measured b262: with the plain signs all three went the other way).
Quat turn_ws(const double deg[3]) {
    const GunNow& g = gun();
    return qunit(qmul(qaxis(g.fwd, -deg[2]), qmul(qaxis(g.up, -deg[1]), qaxis(g.left, -deg[0]))));
}

// A held hand's turn in the world (b262; until then it kept whatever turn the controller had when the hold began, so a
// pose tuned on it meant nothing the next time): the controller's frame laid on the gun's axes (its forward along the
// barrel, its up the gun's up), then the row's built-in turn, then the app's (zones.json tx ty tz plus a move's key),
// each about the gun's own x y z. The same gun, row and numbers give the same hand every time.
Quat held_turn_ws(const evph::Hold* hold, double own[3]) {
    const GunNow& g = gun();
    const Quat laid = qunit(qfrom_axes(g.fwd, mul(g.left, -1.0), g.up));
    gun_row_turn(hold->row, own);
    return qunit(qmul(turn_ws(hold->turnDeg), qmul(turn_ws(own), laid)));
}

void make_bones() {
    if (g_bones_made) return;
    g_bones_made = true;
    for (int side = 0; side < 2; ++side)
        for (int k = 0; k < JOINTS; ++k) {
            wchar_t name[48];
            swprintf_s(name, L"%hs_0%d_%c_bn", settings::EVP_FINGERS[k / 3], k % 3 + 1, side == evph::Left ? L'l' : L'r');
            g_bones[side][k] = ue::name(name);
        }
}

// the engine's own turn-to-angles (FQuat::Rotator), here in C++: one call to the game less per joint
Rot rot_of_quat(const Quat& q) {
    constexpr double RAD = 180.0 / 3.14159265358979323846, EDGE = 0.4999995;
    const double test = q.z * q.x - q.w * q.y, yaw_y = 2.0 * (q.w * q.z + q.x * q.y), yaw_x = 1.0 - 2.0 * (q.y * q.y + q.z * q.z);
    Rot r;
    r.yaw = std::atan2(yaw_y, yaw_x) * RAD;
    if (test < -EDGE) { r.pitch = -90.0; r.roll = normalize_deg180(-r.yaw - 2.0 * std::atan2(q.x, q.w) * RAD); }
    else if (test > EDGE) { r.pitch = 90.0; r.roll = normalize_deg180(r.yaw - 2.0 * std::atan2(q.x, q.w) * RAD); }
    else { r.pitch = std::asin(2.0 * test) * RAD; r.roll = std::atan2(-2.0 * (q.w * q.x + q.y * q.z), 1.0 - 2.0 * (q.x * q.x + q.y * q.y)) * RAD; }
    return r;
}

API::FName root_of(API::UObject* mesh, int side, int finger) {   // the bone a finger hangs on, asked once
    if (!g_roots_made[side][finger]) { g_roots[side][finger] = anim::parent_bone(mesh, g_bones[side][finger * 3]); g_roots_made[side][finger] = true; }
    return g_roots[side][finger];
}

} // namespace

bool hand_natural(int side, Vec3& pos_ws, Quat& rot_ws) { return ik::natural(side_of(side), pos_ws, rot_ws); }

void hand_hold(int side, const evph::Hold* hold) {
    Held& h = g_hold[side];
    const GunNow& g = gun();
    // The gun hangs on the right hand: a hold of THAT hand on its own gun would chase itself (b256, the rifle's bolt: 17 cm
    // off for ever). The right hand is on the bolt only through rhbolt.cpp, which locks the rifle in the left hand first
    // (the game's own dock: the half places nothing then). The row's spot and pose file still count.
    // b265: the rifle's bolt is the one row where it CAN be placed: rhbolt.cpp locks the rifle to the left controller for as
    // long as the app holds the row (as LT does it in play), and the right hand is free to go onto the bolt.
    bool locked = false;
    if (side == evph::Right) {
        const bool bolt = hold != nullptr && g.number == settings::EVP_GUN_RIFLE && hold->row == settings::EVP_ROW_BOLT;
        rhbolt::app_lock(bolt);
        locked = bolt && rhbolt::app_locked();
        if (hold != nullptr && !locked) {
            if (!bolt && !g_said_right) { g_said_right = true; LOGI("%s evp: the app's hold of the RIGHT hand on the row %s is not placed: the gun hangs on that hand (its spot and pose file still count)", TAG, hold->row.c_str()); }
            hold = nullptr;       // the rifle's bolt: not yet, the lock takes a frame or two
            g_refused = !bolt;
        } else g_refused = false;
    }
    if (hold == nullptr || !g.placed) {
        if (h.on) LOGI("%s evp: the %s hand is let go of the row %s", TAG, side == evph::Left ? "left" : "right", h.row.c_str());
        h = Held{};
        ik::override_evp(side_of(side), false, Vec3{}, false, Quat{});
        return;
    }
    if (!h.on || h.row != hold->row) {
        h = Held{};
        h.on = true;
        h.row = hold->row;
        double own[3];
        const Quat q0 = held_turn_ws(hold, own);
        const Vec3 fx = qrot(q0, Vec3{1, 0, 0});
        LOGI("%s evp: the %s hand is HELD on the row %s (%s): %.1f left / %.1f up / %.1f forward cm in the gun's axes; its turn: the row's own %.0f %.0f %.0f, the app's %.0f %.0f %.0f degrees (its forward now %.2f left / %.2f up / %.2f along the barrel)", TAG,
             side == evph::Left ? "left" : "right", h.row.c_str(), hold->spot.c_str(), hold->inGun.x * 100, hold->inGun.y * 100, hold->inGun.z * 100,
             own[0], own[1], own[2], hold->turnDeg[0], hold->turnDeg[1], hold->turnDeg[2], dot(fx, g.left), dot(fx, g.up), dot(fx, g.fwd));
    }
    double own[3];
    Quat q = held_turn_ws(hold, own);
    h.target = gun_to_world(hold->inGun);
    // the locked rifle trails the left controller and is DRAWN one step behind its trail (rhbolt.cpp, so the hands do not
    // slide on it): the right hand's place is carried from the gun as read this tick onto the gun as drawn this frame
    Vec3 dp; Quat dq;
    if (locked && rhbolt::drawn_this_frame(dp, dq)) {
        const Quat carry = qunit(qmul(dq, qconj(g.rot)));
        h.target = add(dp, qrot(carry, sub(h.target, g.at)));
        q = qunit(qmul(carry, q));
    }
    ik::override_evp(side_of(side), true, h.target, true, q);
}

void hand_nudge(int side, const evph::Hold* shift) {
    const GunNow& g = gun();
    if (shift == nullptr || !g.placed) { ik::nudge_evp(side_of(side), false, Vec3{}, Quat{}); return; }
    const Vec3 s = add(add(mul(g.left, shift->inGun.x * g.cm), mul(g.up, shift->inGun.y * g.cm)), mul(g.fwd, shift->inGun.z * g.cm));
    ik::nudge_evp(side_of(side), true, s, turn_ws(shift->turnDeg));
}

// A shot's kick (the shared half's shot clock, kick.json's keys or the built-in): the gun hand goes back and up and the
// muzzle rises, and the gun with it (it hangs on that hand's bone). The hand's smoothing is done by then (ik.cpp).
void gun_kick(const evph::ShotNow& now) {
    const GunNow& g = gun();
    if (!now.in_shot || !g.placed) { ik::kick_evp(false, Vec3{}, Quat{}); return; }
    const double cm = g.cm / 100.0;   // world units to one centimetre of the room
    const double up_deg[3] = {-(double)now.kick.pitch, 0, 0};   // +x tips the top forward: the muzzle up is the other way
    ik::kick_evp(true, add(mul(g.fwd, -(double)now.kick.back * cm), mul(g.up, (double)now.kick.up * cm)), turn_ws(up_deg));
}

bool hand_off_cm(int side, double out[3]) {
    const GunNow& g = gun();
    Vec3 pn, pd; Quat qn, qd;
    if (!g.placed || !ik::natural(side_of(side), pn, qn) || !ik::drawn(side_of(side), pd, qd)) return false;
    const Vec3 d = mul(sub(pd, pn), 100.0 / g.cm);
    out[0] = dot(d, g.left); out[1] = dot(d, g.up); out[2] = dot(d, g.fwd);
    return true;
}

// The drawn hand in the gun's own axes (+x left, y up, z forward; a right-handed set): where its fingers point (wrist to the
// middle finger's root) and where its palm faces (fingers x thumb side for the left hand, the other way for the right),
// from the bones as drawn. Only when the state is written: four questions to the game a hand.
bool hand_axes(int side, double out[6]) {
    API::UObject* mesh = ik::mesh();
    const GunNow& g = gun();
    if (!ue::alive(mesh) || !g.placed) return false;
    make_bones();
    static API::FName wrist[2];
    static bool made = false;
    if (!made) { made = true; wrist[evph::Left] = ue::name(settings::HELDOVER_BONE_L); wrist[evph::Right] = ue::name(settings::HELDOVER_BONE_R); }
    const Vec3 w = anim::bone_transform(mesh, wrist[side]).pos;
    const Vec3 f_ws = sub(anim::bone_transform(mesh, g_bones[side][3]).pos, w);
    const Vec3 t_ws = sub(anim::bone_transform(mesh, g_bones[side][0]).pos, anim::bone_transform(mesh, g_bones[side][9]).pos);
    double f[3] = {dot(f_ws, g.left), dot(f_ws, g.up), dot(f_ws, g.fwd)}, t[3] = {dot(t_ws, g.left), dot(t_ws, g.up), dot(t_ws, g.fwd)};
    const double fl = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    if (fl < 1e-6) return false;
    for (double& v : f) v /= fl;
    double p[3] = {f[1] * t[2] - f[2] * t[1], f[2] * t[0] - f[0] * t[2], f[0] * t[1] - f[1] * t[0]};
    const double pl = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
    if (pl < 1e-6) return false;
    const double sign = side == evph::Left ? 1.0 : -1.0;
    for (int i = 0; i < 3; ++i) { out[i] = f[i]; out[3 + i] = sign * p[i] / pl; }
    return true;
}

// the joints as drawn: each bone's turn in its parent's frame, as pitch / yaw / roll (hands_parameters.json's own form).
// Always READ from the bones (never answered from what a pose file wrote: the live test's proof is this read). 20 questions
// to the game a hand (each bone's place in the world, and the five bones the fingers hang on), only when the state is written.
bool fingers_read(int side, double out[45]) {
    API::UObject* mesh = ik::mesh();
    if (!ue::alive(mesh)) return false;
    make_bones();
    Quat world[JOINTS];
    for (int k = 0; k < JOINTS; ++k) world[k] = anim::bone_transform(mesh, g_bones[side][k]).rot;
    for (int k = 0; k < JOINTS; ++k) {
        const Quat parent = k % 3 == 0 ? anim::bone_transform(mesh, root_of(mesh, side, k / 3)).rot : world[k - 1];
        const Rot r = rot_of_quat(qunit(qmul(qconj(parent), world[k])));
        out[k * 3] = r.pitch; out[k * 3 + 1] = r.yaw; out[k * 3 + 2] = r.roll;
    }
    return true;
}

void fingers_set(int side, const double* a45, const bool* has15) {
    g_fing_on[side] = a45 != nullptr && has15 != nullptr;
    if (!g_fing_on[side]) return;
    for (int i = 0; i < JOINTS * 3; ++i) g_fing[side][i] = a45[i];
    for (int k = 0; k < JOINTS; ++k) g_fing_has[side][k] = has15[k];
}

// Which step runs last: this, after fingers::tick and frontgrip::tick. The joints are kept by the arm mesh in each
// bone's own frame, so a pose once written stays on the hand as it moves: they are written again only when the pose's
// numbers changed (an ease, another file), when somebody else has turned a bone since (anim::bone_writes: the pack's
// poses, the front grip, an animation's end), and once a second in any case. Measured on b260: written every frame, two
// hands cost 0.35 ms a frame in ordinary play.
void hands_late() {
    g_written = 0;
    API::UObject* mesh = ik::mesh();
    if (!ue::alive(mesh)) { g_fing_was[0] = g_fing_was[1] = false; return; }
    make_bones();
    const unsigned others = anim::bone_writes();
    for (int side = 0; side < 2; ++side) {
        Vec3 p; Quat q;
        const bool solved = hand_natural(side, p, q);   // an animation of the game's drives the arms: its fingers stay
        if (g_fing_on[side] && solved) {
            bool same = g_fing_was[side] && others == g_others_seen[side] && ++g_since[side] < settings::EVP_FINGERS_AGAIN_FRAMES;
            for (int k = 0; k < JOINTS && same; ++k) same = g_fing_has[side][k] == g_last_has[side][k];
            for (int i = 0; i < JOINTS * 3 && same; ++i) same = g_fing[side][i] == g_last[side][i];
            if (!same) {
                for (int f = 0; f < JOINTS / 3; ++f) {
                    bool parent_known = false;
                    Quat parent;
                    for (int j = 0; j < 3; ++j) {
                        const int k = f * 3 + j;
                        if (!g_fing_has[side][k]) { parent_known = false; continue; }
                        if (!parent_known) parent = j == 0 ? anim::bone_transform(mesh, root_of(mesh, side, f)).rot : anim::bone_transform(mesh, g_bones[side][k - 1]).rot;
                        // the joint's turn in the world = its parent's, then its own (what set_local_rotator asks the game to work out)
                        parent = qunit(qmul(parent, quat_from_euler(Rot{g_fing[side][k * 3], g_fing[side][k * 3 + 1], g_fing[side][k * 3 + 2]})));
                        parent_known = true;
                        ue::call(mesh, L"SetBoneRotationByName", {g_bones[side][k], rot_of_quat(parent), (int32_t)anim::WORLD_SPACE});
                        ++g_written;
                    }
                }
                for (int k = 0; k < JOINTS; ++k) g_last_has[side][k] = g_fing_has[side][k];
                for (int i = 0; i < JOINTS * 3; ++i) g_last[side][i] = g_fing[side][i];
                g_since[side] = 0;
            }
            g_others_seen[side] = others;
            g_fing_was[side] = true;
        } else if (g_fing_was[side]) {
            g_fing_was[side] = false;
            fingers::repose(side == evph::Left ? fingers::LEFT : fingers::RIGHT);   // the game's own pose again, now
        }
    }
}

int fingers_written() { return g_written; }
bool right_hold_refused() { return g_refused; }

// It proves itself: how far the arm's hand bone ended from where the hold wanted it, after this tick's solve (cm);
// -1 = that hand is not held (or the arm was not solved).
double held_reach(int side) {
    double dist = 0, arm = 0;
    if (!g_hold[side].on || !ik::reach_cm(side_of(side), g_hold[side].target, dist, arm) || arm < 1.0) return -1.0;
    return dist / arm;
}
double held_off_cm(int side) {
    Vec3 at;
    if (!g_hold[side].on || !ik::hand_world(side_of(side), at)) return -1.0;
    return size(sub(at, g_hold[side].target));
}

} // namespace sh2vr::evpgame
