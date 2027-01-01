// doorpush.cpp -- see doorpush.h
#include "doorpush.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "common.h"
#include "controllers.h"
#include "gun.h"
#include "settings.h"
#include "ue.h"
#include "weaponline.h"

namespace sh2vr::doorpush {

namespace {
struct Leaf {
    API::UObject* move = nullptr;   // the door's movement part (AddPhysicForce)
    API::UObject* mesh = nullptr;   // the leaf it drives
    ue::Vec3 lo, hi;                // the leaf's box in its own space
};
struct Contact { bool in = false; int ticks = 0; float angle_in = 0; double force_sum = 0; };

std::vector<Leaf> g_near;
std::map<API::UObject*, std::pair<ue::Vec3, ue::Vec3>> g_bounds;   // per mesh, read once
std::set<API::UObject*> g_no_bounds;                               // meshes without GetLocalBounds (said once each)
std::map<std::pair<API::UObject*, int>, Contact> g_contact;        // (movement, hand) -> the touch in progress
// 2027-01-01 (SH2-233): the pushing points: the two hands, then the held weapon's middle, tip and butt (weaponline.h)
constexpr int HANDS = 2, POINTS = HANDS + weaponline::MOST;
const char* const POINT_NAME[POINTS] = {"left hand", "right hand", "the weapon's middle", "the weapon's tip", "the weapon's butt"};
ue::Vec3 g_last[POINTS];
bool g_have_last[POINTS] = {};
ue::Kept g_weapon;            // the weapon whose reach was last said
int g_weapon_pushes = 0, g_swings_left = 0;
float g_since_list = settings::DOORPUSH_LIST_S, g_since_file = settings::DOORPUSH_FILE_S;
bool g_off = false;
double g_min = settings::DOORPUSH_FORCE_MIN, g_per = settings::DOORPUSH_FORCE_PER_CM_S, g_max = settings::DOORPUSH_FORCE_MAX;
std::string g_tune_said;
int g_off_said = -1, g_lines = 0, g_leaves_said = -1;

bool say() { return g_lines++ < settings::DOORPUSH_LOG_MAX; }

bool off_wanted() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::DOORPUSH_OFF_FILE;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return false;
    std::fclose(f);
    return true;
}

// sh2vr_doorpush.txt: "min per_cm_s max"; missing or unreadable = the built-in numbers
void read_tune() {
    double mn = settings::DOORPUSH_FORCE_MIN, pr = settings::DOORPUSH_FORCE_PER_CM_S, mx = settings::DOORPUSH_FORCE_MAX;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::DOORPUSH_TUNE_FILE;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        double a = 0, b = 0, c = 0;
        if (fscanf_s(f, "%lf %lf %lf", &a, &b, &c) == 3 && a >= 0 && b >= 0 && c >= a) { mn = a; pr = b; mx = c; }
        std::fclose(f);
    }
    g_min = mn; g_per = pr; g_max = mx;
    char line[96];
    std::snprintf(line, sizeof line, "%.2f + %.3f per cm/s, at most %.2f", mn, pr, mx);
    if (g_tune_said != line) { g_tune_said = line; LOGI("%s doorpush: the push is %s", TAG, line); }
}

