// decalhide.cpp -- see decalhide.h.
#include "decalhide.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#include "common.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::decalhide {

namespace {
namespace S = settings;

struct Surface {
    API::UObject* comp = nullptr;
    bool ever = false;      // seen drawn at least once by us
    bool drawable = false;  // a visible mesh of the world (a blocking volume or a hidden helper is never drawn: it proves nothing)
    bool recent = false;    // drawn within the quiet time, as of `stamp`
    bool dead = false;
    unsigned stamp = 0;
};

struct Decal {
    API::UObject* comp = nullptr;
    int32_t name_ci = 0, name_num = 0;   // the object's name: the same address with another name is another decal
    bool resolved = false;    // place and surfaces looked up
    bool usable = false;      // resolved, a middle surface found, not seen moving
    bool moved = false;
    bool ours_out = false;    // we faded it out
    float in_view_s = 0.0f;   // how long its whole box has been in the middle of the view without a break
    float game_fade = 0.0f;   // FadeScreenSize as the game had it
    double c[3] = {0, 0, 0};  // the middle, world, cm
    double radius = 0.0;      // the box's half diagonal, cm
    int surf[S::DECALHIDE_MAX_SURFACES] = {};   // [0] = the middle surface (by lines) or the first mesh touched (by boxes)
    int n_surf = 0;
    bool by_box = false;      // no line found a surface: every shown mesh whose box touches the decal's box is one
    bool wants_box = false;   // waiting for the mesh list
    double half[3] = {0, 0, 0};   // the decal's own box around its middle, world axes, cm
    double ax[3][3] = {};         // the box's own three directions, each already as long as that half side, cm
};

std::vector<Decal> g_decals;
// every shown mesh of the world with its box, for the decals no line finds a surface for (levels far from James have
// no collision loaded: 532 of the 947 decals ahead of the eye at the armory, 2026-12-10)
struct MeshBox { API::UObject* comp = nullptr; float lo[3] = {0, 0, 0}, hi[3] = {0, 0, 0}; bool have = false; };
std::vector<MeshBox> g_meshes;
size_t g_mesh_at = 0;          // boxes still to read from here on
bool g_meshes_ready = false;
float g_mesh_scan_in = 0.0f;
size_t g_box_at = 0;
std::vector<Surface> g_surfaces;
std::unordered_map<API::UObject*, int> g_surface_of;

// the switch file
int g_mode = -1;                    // -1 asleep, 0 count only, 1 take out
double g_edge_cm = S::DECALHIDE_EDGE_CM, g_near_cm = S::DECALHIDE_NEAR_M * 100.0, g_view_h_deg = S::DECALHIDE_VIEW_H_DEG, g_view_v_deg = S::DECALHIDE_VIEW_V_DEG;
float g_quiet_s = S::DECALHIDE_QUIET_S;
float g_file_in = 0.0f, g_scan_in = 0.0f, g_report_in = 0.0f;

// the view of this frame
double g_eye[3] = {0, 0, 0}, g_fwd[3] = {1, 0, 0}, g_right[3] = {0, 1, 0}, g_up[3] = {0, 0, 1};
unsigned g_frame = 0, g_view_frame = 0;
bool g_view_said = false;

// counters since the last report
int g_n_out_now = 0, g_hid = 0, g_back_view = 0, g_back_early = 0, g_back_late = 0, g_back_other = 0;
size_t g_resolve_at = 0, g_verify_at = 0, g_learn_at = 0;
std::string g_last_report;
int g_templates = 0;   // decal objects skipped because they stand in no level (counted again at every scan)
double g_now = 0.0;                 // the world's clock this frame, the one the stamps are written in
int g_c_ahead = 0, g_c_ahead_unusable = 0, g_c_near = 0, g_c_edge = 0, g_c_mid = 0, g_c_own = 0, g_c_neigh = 0, g_c_unknown = 0;   // last frame's breakdown
int g_checks = 0, g_check_bad = 0; bool g_stamps_ok = false;
std::unordered_map<std::string, int> g_class_count;   // what the first few hundred surfaces are, for the log
int g_class_said = 0; bool g_class_logged = false;

// ---- the three game functions, called raw (every frame: no lookup by name, no vector) ----
struct Fns {
    bool tried = false, ok = false;
    API::UObject* kismet = nullptr;
    API::UFunction* trace = nullptr; int trace_size = 0;
    int o_ctx = 0, o_start = 0, o_end = 0, o_complex = 0, o_ignore_self = 0, o_ret = 0, o_hit_comp = 0;
    uint8_t m_complex = 1, m_ignore_self = 1, m_ret = 1;
    API::UFunction* wrr = nullptr; int wrr_size = 0, o_tol = 0, o_wrr_ret = 0; uint8_t m_wrr_ret = 1;
    API::UFunction* fade = nullptr; int fade_size = 0, o_fade = 0;
    API::UClass* decal_cls = nullptr; API::UClass* prim_cls = nullptr;
} g_fn;

uint8_t mask_of(API::FProperty* p) { const uint32_t m = ((API::FBoolProperty*)p)->get_byte_mask(); return (uint8_t)(m != 0 ? m : 1); }

bool find_fns() {
    if (g_fn.tried) return g_fn.ok;
    g_fn.tried = true;
    Fns& f = g_fn;
    f.decal_cls = ue::find_class(L"Class /Script/Engine.DecalComponent");
    f.prim_cls = ue::find_class(L"Class /Script/Engine.PrimitiveComponent");
    f.kismet = ue::cdo(L"Class /Script/Engine.KismetSystemLibrary");
    if (f.decal_cls == nullptr || f.prim_cls == nullptr || f.kismet == nullptr) { LOGW("%s decalhide: a class is missing, module off", TAG); return false; }
    f.trace = f.kismet->get_class()->find_function(L"LineTraceSingle");
    f.wrr = f.prim_cls->find_function(L"WasRecentlyRendered");
    f.fade = f.decal_cls->find_function(L"SetFadeScreenSize");
    if (f.trace == nullptr || f.wrr == nullptr || f.fade == nullptr) { LOGW("%s decalhide: a function is missing (trace %p, recently rendered %p, fade %p), module off", TAG, (void*)f.trace, (void*)f.wrr, (void*)f.fade); return false; }
    auto* p_ctx = f.trace->find_property(L"WorldContextObject"); auto* p_start = f.trace->find_property(L"Start"); auto* p_end = f.trace->find_property(L"End");
    auto* p_cx = f.trace->find_property(L"bTraceComplex"); auto* p_is = f.trace->find_property(L"bIgnoreSelf"); auto* p_ret = f.trace->find_property(L"ReturnValue");
    auto* p_hit = f.trace->find_property(L"OutHit");
    auto* p_tol = f.wrr->find_property(L"Tolerance"); auto* p_wret = f.wrr->find_property(L"ReturnValue");
    auto* p_fade = f.fade->find_property(L"NewFadeScreenSize");
    if (!p_ctx || !p_start || !p_end || !p_cx || !p_is || !p_ret || !p_hit || !p_tol || !p_wret || !p_fade) { LOGW("%s decalhide: a parameter is missing, module off", TAG); return false; }
    auto* hit_struct = ((API::FStructProperty*)p_hit)->get_struct();
    auto* p_comp = hit_struct != nullptr ? hit_struct->find_property(L"Component") : nullptr;
    if (p_comp == nullptr) { LOGW("%s decalhide: the hit result has no Component, module off", TAG); return false; }
    f.trace_size = f.trace->get_properties_size(); f.wrr_size = f.wrr->get_properties_size(); f.fade_size = f.fade->get_properties_size();
    f.o_ctx = p_ctx->get_offset(); f.o_start = p_start->get_offset(); f.o_end = p_end->get_offset();
    f.o_complex = p_cx->get_offset(); f.m_complex = mask_of(p_cx);
    f.o_ignore_self = p_is->get_offset(); f.m_ignore_self = mask_of(p_is);
    f.o_ret = p_ret->get_offset(); f.m_ret = mask_of(p_ret);
    f.o_hit_comp = p_hit->get_offset() + p_comp->get_offset();
    f.o_tol = p_tol->get_offset(); f.o_wrr_ret = p_wret->get_offset(); f.m_wrr_ret = mask_of(p_wret);
    f.o_fade = p_fade->get_offset();
    if (f.trace_size <= 0 || f.trace_size > 1024 || f.wrr_size <= 0 || f.wrr_size > 32 || f.fade_size <= 0 || f.fade_size > 32 || f.o_hit_comp + 8 > f.trace_size) {
        LOGW("%s decalhide: unexpected parameter sizes (%d, %d, %d), module off", TAG, f.trace_size, f.wrr_size, f.fade_size); return false;
    }
    LOGI("%s decalhide: functions found (trace block %d bytes, the hit's component at %d)", TAG, f.trace_size, f.o_hit_comp);
    f.ok = true;
    return true;
}

// a line through the world; the component hit (nullptr: nothing, or its object is gone)
API::UObject* trace(API::UObject* pawn, const double a[3], const double b[3], bool complex = true, bool* any = nullptr) {
    alignas(16) uint8_t buf[1024];
    std::memset(buf, 0, (size_t)g_fn.trace_size);
    std::memcpy(buf + g_fn.o_ctx, &pawn, sizeof pawn);
    std::memcpy(buf + g_fn.o_start, a, 24);
    std::memcpy(buf + g_fn.o_end, b, 24);
    if (complex) buf[g_fn.o_complex] |= g_fn.m_complex;   // the drawn shape's own triangles, where the mesh has them
    buf[g_fn.o_ignore_self] |= g_fn.m_ignore_self;   // James himself is never a surface
    g_fn.kismet->process_event(g_fn.trace, buf);     // channel 0 = visibility, no debug drawing, nothing ignored
    if ((buf[g_fn.o_ret] & g_fn.m_ret) == 0) return nullptr;
    if (any != nullptr) *any = true;
    int32_t weak[2];                                 // a weak pointer: the object's index and its serial number
    std::memcpy(weak, buf + g_fn.o_hit_comp, sizeof weak);
    auto* arr = API::FUObjectArray::get();
    if (arr == nullptr || weak[0] <= 0 || weak[0] >= arr->get_object_count()) return nullptr;
    auto* item = arr->get_item(weak[0]);
    if (item == nullptr || item->object == nullptr || item->serial_number != weak[1]) return nullptr;
    return item->object;
}

bool recently_rendered(API::UObject* comp, float tolerance_s) {
    alignas(8) uint8_t buf[32] = {};
    std::memcpy(buf + g_fn.o_tol, &tolerance_s, sizeof tolerance_s);
    comp->process_event(g_fn.wrr, buf);
    return (buf[g_fn.o_wrr_ret] & g_fn.m_wrr_ret) != 0;
}

// false when the decal's object is gone
bool set_fade(Decal& d, float v) {
    if (!ue::alive(d.comp)) return false;
    alignas(8) uint8_t buf[32] = {};
    std::memcpy(buf + g_fn.o_fade, &v, sizeof v);
    d.comp->process_event(g_fn.fade, buf);
    return true;
}

void put_back(Decal& d) {
    if (!d.ours_out) return;
    set_fade(d, d.game_fade);
    d.ours_out = false;
}

void put_all_back(const char* why) {
    int n = 0;
    for (Decal& d : g_decals) if (d.ours_out) { put_back(d); ++n; }
    if (n > 0) LOGI("%s decalhide: %d decal(s) put back (%s)", TAG, n, why);
}

// ---- finding a decal's place and surfaces ----
void rotate(const ue::Quat& q, const double v[3], double out[3]) {
    const double u[3] = {q.x, q.y, q.z};
    const double c1[3] = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    const double c2[3] = {u[1] * c1[2] - u[2] * c1[1], u[2] * c1[0] - u[0] * c1[2], u[0] * c1[1] - u[1] * c1[0]};
    for (int k = 0; k < 3; ++k) out[k] = v[k] + 2.0 * (q.w * c1[k] + c2[k]);
}

int surface_index(API::UObject* comp) {
    auto it = g_surface_of.find(comp);
    if (it != g_surface_of.end()) return it->second;
    Surface s; s.comp = comp;
    // a surface counts from the start when it is a mesh the game shows; anything else only once we saw it drawn
    static API::UClass* mesh_cls = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    API::UObject* owner = nullptr;
    ue::call_ret(comp, L"GetOwner", {}, owner);
    s.drawable = mesh_cls != nullptr && comp->is_a(mesh_cls) && comp->get_bool_property(L"bVisible") && !comp->get_bool_property(L"bHiddenInGame")
                 && owner != nullptr && !owner->get_bool_property(L"bHidden");
    if (g_class_said < 400) { ++g_class_said; ++g_class_count[narrow(comp->get_class()->get_fname()->to_string()) + (s.drawable ? "" : " (not shown)")]; }
    g_surfaces.push_back(s);
    const int i = (int)g_surfaces.size() - 1;
    g_surface_of[comp] = i;
    return i;
}

bool read_place(Decal& d, ue::Transform& t, ue::Vec3& size) {
    if (!ue::alive(d.comp)) return false;
    if (!ue::call_ret(d.comp, L"K2_GetComponentToWorld", {}, t)) return false;
    auto* sz = ue::prop<ue::Vec3>(d.comp, L"DecalSize");
    if (sz == nullptr) return false;
    size = *sz;
    return true;
}

void resolve(Decal& d, API::UObject* pawn) {
    d.resolved = true; d.usable = false; d.n_surf = 0;
    ue::Transform t; ue::Vec3 size;
    if (!read_place(d, t, size)) return;
    auto* fade = ue::prop<float>(d.comp, L"FadeScreenSize");
    if (fade == nullptr) return;
    if (!d.ours_out) d.game_fade = *fade;
    const double ex = std::fabs(size.x * t.scale.x), ey = std::fabs(size.y * t.scale.y), ez = std::fabs(size.z * t.scale.z);
    if (!(ex > 0.01 && ey > 0.01 && ez > 0.01) || ex > 1.0e5 || ey > 1.0e5 || ez > 1.0e5) return;
    d.c[0] = t.pos.x; d.c[1] = t.pos.y; d.c[2] = t.pos.z;
    d.radius = std::sqrt(ex * ex + ey * ey + ez * ez);
    d.by_box = false; d.wants_box = false;
    const double ux[3] = {1, 0, 0}, uy[3] = {0, 1, 0}, uz[3] = {0, 0, 1};
    double X[3], Y[3], Z[3];
    rotate(t.rot, ux, X); rotate(t.rot, uy, Y); rotate(t.rot, uz, Z);
    for (int k = 0; k < 3; ++k) d.half[k] = std::fabs(X[k]) * ex + std::fabs(Y[k]) * ey + std::fabs(Z[k]) * ez;
    for (int k = 0; k < 3; ++k) { d.ax[0][k] = X[k] * ex; d.ax[1][k] = Y[k] * ey; d.ax[2][k] = Z[k] * ez; }
    const double reach = ex + S::DECALHIDE_PAD_CM;
    // the middle line first, along the decal's direction; the other way when that finds nothing
    double dir = 1.0;
    API::UObject* mid = nullptr;
    for (int tryi = 0; tryi < 2 && mid == nullptr; ++tryi) {
        dir = tryi == 0 ? 1.0 : -1.0;
        const double a[3] = {d.c[0] - X[0] * reach * dir, d.c[1] - X[1] * reach * dir, d.c[2] - X[2] * reach * dir};
        const double b[3] = {d.c[0] + X[0] * reach * dir, d.c[1] + X[1] * reach * dir, d.c[2] + X[2] * reach * dir};
        mid = trace(pawn, a, b);
        if (mid == nullptr) mid = trace(pawn, a, b, false);   // a mesh with only a simple collision shape
    }
    if (mid == nullptr || !mid->is_a(g_fn.prim_cls)) { d.wants_box = !d.moved; return; }   // no line finds a surface: the boxes are asked (always drawn until then)
    d.surf[d.n_surf++] = surface_index(mid);
    // four lines past the decal's edges: the neighbours
    const double offs[4][2] = {{ey + g_edge_cm, 0}, {-(ey + g_edge_cm), 0}, {0, ez + g_edge_cm}, {0, -(ez + g_edge_cm)}};
    for (const auto& o : offs) {
        const double p[3] = {d.c[0] + Y[0] * o[0] + Z[0] * o[1], d.c[1] + Y[1] * o[0] + Z[1] * o[1], d.c[2] + Y[2] * o[0] + Z[2] * o[1]};
        const double a[3] = {p[0] - X[0] * reach * dir, p[1] - X[1] * reach * dir, p[2] - X[2] * reach * dir};
        const double b[3] = {p[0] + X[0] * reach * dir, p[1] + X[1] * reach * dir, p[2] + X[2] * reach * dir};
        API::UObject* n = trace(pawn, a, b);
        if (n == nullptr || !n->is_a(g_fn.prim_cls)) continue;
        const int si = surface_index(n);
        bool have = false;
        for (int k = 0; k < d.n_surf; ++k) have = have || d.surf[k] == si;
        if (!have) d.surf[d.n_surf++] = si;
    }
    d.usable = !d.moved;
}

bool shown(API::UObject* comp) {
    API::UObject* owner = nullptr;
    ue::call_ret(comp, L"GetOwner", {}, owner);
    return comp->get_bool_property(L"bVisible") && !comp->get_bool_property(L"bHiddenInGame") && owner != nullptr && !owner->get_bool_property(L"bHidden");
}

// the list of meshes: slow (walks every object), every DECALHIDE_MESH_SCAN_S; the boxes are read a few a frame
void scan_meshes() {
    static API::UClass* mesh_cls = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    if (mesh_cls == nullptr) return;
    std::unordered_map<API::UObject*, size_t> old;
    old.reserve(g_meshes.size() * 2);
    for (size_t i = 0; i < g_meshes.size(); ++i) old[g_meshes[i].comp] = i;
    std::vector<MeshBox> next, added;
    size_t fresh = 0, kept = 0;
    for (API::UObject* c : mesh_cls->get_objects_matching(false)) {
        if (c == nullptr) continue;
        auto it = old.find(c);
        if (it != old.end() && it->second < g_mesh_at) { next.push_back(g_meshes[it->second]); ++kept; }   // looked at before (box read, or skipped for good)
        else { MeshBox m; m.comp = c; added.push_back(m); ++fresh; }
    }
    const size_t n_kept = next.size();
    const bool lost = kept != std::min(g_mesh_at, g_meshes.size());
    next.insert(next.end(), added.begin(), added.end());
    const bool changed = fresh > 0 || lost;
    g_meshes.swap(next);
    g_mesh_at = n_kept;   // the kept ones come first and have their boxes
    if (changed) {
        g_meshes_ready = false;
        static int said = 0;
        if (said < 40) { ++said; LOGI("%s decalhide: %zu meshes in memory (%zu new)", TAG, g_meshes.size(), fresh); }
    }
}

void read_mesh_boxes() {
    static API::UObject* kismet = ue::cdo(L"Class /Script/Engine.KismetSystemLibrary");
    int budget = S::DECALHIDE_BOXES_PER_FRAME;
    while (budget-- > 0 && g_mesh_at < g_meshes.size()) {
        MeshBox& m = g_meshes[g_mesh_at++];
        if (!ue::alive(m.comp) || !shown(m.comp)) continue;   // gone, or a hidden helper: never a surface
        ue::Vec3 o{}, e{}; float r = 0.0f;
        if (!ue::call(kismet, L"GetComponentBounds", {m.comp, &o, &e, &r})) continue;
        if (!(e.x > 0.0 || e.y > 0.0 || e.z > 0.0)) continue;
        m.lo[0] = (float)(o.x - e.x); m.lo[1] = (float)(o.y - e.y); m.lo[2] = (float)(o.z - e.z);
        m.hi[0] = (float)(o.x + e.x); m.hi[1] = (float)(o.y + e.y); m.hi[2] = (float)(o.z + e.z);
        m.have = true;
    }
    if (g_mesh_at >= g_meshes.size() && !g_meshes_ready && !g_meshes.empty()) {
        g_meshes_ready = true;
        g_box_at = 0;
        for (Decal& d : g_decals) if (d.by_box) { d.wants_box = true; }   // the list changed: the box decals are matched again
    }
}

// every shown mesh whose box touches the decal's box (a little wider) is its surface; too many = too vague: always drawn
void resolve_by_box(Decal& d) {
    d.wants_box = false;
    const bool was = d.by_box;
    int found[S::DECALHIDE_MAX_SURFACES]; int n = 0; bool too_many = false;
    float lo[3], hi[3];
    for (int k = 0; k < 3; ++k) { lo[k] = (float)(d.c[k] - d.half[k] - S::DECALHIDE_BOX_EDGE_CM); hi[k] = (float)(d.c[k] + d.half[k] + S::DECALHIDE_BOX_EDGE_CM); }
    for (const MeshBox& m : g_meshes) {
        if (!m.have || m.lo[0] > hi[0] || m.hi[0] < lo[0] || m.lo[1] > hi[1] || m.hi[1] < lo[1] || m.lo[2] > hi[2] || m.hi[2] < lo[2]) continue;
        if (n >= S::DECALHIDE_MAX_SURFACES) { too_many = true; break; }
        if (!ue::alive(m.comp)) continue;
        found[n++] = surface_index(m.comp);
    }
    if (n == 0 || too_many) { if (was) { d.usable = false; d.by_box = false; d.n_surf = 0; } return; }
    for (int k = 0; k < n; ++k) d.surf[k] = found[k];
    d.n_surf = n; d.by_box = true; d.usable = !d.moved;
}

// a decal the game moves is never ours: a few are looked at again each frame
void verify(Decal& d) {
    ue::Transform t; ue::Vec3 size;
    if (!read_place(d, t, size)) return;
    const double dx = t.pos.x - d.c[0], dy = t.pos.y - d.c[1], dz = t.pos.z - d.c[2];
    if (dx * dx + dy * dy + dz * dz > S::DECALHIDE_MOVED_CM * S::DECALHIDE_MOVED_CM) { d.moved = true; d.usable = false; put_back(d); }
}

void eval(Surface& s) {
    if (s.stamp == g_frame) return;
    s.stamp = g_frame;
    if (s.dead) return;
    if (!ue::alive(s.comp)) { s.dead = true; s.recent = false; g_surface_of.erase(s.comp); return; }
    // the engine's own stamps inside the component: when it was last drawn at all (shadow passes count) and when it was
    // last drawn ON SCREEN (-1000 = never). WasRecentlyRendered reads the first; only the second says "hidden behind
    // things", so it is read directly. Checked against the engine's function below, every run.
    float drawn = 0.0f, on_screen = 0.0f;
    std::memcpy(&drawn, (const uint8_t*)s.comp + S::DECALHIDE_DRAWN_OFFSET, 4);
    std::memcpy(&on_screen, (const uint8_t*)s.comp + S::DECALHIDE_ON_SCREEN_OFFSET, 4);
    if (g_checks < S::DECALHIDE_SELF_CHECKS) {
        ++g_checks;
        const double age = g_now - (double)drawn;
        const bool sane = (drawn == -1000.0f || (drawn >= 0.0f && age > -1.0)) && (on_screen == -1000.0f || (on_screen >= 0.0f && on_screen <= drawn + 0.001f));
        // away from the edge of the tolerance the engine's function and the stamp must agree
        const bool edge = std::fabs(age - (double)g_quiet_s) < 0.25;
        if (!sane || (!edge && recently_rendered(s.comp, g_quiet_s) != (age <= (double)g_quiet_s))) ++g_check_bad;
        if (g_checks == S::DECALHIDE_SELF_CHECKS) {
            g_stamps_ok = g_check_bad <= S::DECALHIDE_SELF_CHECKS / 50;
            LOGI("%s decalhide: the drawn-on-screen stamp checked against the engine's own function on %d surfaces: %d disagree: %s", TAG, g_checks, g_check_bad, g_stamps_ok ? "trusted" : "NOT trusted, nothing is taken out");
        }
    }
    s.recent = g_now - (double)on_screen <= (double)g_quiet_s;
    if (on_screen > -999.0f) s.ever = true;
}

// the full list of decals: slow (walks every object), so only every DECALHIDE_SCAN_S
void scan() {
    LARGE_INTEGER t0, t1, fq; QueryPerformanceCounter(&t0); QueryPerformanceFrequency(&fq);
    std::unordered_map<API::UObject*, size_t> old;
    old.reserve(g_decals.size() * 2);
    for (size_t i = 0; i < g_decals.size(); ++i) old[g_decals[i].comp] = i;
    std::vector<Decal> next;
    int fresh = 0;
    g_templates = 0;
    for (API::UObject* c : g_fn.decal_cls->get_objects_matching(false)) {
        if (c == nullptr) continue;
        auto* fn = c->get_fname();
        const int32_t ci = fn != nullptr ? fn->comparison_index : 0, num = fn != nullptr ? fn->number : 0;
        auto it = old.find(c);
        if (it != old.end() && g_decals[it->second].name_ci == ci && g_decals[it->second].name_num == num) { next.push_back(g_decals[it->second]); continue; }
        // only decals that stand in a level: the game's templates (class defaults, effect assets) are never touched,
        // a new decal would inherit whatever we set on them
        const std::wstring full = c->get_full_name();
        if (full.find(L"PersistentLevel") == std::wstring::npos || full.find(L"Default__") != std::wstring::npos) { ++g_templates; continue; }
        Decal d; d.comp = c; d.name_ci = ci; d.name_num = num;
        next.push_back(d); ++fresh;
    }
    const size_t before = g_decals.size();
    g_decals.swap(next);   // decals that are gone (a level unloaded) are dropped: their objects are gone with them
    g_resolve_at = 0;
    QueryPerformanceCounter(&t1);
    static int said = 0;
    if ((fresh > 0 || before != g_decals.size()) && said < 60) {
        ++said;
        LOGI("%s decalhide: scan: %zu decals in the levels (%d new; %d templates left alone), %zu surfaces known, %.1f ms", TAG, g_decals.size(), fresh, g_templates, g_surfaces.size(), 1000.0 * double(t1.QuadPart - t0.QuadPart) / double(fq.QuadPart));
    }
}

void read_file() {
    const std::wstring p = appdata_dir() + L"\\" + S::PROFILE_DIR + L"\\sh2vr_decalhide.txt";
    FILE* f = nullptr;
    int mode = -1; double edge = S::DECALHIDE_EDGE_CM, nearm = S::DECALHIDE_NEAR_M, vh = S::DECALHIDE_VIEW_H_DEG, vv = S::DECALHIDE_VIEW_V_DEG, quiet = S::DECALHIDE_QUIET_S;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        const int got = fscanf_s(f, "%d %lf %lf %lf %lf %lf", &mode, &edge, &nearm, &vh, &vv, &quiet);
        fclose(f);
        if (got < 1 || mode < 0) mode = 0;
        if (mode > 1) mode = 1;
    }
    edge = std::clamp(edge, 0.0, 2000.0); nearm = std::clamp(nearm, 1.0, 200.0); vh = std::clamp(vh, 5.0, 60.0); vv = std::clamp(vv, 5.0, 60.0); quiet = std::clamp(quiet, 0.2, 30.0);
    const bool changed = mode != g_mode || edge != g_edge_cm || nearm * 100.0 != g_near_cm || vh != g_view_h_deg || vv != g_view_v_deg || (float)quiet != g_quiet_s;
    if (!changed) return;
    const bool re_trace = edge != g_edge_cm;
    if (mode < 0) { put_all_back("the switch file is gone"); g_decals.clear(); g_surfaces.clear(); g_surface_of.clear(); g_meshes.clear(); g_mesh_at = 0; g_meshes_ready = false; g_last_report.clear(); LOGI("%s decalhide: switch file gone, module asleep", TAG); }
    else LOGI("%s decalhide: mode %d (%s), neighbour lines %.0f cm past the edges, always drawn within %.1f m, the middle of the view = %.0f degrees to each side and %.0f up and down, quiet time %.1f s", TAG, mode, mode == 0 ? "count only" : "decals nobody can see are taken out", edge, nearm, vh, vv, quiet);
    if (mode == 0) put_all_back("count only");
    g_mode = mode; g_edge_cm = edge; g_near_cm = nearm * 100.0; g_view_h_deg = vh; g_view_v_deg = vv; g_quiet_s = (float)quiet;
    if (re_trace) { for (Decal& d : g_decals) { d.resolved = false; d.usable = false; } g_resolve_at = 0; }
    g_scan_in = 0.0f;
}

