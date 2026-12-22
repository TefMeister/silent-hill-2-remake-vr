// holsterfile.cpp -- see holsterfile.h.
#include "holsterfile.h"

#include <algorithm>
#include <atomic>
#include <cmath>

#include "common.h"
#include "keyfile.h"
#include "settings_evp.h"

namespace sh2vr::holsterfile {

namespace {

constexpr int N = settings::HOLSTER_SPOT_COUNT;
static_assert(sizeof(settings::HOLSTER_KEYS) / sizeof(settings::HOLSTER_KEYS[0]) == N, "one file key per holster spot");
static_assert(sizeof(settings::HOLSTER_SPOTS) / sizeof(settings::HOLSTER_SPOTS[0]) == N, "HOLSTER_SPOT_COUNT is the table's length");

settings::HolsterSpot g_live[N] = {settings::HOLSTER_SPOTS[0], settings::HOLSTER_SPOTS[1], settings::HOLSTER_SPOTS[2], settings::HOLSTER_SPOTS[3], settings::HOLSTER_SPOTS[4]};
double g_enter = settings::HOLSTER_ENTER_CM, g_leave = settings::HOLSTER_LEAVE_CM;
std::atomic<float> g_dist[N] = {-1.0f, -1.0f, -1.0f, -1.0f, -1.0f};
float g_look_in = 0.0f;
int g_logs = 0;

void read_file() {
    static bool on_table = true;   // no file and the table already in use: nothing to read (one look a second, not six)
    const bool there = keyfile::exists(settings::HOLSTERS_FILE);
    if (!there && on_table) return;
    on_table = !there;
    for (int i = 0; i < N; ++i) {
        const settings::HolsterSpot& t = settings::HOLSTER_SPOTS[i];
        double v[3] = {t.right_cm, t.up_cm, t.forward_cm};
        keyfile::read(settings::HOLSTERS_FILE, settings::HOLSTER_KEYS[i], v, 3);
        v[0] = std::clamp(v[0], settings::HOLSTER_RIGHT_LO_CM, settings::HOLSTER_RIGHT_HI_CM);
        v[1] = std::clamp(v[1], settings::HOLSTER_UP_LO_CM, settings::HOLSTER_UP_HI_CM);
        v[2] = std::clamp(v[2], settings::HOLSTER_FWD_LO_CM, settings::HOLSTER_FWD_HI_CM);
        settings::HolsterSpot& s = g_live[i];
        if (v[0] == s.right_cm && v[1] == s.up_cm && v[2] == s.forward_cm) continue;
        s.right_cm = v[0]; s.up_cm = v[1]; s.forward_cm = v[2];
        if (g_logs < 200) { ++g_logs; LOGI("%s holsters: the %s spot is now %.1f cm right, %.1f up, %.1f forward of the headset (sh2vr_holsters.txt; the table says %.1f / %.1f / %.1f)", TAG, narrow(t.name).c_str(), v[0], v[1], v[2], t.right_cm, t.up_cm, t.forward_cm); }
    }
    double r[2] = {settings::HOLSTER_ENTER_CM, settings::HOLSTER_LEAVE_CM};
    keyfile::read(settings::HOLSTERS_FILE, settings::HOLSTER_REACH_KEY, r, 2);
    r[0] = std::clamp(r[0], settings::HOLSTER_REACH_LO_CM, settings::HOLSTER_REACH_HI_CM);
    r[1] = std::clamp(r[1], r[0] + settings::HOLSTER_LEAVE_GAP_CM, settings::HOLSTER_REACH_HI_CM + settings::HOLSTER_LEAVE_GAP_CM);
    if (r[0] != g_enter || r[1] != g_leave) {
        g_enter = r[0]; g_leave = r[1];
        if (g_logs < 200) { ++g_logs; LOGI("%s holsters: the reach is now %.1f cm in, %.1f cm out (sh2vr_holsters.txt; the table says %.1f / %.1f)", TAG, g_enter, g_leave, settings::HOLSTER_ENTER_CM, settings::HOLSTER_LEAVE_CM); }
    }
}

} // namespace

void tick(float delta) {
    g_look_in -= delta;
    if (g_look_in > 0.0f) return;
    g_look_in = settings::HOLSTERS_LOOK_S;
    read_file();
}

const settings::HolsterSpot& spot(int i) { return g_live[std::clamp(i, 0, N - 1)]; }
double enter_cm() { return g_enter; }
double leave_cm() { return g_leave; }
void note_dist(int i, double cm) { if (i >= 0 && i < N) g_dist[i].store((float)cm); }
double dist_cm(int i) { return i >= 0 && i < N ? (double)g_dist[i].load() : -1.0; }

} // namespace sh2vr::holsterfile
