// arms.cpp -- see arms.h.
#include "arms.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "armanchor.h"
#include "ikmath.h"
#include "settings.h"

namespace sh2vr::arms {

using namespace ikmath;
using ue::Rot;
using ue::Transform;
using ue::Vec3;

namespace {
struct Keys { bool wristzero = false, anchor = false; double adown = 0, aback = 0, afollow = 0; double probe = 0, stretch = 0, elbow = -1, jbend = 0, jroll = 0, jback = 0; Vec3 shoulder; };
Keys g_k;
bool g_said = false;
float g_file_in = 0.0f, g_probe_in = 0.0f;
bool g_dump_due = false;

struct Side {
    int n = 0;
    double over_sum = 0, over_max = 0;     // how far past the arm's own length the controller asked for
    double gap_sum = 0, gap_max = 0;       // the hand bone against where it was asked to be, after the solve
    double stretch_max = 0, arm_len = 0, want_max = 0;
    Vec3 shoulder;
};
Side g_s[2];

std::wstring profile(const wchar_t* name) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name; }
bool same(const Keys& a, const Keys& b) {
    return a.anchor == b.anchor && a.adown == b.adown && a.aback == b.aback && a.afollow == b.afollow && a.wristzero == b.wristzero && a.jbend == b.jbend && a.jroll == b.jroll && a.jback == b.jback && a.probe == b.probe && a.stretch == b.stretch && a.elbow == b.elbow && a.shoulder.x == b.shoulder.x && a.shoulder.y == b.shoulder.y && a.shoulder.z == b.shoulder.z;
}

void read_file() {
    Keys k;
    std::wifstream f(profile(settings::ARMS_FILE).c_str());
    std::wstring line;
    while (f && std::getline(f, line)) {
        std::wistringstream s(line);
        std::wstring key; double v = 0;
        if (!(s >> key >> v)) continue;
        if (key == L"probe" && v >= 0 && v <= 600) k.probe = v;
        else if (key == L"stretch" && v >= 0 && v <= settings::ARMS_STRETCH_CEILING_CM) k.stretch = v;
        else if (key == L"elbow" && v >= -1 && v <= 1) k.elbow = v;
        else if (key == L"headanchor") {
            double back = 0, follow = 0;
            s >> back >> follow;
            if (v >= 0 && v <= 60 && back >= -20 && back <= 30 && follow > 0 && follow <= 1) { k.anchor = true; k.adown = v; k.aback = back; k.afollow = follow; }
        }
        else if (key == L"wristzero") k.wristzero = v == 1;
        else if (key == L"jacket") {
            double r = 0, back = 0;
            s >> r >> back;
            if (v >= 0 && v <= 1 && r >= 0 && r <= 1 && back >= 0 && back <= settings::ARMS_JACKET_BACK_MAX_CM) { k.jbend = v; k.jroll = r; k.jback = back; }
        }
        else if (key == L"shoulder") {
            double y = 0, z = 0;
            if ((s >> y >> z) && std::fabs(v) <= settings::ARMS_SHOULDER_MAX_CM && std::fabs(y) <= settings::ARMS_SHOULDER_MAX_CM && std::fabs(z) <= settings::ARMS_SHOULDER_MAX_CM) k.shoulder = Vec3{v, y, z};
        }
    }
    if (g_said && same(k, g_k)) return;
    if (k.probe > 0 && (!g_said || g_k.probe <= 0)) g_dump_due = true;
    g_said = true; g_k = k; g_probe_in = (float)k.probe;
    LOGI("%s arms: the shoulders under the headset: %s (%.0f cm below, %.0f behind, the turn followed by %.2f a tick)", TAG, k.anchor ? "ON" : "off (as before)", k.adown, k.aback, k.afollow);
    LOGI("%s arms: the wrist's bend and twist counted from the rest pose: %s", TAG, k.wristzero ? "ON" : "off (as before)");
    LOGI("%s arms: the jacket's cuff takes %.2f of the hand's bend, %.2f of its roll, and slips back up to %.1f cm (0 0 0 = as before)", TAG, k.jbend, k.jroll, k.jback);
    LOGI("%s arms: the measuring lines %s; the arm's stretch %s (up to %.0f cm); the arm copy moved by %.1f / %.1f / %.1f cm; the controller's turn steers the elbow by %s%.2f (sh2vr_arms.txt)", TAG,
         k.probe > 0 ? "ON" : "off", k.stretch > 0 ? "ON" : "off", k.stretch, k.shoulder.x, k.shoulder.y, k.shoulder.z, k.elbow < 0 ? "the profile's own number, not " : "", k.elbow);
}

void report() {
    Vec3 head; Rot head_rot;
    const bool have_head = armanchor::head_world(head, head_rot);
    if (have_head && g_s[0].n > 0 && g_s[1].n > 0) {   // the body against the head: the shoulders' middle and the way the shoulder line faces
        const Rot yaw{0.0, head_rot.yaw, 0.0};
        const Vec3 fwd = rotate(Vec3{1, 0, 0}, yaw), right = rotate(Vec3{0, 1, 0}, yaw);
        const Vec3 mid = sub(mul(add(g_s[0].shoulder, g_s[1].shoulder), 0.5), head);
        const Vec3 line = safe_normalize(sub(g_s[1].shoulder, g_s[0].shoulder));
        LOGI("%s arms: the shoulders' middle sits %.0f cm to the right of the headset, %.0f ahead, %.0f above; the shoulders are %.0f cm apart; the shoulder line is turned %.0f degrees from the headset's (+ = the right shoulder back)", TAG,
             dot(mid, right), dot(mid, fwd), mid.z, size(sub(g_s[1].shoulder, g_s[0].shoulder)), std::atan2(-dot(line, fwd), dot(line, right)) * RAD2DEG);
    }
    for (int i = 0; i < 2; ++i) {
        Side& s = g_s[i];
        if (s.n == 0) { LOGI("%s arms: %s arm: not solved in this stretch of time", TAG, i == 0 ? "left" : "right"); continue; }
        char where[160] = "the headset's place is not known";
        if (have_head) {   // the shoulder against the headset, in the headset's own level frame (its yaw only)
            const Rot yaw{0.0, head_rot.yaw, 0.0};
            const Vec3 d = sub(s.shoulder, head);
            const Vec3 fwd = rotate(Vec3{1, 0, 0}, yaw), right = rotate(Vec3{0, 1, 0}, yaw);
            std::snprintf(where, sizeof where, "the shoulder sits %.0f cm to the right, %.0f ahead, %.0f above the headset", dot(d, right), dot(d, fwd), d.z);
        }
        LOGI("%s arms: %s arm: %.1f cm long; %s; asked to reach up to %.1f cm (past its length by mean %.1f, most %.1f); the hand bone off its target by mean %.2f, most %.2f cm; stretched by up to %.1f cm; %d solves", TAG,
             i == 0 ? "left" : "right", s.arm_len, where, s.want_max, s.over_sum / s.n, s.over_max, s.gap_sum / s.n, s.gap_max, s.stretch_max, s.n);
        s = Side{};
    }
}
} // namespace