void report() {
    int by_box = 0, usable = 0, unresolved = 0, no_surface = 0, moved = 0, ever = 0, live = 0, drawable = 0;
    for (const Decal& d : g_decals) {
        if (!d.resolved) ++unresolved; else if (d.moved) ++moved; else if (!d.usable) ++no_surface; else { ++usable; if (d.by_box) ++by_box; }
    }
    for (const Surface& s : g_surfaces) if (!s.dead) { ++live; if (s.ever) ++ever; if (s.drawable) ++drawable; }
    char line[512];
    std::snprintf(line, sizeof line,
        "%zu decals: %d usable (%d of them by mesh boxes), %d with no surface found, %d moving, %d not looked up yet; %d surfaces (%d seen drawn, %d shown meshes); %s %d",
        g_decals.size(), usable, by_box, no_surface, moved, unresolved, live, ever, drawable, g_mode == 1 ? "OUT now" : "would be out", g_n_out_now);
    const int back = g_back_view + g_back_early + g_back_late + g_back_other;
    if (line != g_last_report || g_hid + back > 0) {
        LOGI("%s decalhide: %s | since the last line: taken out %d, put back %d (left the middle of the view or came near %d, a neighbour was drawn first %d, LATE its own surface was already drawn %d, other %d)",
             TAG, line, g_hid, back, g_back_view, g_back_early, g_back_late, g_back_other);
        g_last_report = line;
    }
    g_hid = g_back_view = g_back_early = g_back_late = g_back_other = 0;
    static std::string last_why;
    char why[400];
    std::snprintf(why, sizeof why, "ahead of the eye (within 50 degrees): %d decals; %d of them have no surface found, %d are near, %d at the edge of the view; in the middle and far: %d, of those %d have their own surface on screen, %d only a neighbour on screen, %d a surface that is no shown mesh, %d %s",
                  g_c_ahead, g_c_ahead_unusable, g_c_near, g_c_edge, g_c_mid, g_c_own, g_c_neigh, g_c_unknown, g_n_out_now, g_mode == 1 ? "OUT" : "would be out");
    if (last_why != why) { last_why = why; LOGI("%s decalhide: %s", TAG, why); }
    if (!g_class_logged && unresolved == 0 && g_decals.size() > 200 && g_meshes_ready && g_box_at >= g_decals.size()) {
        g_class_logged = true;
        // sizes, once: how big the decals are (the half diagonal of each one's box), lines against boxes
        const double edges[6] = {25, 50, 100, 200, 400, 1.0e12};
        int by_line[6] = {}, by_boxes[6] = {}, none[6] = {};
        for (const Decal& d : g_decals) {
            int k = 0; while (k < 5 && d.radius >= edges[k]) ++k;
            if (!d.usable) ++none[k]; else if (d.by_box) ++by_boxes[k]; else ++by_line[k];
        }
        LOGI("%s decalhide: sizes (half diagonal under 25 / 50 / 100 / 200 / 400 cm / more): surface by lines %d %d %d %d %d %d; by mesh boxes %d %d %d %d %d %d; none %d %d %d %d %d %d", TAG,
             by_line[0], by_line[1], by_line[2], by_line[3], by_line[4], by_line[5], by_boxes[0], by_boxes[1], by_boxes[2], by_boxes[3], by_boxes[4], by_boxes[5], none[0], none[1], none[2], none[3], none[4], none[5]);
        int shown_n = 0;
        for (const Decal& d : g_decals) if (d.by_box && shown_n < 6) { ++shown_n; LOGI("%s decalhide: a box decal: %s, half box (%.0f, %.0f, %.0f) cm, %d meshes", TAG, ue::name_of(d.comp).c_str(), d.half[0], d.half[1], d.half[2], d.n_surf); }
        std::vector<std::pair<int, std::string>> v;
        for (const auto& kv : g_class_count) v.push_back({kv.second, kv.first});
        std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        std::string out;
        for (size_t k = 0; k < v.size() && k < 8; ++k) out += " " + std::to_string(v[k].first) + " " + v[k].second + ";";
        LOGI("%s decalhide: the first %d surfaces are:%s", TAG, g_class_said, out.c_str());
    }
}

