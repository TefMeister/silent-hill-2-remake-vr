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
#include "settings_evp.h"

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
    bool have_rel = false;
    Quat rel;               // the hand's turn in the gun's own frame when the hold began: kept against the gun while held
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

// turns about the gun's own x (left), y (up), z (forward), degrees, as one turn in the world
Quat turn_ws(const double deg[3]) {
    const GunNow& g = gun();
    return qunit(qmul(qaxis(g.fwd, deg[2]), qmul(qaxis(g.up, deg[1]), qaxis(g.left, deg[0]))));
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
    if (hold != nullptr && side == evph::Right) {
        if (!g_said_right) { g_said_right = true; LOGI("%s evp: the app's hold of the RIGHT hand on the row %s is not placed: the gun hangs on that hand (its spot and pose file still count)", TAG, hold->row.c_str()); }
        hold = nullptr;
        g_refused = true;
    } else if (side == evph::Right) g_refused = false;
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
        Vec3 p; Quat q;
        if (hand_natural(side, p, q)) { h.rel = qunit(qmul(qconj(g.rot), q)); h.have_rel = true; }
        LOGI("%s evp: the %s hand is HELD on the row %s (%s): %.1f left / %.1f up / %.1f forward cm in the gun's axes; its turn against the gun %.3f %.3f %.3f %.3f%s", TAG,
             side == evph::Left ? "left" : "right", h.row.c_str(), hold->spot.c_str(), hold->inGun.x * 100, hold->inGun.y * 100, hold->inGun.z * 100,
             h.rel.x, h.rel.y, h.rel.z, h.rel.w, h.have_rel ? "" : " (the arm was not solved: the controller's own turn stays)");
    }
    const Quat q = h.have_rel ? qunit(qmul(turn_ws(hold->turnDeg), qmul(g.rot, h.rel))) : Quat{};
    h.target = gun_to_world(hold->inGun);
    ik::override_evp(side_of(side), true, h.target, h.have_rel, q);
}

void hand_nudge(int side, const evph::Hold* shift) {
    const GunNow& g = gun();
    if (shift == nullptr || !g.placed) { ik::nudge_evp(side_of(side), false, Vec3{}, Quat{}); return; }
    const Vec3 s = add(add(mul(g.left, shift->inGun.x * g.cm), mul(g.up, shift->inGun.y * g.cm)), mul(g.fwd, shift->inGun.z * g.cm));
    ik::nudge_evp(side_of(side), true, s, turn_ws(shift->turnDeg));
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
double held_off_cm(int side) {
    Vec3 at;
    if (!g_hold[side].on || !ik::hand_world(side_of(side), at)) return -1.0;
    return size(sub(at, g_hold[side].target));
}

} // namespace sh2vr::evpgame
