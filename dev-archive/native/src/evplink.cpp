// evplink.cpp -- see evplink.h. Since 2027-01-01 the link itself is the SHARED half (evphalf/evp_half.h); this file is
// the class the half asks, the map from the game's world to the half's room, and the two calls a frame.
#include "evplink.h"

#include <windows.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>

extern "C" {
#include "gamebridge/bridge.h"
}

#include "common.h"
#include "evpgame.h"
#include "fire.h"
#include "flyhold.h"
#include "gun.h"
#include "ik.h"
#include "input.h"
#include "keyfile.h"
#include "settings_evp.h"
#include "tommy.h"
#include "ue.h"

namespace sh2vr::evplink {

using evpgame::GunNow;
using ue::Quat;
using ue::Vec3;

namespace {

int g_shots_seen = 0;
unsigned g_caps = evph::CapFreeze | evph::CapZones | evph::CapPoses | evph::CapTimings;   // Hand Freeze is an OpenXR layer: it needs nothing from the game
bool g_on = false;
// what the bridge shows (the pipe thread reads them in place)
int32_t g_var_on = 0, g_var_app = 0, g_var_fly = 0, g_var_gun = 0, g_var_states = 0, g_var_rows = 0, g_var_fingers = 0;
float g_var_depth = 0.0f;
int32_t g_var_owe_bolt = 0;   // a TESTING AID, written by a test through the bridge: 1 = the tommy gun's bolt is owed now (taken once)
char g_text[160] = "not started", g_hands[200] = "";
bool g_app_was = false;
float g_cost_in = 10.0f;
unsigned g_gun_logged = ~0u;
std::string g_spot_logged[2];
double g_off[2] = {-1.0, -1.0};   // each held hand's distance from its hold after the last solve (the state file's held_off_cm)

// ---- the map: the game's world -> the half's room ----------------------------------------------------------------------
// The room is the world turned about the up axis and shifted, so that the two controllers stand where the headset
// runtime has them. Nothing but gravity and two points is assumed (no controller turn, whose meaning differs between
// the runtime's poses and the engine's components). No headset: the world about James, unturned.
struct Map {
    double c = 1.0, s = 0.0;        // the turn about the room's +Y
    Vec3 o_world;                   // this world place (cm) ...
    evph::Vec3 o_room;              // ... is this room place (m)
    double cm = 100.0;
} g_map;

evph::Vec3 axes(const Vec3& v) { return {v.y, v.z, -v.x}; }   // world (X forward, Y right, Z up) -> room (x right, y up, -z forward)
evph::Vec3 turned(const evph::Vec3& v) { return {v.x * g_map.c + v.z * g_map.s, v.y, -v.x * g_map.s + v.z * g_map.c}; }
evph::Vec3 dir_room(const Vec3& v) { return turned(axes(v)); }
evph::Vec3 point_room(const Vec3& p) {
    const evph::Vec3 d = dir_room(Vec3{p.x - g_map.o_world.x, p.y - g_map.o_world.y, p.z - g_map.o_world.z});
    return {g_map.o_room.x + d.x / g_map.cm, g_map.o_room.y + d.y / g_map.cm, g_map.o_room.z + d.z / g_map.cm};
}

void map_tick(double cm) {
    g_map.cm = cm;
    const auto* vr = API::get()->param()->vr;
    Vec3 lw, rw; ue::Rot lr, rr;
    if (vr != nullptr && vr->is_hmd_active() && gun::controller(controllers::LEFT, lw, lr) && gun::controller(controllers::RIGHT, rw, rr)) {
        UEVR_Vector3f lp{}, rp{};
        UEVR_Quaternionf q{0, 0, 0, 1};
        vr->get_grip_pose(API::VR::get_left_controller_index(), &lp, &q);
        vr->get_grip_pose(API::VR::get_right_controller_index(), &rp, &q);
        const evph::Vec3 a = axes(Vec3{lw.x - rw.x, lw.y - rw.y, lw.z - rw.z});
        const double bx = lp.x - rp.x, bz = lp.z - rp.z;
        const bool finite = std::isfinite(bx) && std::isfinite(bz) && std::isfinite(rp.y);
        if (finite && std::hypot(a.x, a.z) / cm >= settings::EVP_MAP_MIN_APART_M && std::hypot(bx, bz) >= settings::EVP_MAP_MIN_APART_M) {
            const double turn = std::atan2(bx, bz) - std::atan2(a.x, a.z);
            g_map.c = std::cos(turn); g_map.s = std::sin(turn);
        }
        if (finite) { g_map.o_world = rw; g_map.o_room = {rp.x, rp.y, rp.z}; return; }
    }
    Vec3 at;
    if (API::UObject* pawn = gun::pawn(); pawn != nullptr && ue::call_ret(pawn, L"K2_GetActorLocation", {}, at)) { g_map.o_world = at; g_map.o_room = {}; }
}

// a turn from three axes (x, y, z as columns, right-handed)
void quat_of_axes(const evph::Vec3& x, const evph::Vec3& y, const evph::Vec3& z, double q[4]) {
    const double m00 = x.x, m10 = x.y, m20 = x.z, m01 = y.x, m11 = y.y, m21 = y.z, m02 = z.x, m12 = z.y, m22 = z.z;
    const double tr = m00 + m11 + m22;
    if (tr > 0) { const double s = std::sqrt(tr + 1.0) * 2; q[3] = 0.25 * s; q[0] = (m21 - m12) / s; q[1] = (m02 - m20) / s; q[2] = (m10 - m01) / s; }
    else if (m00 > m11 && m00 > m22) { const double s = std::sqrt(1.0 + m00 - m11 - m22) * 2; q[3] = (m21 - m12) / s; q[0] = 0.25 * s; q[1] = (m01 + m10) / s; q[2] = (m02 + m20) / s; }
    else if (m11 > m22) { const double s = std::sqrt(1.0 + m11 - m00 - m22) * 2; q[3] = (m02 - m20) / s; q[0] = (m01 + m10) / s; q[1] = 0.25 * s; q[2] = (m12 + m21) / s; }
    else { const double s = std::sqrt(1.0 + m22 - m00 - m11) * 2; q[3] = (m10 - m01) / s; q[0] = (m02 + m20) / s; q[1] = (m12 + m21) / s; q[2] = 0.25 * s; }
}

evph::Pose pose_of(const UEVR_Vector3f& p, const UEVR_Quaternionf& q) {
    evph::Pose out;
    out.p = {p.x, p.y, p.z};
    out.q[0] = q.x; out.q[1] = q.y; out.q[2] = q.z; out.q[3] = q.w;
    out.ok = std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) && std::isfinite(q.w);
    return out;
}

std::string folder_utf8() {   // <the game program's folder>\evp
    wchar_t exe[MAX_PATH];
    const DWORD n = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir(exe, n);
    dir = dir.substr(0, dir.find_last_of(L"\\/") + 1) + settings::EVP_FOLDER;
    return narrow(dir);
}

// ---- the class the shared half asks -----------------------------------------------------------------------------------
class Sh2Game final : public evph::Game {
public:
    const char* Id() const override { return settings::EVP_GAME; }
    const char* Engine() const override { return "Unreal Engine 5 (a UEVR plugin)"; }
    unsigned Caps() const override { return g_caps; }

