// tommy.cpp -- see tommy.h   [compile-verified 2026-12-23; what ran is in modding-notes/2026-12-23b]
#include "tommy.h"

#include <algorithm>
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

enum class St { SEATED, DROPPED, MAG_IN_HAND };   // (IN and OUT are Windows macros)
St g_st = St::SEATED;
bool g_in_pouch = false, g_was_managed = false;
float g_since_grab = 99.0f;
double g_closest = 1e9;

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
} // namespace

bool managed() { return newgun::in_hand(GUN) && gun::hmd_active(); }
bool blocks_fire() { return managed() && g_st != St::SEATED; }
bool auto_fire() {
    if (!managed() || g_st != St::SEATED) return false;
    API::UObject* w = newgun::actor(GUN);
    return w != nullptr && ammo::rounds(w) > 0;
}

void tick(float delta) {
    g_since_grab += delta;
    if (!managed()) { g_was_managed = false; return; }
    API::UObject* w = newgun::actor(GUN);
    if (w == nullptr) return;
    if (!g_was_managed) {   // drawn: the magazine's part shows what the state says (the parts may have been made new)
        g_was_managed = true;
        newgun::show_part(GUN, MAG_PART, g_st == St::SEATED);
        LOGI("%s tommy: in hand: %d of %d round(s), %d of its own carried, the magazine %s", TAG, ammo::rounds(w), ammo::clip_size(w), newgun::carried(GUN), g_st == St::SEATED ? "in" : "OUT");
    }

    Vec3 left; Rot left_rot;
    if (!gun::controller(controllers::LEFT, left, left_rot)) return;
    double d = 0;
    if (holsters::left_hand_to_spot_cm(settings::HIP_RIGHT_CM, settings::HIP_UP_CM, settings::HIP_FORWARD_CM, d)) {
        if (!g_in_pouch && d < settings::HIP_ENTER_CM) { g_in_pouch = true; if (g_st == St::DROPPED) gun::buzz(controllers::LEFT, settings::BUZZ_DENY_AMP, settings::BUZZ_S); }
        else if (g_in_pouch && d > settings::HIP_LEAVE_CM) g_in_pouch = false;
    }

    switch (g_st) {
    case St::SEATED:
        if (input::pressed(settings::QUEST_B)) {
            const int left_in = ammo::rounds(w);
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
