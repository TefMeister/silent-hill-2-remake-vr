// sleeve.cpp -- see sleeve.h.
#include "sleeve.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "common.h"
#include "settings.h"

namespace sh2vr::sleeve {

namespace {
Params g_p{settings::SLEEVE_ON, settings::SLEEVE_BEND_FROM_DEG, settings::SLEEVE_BEND_TO_DEG, settings::SLEEVE_BEND_SHARE,
           settings::SLEEVE_TWIST_FROM_DEG, settings::SLEEVE_TWIST_TO_DEG, settings::SLEEVE_TWIST_SHARE, false};
float g_file_timer = 1.0f, g_log_timer = 0.0f;
double g_max_bend[2] = {0, 0}, g_max_twist[2] = {0, 0}, g_now_bend[2] = {0, 0}, g_now_twist[2] = {0, 0};
bool g_said = false;

bool same(const Params& a, const Params& b) {
    return a.on == b.on && a.bend_from == b.bend_from && a.bend_to == b.bend_to && a.bend_share == b.bend_share &&
           a.twist_from == b.twist_from && a.twist_to == b.twist_to && a.twist_share == b.twist_share && a.log == b.log;
}

void read_file() {
    Params p{settings::SLEEVE_ON, settings::SLEEVE_BEND_FROM_DEG, settings::SLEEVE_BEND_TO_DEG, settings::SLEEVE_BEND_SHARE,
             settings::SLEEVE_TWIST_FROM_DEG, settings::SLEEVE_TWIST_TO_DEG, settings::SLEEVE_TWIST_SHARE, false};
    const std::wstring path = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_sleeve.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"r") == 0 && f != nullptr) {
        float on = -1, b0 = -1, b1 = -1, bs = -1, t0 = -1, t1 = -1, ts = -1, lg = 0;
        const int n = fscanf_s(f, "%f %f %f %f %f %f %f %f", &on, &b0, &b1, &bs, &t0, &t1, &ts, &lg);
        if (n >= 1 && (on == 0.0f || on == 1.0f)) p.on = on == 1.0f;
        if (n >= 3 && b0 >= 0.0f && b1 > b0 && b1 <= 180.0f) { p.bend_from = b0; p.bend_to = b1; }
        if (n >= 4 && bs >= 0.0f && bs <= 1.0f) p.bend_share = bs;
        if (n >= 6 && t0 >= 0.0f && t1 > t0 && t1 <= 180.0f) { p.twist_from = t0; p.twist_to = t1; }
        if (n >= 7 && ts >= 0.0f && ts <= 1.0f) p.twist_share = ts;
        if (n >= 8) p.log = lg == 1.0f;
        std::fclose(f);
    }
    if (!g_said || !same(p, g_p)) {
        g_said = true; g_p = p;
        LOGI("%s sleeve: the cuff gives way to the hand: %s; bend: its share rises from %.0f to %.0f degrees, to %.2f; twist: from %.0f to %.0f degrees, to %.2f (sh2vr_sleeve.txt)", TAG,
             p.on ? "ON" : "off", p.bend_from, p.bend_to, p.bend_share, p.twist_from, p.twist_to, p.twist_share);
    }
}
} // namespace

Params params() { return g_p; }

double grown(double own, double amount_deg, double from, double to, double share) {
    if (share <= own || to <= from) return own;
    double t = (std::fabs(amount_deg) - from) / (to - from);
    t = t < 0.0 ? 0.0 : t > 1.0 ? 1.0 : t;
    t = t * t * (3.0 - 2.0 * t);
    return own + (share - own) * t;
}

void note(int side, double bend_deg, double twist_deg) {
    if (side < 0 || side > 1) return;
    g_now_bend[side] = bend_deg; g_now_twist[side] = twist_deg;
    if (std::fabs(bend_deg) > std::fabs(g_max_bend[side])) g_max_bend[side] = bend_deg;
    if (std::fabs(twist_deg) > std::fabs(g_max_twist[side])) g_max_twist[side] = twist_deg;
}

void tick(float delta) {
    g_file_timer += delta;
    if (g_file_timer >= 1.0f) { g_file_timer = 0.0f; read_file(); }
    if (!g_p.log) return;
    g_log_timer += delta;
    if (g_log_timer >= settings::SLEEVE_LOG_S) {
        g_log_timer = 0.0f;
        LOGI("%s sleeve: the hand against the forearm now: left bend %.0f twist %.0f, right bend %.0f twist %.0f degrees; the most since the last line: left %.0f / %.0f, right %.0f / %.0f", TAG,
             g_now_bend[0], g_now_twist[0], g_now_bend[1], g_now_twist[1], g_max_bend[0], g_max_twist[0], g_max_bend[1], g_max_twist[1]);
        g_max_bend[0] = g_max_bend[1] = g_max_twist[0] = g_max_twist[1] = 0.0;
    }
}

} // namespace sh2vr::sleeve
