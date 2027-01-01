// tommy.cpp -- see tommy.h   [compile-verified 2026-12-23; what ran is in modding-notes/2026-12-23b]
#include "tommy.h"

#include <algorithm>
#include <cmath>

#include "ammo.h"
#include "controllers.h"
#include "ghosthand.h"
#include "gun.h"
#include "holsters.h"
#include "ik.h"
#include "ikmath.h"
#include "input.h"
#include "newgun.h"
#include "pullback.h"
#include "settings.h"
#include "twohand.h"
#include "ue.h"

namespace sh2vr::tommy {

namespace {
using gun::Rot;
using gun::Vec3;

constexpr const char* GUN = "tommy";            // its name in newgun.cpp's table
constexpr const char* MAG_PART = "mag";
constexpr const char* BOLT_PART = "bolt";
constexpr const wchar_t* MAG_FALLBACK_SOCKET = L"magazine_socket_joint";   // the hidden pistol mesh's well: no mag part in the parts file
constexpr double DOCK_CM = 18.0;            // a magazine let go this close to the well goes in
constexpr float GRAB_COOLDOWN_S = 0.25f;
constexpr double BOLT_REACH_CM = 16.0;      // a left grip this close to the bolt's knob takes it
constexpr double BOLT_PULL_CM = 8.0;        // the hand's full pull; the knob itself runs `set bolt_cm`
constexpr double BOLT_TRAVEL_CM = 4.0;      // the parts file's `set bolt_cm` overrides

enum class St { SEATED, DROPPED, MAG_IN_HAND };   // (IN and OUT are Windows macros)
St g_st = St::SEATED;
bool g_in_pouch = false, g_was_managed = false;
float g_since_grab = 99.0f;
double g_closest = 1e9;
bool g_dry = false;                // the magazine that came out was empty (or the bolt was still owed)
bool g_bolt_owed = false, g_bolt_on = false;
PullBack g_bolt;
double g_bolt_shown = -1.0;        // what the knob was last set to
Vec3 g_bolt_grab{}, g_bolt_axis{1, 0, 0};   // the hand at the grab; the barrel then, world

double dist(const Vec3& a, const Vec3& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

void set(St s, const char* why) {
    if (s == g_st) return;
    static const char* names[] = {"magazine in", "magazine out", "a magazine in the left hand"};
    LOGI("%s tommy: %s -> %s (%s)", TAG, names[(int)g_st], names[(int)s], why);
    if ((g_st == St::SEATED) != (s == St::SEATED)) newgun::show_part(GUN, MAG_PART, s == St::SEATED);
    g_st = s;
}

bool well_place(API::UObject* w, Vec3& out) {
    return newgun::part_place(GUN, MAG_PART, out) || gun::socket_loc(gun::mesh(w), MAG_FALLBACK_SOCKET, out);
}

// ---- the bolt ----
void show_bolt() {
    if (std::fabs(g_bolt.travel - g_bolt_shown) < 0.005) return;
    g_bolt_shown = g_bolt.travel;
    newgun::slide_part(GUN, BOLT_PART, g_bolt.travel * newgun::setting(GUN, "bolt_cm", BOLT_TRAVEL_CM));
}
void bolt_home(const char* how) {
    g_bolt_owed = false;
    gun::buzz(controllers::LEFT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
    ghosthand::event("bolt", "done");
    LOGI("%s tommy: BOLT WORKED (%s): it fires once the hand is off it", TAG, how);
}
void bolt_off(const char* why) {
    if (!g_bolt_on) return;
    g_bolt_on = false;
    ik::override_left(false, Vec3{}, Rot{});
    const double got = g_bolt.travel;
    if (g_bolt.let_go() == PullBack::HOME) bolt_home(why);
    else if (g_bolt_owed) { ghosthand::event("bolt", "cancel"); LOGI("%s tommy: the bolt let go at %.0f %% of its way (%s): not worked", TAG, got * 100.0, why); }
    else LOGI("%s tommy: the hand off the bolt (%s)", TAG, why);
}
// the drawn left hand rides on the knob, as rack.cpp's does on the pistol's slide (the same hand sliders)
void hand_on_bolt(API::UObject* w) {
    gun::Transform mesh_world, local, world;
    Vec3 knob;
    API::UObject* kml = ue::cdo(L"Class /Script/Engine.KismetMathLibrary");
    if (!newgun::part_place(GUN, BOLT_PART, knob) || !ue::call_ret(gun::mesh(w), L"K2_GetComponentToWorld", {}, mesh_world)) return;
    mesh_world.pos = knob;
    local.pos = Vec3{settings::SLIDE_HAND_LOC[0], settings::SLIDE_HAND_LOC[1], settings::SLIDE_HAND_LOC[2]};
    local.rot = ikmath::quat_from_euler(Rot{settings::SLIDE_HAND_ROT[0], settings::SLIDE_HAND_ROT[1], settings::SLIDE_HAND_ROT[2]});
    if (ue::call_ret(kml, L"ComposeTransforms", {local, mesh_world}, world)) ik::override_left(true, world.pos, gun::rot_of(world));
}
void bolt_tick(API::UObject* w, const Vec3& left) {
    if (!g_bolt_on) {
        g_bolt.spring(settings::RACK_SPRING_STEP);
        const bool grab = g_st == St::SEATED && input::grip_pressed(false) && !twohand::gun_two_handed();
        const bool takes = grab && tommy::bolt_takes(left);
        if (grab && !takes && g_bolt_owed) {   // a miss says how far off it was
            Vec3 knob, front;
            const double to_knob = newgun::part_place(GUN, BOLT_PART, knob) ? dist(left, knob) : -1.0, to_front = newgun::front_place(front) ? dist(left, front) : -1.0;
            LOGI("%s tommy: the bolt is owed, but the left grip closed %.0f cm from it (needs %.0f; the foregrip %.0f cm away)", TAG, to_knob, BOLT_REACH_CM, to_front);
        }
        if (takes) {
            gun::Transform m;
            if (ue::call_ret(gun::mesh(w), L"K2_GetComponentToWorld", {}, m)) {
                g_bolt_on = true;
                g_bolt.reset();
                g_bolt_grab = left;
                g_bolt_axis = ikmath::rotate_quat(newgun::barrel_axis(), m.rot);
                gun::buzz(controllers::LEFT, settings::BUZZ_GRAB_AMP, settings::BUZZ_S);
                ghosthand::event("bolt", "start");
                LOGI("%s tommy: left grip on the bolt: pull it back along the barrel, then forward (or let go)", TAG);
            }
        }
    } else if (!input::grip(false)) {
        bolt_off("left grip let go");
    } else {
        const double back = ikmath::dot(ikmath::sub(g_bolt_grab, left), g_bolt_axis);
        const auto what = g_bolt.hold(back, BOLT_PULL_CM, settings::RACK_FOLLOW, settings::RACK_PULLED_AT, settings::RACK_HOME_AT);
        if (what == PullBack::FULLY_BACK) { gun::buzz(controllers::LEFT, settings::BUZZ_DONE_AMP, settings::BUZZ_S); LOGI("%s tommy: the bolt is fully back (%.1f cm)", TAG, back); }
        else if (what == PullBack::HOME) bolt_home("pushed forward again");
    }
    show_bolt();
    if (g_bolt_on) hand_on_bolt(w);
}
} // namespace

bool managed() { return newgun::in_hand(GUN) && gun::hmd_active(); }
bool blocks_fire() { return managed() && (g_st != St::SEATED || g_bolt_owed || g_bolt_on); }
bool bolt_takes(const Vec3& left) {
    Vec3 knob, front;
    if (!managed() || !g_bolt_owed || g_st != St::SEATED || !newgun::part_place(GUN, BOLT_PART, knob)) return false;
    const double d = dist(left, knob);
    return d <= BOLT_REACH_CM && (!newgun::front_place(front) || d <= dist(left, front));
}
bool bolt_in_hand() { return managed() && g_bolt_on; }
double bolt_travel() { return managed() ? g_bolt.travel : 0.0; }
void owe_bolt() { if (managed() && g_st == St::SEATED && !g_bolt_on) { g_bolt_owed = true; LOGI("%s tommy: the bolt is OWED by a test's word (the bridge's evp.test_owe_bolt)", TAG); } }
bool auto_fire() {
    if (!managed() || g_st != St::SEATED || g_bolt_owed || g_bolt_on) return false;
    API::UObject* w = newgun::actor(GUN);
    return w != nullptr && ammo::rounds(w) > 0;
}

void tick(float delta) {
    g_since_grab += delta;
    if (!managed()) {
        if (g_was_managed) { bolt_off("the gun is gone"); g_bolt.reset(); }
        g_was_managed = false;
        return;
    }
    API::UObject* w = newgun::actor(GUN);
    if (w == nullptr) return;
    if (!g_was_managed) {   // drawn: the magazine's part shows what the state says (the parts may have been made new)
        g_was_managed = true;
        newgun::show_part(GUN, MAG_PART, g_st == St::SEATED);
        g_bolt_shown = -1.0;
        LOGI("%s tommy: in hand: %d of %d round(s), %d of its own carried, the magazine %s, the bolt %s", TAG, ammo::rounds(w), ammo::clip_size(w), newgun::carried(GUN), g_st == St::SEATED ? "in" : "OUT", g_bolt_owed ? "OWED" : "ready");
    }

    Vec3 left; Rot left_rot;
    if (!gun::controller(controllers::LEFT, left, left_rot)) return;
    double d = 0;
    if (holsters::left_hand_to_spot_cm(settings::HIP_RIGHT_CM, settings::HIP_UP_CM, settings::HIP_FORWARD_CM, d)) {
        if (!g_in_pouch && d < settings::HIP_ENTER_CM) { g_in_pouch = true; if (g_st == St::DROPPED) gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S); }
        else if (g_in_pouch && d > settings::HIP_LEAVE_CM) g_in_pouch = false;
    }

    bolt_tick(w, left);
    switch (g_st) {
    case St::SEATED:
        if (input::pressed(settings::QUEST_B) && !g_bolt_on) {
            const int left_in = ammo::rounds(w);
            g_dry = left_in <= 0 || g_bolt_owed;
            g_bolt_owed = false;
            newgun::give_carried(GUN, left_in);
            ammo::fill(w, 0);
            LOGI("%s tommy: the magazine out with %d round(s) in it: back to the carried count (%d now)", TAG, left_in, newgun::carried(GUN));
            set(St::DROPPED, "B: the magazine drops");
        }
        break;
    case St::DROPPED:
        if (input::grip_pressed(false) && g_in_pouch && g_since_grab >= GRAB_COOLDOWN_S) {
            g_since_grab = 0.0f;
            if (newgun::carried(GUN) <= 0) LOGI("%s tommy: none of its own rounds carried: no magazine to take", TAG);
            else { g_closest = 1e9; gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S); set(St::MAG_IN_HAND, "left grip at the ammo spot"); }
        }
        break;
    case St::MAG_IN_HAND: {
        Vec3 well;
        const bool have = well_place(w, well);
        if (have) g_closest = std::fmin(g_closest, dist(left, well));
        if (input::grip(false)) break;
        if (have && dist(left, well) <= DOCK_CM) {
            const int before = newgun::carried(GUN);
            const int taken = newgun::take_carried(GUN, ammo::clip_size(w));
            ammo::fill(w, taken);
            gun::buzz(controllers::LEFT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
            LOGI("%s tommy: MAGAZINE IN at %.1f cm: %d round(s) in it of %d; carried %d -> %d", TAG, dist(left, well), taken, ammo::clip_size(w), before, newgun::carried(GUN));
            ghosthand::event("magazine", "ok");
            set(St::SEATED, "the magazine seated");
            if (g_dry && taken > 0) { g_bolt_owed = true; LOGI("%s tommy: the gun had run dry: the bolt is OWED, the trigger waits", TAG); }
            g_dry = false;
        } else {
            LOGI("%s tommy: magazine let go away from the well: it came within %.1f cm (needs %.0f)", TAG, g_closest, DOCK_CM);
            ghosthand::event("magazine", "fail");
            set(St::DROPPED, "left grip let go");
        }
        break;
    }
    }
}

} // namespace sh2vr::tommy