double stretch_cm() { return g_k.stretch; }
Vec3 shoulder_offset() { return g_k.shoulder; }
double elbow_influence() { return g_k.elbow; }
bool probing() { return g_k.probe > 0; }
bool wrist_zero() { return g_k.wristzero; }
bool head_anchor(double& down, double& back, double& follow) { down = g_k.adown; back = g_k.aback; follow = g_k.afollow; return g_k.anchor; }
double jacket_bend() { return g_k.jbend; }
double jacket_roll() { return g_k.jroll; }
double jacket_back_cm() { return g_k.jback; }

void note(int side, const Vec3& shoulder_ws, const Vec3& target_ws, const Vec3& hand_bone_ws, double arm_len, double stretched_cm) {
    if (side < 0 || side > 1 || g_k.probe <= 0) return;
    Side& s = g_s[side];
    const double want = size(sub(target_ws, shoulder_ws));
    const double over = want > arm_len ? want - arm_len : 0.0;
    const double gap = size(sub(hand_bone_ws, target_ws));
    ++s.n;
    s.over_sum += over; if (over > s.over_max) s.over_max = over;
    s.gap_sum += gap; if (gap > s.gap_max) s.gap_max = gap;
    if (stretched_cm > s.stretch_max) s.stretch_max = stretched_cm;
    if (want > s.want_max) s.want_max = want;
    s.arm_len = arm_len; s.shoulder = shoulder_ws;
}

void dump_bones(API::UObject* mesh) {
    if (!g_dump_due || !ue::alive(mesh)) return;
    g_dump_due = false;
    int32_t n = 0;
    ue::call_ret(mesh, L"GetNumBones", {}, n);
    FILE* f = nullptr;
    if (_wfopen_s(&f, profile(settings::ARMS_BONES_FILE).c_str(), L"w") != 0 || f == nullptr) { LOGW("%s arms: could not write the bone list", TAG); return; }
    std::fprintf(f, "# every bone of the arm copy: index, name, parent, its place in the copy's own frame (cm), as posed now\n");
    for (int32_t i = 0; i < n; ++i) {
        API::FName b{}, p{};
        if (!ue::call_ret(mesh, L"GetBoneName", {i}, b)) continue;
        ue::call_ret(mesh, L"GetParentBone", {b}, p);
        Vec3 loc;
        ue::call_ret(mesh, L"GetBoneLocationByName", {b, (int32_t)1}, loc);   // EBoneSpaces::ComponentSpace
        std::fprintf(f, "%d\t%s\t%s\t%.2f\t%.2f\t%.2f\n", i, narrow(ue::str(b)).c_str(), ue::is_none(p) ? "-" : narrow(ue::str(p)).c_str(), loc.x, loc.y, loc.z);
    }
    std::fclose(f);
    LOGI("%s arms: the bone list is written, %d bones (sh2vr_bones.txt in the profile)", TAG, n);
}

void tick(float delta) {
    g_file_in -= delta;
    if (g_file_in <= 0.0f) { g_file_in = settings::ARMS_LOOK_S; read_file(); }
    if (g_k.probe <= 0) return;
    g_probe_in -= delta;
    if (g_probe_in <= 0.0f) { g_probe_in = (float)g_k.probe; report(); }
}

} // namespace sh2vr::arms
