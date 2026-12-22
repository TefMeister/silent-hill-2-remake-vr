// wirepaint.cpp -- see wirepaint.h. The game-thread and render-thread halves. [compile-verified 2026-12-22, NOT run]
#include "wirepaint.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "common.h"
#include "gpustate.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"
#include "wirepaint_internal.h"
#include "wirepaint_math.h"

namespace sh2vr::wirepaint {

Slot g_slots[settings::WIREPAINT_SLOTS];

namespace {
using wiremath::V3;
constexpr const wchar_t* SWITCH_FILE = L"sh2vr_wirepaint.txt";
constexpr const wchar_t* TABLE_FILE = L"sh2vr_wirespans.txt";
constexpr const wchar_t* MARK_NAME = L"sh2vr.WireMark";

// ---- what the switch file says (the game thread writes, the render thread reads) ----
std::atomic<bool> g_on{false};
std::atomic<float> g_sharp{settings::WIREPAINT_SHARP}, g_sharp_deg{settings::WIREPAINT_SHARP_WITHIN_DEG};
std::atomic<float> g_dark{settings::WIREPAINT_DARK}, g_radius{settings::WIREPAINT_RADIUS_CM}, g_fog_cm{settings::WIREPAINT_FOG_CM};
std::atomic<int> g_test{0}, g_rel{1}, g_hit_mode{0}, g_depth_mode{0};
double g_range_cm = settings::WIREPAINT_RANGE_CM;

// ---- the spans near James, published set by set ----
struct Published { std::atomic<int> set{-1}; int count[settings::WIREPAINT_SPAN_SETS] = {}; double anchor[settings::WIREPAINT_SPAN_SETS][3] = {}; };
Published g_pub;
std::atomic<double> g_pawn[3];   // where James stands (for the "is this the eye's matrix" check)
std::atomic<bool> g_pawn_known{false};   // 2026-12-22: looked for in the main menu, with James at 0 0 0, the world-to-eye matrix was taken for its inverse

std::wstring profile(const wchar_t* f) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + f; }

// =====================================================================================================================
// the game thread: the file, the table, the cables, the near spans
// =====================================================================================================================
struct Span { ue::Vec3 p0, p2, s; };                       // in the mesh's own space, or in the world
struct Cable { int mesh = -1; std::vector<Span> spans; };  // a loaded cable component's spans in the world
std::vector<std::wstring> g_mesh_names;
std::vector<std::vector<Span>> g_mesh_spans;
std::unordered_map<std::wstring, int> g_mesh_index;
std::unordered_map<API::UObject*, int> g_mesh_seen;
std::unordered_map<API::UObject*, Cable> g_cables;
int32_t g_mesh_offset = -1;
FILETIME g_table_time{};
bool g_table_ok = false;
float g_file_in = 0.0f, g_scan_in = 0.0f, g_cull_in = 0.0f, g_say_in = settings::WIREPAINT_SAY_S;
int g_next_set = 0, g_said = 0;

void read_switch() {
    const std::wstring p = profile(SWITCH_FILE);
    const bool on = GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
    float sharp = settings::WIREPAINT_SHARP, within = settings::WIREPAINT_SHARP_WITHIN_DEG;
    float dark = settings::WIREPAINT_DARK, radius = settings::WIREPAINT_RADIUS_CM, fog = settings::WIREPAINT_FOG_CM;
    double range = settings::WIREPAINT_RANGE_CM;
    int test = 0, rel = 1, hit = 0, depth = 0, probe = 0;
    if (on) {
        std::wifstream f(p.c_str());
        std::wstring line;
        while (std::getline(f, line)) {
            std::wistringstream s(line);
            std::wstring k; double v = 0;
            if (!(s >> k >> v)) continue;
            if (k == L"dark" && v >= 0 && v <= 1) dark = (float)v;
            else if (k == L"radius" && v > 0.01 && v < 100) radius = (float)v;
            else if (k == L"fog" && v > 1 && v < 10000) fog = (float)(v * 100.0);
            else if (k == L"range" && v > 1 && v < 500) range = v * 100.0;
            else if (k == L"test" && v >= 0 && v <= 9) test = (int)v;
            else if (k == L"depth") depth = v != 0 ? 1 : 0;
            else if (k == L"probe") probe = (int)v;
            else if (k == L"sharp" && v >= 0 && v <= 1) sharp = (float)v;
            else if (k == L"within" && v >= 1 && v <= 89) within = (float)v;
            else if (k == L"rel") rel = v != 0 ? 1 : 0;
            else if (k == L"hit") hit = v != 0 ? 1 : 0;
        }
    }
    const bool changed = on != g_on.load() || dark != g_dark.load() || radius != g_radius.load() || fog != g_fog_cm.load() || range != g_range_cm || test != g_test.load() || rel != g_rel.load() || hit != g_hit_mode.load() || depth != g_depth_mode.load() || sharp != g_sharp.load() || within != g_sharp_deg.load();
    g_dark.store(dark); g_radius.store(radius); g_fog_cm.store(fog); g_range_cm = range; g_test.store(test); g_rel.store(rel); g_hit_mode.store(hit); g_depth_mode.store(depth); g_sharp.store(sharp); g_sharp_deg.store(within);
    g_on.store(on);
    gpu_probe(probe);
    if (changed) {
        if (on) LOGI("%s wirepaint: ON (sh2vr_wirepaint.txt): dark %.2f, radius %.2f cm, fog %.0f m, range %.0f m, test view %d, pixels counted from %s, the ray's own hit %s, the depth picture read as %s; sharp %.2f within %.0f degrees", TAG, dark, radius, fog / 100.0f, range / 100.0, test, rel ? "the view's corner" : "the buffer's corner", hit ? "ignored" : "respected", depth ? "the device's z" : "a distance in cm", sharp, within);
        else LOGI("%s wirepaint: off (no sh2vr_wirepaint.txt in the profile): no pass is added", TAG);
    }
}

void load_table() {
    const std::wstring p = profile(TABLE_FILE);
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) { if (g_table_ok) LOGI("%s wirepaint: the spans table is gone", TAG); g_table_ok = false; return; }
    if (g_table_ok && CompareFileTime(&a.ftLastWriteTime, &g_table_time) == 0) return;
    g_table_time = a.ftLastWriteTime;
    g_mesh_names.clear(); g_mesh_spans.clear(); g_mesh_index.clear(); g_mesh_seen.clear(); g_cables.clear();
    std::wifstream f(p.c_str());
    std::wstring line;
    size_t spans = 0;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == L'#') continue;
        std::wistringstream s(line);
        std::wstring k;
        s >> k;
        if (k == L"mesh") {
            std::wstring n; s >> n;
            g_mesh_index[n] = (int)g_mesh_names.size();
            g_mesh_names.push_back(n);
            g_mesh_spans.emplace_back();
        } else if (k == L"s" && !g_mesh_spans.empty()) {
            Span sp;
            if (s >> sp.p0.x >> sp.p0.y >> sp.p0.z >> sp.p2.x >> sp.p2.y >> sp.p2.z >> sp.s.x >> sp.s.y >> sp.s.z) { g_mesh_spans.back().push_back(sp); ++spans; }
        }
    }
    g_table_ok = spans > 0;
    LOGI("%s wirepaint: the spans table read: %zu cable meshes, %zu hanging spans", TAG, g_mesh_names.size(), spans);
}