    bool Head(evph::Pose* kept, evph::Pose* real) override {
        const auto* vr = API::get()->param()->vr;
        if (vr == nullptr || !vr->is_hmd_active()) return false;
        UEVR_Vector3f p{};
        UEVR_Quaternionf q{0, 0, 0, 1};
        if (flyhold::head_room(p, q)) *kept = pose_of(p, q);
        vr->get_pose(vr->get_hmd_index(), &p, &q);
        *real = pose_of(p, q);
        return true;
    }
    bool Gun(unsigned* number, std::string* name, evph::Pose* room) override {
        const GunNow& g = evpgame::gun();
        if (g.number == 0) return false;
        *number = g.number;
        *name = g.name;
        if (g.placed) {
            room->p = point_room(g.at);
            quat_of_axes(dir_room(g.left), dir_room(g.up), dir_room(g.fwd), room->q);
            room->ok = true;
        }
        return true;
    }
    bool Hand(int side, evph::Pose* room) override {
        Vec3 p; Quat q;
        if (!evpgame::hand_natural(side, p, q)) return false;
        *room = evpgame::to_room(p, q);
        return true;
    }
    void Zones(std::vector<evph::ZoneDef>* out) override { evpgame::gun_rows(out); }
    bool Part(const std::string& part, evph::Pose* in_gun, double* pulled) override { return evpgame::gun_part(part, in_gun, pulled); }
    bool Docked(int side, std::string* row) override { return evpgame::gun_docked(side, row); }
    double Trigger(int side) override { return (side == evph::Right ? input::right_trigger() : input::left_trigger()) ? 1.0 : 0.0; }
    bool GripHeld(int side) override { return input::grip(side == evph::Right); }