ue::Vec3 sub(const ue::Vec3& a, const ue::Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
double dot(const ue::Vec3& a, const ue::Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
ue::Vec3 cross(const ue::Vec3& a, const ue::Vec3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double len(const ue::Vec3& a) { return std::sqrt(dot(a, a)); }

// v turned by q (or by its inverse)
ue::Vec3 turn(const ue::Quat& q, const ue::Vec3& v, bool inverse) {
    const double s = inverse ? -1.0 : 1.0;
    const ue::Vec3 u{q.x * s, q.y * s, q.z * s};
    const ue::Vec3 c1 = cross(u, v);
    const ue::Vec3 c2 = cross(u, c1);
    return {v.x + 2.0 * (q.w * c1.x + c2.x), v.y + 2.0 * (q.w * c1.y + c2.y), v.z + 2.0 * (q.w * c1.z + c2.z)};
}

bool bounds_of(API::UObject* mesh, ue::Vec3& lo, ue::Vec3& hi) {
    auto it = g_bounds.find(mesh);
    if (it != g_bounds.end()) { lo = it->second.first; hi = it->second.second; return true; }
    if (g_no_bounds.count(mesh)) return false;
    ue::Vec3 a, b;
    if (!ue::call(mesh, L"GetLocalBounds", {&a, &b}) || (b.x - a.x) < 1.0 || (b.y - a.y) < 0.1 || (b.z - a.z) < 1.0) {
        g_no_bounds.insert(mesh);
        if (ue::name_of(mesh).find("Default__") == std::string::npos && say()) LOGW("%s doorpush: no usable box for %s (%.0f x %.0f x %.0f cm): that leaf is skipped", TAG, ue::name_of(mesh).c_str(), b.x - a.x, b.y - a.y, b.z - a.z);
        return false;
    }
    g_bounds[mesh] = {a, b};
    lo = a; hi = b;
    return true;
}

API::UObject* leaf_mesh(API::UObject* move) {
    if (auto** m = ue::prop<API::UObject*>(move, L"ManagedDoorMesh"); m != nullptr && *m != nullptr && ue::alive(*m)) return *m;
    API::UObject* owner = nullptr;
    if (!ue::call_ret(move, L"GetOwner", {}, owner) || owner == nullptr) return nullptr;
    static const wchar_t* pairs[3][2] = {{L"DoorMovement", L"DoorMesh"}, {L"LeftDoorMovement", L"LeftDoorMesh"}, {L"RightDoorMovement", L"RightDoorMesh"}};
    for (auto& p : pairs) {
        auto** mv = ue::prop<API::UObject*>(owner, p[0]);
        auto** ms = ue::prop<API::UObject*>(owner, p[1]);
        if (mv != nullptr && *mv == move && ms != nullptr && *ms != nullptr && ue::alive(*ms)) return *ms;
    }
    return nullptr;
}

void list_near(API::UObject* pawn) {
    g_near.clear();
    ue::Vec3 me;
    if (!ue::call_ret(pawn, L"K2_GetActorLocation", {}, me)) return;
    auto* cls = ue::find_class(settings::DOORPUSH_MOVE_CLASS);
    if (cls == nullptr) return;
    int all = 0, no_mesh = 0;
    for (auto* mv : cls->get_objects_matching(false)) {
        if (!ue::alive(mv)) continue;
        ++all;
        API::UObject* mesh = leaf_mesh(mv);
        if (mesh == nullptr) { ++no_mesh; continue; }
        ue::Vec3 at;
        if (!ue::call_ret(mesh, L"K2_GetComponentLocation", {}, at) || len(sub(at, me)) > settings::DOORPUSH_NEAR_CM) continue;
        Leaf l; l.move = mv; l.mesh = mesh;
        if (!bounds_of(mesh, l.lo, l.hi)) continue;
        g_near.push_back(l);
    }
    if ((int)g_near.size() != g_leaves_said && say()) {
        g_leaves_said = (int)g_near.size();
        LOGI("%s doorpush: leaves: %d near James (of %d door movement parts; %d without a leaf found)", TAG, (int)g_near.size(), all, no_mesh);
    }
}

float angle_of(API::UObject* move) { float a = 0; ue::call_ret(move, L"GetCurrentDoorAngle", {}, a); return a; }

void touch(const Leaf& l, int hand, const ue::Vec3& p, const ue::Vec3& vel) {
    ue::Transform t;
    if (!ue::call_ret(l.mesh, L"K2_GetComponentToWorld", {}, t)) return;
    const ue::Vec3 rel = turn(t.rot, sub(p, t.pos), true);
    const ue::Vec3 loc{rel.x / (t.scale.x != 0 ? t.scale.x : 1), rel.y / (t.scale.y != 0 ? t.scale.y : 1), rel.z / (t.scale.z != 0 ? t.scale.z : 1)};
    const double m = settings::DOORPUSH_MARGIN_CM;
    const bool inside = loc.x >= l.lo.x - m && loc.x <= l.hi.x + m && loc.y >= l.lo.y - m && loc.y <= l.hi.y + m && loc.z >= l.lo.z - m && loc.z <= l.hi.z + m;
    Contact& c = g_contact[{l.move, hand}];
    if (!inside) {
        if (c.in && say())
            LOGI("%s doorpush: %s left %s after %d tick(s): door angle %.1f -> %.1f, force sum %.1f", TAG, POINT_NAME[hand],
                 ue::name_of(l.mesh).c_str(), c.ticks, c.angle_in, angle_of(l.move), c.force_sum);
        c = Contact{};
        return;
    }
    if (!c.in) {
        c.in = true; c.angle_in = angle_of(l.move);
        bool frozen = false;
        ue::call_ret(l.move, L"IsDoorFrozen", {}, frozen);
        if (say()) LOGI("%s doorpush: %s on %s (moved by %s), door angle %.1f%s", TAG, POINT_NAME[hand], ue::name_of(l.mesh).c_str(),
                        ue::name_of(l.move).c_str(), c.angle_in, frozen ? ", FROZEN by the game (locked?): no push" : "");
    }
    bool frozen = false;
    if (ue::call_ret(l.move, L"IsDoorFrozen", {}, frozen) && frozen) return;
    const ue::Vec3 up = turn(t.rot, ue::Vec3{0, 0, 1}, false);
    ue::Vec3 tan = cross(up, sub(p, t.pos));   // the swing direction around the hinge (the pack's maths)
    const double tl = len(tan);
    if (tl < 1.0) return;                      // on the hinge itself
    tan = {tan.x / tl, tan.y / tl, tan.z / tl};
    const double along = dot(vel, tan);        // the hand's speed along the swing, cm/s
    if (std::fabs(along) < settings::DOORPUSH_MIN_CM_S) return;
    const double mag = std::min(g_max, g_min + std::fabs(along) * g_per);
    const float force = (float)(along > 0 ? mag : -mag);
    if (ue::call(l.move, L"AddPhysicForce", {force})) { ++c.ticks; c.force_sum += force; if (hand >= HANDS) ++g_weapon_pushes; }
}

// One pushing point of this frame: its speed from the frame before, then every near leaf asked.
void point(int i, const ue::Vec3& p, float delta, bool weapon) {
    const bool had = g_have_last[i];
    const ue::Vec3 vel = had ? ue::Vec3{(p.x - g_last[i].x) / delta, (p.y - g_last[i].y) / delta, (p.z - g_last[i].z) / delta} : ue::Vec3{};
    g_last[i] = p; g_have_last[i] = true;
    if (!had || g_near.empty()) return;
    const double speed = len(vel);
    if (speed > settings::DOORPUSH_JUMP_CM_S) return;   // a jump (teleport, recentre), not a push
    // a swung weapon is the melee's business (it breaks and hits through the game's own attack), never a door push
    if (weapon && weaponline::swing(speed)) { ++g_swings_left; return; }
    const ue::Vec3 v = speed < settings::DOORPUSH_MIN_CM_S ? ue::Vec3{} : vel;   // a resting point still marks the contact, pushes nothing
    for (const Leaf& l : g_near)
        if (ue::alive(l.move) && ue::alive(l.mesh)) touch(l, i, p, v);
}

// The held weapon (a gun or a melee weapon) as up to three more points, from the right hand through its middle.
void weapon_points(const ue::Vec3& right_hand, bool have_hand, float delta) {
    bool has[weaponline::MOST] = {};
    weaponline::P out[weaponline::MOST];
    API::UObject* w = have_hand ? gun::held() : nullptr;
    API::UObject* mesh = w != nullptr ? gun::mesh(w) : nullptr;
    API::UObject* lib = mesh != nullptr ? ue::cdo(L"Class /Script/Engine.KismetSystemLibrary") : nullptr;
    ue::Vec3 mid, box;
    float radius = 0.0f;
    if (lib != nullptr && ue::call(lib, L"GetComponentBounds", {mesh, &mid, &box, &radius})) {
        weaponline::points({right_hand.x, right_hand.y, right_hand.z}, {mid.x, mid.y, mid.z}, radius, out, has);
        if (g_weapon.get() != w) {
            g_weapon = w;
            if (say()) LOGI("%s doorpush: the held %s pushes doors too: its middle %.0f cm from the right hand, the ball around it %.0f cm: %s", TAG, ue::name_of(w).c_str(), len(sub(mid, right_hand)), (double)radius,
                            has[weaponline::BUTT] ? "middle, tip and butt" : has[weaponline::TIP] ? "middle and tip" : "the middle only");
        }
    } else if (w == nullptr && g_weapon.was_set()) {
        if (say()) LOGI("%s doorpush: the weapon is put away: it made %d push(es); %d frame(s) of a swing were left to the melee", TAG, g_weapon_pushes, g_swings_left);
        g_weapon = nullptr; g_weapon_pushes = g_swings_left = 0;
    }
    for (int k = 0; k < weaponline::MOST; ++k) {
        if (!has[k]) { g_have_last[HANDS + k] = false; continue; }
        point(HANDS + k, ue::Vec3{out[k].x, out[k].y, out[k].z}, delta, true);
    }
}
} // namespace

void tick(float delta) {
    g_since_file += delta;
    if (g_since_file >= settings::DOORPUSH_FILE_S) {
        g_since_file = 0.0f;
        g_off = off_wanted();
        read_tune();
        if ((int)g_off != g_off_said) { g_off_said = (int)g_off; LOGI("%s doorpush: pushing doors by hand is %s", TAG, g_off ? "OFF (sh2vr_doorpush_off.txt)" : "on in VR"); }
    }
    const auto* vr = API::get()->param()->vr;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (g_off || vr == nullptr || !vr->is_hmd_active() || pawn == nullptr || delta <= 0.0f) { for (bool& b : g_have_last) b = false; g_near.clear(); return; }

    g_since_list += delta;
    if (g_since_list >= settings::DOORPUSH_LIST_S) { g_since_list = 0.0f; list_near(pawn); }

    ue::Vec3 right;
    bool have_right = false;
    for (int hand = 0; hand < HANDS; ++hand) {
        API::UObject* ctrl = controllers::find(hand == 0 ? controllers::LEFT : controllers::RIGHT);
        ue::Vec3 p;
        if (ctrl == nullptr || !ue::call_ret(ctrl, L"K2_GetComponentLocation", {}, p)) { g_have_last[hand] = false; continue; }
        if (hand == 1) { right = p; have_right = true; }
        point(hand, p, delta, false);
    }
    // only with a door near (the list is made twice a second): the weapon's ball is not asked for on the open street
    if (settings::DOORPUSH_WEAPON && !g_near.empty()) weapon_points(right, have_right, delta);
    else for (int k = HANDS; k < POINTS; ++k) g_have_last[k] = false;
}

} // namespace sh2vr::doorpush
