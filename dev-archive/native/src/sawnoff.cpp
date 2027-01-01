// sawnoff.cpp -- see sawnoff.h   [compile-verified 2026-12-23; what ran is in modding-notes/2026-12-23b]
#include "sawnoff.h"

#include <algorithm>
#include <cmath>

#include "ammo.h"
#include "bridge.h"
#include "controllers.h"
#include "ghosthand.h"
#include "gun.h"
#include "holsters.h"
#include "input.h"
#include "newgun.h"
#include "settings.h"
#include "twohand.h"
#include "ue.h"

namespace sh2vr::sawnoff {

namespace {
using gun::Rot;
using gun::Vec3;

constexpr const char* GUN = "sawnoff";          // its name in newgun.cpp's table
constexpr const char* LEVER_PART = "lever";
constexpr const char* GATE_PART = "gate";
constexpr const char* FRONT_PART = "foreend";
constexpr const wchar_t* GATE_FALLBACK_SOCKET = L"bone_forearm";   // no gate part in the parts file
constexpr double LEVER_REACH_CM = 16.0;     // a left grip this close to the lever takes it
constexpr double LEVER_PULL_CM = 9.0;       // the hand this far from where it took the lever = fully open
constexpr double LEVER_DEG = 60.0;          // the lever's swing (the parts file's `set lever_deg` overrides)
constexpr double GATE_DOCK_CM = 18.0;       // a shell let go this close to the loading gate goes in
constexpr float FLICK_S = 0.30f;            // the right hand's flick: open and shut in this long
constexpr float GRAB_COOLDOWN_S = 0.25f;
constexpr float TELL_EVERY_S = 1.0f;        // the pack is told again this often (a script reset forgets it)

bool g_was_managed = false;
bool g_owed = false;              // a shot was fired: the lever must be worked before the next
int g_last_rounds = -1;
double g_pos = 0.0, g_posed = -1.0;   // the lever: 0 shut .. 1 open; what the part was last set to
bool g_lever_held = false, g_opened = false, g_done_this_grab = false;
Vec3 g_grab_at{};
float g_flick_t = -1.0f;          // >= 0: the right hand's flick runs
bool g_shell = false;             // a shell in the left hand
bool g_in_pouch = false;
float g_since_grab = 99.0f, g_tell_in = 0.0f;
double g_closest = 1e9;
bool g_told = false;

double dist(const Vec3& a, const Vec3& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

void tell(bool ours, float delta) {
    g_tell_in -= delta;
    if (ours == g_told && g_tell_in > 0.0f) return;
    if (!ours && !g_told && g_tell_in > -60.0f) return;   // nothing of ours out: a reminder once a minute is plenty
    if (ours != g_told) LOGI("%s sawnoff: the pack is told: %s", TAG, ours ? "the sawn-off is in hand, its shotgun scripts stand down" : "no gun of ours on the shotgun's class is out");
    g_told = ours;
    g_tell_in = TELL_EVERY_S;
    bridge::tell_lua("sh2vr_newgun", ours ? GUN : "");
}

void cycle_done(const char* how) {
    const bool was_owed = g_owed;
    g_owed = false;
    g_opened = false;
    gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
    LOGI("%s sawnoff: LEVER WORKED (%s)%s", TAG, how, was_owed ? ": the next shot is free" : " (none was owed)");
    ghosthand::event("lever", "ok");
}

void set_lever(double pos) {
    g_pos = std::clamp(pos, 0.0, 1.0);
    if (std::fabs(g_pos - g_posed) < 0.01) return;
    g_posed = g_pos;
    newgun::turn_part(GUN, LEVER_PART, newgun::setting(GUN, "lever_deg", LEVER_DEG) * g_pos);
}

bool gate_place(API::UObject* w, Vec3& out) {
    return newgun::part_place(GUN, GATE_PART, out) || gun::socket_loc(gun::mesh(w), GATE_FALLBACK_SOCKET, out);
}
} // namespace

bool managed() { return newgun::in_hand(GUN) && gun::hmd_active(); }
bool blocks_fire() { return managed() && (g_owed || g_pos > 0.05 || g_shell); }
// b178: the short fore-end is 13.5 cm from the lever, inside the lever's reach: one grip there took the lever AND started the
// two-handed hold. The nearer part wins now; twohand.cpp asks the same question.
bool lever_takes(const Vec3& left) {
    Vec3 lever, front;
    if (!managed() || !newgun::part_place(GUN, LEVER_PART, lever)) return false;
    const double d = dist(left, lever);
    return d <= LEVER_REACH_CM && (!newgun::part_place(GUN, FRONT_PART, front) || d <= dist(left, front));
}
bool claims_rg() { return managed() && twohand::gun_two_handed() && input::left_trigger(); }
bool lever_in_hand() { return managed() && g_lever_held; }
double lever_pos() { return managed() ? g_pos : 0.0; }

void tick(float delta) {
    g_since_grab += delta;
    const bool ours = managed();
    tell(newgun::in_hand(GUN), delta);
    if (!ours) {
        if (g_was_managed) { g_was_managed = false; g_lever_held = g_opened = g_shell = false; g_flick_t = -1.0f; g_pos = 0.0; g_posed = -1.0; g_last_rounds = -1; LOGI("%s sawnoff: reset (not in hand); lever owed: %d", TAG, g_owed ? 1 : 0); }
        return;
    }
    API::UObject* w = newgun::actor(GUN);
    if (w == nullptr) return;
    if (!g_was_managed) { g_was_managed = true; g_posed = -1.0; g_last_rounds = -1; LOGI("%s sawnoff: in hand: %d of %d shell(s), %d of its own carried, lever owed %d", TAG, ammo::rounds(w), ammo::clip_size(w), newgun::carried(GUN), g_owed ? 1 : 0); }

    // a shot = one shell less: the lever is owed
    const int n = ammo::rounds(w);
    if (g_last_rounds > 0 && n == g_last_rounds - 1) { g_owed = true; LOGI("%s sawnoff: a shot (%d -> %d): the lever is owed", TAG, g_last_rounds, n); }
    g_last_rounds = n;

    Vec3 left; Rot left_rot;
    if (!gun::controller(controllers::LEFT, left, left_rot)) return;
    double d = 0;
    if (holsters::left_hand_to_spot_cm(settings::HIP_RIGHT_CM, settings::HIP_UP_CM, settings::HIP_FORWARD_CM, d)) {
        if (!g_in_pouch && d < settings::HIP_ENTER_CM) g_in_pouch = true;
        else if (g_in_pouch && d > settings::HIP_LEAVE_CM) g_in_pouch = false;
    }

    // ---- the right hand's flick: the left hand holds the front (LG + LT), a right grip press works the lever ----
    if (g_flick_t >= 0.0f) {
        g_flick_t += delta;
        const double k = (double)g_flick_t / FLICK_S;
        set_lever(k < 0.5 ? k * 2.0 : 2.0 - k * 2.0);
        if (k >= 1.0) { g_flick_t = -1.0f; set_lever(0.0); cycle_done("the right hand's flick"); }
        return;
    }
    if (claims_rg() && input::grip_pressed(true) && !g_shell && !g_lever_held) { g_flick_t = 0.0f; LOGI("%s sawnoff: right grip with the left hand holding the front: the lever flicks", TAG); return; }

    // ---- the left hand on the lever ----
    if (g_lever_held) {
        const double pulled = dist(left, g_grab_at);
        if (input::grip(false)) {
            set_lever(pulled / LEVER_PULL_CM);
            if (g_pos >= 0.9) g_opened = true;
            if (g_opened && g_pos <= 0.2) { cycle_done("the left hand, out and back"); g_done_this_grab = true; }
        } else {
            g_lever_held = false;
            if (g_opened) cycle_done("the left hand, let go after the full pull");
            else if (g_done_this_grab) LOGI("%s sawnoff: the lever let go", TAG);   // b177: worked already while held: no "not worked" line, no fail event
            else { LOGI("%s sawnoff: the lever let go at %.0f %% of its way: not worked", TAG, g_pos * 100.0); ghosthand::event("lever", "fail"); }
            set_lever(0.0);
        }
        return;
    }
    if (!g_shell && input::grip_pressed(false) && !g_in_pouch && !twohand::gun_two_handed()) {
        if (lever_takes(left)) {
            Vec3 lever;
            newgun::part_place(GUN, LEVER_PART, lever);
            const double reach = dist(left, lever);
            g_lever_held = true;
            g_opened = false;
            g_done_this_grab = false;
            g_grab_at = left;
            gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S);
            LOGI("%s sawnoff: left grip on the lever (%.0f cm from it)", TAG, reach);
            return;
        }
    }