// UE's FRotator to its three axes (FRotationMatrix), as wirestandin.cpp
void axes(const ue::Rot& r, ue::Vec3& x, ue::Vec3& y, ue::Vec3& z) {
    const double d = 3.14159265358979 / 180.0;
    const double sp = std::sin(r.pitch * d), cp = std::cos(r.pitch * d);
    const double sy = std::sin(r.yaw * d), cy = std::cos(r.yaw * d);
    const double sr = std::sin(r.roll * d), cr = std::cos(r.roll * d);
    x = {cp * cy, cp * sy, sp};
    y = {sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp};
    z = {-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp};
}
// a direction (or, with `at`, a point) of the mesh's own space in the world
ue::Vec3 turned(const ue::Vec3& p, const ue::Vec3& x, const ue::Vec3& y, const ue::Vec3& z, const ue::Vec3& sc) {
    const double px = p.x * sc.x, py = p.y * sc.y, pz = p.z * sc.z;
    return {x.x * px + y.x * py + z.x * pz, x.y * px + y.y * py + z.y * pz, x.z * px + y.z * py + z.z * pz};
}

// the loaded cable components, each with its spans in the world (the same search as wirestandin.cpp's)
void scan() {
    auto* smc = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    auto* sm = ue::find_class(L"Class /Script/Engine.StaticMesh");
    if (smc == nullptr || sm == nullptr) return;
    if (g_mesh_offset < 0) {
        auto* p = smc->find_property(L"StaticMesh");
        if (p == nullptr) return;
        g_mesh_offset = p->get_offset();
    }
    for (API::UObject* m : API::UObjectHook::get_objects_by_class(sm, false)) {
        if (g_mesh_seen.count(m)) continue;
        const std::string n = ue::name_of(m);
        const size_t dot = n.rfind('.');
        int idx = -1;
        if (dot != std::string::npos && n.find("CableConnect") != std::string::npos) {
            const std::string s = n.substr(dot + 1);
            const auto it = g_mesh_index.find(std::wstring(s.begin(), s.end()));
            if (it != g_mesh_index.end()) idx = it->second;
        }
        g_mesh_seen[m] = idx;
    }
    for (auto it = g_cables.begin(); it != g_cables.end();) { if (!ue::alive(it->first)) it = g_cables.erase(it); else ++it; }
    size_t added = 0;
    for (API::UObject* c : API::UObjectHook::get_objects_by_class(smc, false)) {
        auto* m = *reinterpret_cast<API::UObject**>(reinterpret_cast<uintptr_t>(c) + g_mesh_offset);
        if (m == nullptr) continue;
        const auto it = g_mesh_seen.find(m);
        if (it == g_mesh_seen.end() || it->second < 0 || g_cables.count(c)) continue;
        ue::Vec3 at{}, sc{1, 1, 1};
        ue::Rot r{};
        if (!ue::call_ret(c, L"K2_GetComponentLocation", {}, at) || !ue::call_ret(c, L"K2_GetComponentRotation", {}, r)) continue;
        ue::call_ret(c, L"K2_GetComponentScale", {}, sc);
        ue::Vec3 x, y, z;
        axes(r, x, y, z);
        Cable& cab = g_cables[c];
        cab.mesh = it->second;
        for (const Span& s : g_mesh_spans[cab.mesh]) {
            const ue::Vec3 a = turned(s.p0, x, y, z, sc), b = turned(s.p2, x, y, z, sc);
            cab.spans.push_back({{at.x + a.x, at.y + a.y, at.z + a.z}, {at.x + b.x, at.y + b.y, at.z + b.z}, turned(s.s, x, y, z, sc)});
        }
        added += cab.spans.size();
    }
    if (added > 0 && g_said < 200) { ++g_said; LOGI("%s wirepaint: %zu spans of newly loaded cables placed in the world (%zu cables loaded)", TAG, added, g_cables.size()); }
}