    void HoldHand(int side, const evph::Hold* hold) override { evpgame::hand_hold(side, hold); }
    void NudgeHand(int side, const evph::Hold* shift) override { evpgame::hand_nudge(side, shift); }
    void KickNow(const evph::ShotNow& now) override { evpgame::gun_kick(now); }   // b263: the half's own shot clock (the Timings tab)
    void PullPart(const std::string& part, bool on, double pulled) override { evpgame::gun_pull(part, on, pulled); }
    bool Fingers(int side, double out[45]) override { return evpgame::fingers_read(side, out); }
    void SetFingers(int side, const double* a45, const bool* has15) override { evpgame::fingers_set(side, a45, has15); }
    std::string MoreState() override {
        char s[200];
        std::snprintf(s, sizeof s, "\"play\":%s,\"held_off_cm\":[%.2f,%.2f],\"held_reach\":[%.3f,%.3f],\"right_not_placed\":%s,", gun::pawn() != nullptr ? "true" : "false", g_off[0], g_off[1],
                      evpgame::held_reach(evph::Left), evpgame::held_reach(evph::Right), evpgame::right_hold_refused() ? "true" : "false");
        std::string out = s;
        // b262: the drawn left hand in the gun's axes, from its bones: where the fingers point, where the palm faces (the
        // proof of a row's hand turn, by numbers: tools/live_test.py)
        double a[6];
        if (evpgame::hand_axes(evph::Left, a)) {
            char t[140];
            std::snprintf(t, sizeof t, "\"lhand_fingers\":[%.3f,%.3f,%.3f],\"lhand_palm\":[%.3f,%.3f,%.3f],", a[0], a[1], a[2], a[3], a[4], a[5]);
            out += t;
        }
        if (evpgame::hand_off_cm(evph::Right, a)) {   // b263: the gun hand from where its controller has it (a shot's kick, by numbers)
            char t[100];
            std::snprintf(t, sizeof t, "\"rhand_off_cm\":[%.2f,%.2f,%.2f],", a[0], a[1], a[2]);
            out += t;
        }
        return out;
    }
    void Log(const std::string& line) override { LOGI("%s evp: %s", TAG, line.c_str()); }
};

Sh2Game g_game;
evph::Half g_half(g_game);

double seconds_now() {
    using clock = std::chrono::steady_clock;
    static const clock::time_point first = clock::now();
    return std::chrono::duration<double>(clock::now() - first).count();
}

} // namespace

bool on() { return g_on; }
bool app_there() { return g_on && g_half.AppHere(); }
bool fly() { return g_on && g_half.Fly(); }
void add_tab(const char* key) {
    const std::string k = key;
    g_caps |= k == "game" ? evph::CapGame : k == "holsters" ? evph::CapHolsters : k == "timings" ? evph::CapTimings : k == "weapon" ? evph::CapWeapon : 0u;
}

void start() {
    static bool done = false;
    if (done) return;
    done = true;
    if (keyfile::exists(settings::EVP_OFF_FILE)) { LOGI("%s evp: switched off by sh2vr_noevp.txt in the profile: no link, no bridge", TAG); return; }
    g_on = true; g_var_on = 1;
    bridge_var("evp.on", BRIDGE_I32, &g_var_on, 0, "1 = the link to Enhanced VR Presence runs (evp\\evp.json in, evp_state.json out)");
    bridge_var("evp.app", BRIDGE_I32, &g_var_app, 0, "1 = the app is there (its evp.json is fresh)");
    bridge_var("evp.fly", BRIDGE_I32, &g_var_fly, 0, "1 = the app says the camera flies");
    bridge_var("evp.gun", BRIDGE_I32, &g_var_gun, 0, "the gun in hand as the app is told: 0 none, 1 handgun, 2 shotgun, 3 rifle, 4 revolver, 5 sawn-off, 6 tommy gun");
    bridge_var("evp.states", BRIDGE_I32, &g_var_states, 0, "state files written since the game started (none while the app is closed)");
    bridge_var("evp.rows", BRIDGE_I32, &g_var_rows, 0, "the grip zone rows of the gun in hand");
    bridge_var("evp.fingers", BRIDGE_I32, &g_var_fingers, 0, "finger joints written from a pose file in the last tick (0 = the game's own fingers)");
    bridge_var("evp.depth", BRIDGE_F32, &g_var_depth, 0, "the left hand coming onto a row: 0 at the zone's edge .. 1 at its middle");
    bridge_var("evp.test_owe_bolt", BRIDGE_I32, &g_var_owe_bolt, 1, "a testing aid: write 1 and the tommy gun in hand owes its bolt, as after a dry magazine (so a test can take the knob); it reads 0 again once taken");
    bridge_var_str("evp.text", g_text, sizeof g_text, 0, "the link as last seen");
    bridge_var_str("evp.hands", g_hands, sizeof g_hands, 0, "each hand's spot on the gun and the pose file it took");
    g_half.SetFolder(folder_utf8());
    const bool told = g_half.Announce(settings::EVP_GAME_NAME, settings::EVP_GAME_PROGRAM, (long)GetCurrentProcessId());
    g_half.UseFileThread(true);   // every file of the link is read and written off the game's thread (b257 to b259, measured: up to 2.5 ms at once inside the frame)
    g_half.UseShotClock(true);   // b263: no firing clip of the game's is drawn (the gun hangs on our arm): the half's clock and kick.json's keys
    g_half.UseDock(true);   // a hand inside a row with its grip held is ON the row, where the game's own hand code has no say
    LOGI("%s evp: the link is started on the SHARED half: the folder `evp` beside the game's program; the app %s told this game runs; its own dock is on (LG in a row holds the hand there)",
         TAG, told ? "is" : "could NOT be");
}