    // ---- shells, its own ----
    if (!g_shell) {
        if (input::grip_pressed(false) && g_in_pouch && g_since_grab >= GRAB_COOLDOWN_S) {
            g_since_grab = 0.0f;
            if (n >= ammo::clip_size(w)) LOGI("%s sawnoff: the tube is full: no shell taken", TAG);
            else if (newgun::carried(GUN) <= 0) LOGI("%s sawnoff: none of its own shells carried: nothing to take", TAG);
            else { g_shell = true; g_closest = 1e9; gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S); LOGI("%s sawnoff: a shell in the left hand (left grip at the ammo spot)", TAG); }
        }
        return;
    }
    Vec3 gate;
    const bool have_gate = gate_place(w, gate);
    if (have_gate) g_closest = std::fmin(g_closest, dist(left, gate));
    if (input::grip(false)) return;
    g_shell = false;
    if (have_gate && dist(left, gate) <= GATE_DOCK_CM) {
        const int carried_before = newgun::carried(GUN);
        if (newgun::take_carried(GUN, 1) == 1) {
            ammo::fill(w, n + 1);
            g_last_rounds = n + 1;
            gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S);
            LOGI("%s sawnoff: SHELL IN at %.1f cm: %d -> %d of %d; carried %d -> %d", TAG, dist(left, gate), n, ammo::rounds(w), ammo::clip_size(w), carried_before, newgun::carried(GUN));
            ghosthand::event("shell", "ok");
        }
    } else {
        LOGI("%s sawnoff: shell let go away from the gate: it came within %.1f cm (needs %.0f)", TAG, g_closest, GATE_DOCK_CM);
        ghosthand::event("shell", "fail");
    }
}

} // namespace sh2vr::sawnoff