GpuSpan to_gpu(const ue::Vec3& p0, const ue::Vec3& p2, const ue::Vec3& s, const ue::Vec3& anchor, float radius) {
    GpuSpan g{};
    const wiremath::Span w{{p0.x - anchor.x, p0.y - anchor.y, p0.z - anchor.z}, {p2.x - p0.x, p2.y - p0.y, p2.z - p0.z}, {s.x, s.y, s.z}};
    V3 centre; double reach = 0;
    wiremath::ball(w, centre, reach);
    g.p0[0] = (float)w.p0.x; g.p0[1] = (float)w.p0.y; g.p0[2] = (float)w.p0.z; g.radius = radius;
    g.c[0] = (float)w.c.x; g.c[1] = (float)w.c.y; g.c[2] = (float)w.c.z; g.reach = (float)reach;
    g.s[0] = (float)w.s.x; g.s[1] = (float)w.s.y; g.s[2] = (float)w.s.z;
    g.centre[0] = (float)centre.x; g.centre[1] = (float)centre.y; g.centre[2] = (float)centre.z;
    return g;
}

// the spans within range of James, nearest first, into the next buffer; then that buffer is the one new frames use
void cull() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    ue::Vec3 james{};
    if (pawn == nullptr || !ue::call_ret(pawn, L"K2_GetActorLocation", {}, james)) return;
    g_pawn[0].store(james.x); g_pawn[1].store(james.y); g_pawn[2].store(james.z);
    g_pawn_known.store(true);
    const ue::Vec3 anchor{std::round(james.x / 100.0) * 100.0, std::round(james.y / 100.0) * 100.0, std::round(james.z / 100.0) * 100.0};
    struct Near { double d; const Span* s; };
    std::vector<Near> near_;
    const float radius = g_radius.load();
    static GpuSpan out[settings::WIREPAINT_MAX_SPANS];
    int n = 0;
    if (g_test.load() == 4) {
        // two fat wires crossed over James: along the world's X and along its Y
        const double up = settings::WIREPAINT_TEST_WIRE_UP_CM, half = settings::WIREPAINT_TEST_WIRE_LEN_CM * 0.5, sag = settings::WIREPAINT_TEST_WIRE_SAG_CM;
        out[n++] = to_gpu({james.x - half, james.y, james.z + up}, {james.x + half, james.y, james.z + up}, {0, 0, -sag}, anchor, settings::WIREPAINT_TEST_WIRE_RADIUS_CM);
        out[n++] = to_gpu({james.x, james.y - half, james.z + up}, {james.x, james.y + half, james.z + up}, {0, 0, -sag}, anchor, settings::WIREPAINT_TEST_WIRE_RADIUS_CM);
    } else {
        for (const auto& [c, cab] : g_cables) {
            for (const Span& s : cab.spans) {
                // the span's middle against James, less half its length: a long span whose end is near still counts
                const double mx = (s.p0.x + s.p2.x) * 0.5 - james.x, my = (s.p0.y + s.p2.y) * 0.5 - james.y, mz = (s.p0.z + s.p2.z) * 0.5 - james.z;
                const double lx = s.p2.x - s.p0.x, ly = s.p2.y - s.p0.y, lz = s.p2.z - s.p0.z;
                const double d = std::sqrt(mx * mx + my * my + mz * mz) - 0.5 * std::sqrt(lx * lx + ly * ly + lz * lz);
                if (d < g_range_cm) near_.push_back({d, &s});
            }
        }
        std::sort(near_.begin(), near_.end(), [](const Near& a, const Near& b) { return a.d < b.d; });
        for (const Near& e : near_) {
            if (n >= settings::WIREPAINT_MAX_SPANS) break;
            out[n++] = to_gpu(e.s->p0, e.s->p2, e.s->s, anchor, radius);
        }
    }
    const int set = g_next_set;
    if (!gpu_write_spans(set, out, n)) return;
    g_pub.count[set] = n;
    g_pub.anchor[set][0] = anchor.x; g_pub.anchor[set][1] = anchor.y; g_pub.anchor[set][2] = anchor.z;
    g_pub.set.store(set, std::memory_order_release);
    g_next_set = (set + 1) % settings::WIREPAINT_SPAN_SETS;
    static int s_last = -1; static size_t s_last_near = 0;
    if ((n != s_last || near_.size() != s_last_near) && g_said < 2000) { ++g_said; s_last = n; s_last_near = near_.size(); LOGI("%s wirepaint: %d spans handed to the pass (%zu within %.0f m of James, %zu cables loaded)", TAG, n, near_.size(), g_range_cm / 100.0, g_cables.size()); }
}

