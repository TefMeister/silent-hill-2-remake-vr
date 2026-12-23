// revolver.cpp -- see revolver.h
#include "revolver.h"

#include <cmath>

#include "ammo.h"
#include "controllers.h"
#include "ghosthand.h"
#include "gun.h"
#include "holsters.h"
#include "input.h"
#include "newgun.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::revolver {

namespace {
using gun::Rot;
using gun::Vec3;

constexpr double DOCK_CM = 18.0;            // a round let go this close to the cylinder goes in (the magazine's reach)
constexpr float GRAB_COOLDOWN_S = 0.25f;
constexpr const char* GUN = "revolver";   // its name in newgun.cpp's table
constexpr const char* CYLINDER_PART = "drum";
constexpr const wchar_t* CYLINDER_FALLBACK_SOCKET = L"trigger_joint";   // no drum part in the parts file: near enough

enum class St { SHUT, OPEN, ROUND_IN_HAND };
St g_st = St::SHUT;
bool g_in_pouch = false;
float g_since_grab = 99.0f;
double g_closest = 1e9;
int g_loaded_this_opening = 0;

double dist(const Vec3& a, const Vec3& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

void set(St s, const char* why) {
    if (s == g_st) return;
    static const char* names[] = {"shut", "open", "a round in the left hand"};
    LOGI("%s revolver: %s -> %s (%s)", TAG, names[(int)g_st], names[(int)s], why);
    if ((g_st == St::SHUT) != (s == St::SHUT)) newgun::open_cylinder(s != St::SHUT);
    g_st = s;
}

bool cylinder_place(API::UObject* w, Vec3& out) {
    return newgun::part_place(GUN, CYLINDER_PART, out) || gun::socket_loc(gun::mesh(w), CYLINDER_FALLBACK_SOCKET, out);
}
} // namespace

bool managed() { return newgun::in_hand(GUN) && gun::hmd_active(); }
bool blocks_fire() { return managed() && g_st != St::SHUT; }

void tick(float delta) {
    g_since_grab += delta;
    if (!managed()) { if (g_st != St::SHUT) { g_st = St::SHUT; LOGI("%s revolver: reset (not in hand)", TAG); } return; }
    API::UObject* w = newgun::actor(GUN);
    if (w == nullptr) return;

    Vec3 left; Rot left_rot;
    if (!gun::controller(controllers::LEFT, left, left_rot)) return;
    double d = 0;
    if (holsters::left_hand_to_spot_cm(settings::HIP_RIGHT_CM, settings::HIP_UP_CM, settings::HIP_FORWARD_CM, d)) {
        if (!g_in_pouch && d < settings::HIP_ENTER_CM) { g_in_pouch = true; if (g_st == St::OPEN) gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S); }
        else if (g_in_pouch && d > settings::HIP_LEAVE_CM) g_in_pouch = false;
    }

    switch (g_st) {
    case St::SHUT:
        if (input::pressed(settings::QUEST_B)) { g_loaded_this_opening = 0; set(St::OPEN, "B: the cylinder swings out"); }
        break;
    case St::OPEN:
        if (input::pressed(settings::QUEST_B)) { LOGI("%s revolver: shut with %d of %d round(s), %d loaded this time", TAG, ammo::rounds(w), ammo::clip_size(w), g_loaded_this_opening); set(St::SHUT, "B: the cylinder shut"); break; }
        if (input::grip_pressed(false) && g_in_pouch && g_since_grab >= GRAB_COOLDOWN_S) {
            g_since_grab = 0.0f;
            const int have = newgun::carried(GUN);   // 2026-12-22 (part 3): its OWN ammo, the plugin's count, never the pistol's
            if (ammo::rounds(w) >= ammo::clip_size(w)) LOGI("%s revolver: the cylinder is full: no round taken", TAG);
            else if (have <= 0) LOGI("%s revolver: none of its own rounds carried: nothing to take", TAG);
            else { g_closest = 1e9; gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S); set(St::ROUND_IN_HAND, "left grip at the ammo spot"); }
        }
        break;
    case St::ROUND_IN_HAND: {
        Vec3 cyl;
        const bool have_place = cylinder_place(w, cyl);
        if (have_place) g_closest = std::fmin(g_closest, dist(left, cyl));
        if (input::grip(false)) break;
        if (have_place && dist(left, cyl) <= DOCK_CM) {
            const int before = ammo::rounds(w), carried_before = newgun::carried(GUN);
            const int taken = newgun::take_carried(GUN, 1);
            if (taken == 1) {
                ammo::fill(w, before + 1);
                ++g_loaded_this_opening;
                gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S);
                LOGI("%s revolver: ROUND IN at %.1f cm: %d -> %d of %d; carried %d -> %d", TAG, dist(left, cyl), before, ammo::rounds(w), ammo::clip_size(w), carried_before, newgun::carried(GUN));
                ghosthand::event("round", "ok");
            } else LOGI("%s revolver: no round of its own left (carried %d)", TAG, carried_before);
        } else {
            LOGI("%s revolver: round let go away from the cylinder: it came within %.1f cm (needs %.0f)", TAG, g_closest, DOCK_CM);
            ghosthand::event("round", "fail");
        }
        set(St::OPEN, "left grip let go");
        break;
    }
    }
}

} // namespace sh2vr::revolver
