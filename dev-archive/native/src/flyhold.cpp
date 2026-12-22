// flyhold.cpp -- see flyhold.h.
#include "flyhold.h"

#include <cmath>
#include <cstdio>

extern "C" {
#include "gamebridge/bridge.h"
}

#include "bridge.h"
#include "evplink.h"
#include "holsterfile.h"
#include "settings_evp.h"

namespace sh2vr::flyhold {

namespace {

bool g_flying = false, g_holding = false;
bool g_have_room = false, g_have_world = false, g_have_james = false;
UEVR_Vector3f g_room_p{};
UEVR_Quaternionf g_room_q{0, 0, 0, 1};
ue::Vec3 g_world_p, g_james_p;
ue::Rot g_world_r, g_james_r;
float g_log_in = 0.0f;
double g_drift_max = 0.0, g_turn_max = 0.0;
// the bridge reads these in place
int32_t g_var_on = 0, g_var_hold = 1;
float g_var_drift = 0.0f, g_var_turn = 0.0f, g_var_hand = -1.0f;

bool real_room(UEVR_Vector3f& pos, UEVR_Quaternionf& rot) {
    const auto* vr = API::get()->param()->vr;
    if (vr == nullptr || !vr->is_hmd_active()) return false;
    vr->get_pose(vr->get_hmd_index(), &pos, &rot);
    return true;
}

bool james(ue::Vec3& pos, ue::Rot& rot) {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    return pawn != nullptr && ue::call_ret(pawn, L"K2_GetActorLocation", {}, pos) && ue::call_ret(pawn, L"K2_GetActorRotation", {}, rot);
}

double turn_between(double a, double b) {   // degrees, -180..180
    double d = std::fmod(b - a, 360.0);
    if (d > 180.0) d -= 360.0;
    if (d < -180.0) d += 360.0;
    return d;
}

void begin() {
    g_holding = g_var_hold != 0;
    g_have_room = real_room(g_room_p, g_room_q);
    g_have_world = false;   // taken from the first real world head that passes through head_world
    g_have_james = james(g_james_p, g_james_r);
    g_drift_max = g_turn_max = 0.0;
    g_log_in = settings::FLY_LOG_S;
    if (g_holding) bridge::tell_lua("sh2vr_fly", "1");
    LOGI("%s flyhold: the camera FLIES: %s. The head is kept at room %.2f / %.2f / %.2f m; James stands at %.0f / %.0f / %.0f, facing %.0f",
         TAG, g_holding ? "the body spots, the shoulders, James's walk and his turn are HELD" : "nothing is held (fly.hold 0: the measuring run)",
         g_room_p.x, g_room_p.y, g_room_p.z, g_james_p.x, g_james_p.y, g_james_p.z, g_james_r.yaw);
}

void measure(float delta, bool last) {
    ue::Vec3 p; ue::Rot r;
    if (!g_have_james || !james(p, r)) return;
    const double drift = std::sqrt((p.x - g_james_p.x) * (p.x - g_james_p.x) + (p.y - g_james_p.y) * (p.y - g_james_p.y));   // on the floor, cm
    const double turn = turn_between(g_james_r.yaw, r.yaw);
    if (drift > g_drift_max) g_drift_max = drift;
    if (std::fabs(turn) > std::fabs(g_turn_max)) g_turn_max = turn;
    g_var_drift = (float)(drift * 0.01); g_var_turn = (float)turn;
    g_var_hand = (float)(holsterfile::dist_cm(0) * 0.01);
    g_log_in -= delta;
    if (!last && g_log_in > 0.0f) return;
    g_log_in = settings::FLY_LOG_S;
    UEVR_Vector3f hp{}; UEVR_Quaternionf hq{0, 0, 0, 1};
    real_room(hp, hq);
    const double head_moved = 100.0 * std::sqrt((hp.x - g_room_p.x) * (hp.x - g_room_p.x) + (hp.y - g_room_p.y) * (hp.y - g_room_p.y) + (hp.z - g_room_p.z) * (hp.z - g_room_p.z));
    LOGI("%s flyhold: %s: the head is %.0f cm from where it was kept; James has moved %.1f cm (most %.1f) and turned %.1f degrees (most %.1f); the right hand is %.1f cm from the right hip spot",
         TAG, last ? "flying ENDS" : "flying", head_moved, drift, g_drift_max, turn, g_turn_max, holsterfile::dist_cm(0));
}

} // namespace

bool holding() { return g_flying && g_holding; }

bool head_room(UEVR_Vector3f& pos, UEVR_Quaternionf& rot) {
    if (holding() && g_have_room) { pos = g_room_p; rot = g_room_q; return true; }
    return real_room(pos, rot);
}

void head_world(ue::Vec3& pos, ue::Rot& rot) {
    if (!holding()) return;
    if (!g_have_world) { g_world_p = pos; g_world_r = rot; g_have_world = true; return; }   // the first one after flying began: about where it was
    pos = g_world_p; rot = g_world_r;
}

void start() {
    if (!evplink::on()) return;
    bridge_var("fly.on", BRIDGE_I32, &g_var_on, 0, "1 = the camera flies (the app's FLY)");
    bridge_var("fly.hold", BRIDGE_I32, &g_var_hold, 1, "1 = while flying, the body spots, the shoulders and James stay where they were; 0 = nothing is held (a measuring run); taken when flying begins [switch]");
    bridge_var("fly.drift", BRIDGE_F32, &g_var_drift, 0, "while flying: how far James has moved from where he stood, metres");
    bridge_var("fly.turn", BRIDGE_F32, &g_var_turn, 0, "while flying: how far James has turned from how he faced, degrees");
    bridge_var("fly.hand", BRIDGE_F32, &g_var_hand, 0, "while flying: the right hand's distance to the right hip spot, metres (it must not change when only the head flies)");
}

void tick(float delta) {
    if (!evplink::on()) return;
    const bool fly = evplink::fly() && API::get()->get_local_pawn(0) != nullptr;
    if (fly && !g_flying) { g_flying = true; g_var_on = 1; begin(); }
    else if (!fly && g_flying) {
        measure(delta, true);
        if (g_holding) bridge::tell_lua("sh2vr_fly", "0");
        g_flying = false; g_holding = false; g_var_on = 0;
    }
    else if (g_flying) measure(delta, false);
}

} // namespace sh2vr::flyhold