// =====================================================================================================================
// the render thread: the five makings, the markers, the copy passes, the view's numbers
// =====================================================================================================================
using addr = uintptr_t;
using MakeFn = void* (*)(void* builder, const uint64_t* description, const wchar_t* name, uint32_t flags);
using CopyPassFn = void (*)(void* builder, void* from, void* to, const void* info);

uint8_t* exe() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }
const wchar_t* name_at(unsigned rva) { return reinterpret_cast<const wchar_t*>(exe() + rva); }

bool copy_guarded(void* to, const void* from, size_t n) {
    __try { std::memcpy(to, from, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// this function's pictures so far (one reflections call at a time, on the render thread)
struct Current { void* builder = nullptr; void* tex[KINDS] = {}; uint8_t desc[KINDS][settings::WIREPAINT_DESC_BYTES] = {}; };
Current g_cur;
int g_next_slot = 0;
std::atomic<unsigned> g_added{0}, g_no_view{0};

// ---- the view's matrices, found by their shape (FViewMatrices: 4 x 4 of doubles, row vectors) ----
int g_proj_at = -1, g_eye_at = -1;   // offsets in the view: the projection; the eye-to-world matrix
bool g_matrix_gave_up = false;
int g_matrix_tries = 0;

bool is_projection(const double* m) {
    return m[11] == 1.0 && m[15] == 0.0 && m[3] == 0.0 && m[7] == 0.0 && m[1] == 0.0 && m[4] == 0.0 &&
           m[0] > 0.2 && m[0] < 20.0 && m[5] > 0.2 && m[5] < 20.0 && std::fabs(m[8]) < 1.0 && std::fabs(m[9]) < 1.0;
}
bool is_rigid(const double* m) {
    if (m[3] != 0.0 || m[7] != 0.0 || m[11] != 0.0 || m[15] != 1.0) return false;
    for (int r = 0; r < 3; ++r) {
        const double l = m[r * 4] * m[r * 4] + m[r * 4 + 1] * m[r * 4 + 1] + m[r * 4 + 2] * m[r * 4 + 2];
        if (!(std::fabs(l - 1.0) < 1e-3)) return false;
    }
    const double d01 = m[0] * m[4] + m[1] * m[5] + m[2] * m[6], d02 = m[0] * m[8] + m[1] * m[9] + m[2] * m[10], d12 = m[4] * m[8] + m[5] * m[9] + m[6] * m[10];
    return std::fabs(d01) < 1e-3 && std::fabs(d02) < 1e-3 && std::fabs(d12) < 1e-3;
}
bool near_pawn(const double* m) {
    const double dx = m[12] - g_pawn[0].load(), dy = m[13] - g_pawn[1].load(), dz = m[14] - g_pawn[2].load();
    return dx * dx + dy * dy + dz * dz < settings::WIREPAINT_CAMERA_NEAR_PAWN_CM * settings::WIREPAINT_CAMERA_NEAR_PAWN_CM;
}

void find_matrices(const uint8_t* view) {
    static uint8_t bytes[settings::WIREPAINT_VIEW_SCAN_TO + 256];
    if (g_matrix_gave_up || !g_pawn_known.load()) return;
    if (!copy_guarded(bytes, view, sizeof bytes)) return;
    int proj = -1, eye = -1, rigid_seen = 0;
    for (unsigned o = settings::WIREPAINT_VIEW_SCAN_FROM; o + 128 <= settings::WIREPAINT_VIEW_SCAN_TO && (proj < 0 || eye < 0); o += 8) {
        double m[16];
        std::memcpy(m, bytes + o, sizeof m);
        if (proj < 0 && is_projection(m)) proj = (int)o;
        if (eye < 0 && is_rigid(m)) {
            ++rigid_seen;
            // the eye-to-world matrix: its last row is where the eye is, and the eye is near James. (World-to-eye's last
            // row is the same place turned into the eye's own axes: near James only by accident, at the world's origin.)
            // A neighbour must be its inverse (a turn's inverse is its transpose): the two always sit side by side.
            bool pair = false;
            for (int side = -1; side <= 1 && !pair; side += 2) {
                const int at = (int)o + side * 128;
                if (at < (int)settings::WIREPAINT_VIEW_SCAN_FROM || at + 128 > (int)sizeof bytes) continue;
                double n[16];
                std::memcpy(n, bytes + at, sizeof n);
                pair = is_rigid(n) && std::fabs(n[0] - m[0]) < 1e-3 && std::fabs(n[1] - m[4]) < 1e-3 && std::fabs(n[2] - m[8]) < 1e-3 && std::fabs(n[6] - m[9]) < 1e-3;
            }
            if (near_pawn(m) && pair) eye = (int)o;
        }
    }
    ++g_matrix_tries;
    if (proj >= 0 && eye >= 0) {
        g_proj_at = proj; g_eye_at = eye;
        double p[16], e[16];
        std::memcpy(p, bytes + proj, sizeof p); std::memcpy(e, bytes + eye, sizeof e);
        LOGI("%s wirepaint: the view's matrices found by their shape: projection at view + 0x%X (%.4f, %.4f, off-centre %.4f, %.4f), eye-to-world at view + 0x%X (the eye at %.0f, %.0f, %.0f)", TAG, proj, p[0], p[5], p[8], p[9], eye, e[12], e[13], e[14]);
    } else if (g_matrix_tries == 1 || g_matrix_tries == 200) {
        LOGW("%s wirepaint: the view's matrices NOT found yet (try %d): projection %s, eye-to-world %s (%d turn-and-move matrices seen)", TAG, g_matrix_tries, proj >= 0 ? "found" : "not found", eye >= 0 ? "found" : "not found", rigid_seen);
        if (g_matrix_tries >= 200) { g_matrix_gave_up = true; LOGW("%s wirepaint: giving up on the view's matrices: no pass is added", TAG); }
    }
}

// the view's numbers for the compute pass: false = not trustworthy this time (nothing is added)
bool fill_slot(Slot& slot, const uint8_t* view, const uint8_t* frame) {
    int32_t rect[4] = {}, factor = 0, vsize[2] = {}, bsize[2] = {};
    if (!copy_guarded(rect, view + settings::WIREPAINT_VIEW_RECT, sizeof rect) || !copy_guarded(&factor, frame + settings::WIREPAINT_FRAME_FACTOR, sizeof factor) ||
        !copy_guarded(vsize, frame + settings::WIREPAINT_FRAME_VIEW_SIZE, sizeof vsize) || !copy_guarded(bsize, frame + settings::WIREPAINT_FRAME_BUFFER_SIZE, sizeof bsize)) return false;
    const int w = rect[2] - rect[0], h = rect[3] - rect[1];
    if (factor < 1 || factor > 8 || w < 64 || h < 64 || w > 16384 || h > 16384) return false;
    if (vsize[0] != (w + factor - 1) / factor || vsize[1] != (h + factor - 1) / factor || bsize[0] < vsize[0] || bsize[1] < vsize[1] || bsize[0] > 16384 || bsize[1] > 16384) return false;   // the frame's numbers are what the code at exe + 0x35048A5 makes of the rectangle, or this is not that frame
    if (g_proj_at < 0 || g_eye_at < 0) { find_matrices(view); if (g_proj_at < 0 || g_eye_at < 0) return false; }
    double p[16], e[16];
    if (!copy_guarded(p, view + g_proj_at, sizeof p) || !copy_guarded(e, view + g_eye_at, sizeof e)) return false;
    if (!is_projection(p) || !is_rigid(e)) return false;
    if (!near_pawn(e)) { g_eye_at = -1; g_proj_at = -1; return false; }   // not the eye any more (or never was): looked for again
    const int set = g_pub.set.load(std::memory_order_acquire);
    if (set < 0) return false;
    ViewNumbers& n = slot.n;
    n.cam[0] = (float)(e[12] - g_pub.anchor[set][0]); n.cam[1] = (float)(e[13] - g_pub.anchor[set][1]); n.cam[2] = (float)(e[14] - g_pub.anchor[set][2]);
    for (int i = 0; i < 3; ++i) { n.ax[i] = (float)e[i]; n.ay[i] = (float)e[4 + i]; n.az[i] = (float)e[8 + i]; }
    n.p00 = (float)p[0]; n.p11 = (float)p[5]; n.p20 = (float)p[8]; n.p21 = (float)p[9];
    n.factor = (float)factor;
    n.view_size[0] = (float)w; n.view_size[1] = (float)h;
    n.pix = (float)factor / ((float)w * n.p00);   // half a ray pixel, as a tangent: (factor / w) of the half view, the half view's tangent being 1 / p00
    const bool rel = g_rel.load() != 0;
    n.view_min[0] = rel ? 0.0f : (float)rect[0] / (float)factor; n.view_min[1] = rel ? 0.0f : (float)rect[1] / (float)factor;
    n.count = (uint32_t)g_pub.count[set]; n.test = (uint32_t)g_test.load();
    n.dark = g_dark.load(); n.fog_cm = g_fog_cm.load(); n.znear = g_depth_mode.load() != 0 ? (float)p[14] : 0.0f; n.hit_mode = (float)g_hit_mode.load();
    n.sharp = g_sharp.load(); n.sharp_cos = (float)std::cos(g_sharp_deg.load() * 3.14159265358979 / 180.0); n.pad2 = n.pad3 = 0.0f;
    slot.span_set = set;
    slot.region_w = rel ? (uint32_t)vsize[0] : (uint32_t)bsize[0]; slot.region_h = rel ? (uint32_t)vsize[1] : (uint32_t)bsize[1];
    return true;
}

// each distinct shape of a reflections call, said once: the view's rectangle, the frame's numbers, the four pictures' sizes
void say_shape(const uint8_t* view, const uint8_t* frame, bool ok) {
    struct Shape { int32_t rect[4], factor, vsize[2], bsize[2], ext[KINDS][2], ok; };
    static Shape seen[24];
    static int n_seen = 0;
    Shape s{};
    copy_guarded(s.rect, view + settings::WIREPAINT_VIEW_RECT, sizeof s.rect);
    copy_guarded(&s.factor, frame + settings::WIREPAINT_FRAME_FACTOR, sizeof s.factor);
    copy_guarded(s.vsize, frame + settings::WIREPAINT_FRAME_VIEW_SIZE, sizeof s.vsize);
    copy_guarded(s.bsize, frame + settings::WIREPAINT_FRAME_BUFFER_SIZE, sizeof s.bsize);
    for (int k = 0; k < KINDS; ++k) std::memcpy(s.ext[k], g_cur.desc[k] + settings::WIREPAINT_DESC_EXTENT, sizeof s.ext[k]);
    s.ok = ok ? 1 : 0;
    for (int i = 0; i < n_seen; ++i) if (std::memcmp(&seen[i], &s, sizeof s) == 0) return;
    if (n_seen >= 24) return;
    seen[n_seen++] = s;
    LOGI("%s wirepaint: a reflections call of a new shape (%s): view rectangle %d,%d..%d,%d; factor %d; view/factor %d x %d; buffer/factor %d x %d; pictures: ray %d x %d, depth %d x %d, hit %d x %d, radiance %d x %d; view %p", TAG, ok ? "passes added" : "NOT trusted, nothing added",
         s.rect[0], s.rect[1], s.rect[2], s.rect[3], s.factor, s.vsize[0], s.vsize[1], s.bsize[0], s.bsize[1], s.ext[RAY][0], s.ext[RAY][1], s.ext[DEPTH][0], s.ext[DEPTH][1], s.ext[HIT][0], s.ext[HIT][1], s.ext[RADIANCE][0], s.ext[RADIANCE][1], (const void*)view);
}

// the one byte of the engine's copy step that says whether its pass may be dropped: checked and made writable once
uint8_t* g_cull_flag = nullptr;
bool g_cull_flag_bad = false;
bool cull_flag_ready() {
    if (g_cull_flag != nullptr) return true;
    if (g_cull_flag_bad) return false;
    uint8_t* at = exe() + settings::WIREPAINT_PASS_FLAG_RVA;
    uint8_t now[3] = {};
    DWORD old = 0;
    if (!copy_guarded(now, at, sizeof now) || now[0] != 0x41 || now[1] != 0xB1 || now[2] != settings::WIREPAINT_PASS_FLAG_GAME || !VirtualProtect(at + 2, 1, PAGE_EXECUTE_READWRITE, &old)) {
        g_cull_flag_bad = true;
        LOGW("%s wirepaint: the copy step's flag byte is not what this was found in (another game version): no pass is added", TAG);
        return false;
    }
    g_cull_flag = at + 2;
    return true;
}

void add_passes(void* builder, const uint8_t* view, const uint8_t* frame) {
    if (!cull_flag_ready()) return;
    const int slot_no = g_next_slot;
    Slot& slot = g_slots[slot_no];
    slot.ready.store(0, std::memory_order_release);
    const bool ok = fill_slot(slot, view, frame);
    say_shape(view, frame, ok);
    if (!ok) { g_no_view.fetch_add(1, std::memory_order_relaxed); return; }
    slot.ready.store(1, std::memory_order_release);
    g_next_slot = (slot_no + 1) % settings::WIREPAINT_SLOTS;
    const auto make = reinterpret_cast<MakeFn>(exe() + settings::RDGLIST_CREATE_RVA);
    const auto copy = reinterpret_cast<CopyPassFn>(exe() + settings::WIREPAINT_COPY_PASS_RVA);
    void* mark[KINDS] = {};
    for (int k = 0; k < KINDS; ++k) {
        alignas(8) uint8_t d[settings::WIREPAINT_DESC_BYTES];
        std::memcpy(d, g_cur.desc[k], sizeof d);
        const int32_t extent[2] = {(int32_t)settings::WIREPAINT_MARK_W, (int32_t)(settings::WIREPAINT_MARK_H0 + settings::WIREPAINT_MARK_H_STEP * k)};
        std::memcpy(d + settings::WIREPAINT_DESC_EXTENT, extent, sizeof extent);
        mark[k] = make(builder, reinterpret_cast<const uint64_t*>(d), MARK_NAME, 0);
        if (mark[k] == nullptr) return;
    }
    // One pixel of each trace picture into its marker, then one pixel of the radiance marker back (our pass runs there).
    // 2026-12-22 live: the copies were first kept alive by copying every marker back, but the full-size run of the
    // reflections function (the one the bright puddles come from) never reads its ray and depth pictures again, so the
    // frame builder dropped those copies as unused. The engine's copy step hands its pass over with the flag "copy"
    // (mov r9b, 8 at exe + 0x402ACDB); for the length of our five calls that byte reads 0x18 = "copy, never dropped".
    alignas(4) uint8_t info[settings::WIREPAINT_INFO_BYTES] = {};
    const int32_t one[3] = {1, 1, 1};
    std::memcpy(info, one, sizeof one);
    const uint32_t single = 1;
    std::memcpy(info + settings::WIREPAINT_INFO_SLICES, &single, sizeof single);
    std::memcpy(info + settings::WIREPAINT_INFO_MIPS, &single, sizeof single);
    *g_cull_flag = settings::WIREPAINT_PASS_FLAG_KEPT;
    for (int k = 0; k < KINDS; ++k) copy(builder, g_cur.tex[k], mark[k], info);
    const int32_t from_x = slot_no;
    std::memcpy(info + settings::WIREPAINT_INFO_FROM_X, &from_x, sizeof from_x);
    copy(builder, mark[RADIANCE], g_cur.tex[RADIANCE], info);
    *g_cull_flag = settings::WIREPAINT_PASS_FLAG_GAME;
    g_added.fetch_add(1, std::memory_order_relaxed);
}
} // namespace

bool wanted() { return g_on.load(std::memory_order_relaxed); }

bool keeps_as_is(const wchar_t* name) { return name == name_at(settings::WIREPAINT_NAME_RAY_RVA) || name == name_at(settings::WIREPAINT_NAME_DEPTH_RVA); }

void on_present() { if (g_on.load(std::memory_order_relaxed) && !gpustate::installed()) gpustate::install(); }

void on_make(void* builder, const uint64_t* description, const wchar_t* name, void* picture, void* view, void* frame) {
    if (!g_on.load(std::memory_order_relaxed) || picture == nullptr || description == nullptr) return;
    int kind = -1;
    if (name == name_at(settings::WIREPAINT_NAME_RAY_RVA)) { kind = RAY; g_cur = Current{}; g_cur.builder = builder; }   // the first of a reflections call: start over
    else if (name == name_at(settings::WIREPAINT_NAME_DEPTH_RVA)) kind = DEPTH;
    else if (name == name_at(settings::WIREPAINT_NAME_RADIANCE_RVA)) kind = RADIANCE;
    else if (name == name_at(settings::WIREPAINT_NAME_HIT_RVA)) kind = HIT;
    if (kind >= 0) {
        if (g_cur.builder != builder) return;
        g_cur.tex[kind] = picture;
        std::memcpy(g_cur.desc[kind], description, settings::WIREPAINT_DESC_BYTES);
        return;
    }
    if (name != name_at(settings::WIREPAINT_NAME_RESOLVED_RVA)) return;
    const Current cur = g_cur;
    const bool whole = cur.builder == builder && cur.tex[RAY] != nullptr && cur.tex[DEPTH] != nullptr && cur.tex[HIT] != nullptr && cur.tex[RADIANCE] != nullptr;
    if (whole && gpustate::installed() && !gpu_failed(nullptr) && view != nullptr && frame != nullptr) add_passes(builder, static_cast<const uint8_t*>(view), static_cast<const uint8_t*>(frame));
    g_cur = Current{};
}

void tick(float delta) {
    g_file_in -= delta;
    if (g_file_in <= 0.0f) { g_file_in = settings::WIREPAINT_FILE_S; read_switch(); }
    if (!g_on.load()) return;
    g_scan_in -= delta;
    if (g_scan_in <= 0.0f) { g_scan_in = settings::WIREPAINT_SCAN_S; load_table(); if (g_table_ok) scan(); }
    g_cull_in -= delta;
    if (g_cull_in <= 0.0f) { g_cull_in = settings::WIREPAINT_CULL_S; cull(); }
    g_say_in -= delta;
    if (g_say_in <= 0.0f) {
        g_say_in = settings::WIREPAINT_SAY_S;
        unsigned painted = 0, taken = 0, skip_list = 0, skip_other = 0;
        gpu_counts(painted, taken, skip_list, skip_other);
        const unsigned added = g_added.exchange(0), no_view = g_no_view.exchange(0);
        const char* why = nullptr;
        static bool said_fail = false;
        if (gpu_failed(&why) && !said_fail) { said_fail = true; LOGW("%s wirepaint: the pass switched itself off: %s", TAG, why != nullptr ? why : "?"); }
        if (g_said < 2000) { ++g_said; LOGI("%s wirepaint: in the last %.0f s: passes added for %u views (%u views without trustworthy numbers), %u trace pictures copied, %u views painted, %u skipped (the list's state not known), %u skipped (other); %llu list calls noted", TAG, settings::WIREPAINT_SAY_S, added, no_view, taken, painted, skip_list, skip_other, gpustate::calls_noted()); }
    }
}

} // namespace sh2vr::wirepaint