void frame(API::UObject* pawn, float delta) {
    // new decals: a few looked up each frame (five lines each)
    int budget = S::DECALHIDE_RESOLVE_PER_FRAME;
    while (budget > 0 && g_resolve_at < g_decals.size()) {
        Decal& d = g_decals[g_resolve_at++];
        if (!d.resolved) { resolve(d, pawn); --budget; }
    }
    read_mesh_boxes();
    if (g_meshes_ready) {
        int box_budget = S::DECALHIDE_BOX_MATCH_PER_FRAME;
        while (box_budget > 0 && g_box_at < g_decals.size()) {
            Decal& d = g_decals[g_box_at++];
            if (d.resolved && d.wants_box) { resolve_by_box(d); --box_budget; }
        }
    }
    for (int k = 0; k < S::DECALHIDE_VERIFY_PER_FRAME && !g_decals.empty(); ++k) {
        Decal& d = g_decals[g_verify_at++ % g_decals.size()];
        if (d.usable) verify(d);
    }
    for (int k = 0; k < S::DECALHIDE_LEARN_PER_FRAME && !g_surfaces.empty(); ++k) eval(g_surfaces[g_learn_at++ % g_surfaces.size()]);

    if (g_frame - g_view_frame > 3) { put_all_back("no view this frame"); g_n_out_now = 0; return; }
    const double tan_h = std::tan(g_view_h_deg * 0.017453292519943295), tan_v = std::tan(g_view_v_deg * 0.017453292519943295);
    int out_now = 0, hides = 0;
    const bool count = g_report_in <= 0.034f;   // the breakdown is counted on the frame before a report only
    if (count) g_c_ahead = g_c_ahead_unusable = g_c_near = g_c_edge = g_c_mid = g_c_own = g_c_neigh = g_c_unknown = 0;
    for (Decal& d : g_decals) {
        const double v[3] = {d.c[0] - g_eye[0], d.c[1] - g_eye[1], d.c[2] - g_eye[2]};
        const double dist = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        const double along = v[0] * g_fwd[0] + v[1] * g_fwd[1] + v[2] * g_fwd[2];
        // "ahead" = roughly inside the picture (50 degrees), for the log only; a decal not looked up has no place yet
        const bool ahead = d.resolved && d.radius > 0.0 && along > 0.0 && std::acos(std::min(1.0, along / std::max(dist, 1.0))) < 0.8727;
        if (count && ahead) { ++g_c_ahead; if (!d.usable) ++g_c_ahead_unusable; }
        if (!d.usable) { if (d.ours_out) { put_back(d); ++g_back_other; } continue; }
        // how far the eye is from the decal's box, and whether the WHOLE box lies in the middle of the view: all eight
        // corners inside a pyramid that is well inside the picture (so "not on screen" can only mean "hidden behind
        // something", never "past the picture's edge")
        double gap2 = 0.0;
        for (int a = 0; a < 3; ++a) {
            const double len2 = d.ax[a][0] * d.ax[a][0] + d.ax[a][1] * d.ax[a][1] + d.ax[a][2] * d.ax[a][2];
            const double len = std::sqrt(len2);
            const double t = std::fabs(v[0] * d.ax[a][0] + v[1] * d.ax[a][1] + v[2] * d.ax[a][2]) / std::max(len, 1.0e-6);   // the eye's distance along this side
            if (t > len) gap2 += (t - len) * (t - len);
        }
        bool in_view = false;
        if (gap2 > g_near_cm * g_near_cm) {
            in_view = along > 0.0;
            for (int c8 = 0; c8 < 8 && in_view; ++c8) {
                const double sx = (c8 & 1) ? 1.0 : -1.0, sy = (c8 & 2) ? 1.0 : -1.0, sz = (c8 & 4) ? 1.0 : -1.0;
                const double p[3] = {v[0] + sx * d.ax[0][0] + sy * d.ax[1][0] + sz * d.ax[2][0], v[1] + sx * d.ax[0][1] + sy * d.ax[1][1] + sz * d.ax[2][1], v[2] + sx * d.ax[0][2] + sy * d.ax[1][2] + sz * d.ax[2][2]};
                const double f = p[0] * g_fwd[0] + p[1] * g_fwd[1] + p[2] * g_fwd[2];
                if (f < 10.0) { in_view = false; break; }
                const double rr = p[0] * g_right[0] + p[1] * g_right[1] + p[2] * g_right[2], uu = p[0] * g_up[0] + p[1] * g_up[1] + p[2] * g_up[2];
                in_view = std::fabs(rr) <= f * tan_h && std::fabs(uu) <= f * tan_v;
            }
            if (count && ahead && !in_view) ++g_c_edge;
        } else if (count && ahead) ++g_c_near;
        if (count && in_view) ++g_c_mid;
        if (!in_view) { d.in_view_s = 0.0f; if (d.ours_out) { put_back(d); ++g_back_view; } continue; }
        d.in_view_s += delta;
        bool all_known = true, any_recent = false, lost = false;
        for (int k = 0; k < d.n_surf; ++k) {
            Surface& s = g_surfaces[d.surf[k]];
            eval(s);
            if (s.dead) { lost = true; break; }
            all_known = all_known && (s.ever || s.drawable);
            any_recent = any_recent || s.recent;
        }
        if (lost) { if (d.ours_out) { put_back(d); ++g_back_other; } d.resolved = false; d.usable = false; d.by_box = false; g_resolve_at = 0; continue; }
        // settled: a surface that only just came into the picture has a stale stamp for a frame or two (a fast head turn)
        const bool want_out = g_stamps_ok && all_known && !any_recent && d.in_view_s >= S::DECALHIDE_SETTLE_S;
        if (count && !want_out) { if (g_surfaces[d.surf[0]].recent) ++g_c_own; else if (any_recent) ++g_c_neigh; else ++g_c_unknown; }
        if (want_out) {
            if (g_mode == 1 && !d.ours_out && hides < S::DECALHIDE_HIDES_PER_FRAME) {
                if (set_fade(d, S::DECALHIDE_OUT_FADE)) { d.ours_out = true; ++hides; ++g_hid; }
            }
            if (g_mode == 0 || d.ours_out) ++out_now;
        } else if (d.ours_out) {
            put_back(d);
            if (d.by_box || g_surfaces[d.surf[0]].recent) ++g_back_late; else ++g_back_early;   // a box decal has no neighbours apart: counted as late
        }
    }
    g_n_out_now = out_now;
}
} // namespace

