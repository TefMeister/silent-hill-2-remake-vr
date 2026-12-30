// devturn.cpp -- see devturn.h.
#include "devturn.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "common.h"
#include "settings.h"
#include "swaypath.h"

namespace sh2vr::devturn {

namespace {
float g_yaw = 0.0f;        // degrees, + = right; 0 = off
int g_mode = 0;
float g_middle = 0.0f, g_sway = 0.0f, g_speed = 0.0f; double g_t = 0.0;   // the steady turn: about where, how far, how fast, since when
int g_log_left = 0;        // view calls still to be logged after a change
double g_origin[3]{};      // the camera's origin as the pre call saw it (mode 1 swings the eye about it)
double g_in_yaw[2]{};      // the yaw each eye came in with (the log)
bool g_wrote_any = false; double g_wrote = 0.0;     // what mode 0 last wrote, so a rotation handed on from eye to eye is not turned twice

struct V { double x, y, z; };
V get_v(const void* p, bool d) { if (d) { const double* q = (const double*)p; return {q[0], q[1], q[2]}; } const float* q = (const float*)p; return {q[0], q[1], q[2]}; }
void set_v(void* p, bool d, const V& v) { if (d) { double* q = (double*)p; q[0] = v.x; q[1] = v.y; q[2] = v.z; } else { float* q = (float*)p; q[0] = (float)v.x; q[1] = (float)v.y; q[2] = (float)v.z; } }
double norm180(double a) { a = std::fmod(a, 360.0); if (a > 180.0) a -= 360.0; if (a < -180.0) a += 360.0; return a; }   // fmod: never a loop (b151 hung the game on its 1e30 sentinel)
} // namespace

void tick(float delta) {
    static float in = 0.0f;
    in -= delta;
    if (g_sway > 0.0f) { g_t += delta; g_yaw = g_middle + (float)swaypath::at(g_t, g_sway, g_speed); }   // every frame, before the views are asked for: both eyes get the same
    if (in > 0.0f) return;
    in = settings::DEVTURN_LOOK_S;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_turn.txt";
    float yaw = 0.0f, sway = 0.0f, speed = 0.0f;
    int mode = 0;
    if (GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES) {
        FILE* f = nullptr;
        if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
            const int n = fscanf_s(f, "%f %d %f %f", &yaw, &mode, &sway, &speed);
            std::fclose(f);
            if (n < 1 || yaw < -360.0f || yaw > 360.0f) yaw = 0.0f;
            if (n < 2 || mode < 0 || mode > 1) mode = 0;
            if (n < 4 || !(sway > 0.0f && sway <= 90.0f) || !(speed > 0.0f && speed <= 720.0f)) sway = speed = 0.0f;
        }
    }
    if (yaw == g_middle && mode == g_mode && sway == g_sway && speed == g_speed) return;
    LOGI("%s devturn: the view is now held turned by %.1f degrees, mode %d, swaying %.1f to each side at %.1f a second (was %.1f, mode %d; sh2vr_turn.txt, a dev helper)", TAG, yaw, mode, sway, speed, g_middle, g_mode);
    g_yaw = g_middle = yaw; g_sway = sway; g_speed = speed; g_t = 0.0; g_mode = mode; g_log_left = 4; g_wrote_any = false;
}

void on_pre_view(int view_index, void* position, void* rotation, bool is_double) {
    if (g_yaw == 0.0f || position == nullptr || rotation == nullptr) return;
    const V o = get_v(position, is_double);
    g_origin[0] = o.x; g_origin[1] = o.y; g_origin[2] = o.z;
    V r = get_v(rotation, is_double);   // pitch, yaw, roll
    if (view_index >= 0 && view_index < 2) g_in_yaw[view_index] = r.y;
    if (g_mode != 0) return;
    if (g_wrote_any && std::fabs(norm180(r.y - g_wrote)) < 1e-4) return;   // the same rotation handed on to the second eye: already turned
    r.y = norm180(r.y + g_yaw);
    g_wrote = r.y; g_wrote_any = true;
    set_v(rotation, is_double, r);
}

void on_post_view(int view_index, void* position, void* rotation, bool is_double) {
    if (g_yaw == 0.0f || position == nullptr || rotation == nullptr) return;
    V r = get_v(rotation, is_double);
    if (g_mode == 1) {
        const double a = g_yaw * 3.14159265358979323846 / 180.0, c = std::cos(a), s = std::sin(a);
        V p = get_v(position, is_double);
        const double dx = p.x - g_origin[0], dy = p.y - g_origin[1];
        p.x = g_origin[0] + dx * c - dy * s;
        p.y = g_origin[1] + dx * s + dy * c;
        set_v(position, is_double, p);
        r.y = norm180(r.y + g_yaw);
        set_v(rotation, is_double, r);
    }
    if (g_log_left > 0) {
        --g_log_left;
        const V p = get_v(position, is_double);
        LOGI("%s devturn: eye %d: yaw in %.2f, out %.2f (pitch %.2f); the eye at %.1f %.1f %.1f, the origin %.1f %.1f %.1f", TAG, view_index, view_index >= 0 && view_index < 2 ? g_in_yaw[view_index] : 0.0, r.y, r.x, p.x, p.y, p.z, g_origin[0], g_origin[1], g_origin[2]);
    }
}

} // namespace sh2vr::devturn