void tick(float delta) {
    if (!g_on) return;
    const GunNow& g = evpgame::gun_tick(delta);
    map_tick(g.cm);
    if (g_var_owe_bolt != 0) { g_var_owe_bolt = 0; tommy::owe_bolt(); }
    if (const int shots = fire::shots_performed(); shots != g_shots_seen) { g_shots_seen = shots; g_half.Shot(seconds_now()); }   // fire.cpp's "a shot was performed"
    g_half.Tick(seconds_now());

    const bool app = g_half.AppHere();
    g_cost_in -= delta;
    if (g_cost_in <= 0.0f) {   // the half's own cost meter, one line every ten seconds while the app is there
        g_cost_in = 10.0f;
        double c[6];
        g_half.CostMax(c);
        if (app) LOGI("%s evp: the longest each part of the link took in the last ten seconds, ms: %s %.2f, %s %.2f, %s %.2f, %s %.2f, %s %.2f, %s %.2f", TAG, evph::Half::CostName(0), c[0],
                      evph::Half::CostName(1), c[1], evph::Half::CostName(2), c[2], evph::Half::CostName(3), c[3], evph::Half::CostName(4), c[4], evph::Half::CostName(5), c[5]);
    }
    g_var_app = app ? 1 : 0; g_var_fly = g_half.Fly() ? 1 : 0; g_var_states = g_half.StateWrites();
    g_var_gun = (int32_t)g.number; g_var_rows = (int32_t)g_half.Zones().size();
    g_var_depth = (float)g_half.Hand(evph::Left).depth;
    if (app != g_app_was) { g_app_was = app; LOGI("%s evp: Enhanced VR Presence %s", TAG, app ? "is THERE (its evp.json is fresh): the state file is written" : "is gone: nothing is written"); }
    if (g.number != g_gun_logged) { g_gun_logged = g.number; LOGI("%s evp: the gun in hand: %u (%s), %d rows", TAG, g.number, g.number == 0 ? "none" : g.name, (int)g_half.Zones().size()); }
    for (int side = 0; side < 2; ++side) {
        const std::string now = g_half.Spot(side) + " / " + g_half.PoseTaken(side);
        if (now == g_spot_logged[side]) continue;
        g_spot_logged[side] = now;
        LOGI("%s evp: the %s hand's spot: %s; pose file: %s", TAG, side == evph::Left ? "left" : "right", g_half.Spot(side).c_str(), g_half.PoseTaken(side).empty() ? "none (the game's own fingers)" : g_half.PoseTaken(side).c_str());
    }
    std::snprintf(g_text, sizeof g_text, "the app is %s, fly %s, gun %u, %d rows, %d state files written", app ? "there" : "not there", g_half.Fly() ? "on" : "off", g.number, (int)g_half.Zones().size(), g_half.StateWrites());
    std::snprintf(g_hands, sizeof g_hands, "left: %s / %s; right: %s / %s", g_half.Spot(evph::Left).c_str(), g_half.PoseTaken(evph::Left).c_str(), g_half.Spot(evph::Right).c_str(), g_half.PoseTaken(evph::Right).c_str());
}

void late() {
    if (!g_on) return;
    evpgame::hands_late();
    for (int side = 0; side < 2; ++side) g_off[side] = evpgame::held_off_cm(side);
    g_var_fingers = evpgame::fingers_written();
}

} // namespace sh2vr::evplink

namespace sh2vr::evpgame {
evph::Pose to_room(const ue::Vec3& pos_ws, const ue::Quat& rot_ws) {
    evph::Pose out;
    out.p = evplink::point_room(pos_ws);
    // the turn's own three axes carried over: the engine's X forward / Y right / Z up are the room's -z / x / y
    evplink::quat_of_axes(evplink::dir_room(qrot(rot_ws, ue::Vec3{0, 1, 0})), evplink::dir_room(qrot(rot_ws, ue::Vec3{0, 0, 1})), evplink::dir_room(qrot(rot_ws, ue::Vec3{-1, 0, 0})), out.q);
    out.ok = true;
    return out;
}
} // namespace sh2vr::evpgame