int first_hit(API::UObject* pawn, const double a[3], const double b[3], API::UObject*& hit) {
    hit = nullptr;
    if (pawn == nullptr || !find_fns()) return -1;
    bool any = false;
    hit = trace(pawn, a, b, true, &any);
    return any ? 1 : 0;
}

void on_view(const void* position, const void* rotation, bool is_double) {
    if (g_mode < 0 || position == nullptr || rotation == nullptr || !is_double) return;
    std::memcpy(g_eye, position, sizeof g_eye);          // FVector, three doubles, the world
    const double* r = (const double*)rotation;           // FRotator: pitch, yaw, roll in degrees
    const double pitch = r[0] * 0.017453292519943295, yaw = r[1] * 0.017453292519943295;
    const double roll = r[2] * 0.017453292519943295;
    const double cp = std::cos(pitch), sp = std::sin(pitch), cy = std::cos(yaw), sy = std::sin(yaw), cr = std::cos(roll), sr = std::sin(roll);
    g_fwd[0] = cp * cy; g_fwd[1] = cp * sy; g_fwd[2] = sp;                                   // Unreal's rotation matrix, row by row
    g_right[0] = sr * sp * cy - cr * sy; g_right[1] = sr * sp * sy + cr * cy; g_right[2] = -sr * cp;
    g_up[0] = -(cr * sp * cy + sr * sy); g_up[1] = cy * sr - cr * sp * sy; g_up[2] = cr * cp;
    g_view_frame = g_frame;
}

