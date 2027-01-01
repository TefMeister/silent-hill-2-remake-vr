// headwalk.cpp -- see headwalk.h and leanrule.h.
// WHERE THE HEAD IS, IN THE WORLD, is not worked out from a formula of the injector's: it is MEASURED from the
// injector's own picture. At every view the injector is handed the game's eye place (on_pre_...) and hands back each
// eye's place (on_post_...); the middle of the two eyes less the game's eye, on the level, IS the head's offset from
// James's own spot in world cm, whatever turn offsets and scales the injector used. The same offset in the room's own
// metres (the head less the room's centre point) is read at the same moment. James is walked along the world offset;
// the room's centre point takes the same SHARE of the room offset, so no turn has to be known at all.
// Which step runs last: this tick moves James and the centre point together BEFORE the frame's views are built; the
// injector then adds the (now smaller) offset to the (now moved) eye of James: the picture is the same to the player.
#include "headwalk.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

#include "common.h"
#include "keyfile.h"
#include "leanrule.h"
#include "settings.h"
#include "steadyroof.h"
#include "ue.h"
#include "uevr/API.hpp"
#include "viewease.h"
#include "viewtrace.h"
#include "wallfade.h"
#include "wallfade_rule.h"

namespace sh2vr::headwalk {

namespace {
bool g_file = false;                 // sh2vr_injectorwalk.txt
double g_pre[2][3]{};  bool g_have_pre[2]{};
double g_post[2][3]{}; bool g_have_post[2]{};
// the last whole view: the head's offset in the world (cm, x y) and in the room (metres, x z), read together
double g_w[2]{}, g_r[2]{};
bool g_have = false;
double g_head_was[2]{}; bool g_have_head = false;
leanrule::State g_state;
// the proof, per stretch of walking
double g_went_cm = 0.0, g_blocked_cm = 0.0, g_far_cm = 0.0, g_on_s = 0.0;
int g_disagree = 0, g_said = 0, g_moves = 0;
float g_say_in = 0.0f;
// SH2-235: the head through what stopped James. The last whole view's eye of James and the head's own place (world cm)
double g_eye[3]{}, g_mid[3]{};
wallfade_rule::State g_wall;
double g_wall_hit = -1.0, g_wall_head = 0.0;
int g_wall_could = 1;

void read3(const void* p, bool is_double, double out[3]) {
    if (is_double) { std::memcpy(out, p, 3 * sizeof(double)); return; }
    float f[3]; std::memcpy(f, p, sizeof f);
    out[0] = f[0]; out[1] = f[1]; out[2] = f[2];
}
double g_scale = 1.0; float g_scale_in = 0.0f;
double world_scale() { return g_scale; }
void read_scale(float delta) {   // the injector's world scale, once a second (a text; 1 when it cannot be read)
    g_scale_in -= delta;
    if (g_scale_in > 0.0f) return;
    g_scale_in = 1.0f;
    const double v = std::atof(API::VR::get_mod_value<std::string>("VR_WorldScale").c_str());
    g_scale = v > 0.01 ? v : 1.0;
}

// SH2-235: one view's darkness. A level line at the head's own height, from over James's spot to a little past the
// head: does it meet anything, and where? Asked only while James is stopped and the head is past the free lean
// (one line, and five more only when it met something).
void wall(float delta, bool walking, bool is_stopped, double head_cm) {
    const auto& n = settings::WALLFADE_NUMBERS;
    double want = 0.0;
    g_wall_head = head_cm;
    if (walking && is_stopped && head_cm > n.free_cm && (g_w[0] != 0.0 || g_w[1] != 0.0)) {
        API::UObject* pawn = API::get()->get_local_pawn(0);
        const double len = std::sqrt(g_w[0] * g_w[0] + g_w[1] * g_w[1]);
        const double ux = g_w[0] / len, uy = g_w[1] / len;
        const ue::Vec3 from{g_eye[0], g_eye[1], g_mid[2]};
        int could = 1;
        g_wall_could = 1;
        g_wall_hit = wallfade_rule::first_hit([&](double cm) {
            const int r = steadyroof::line(pawn, from, ue::Vec3{from.x + ux * cm, from.y + uy * cm, from.z});
            if (r < 0) could = 0;
            return r == 1;
        }, head_cm + n.before_cm, n.halvings);
        g_wall_could = could;
        want = wallfade_rule::wanted(could, head_cm, g_wall_hit, n);
    }
    wallfade_rule::step(g_wall, walking, is_stopped, want, delta, n);
}
} // namespace

double wall_dark() { return g_wall.dark; }
double wall_head_cm() { return g_wall_head; }
double wall_hit_cm() { return g_wall_hit; }

bool ours() { return settings::HEADWALK_OURS && !g_file; }
void look_for_file() { g_file = keyfile::exists(settings::HEADWALK_INJECTOR_FILE); wallfade::look_for_file(); viewtrace::look_for_file(); viewease::look_for_file(); }

void on_pre_view(int view_index, const void* position, bool is_double) {
    if (position == nullptr || view_index < 0 || view_index > 1) return;
    read3(position, is_double, g_pre[view_index]); g_have_pre[view_index] = true;
}

void on_post_view(int view_index, const void* position, bool is_double) {
    if (position == nullptr || view_index < 0 || view_index > 1) return;
    read3(position, is_double, g_post[view_index]); g_have_post[view_index] = true;
    if (!(g_have_pre[0] && g_have_pre[1] && g_have_post[0] && g_have_post[1])) return;
    g_have_pre[0] = g_have_pre[1] = g_have_post[0] = g_have_post[1] = false;
    g_w[0] = (g_post[0][0] + g_post[1][0]) * 0.5 - (g_pre[0][0] + g_pre[1][0]) * 0.5;
    g_w[1] = (g_post[0][1] + g_post[1][1]) * 0.5 - (g_pre[0][1] + g_pre[1][1]) * 0.5;
    const auto o = API::VR::get_standing_origin();
    const auto h = API::VR::get_pose(API::VR::get_hmd_index()).position;
    g_r[0] = h.x - o.x; g_r[1] = h.z - o.z;
    g_have = true;
    const double eye[3] = {(g_pre[0][0] + g_pre[1][0]) * 0.5, (g_pre[0][1] + g_pre[1][1]) * 0.5, (g_pre[0][2] + g_pre[1][2]) * 0.5};
    const double mid[3] = {(g_post[0][0] + g_post[1][0]) * 0.5, (g_post[0][1] + g_post[1][1]) * 0.5, (g_post[0][2] + g_post[1][2]) * 0.5};
    std::memcpy(g_eye, eye, sizeof g_eye); std::memcpy(g_mid, mid, sizeof g_mid);
    viewtrace::on_view(eye, mid, g_r);
}

void reset() { g_wall.blocked_s = 0.0; g_state = leanrule::State{}; g_have = false; g_have_head = false; g_went_cm = g_blocked_cm = g_far_cm = 0.0; g_on_s = 0.0; g_moves = 0; }

void say_off(const char* why) {
    if (g_said >= settings::HEADWALK_SAY_MOST) return;
    ++g_said;
    LOGI("%s headwalk: off (%s) after %.0f s; James was walked %.0f cm in %d moves, stopped by something for %.0f cm; the head stood at most %.0f cm from him",
         TAG, why, g_on_s, g_went_cm, g_moves, g_blocked_cm, g_far_cm);
}

void tick(float delta, bool may_walk) {
    if (!may_walk || !ours()) { wall(delta, false, false, 0.0); return; }
    g_on_s += delta;
    read_scale(delta);
    if (!g_have) return;
    g_have = false;   // one view, one move
    const double world_cm = std::sqrt(g_w[0] * g_w[0] + g_w[1] * g_w[1]);
    const double room_cm = std::sqrt(g_r[0] * g_r[0] + g_r[1] * g_r[1]) * 100.0 * world_scale();
    const auto h = API::VR::get_pose(API::VR::get_hmd_index()).position;
    double speed = 0.0;
    if (g_have_head && delta > 0.0f) speed = std::sqrt((h.x - g_head_was[0]) * (h.x - g_head_was[0]) + (h.z - g_head_was[1]) * (h.z - g_head_was[1])) * 100.0 / delta;
    g_head_was[0] = h.x; g_head_was[1] = h.z; g_have_head = true;
    if (world_cm > g_far_cm) g_far_cm = world_cm;
    g_say_in -= delta;
    if (!leanrule::agree(world_cm, room_cm)) {   // something else moved the view (a cutscene camera, a ride): hands off
        if (++g_disagree % settings::HEADWALK_DISAGREE_SAY == 1 && g_said < settings::HEADWALK_SAY_MOST) {
            ++g_said;
            LOGW("%s headwalk: the head's offset reads %.0f cm in the world and %.0f cm in the room (%d times so far): James is NOT walked by it", TAG, world_cm, room_cm, g_disagree);
        }
        wall(delta, false, false, world_cm);
        return;
    }
    const bool was = g_state.following;
    const double share = leanrule::step(g_state, world_cm, speed, delta, settings::HEADWALK_NUMBERS);
    if (was != g_state.following && g_said < settings::HEADWALK_SAY_MOST) {
        ++g_said;
        LOGI("%s headwalk: %s (the head %.0f cm from James, moving %.0f cm/s)", TAG, g_state.following ? "James follows the head" : "James stands, the next lean is free", world_cm, speed);
    }
    if (!(share > 0.0)) { wall(delta, true, false, world_cm); return; }
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return;
    ue::Vec3 at{}, now{};
    if (!ue::call_ret(pawn, L"K2_GetActorLocation", {}, at)) return;
    const ue::Vec3 to{at.x + g_w[0] * share, at.y + g_w[1] * share, at.z};
    // swept, not a teleport: he stops at a wall, a desk, a locked door (the two parameters left out stay zero: no hit record, no teleport)
    if (!ue::call(pawn, L"K2_SetActorLocation", {to, true})) return;
    if (!ue::call_ret(pawn, L"K2_GetActorLocation", {}, now)) return;
    const double wanted = world_cm * share;
    const double moved = std::sqrt((now.x - at.x) * (now.x - at.x) + (now.y - at.y) * (now.y - at.y));
    wall(delta, true, wallfade_rule::stopped(wanted, moved), world_cm - moved);
    const double take = leanrule::centre_share(share, wanted, moved);
    if (take > 0.0) {
        auto o = API::VR::get_standing_origin();
        o.x += (float)(g_r[0] * take); o.z += (float)(g_r[1] * take);
        API::VR::set_standing_origin(o);
    }
    ++g_moves; g_went_cm += moved; g_blocked_cm += wanted > moved ? wanted - moved : 0.0;
    if (g_say_in <= 0.0f && wanted - moved > 0.5 && g_said < settings::HEADWALK_SAY_MOST) {   // the proof of the desk
        ++g_said; g_say_in = settings::HEADWALK_SAY_S;
        LOGI("%s headwalk: James is stopped by something: asked %.1f cm, went %.1f; the head goes on, now %.0f cm from him (the view is not held back); the line at head height: %s %.0f cm, stopped for %.2f s, darkness %.2f", TAG, wanted, moved, world_cm - moved,
             g_wall_could == 0 ? "cannot be asked" : g_wall_hit < 0.0 ? "free to" : "a surface at", g_wall_hit < 0.0 ? world_cm - moved : g_wall_hit, g_wall.blocked_s, g_wall.dark);
    }
}

} // namespace sh2vr::headwalk