void tick(float delta) {
    ++g_frame;
    g_file_in -= delta;
    if (g_file_in <= 0.0f) { g_file_in = S::DECALHIDE_FILE_S; read_file(); }
    if (g_mode < 0) return;
    if (!find_fns()) return;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) { put_all_back("no player"); return; }
    g_scan_in -= delta;
    if (g_scan_in <= 0.0f) { g_scan_in = S::DECALHIDE_SCAN_S; scan(); g_box_at = 0; }
    g_mesh_scan_in -= delta;
    if (g_mesh_scan_in <= 0.0f) { g_mesh_scan_in = S::DECALHIDE_MESH_SCAN_S; scan_meshes(); }
    if (!g_view_said && g_view_frame != 0) {
        g_view_said = true;
        ue::Vec3 me{};
        if (ue::call_ret(pawn, L"K2_GetActorLocation", {}, me))
            LOGI("%s decalhide: the eye is %.0f cm from James's middle, looking (%.2f, %.2f, %.2f)", TAG, std::sqrt((me.x - g_eye[0]) * (me.x - g_eye[0]) + (me.y - g_eye[1]) * (me.y - g_eye[1]) + (me.z - g_eye[2]) * (me.z - g_eye[2])), g_fwd[0], g_fwd[1], g_fwd[2]);
    }
    double now = 0.0;
    if (!ue::call_ret(ue::cdo(L"Class /Script/Engine.GameplayStatics"), L"GetTimeSeconds", {pawn}, now)) return;
    g_now = now;
    frame(pawn, delta);
    g_report_in -= delta;
    if (g_report_in <= 0.0f) { g_report_in = S::DECALHIDE_REPORT_S; report(); }
}

} // namespace sh2vr::decalhide
