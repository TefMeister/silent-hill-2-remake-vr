// wirepaint.cpp -- see wirepaint.h. The game-thread and render-thread halves.
#include "eyesearch.h"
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
#include "reflwipe.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"
#include "wirepaint_internal.h"
#include "wirepaint_math.h"
#include "wireplace.h"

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

// ---- b154: the second pass and the cost keys (all 0 = exactly b150's behaviour; since b208 `after 1`, `part 1`, `runs 1` is the
//      default: the version Tefa wore and kept, 2026-12-28 "these look all good!!") ----
//   after 1      = a second painting AFTER the engine's resolve, time blend and smoothing, on the picture the reflections
//                  function hands back, with the mirror direction only (a crisp line where the first pass gives a soft band)
//   after 2      = the second painting alone (the first pass still copies, paints nothing): to compare
//   after_dark N = the second pass's own darkness (0..1; default: `dark`)
//   after_test 1 = every traced pixel of the handed-back picture tinted red; 2 = only the pixels it would paint, green
//   after_rel 1  = that picture is counted from its own corner, not from the view's rectangle in the buffer
//   part 1       = our copies take only the view's part of each trace picture (the cost)
//   runs 1       = only the half-size run of the reflections function is painted, the full-size run is left alone (the cost)
std::atomic<int> g_after{0}, g_after_test{0}, g_after_rel{0}, g_part{0}, g_runs{0};
std::atomic<float> g_after_dark{-1.0f};
std::atomic<unsigned> g_after_added{0}, g_after_other{0};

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
// a loaded cable component and its spans in the world. 2026-12-28: asked where it is in EVERY scan; one the game has not put
// into the world yet has no spans, a twin (the same mesh at the same place, left over from the world before a death or a
// load) gives none to the pass (wireplace.h has the why)
struct Cable { int mesh = -1; bool placed = false, twin = false; unsigned scan = 0; wireplace::Where at; std::vector<Span> spans; };
struct MeshSeen { int index = -1; int32_t name = 0, number = 0; };   // which table entry a loaded mesh is; its name, since another mesh can move in at its address
std::vector<std::wstring> g_mesh_names;
std::vector<std::vector<Span>> g_mesh_spans;
std::unordered_map<std::wstring, int> g_mesh_index;
std::unordered_map<API::UObject*, MeshSeen> g_mesh_seen;
unsigned g_scan_no = 0;
std::unordered_map<API::UObject*, Cable> g_cables;
int32_t g_mesh_offset = -1;
FILETIME g_table_time{};
bool g_table_ok = false;
float g_levels_in = 0.0f, g_busy_left = 0.0f; int g_levels = -1;   // SH2-227: scans follow the world's loading
float g_file_in = 0.0f, g_scan_in = 0.0f, g_cull_in = 0.0f, g_say_in = settings::WIREPAINT_SAY_S;
int g_next_set = 0, g_said = 0;

void read_after_keys(const std::wstring& p, bool on) {
    int after = settings::WIREPAINT_AFTER, test = 0, rel = 0, part = settings::WIREPAINT_PART, runs = settings::WIREPAINT_RUNS; float dark = -1.0f;
    if (on) {
        std::wifstream f(p.c_str());
        std::wstring line;
        while (std::getline(f, line)) {
            std::wistringstream s(line);
            std::wstring k; double v = 0;
            if (!(s >> k >> v)) continue;
            if (k == L"after" && v >= 0 && v <= 2) after = (int)v;
            else if (k == L"after_dark" && v >= 0 && v <= 1) dark = (float)v;
            else if (k == L"after_test" && v >= 0 && v <= 2) test = (int)v;
            else if (k == L"after_rel") rel = v != 0 ? 1 : 0;
            else if (k == L"part") part = v != 0 ? 1 : 0;
            else if (k == L"runs" && v >= 0 && v <= 1) runs = (int)v;
        }
    }
    if (after != g_after.load() || test != g_after_test.load() || rel != g_after_rel.load() || part != g_part.load() || runs != g_runs.load() || dark != g_after_dark.load())
        LOGI("%s wirepaint: the second pass (after the engine's smoothing) %s, its darkness %s%.2f, its test view %d, its picture counted from %s; copies of %s; runs painted: %s", TAG,
             after == 0 ? "off" : after == 1 ? "ON beside the first" : "ON ALONE (the first pass paints nothing)", dark < 0.0f ? "as the first pass's, " : "", dark < 0.0f ? g_dark.load() : dark, test,
             rel ? "its own corner" : "the view's rectangle", part ? "the view's part only" : "the whole pictures", runs ? "the half-size run only" : "both");
    g_after.store(after); g_after_test.store(test); g_after_rel.store(rel); g_part.store(part); g_runs.store(runs); g_after_dark.store(dark);
}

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
    read_after_keys(p, on);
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
// 2027-01-01 (SH2-227, F-802): THE SCAN IS SPREAD OVER MANY FRAMES. In one go it walked every mesh and every mesh part of
// the loaded world: 5 to 6 ms at once, every 3 s [measured 2027-01-01, b246, the cost line's "longest single jobs"]. Now
// the two lists are fetched when a scan begins and a little of them is done each frame (WIREPAINT_SCAN_SLICE_MS); a
// thing that left the world in between is skipped (asked of the injector's own list before it is touched).
std::vector<API::UObject*> g_todo_m, g_todo_c;
size_t g_at_m = 0, g_at_c = 0, g_scan_added = 0, g_scan_laid = 0;
int g_scan_phase = 0;             // 0 none, 1 the meshes, 2 the parts, 3 the tidy-up
double g_scan_fetch_ms = 0.0, g_scan_slice_ms = 0.0; int g_scan_frames = 0;
double ms_since(long long t0) { LARGE_INTEGER n, f; QueryPerformanceCounter(&n); QueryPerformanceFrequency(&f); return (double)(n.QuadPart - t0) * 1000.0 / (double)f.QuadPart; }
long long clock_now() { LARGE_INTEGER n; QueryPerformanceCounter(&n); return n.QuadPart; }

void scan_begin() {
    auto* smc = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    auto* sm = ue::find_class(L"Class /Script/Engine.StaticMesh");
    if (smc == nullptr || sm == nullptr) return;
    if (g_mesh_offset < 0) {
        auto* p = smc->find_property(L"StaticMesh");
        if (p == nullptr) return;
        g_mesh_offset = p->get_offset();
    }
    const long long t0 = clock_now();
    g_todo_m = API::UObjectHook::get_objects_by_class(sm, false);
    g_todo_c = API::UObjectHook::get_objects_by_class(smc, false);
    g_scan_fetch_ms = ms_since(t0);
    g_at_m = g_at_c = 0; g_scan_added = g_scan_laid = 0; g_scan_phase = 1; g_scan_slice_ms = 0.0; g_scan_frames = 0;
}

void scan_finish();
// a slice of the scan; true when the scan is done
void scan_step() {
    const long long t0 = clock_now();
    ++g_scan_frames;
    int n = 0;
    auto over = [&] { return (++n & 63) == 0 && ms_since(t0) >= settings::WIREPAINT_SCAN_SLICE_MS; };
    if (g_scan_phase == 1) {
        while (g_at_m < g_todo_m.size()) {
            if (over()) break;
            API::UObject* m = g_todo_m[g_at_m++];
            if (!API::UObjectHook::exists(m)) continue;
        const API::FName* fname = m->get_fname();
        const auto known = g_mesh_seen.find(m);
        if (known != g_mesh_seen.end() && known->second.name == fname->comparison_index && known->second.number == fname->number) continue;
        const std::string n = ue::name_of(m);
        const size_t dot = n.rfind('.');
        int idx = -1;
        if (dot != std::string::npos) {   // any mesh the table names: the merged bundles and, since 2026-12-28, the loose single wires (CableX..)
            const std::string s = n.substr(dot + 1);
            const auto it = g_mesh_index.find(std::wstring(s.begin(), s.end()));
            if (it != g_mesh_index.end()) idx = it->second;
        }
        g_mesh_seen[m] = {idx, fname->comparison_index, fname->number};
        }
        if (g_at_m >= g_todo_m.size()) { ++g_scan_no; g_scan_phase = 2; }
    }
    if (g_scan_phase == 2) {
        size_t& added = g_scan_added; size_t& laid = g_scan_laid;
        while (g_at_c < g_todo_c.size()) {
            if (over()) break;
            API::UObject* c = g_todo_c[g_at_c++];
            if (!API::UObjectHook::exists(c)) continue;
        auto* m = *reinterpret_cast<API::UObject**>(reinterpret_cast<uintptr_t>(c) + g_mesh_offset);
        if (m == nullptr) continue;
        const auto it = g_mesh_seen.find(m);
        if (it == g_mesh_seen.end() || it->second.index < 0) continue;
        ue::Vec3 at{}, sc{1, 1, 1};
        ue::Rot r{};
        if (!ue::call_ret(c, L"K2_GetComponentLocation", {}, at) || !ue::call_ret(c, L"K2_GetComponentRotation", {}, r)) continue;
        ue::call_ret(c, L"K2_GetComponentScale", {}, sc);
        const wireplace::Where now{{at.x, at.y, at.z}, {r.pitch, r.yaw, r.roll}, {sc.x, sc.y, sc.z}};
        Cable& cab = g_cables[c];
        cab.scan = g_scan_no;
        const wireplace::Do what = wireplace::step(cab.placed, cab.mesh, cab.at, it->second.index, now);
        if (what == wireplace::Do::KEEP) continue;
        cab.spans.clear();
        cab.placed = what == wireplace::Do::PLACE;
        if (!cab.placed) continue;
        ue::Vec3 x, y, z;
        axes(r, x, y, z);
        cab.mesh = it->second.index;
        cab.at = now;
        ++laid;
        for (const Span& s : g_mesh_spans[cab.mesh]) {
            const ue::Vec3 a = turned(s.p0, x, y, z, sc), b = turned(s.p2, x, y, z, sc);
            cab.spans.push_back({{at.x + a.x, at.y + a.y, at.z + a.z}, {at.x + b.x, at.y + b.y, at.z + b.z}, turned(s.s, x, y, z, sc)});
        }
        added += cab.spans.size();
        }
        if (g_at_c >= g_todo_c.size()) g_scan_phase = 3;
    }
    const double took = ms_since(t0);
    if (took > g_scan_slice_ms) g_scan_slice_ms = took;
    if (g_scan_phase == 3) { scan_finish(); g_scan_phase = 0; g_todo_m.clear(); g_todo_c.clear(); }
}

void scan_finish() {
    size_t added = g_scan_added, laid = g_scan_laid, waiting = 0, twins = 0;
    // gone since the last scan (unloaded, or it shows another mesh now); then the twins among what is left
    std::vector<const Cable*> firsts;
    for (auto it = g_cables.begin(); it != g_cables.end();) {
        Cable& cab = it->second;
        if (cab.scan != g_scan_no) { it = g_cables.erase(it); continue; }
        cab.twin = cab.placed && std::any_of(firsts.begin(), firsts.end(), [&](const Cable* f) { return f->mesh == cab.mesh && wireplace::twins(f->at, cab.at); });
        if (cab.placed && !cab.twin) firsts.push_back(&cab);
        waiting += !cab.placed;
        twins += cab.twin;
        ++it;
    }
    static size_t s_waiting = 0, s_twins = 0;
    if ((added > 0 || waiting != s_waiting || twins != s_twins) && g_said < 400) {
        ++g_said; s_waiting = waiting; s_twins = twins;
        LOGI("%s wirepaint: %zu cables laid in the world (%zu spans); %zu loaded, %zu of them not in the world yet, %zu twins left out (the scan: %d frames, at most %.2f ms in one, the two lists fetched in %.2f ms)", TAG, laid, added, g_cables.size(), waiting, twins, g_scan_frames, g_scan_slice_ms, g_scan_fetch_ms);
    }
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

// the spans within range of James, the ones in the nearest puddles first (wireplace.h), into the next buffer; then that buffer is the one new frames use
void cull() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    ue::Vec3 james{};
    if (pawn == nullptr || !ue::call_ret(pawn, L"K2_GetActorLocation", {}, james)) return;
    g_pawn[0].store(james.x); g_pawn[1].store(james.y); g_pawn[2].store(james.z);
    g_pawn_known.store(true);
    const ue::Vec3 anchor{std::round(james.x / 100.0) * 100.0, std::round(james.y / 100.0) * 100.0, std::round(james.z / 100.0) * 100.0};
    struct Near { double puddle; const Span* s; };
    const double feet = james.z - settings::WIREPAINT_PAWN_TO_GROUND_CM, here[2] = {james.x, james.y};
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
            if (cab.twin) continue;
            for (const Span& s : cab.spans) {
                // the span's middle against James, less half its length: a long span whose end is near still counts
                const double mx = (s.p0.x + s.p2.x) * 0.5 - james.x, my = (s.p0.y + s.p2.y) * 0.5 - james.y, mz = (s.p0.z + s.p2.z) * 0.5 - james.z;
                const double lx = s.p2.x - s.p0.x, ly = s.p2.y - s.p0.y, lz = s.p2.z - s.p0.z;
                const double d = std::sqrt(mx * mx + my * my + mz * mz) - 0.5 * std::sqrt(lx * lx + ly * ly + lz * lz);
                if (d >= g_range_cm) continue;
                const double a[3] = {s.p0.x, s.p0.y, s.p0.z}, b[3] = {s.p2.x, s.p2.y, s.p2.z};
                near_.push_back({wireplace::span_puddle(a, b, here, feet, settings::WIREPAINT_EYE_CM), &s});
            }
        }
        std::sort(near_.begin(), near_.end(), [](const Near& a, const Near& b) { return a.puddle < b.puddle; });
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
eyesearch::Search g_eye_search;       // when to look for them (again): never given up (F-759)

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
    const uint64_t now = GetTickCount64();
    if (!g_pawn_known.load() || !g_eye_search.due(now)) return;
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
    if (proj >= 0 && eye >= 0) {
        g_proj_at = proj; g_eye_at = eye; g_eye_search.found();
        double p[16], e[16];
        std::memcpy(p, bytes + proj, sizeof p); std::memcpy(e, bytes + eye, sizeof e);
        LOGI("%s wirepaint: the view's matrices found by their shape: projection at view + 0x%X (%.4f, %.4f, off-centre %.4f, %.4f), eye-to-world at view + 0x%X (the eye at %.0f, %.0f, %.0f)", TAG, proj, p[0], p[5], p[8], p[9], eye, e[12], e[13], e[14]);
    } else if (g_eye_search.miss(now)) {
        LOGW("%s wirepaint: the view's matrices NOT found (miss %d in a row): projection %s, eye-to-world %s (%d turn-and-move matrices seen)%s", TAG, g_eye_search.missed, proj >= 0 ? "found" : "not found", eye >= 0 ? "found" : "not found", rigid_seen,
             g_eye_search.slow() ? "; nothing is painted until they are, looked for four times a second from now on" : "");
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
    n.sharp = g_sharp.load(); n.sharp_cos = (float)std::cos(g_sharp_deg.load() * 3.14159265358979 / 180.0); n.second = n.pad3 = 0.0f;
    slot.span_set = set;
    slot.region_w = rel ? (uint32_t)vsize[0] : (uint32_t)bsize[0]; slot.region_h = rel ? (uint32_t)vsize[1] : (uint32_t)bsize[1];
    // b154: the second pass works on full-size pixels of the view, with the mirror direction only
    const int after = g_after.load(std::memory_order_relaxed), after_test = g_after_test.load(std::memory_order_relaxed);
    const float after_dark = g_after_dark.load(std::memory_order_relaxed);
    slot.n2 = n;
    slot.n2.pix = 1.0f / ((float)w * n.p00); slot.n2.view_min[0] = slot.n2.view_min[1] = 0.0f; slot.n2.second = 1.0f; slot.n2.sharp = 1.0f;
    slot.n2.test = after_test == 1 ? 1u : after_test == 2 ? 10u : 0u;
    if (after_dark >= 0.0f) slot.n2.dark = after_dark;
    std::memcpy(slot.rect, rect, sizeof rect);
    int32_t trace_ext[2] = {};
    std::memcpy(trace_ext, g_cur.desc[RAY] + settings::WIREPAINT_DESC_EXTENT, sizeof trace_ext);
    slot.trace_w = (uint32_t)trace_ext[0]; slot.trace_h = (uint32_t)trace_ext[1];
    slot.after = after != 0 ? 1u : 0u; slot.first = after == 2 ? 0u : 1u; slot.final_rel = (uint32_t)g_after_rel.load(std::memory_order_relaxed);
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

// returns the slot the view's numbers went into, -1 = nothing was added
int add_passes(void* builder, const uint8_t* view, const uint8_t* frame) {
    if (!cull_flag_ready()) return -1;
    const int slot_no = g_next_slot;
    Slot& slot = g_slots[slot_no];
    slot.ready.store(0, std::memory_order_release);
    const bool ok = fill_slot(slot, view, frame);
    say_shape(view, frame, ok);
    if (!ok) { g_no_view.fetch_add(1, std::memory_order_relaxed); return -1; }
    if (g_runs.load(std::memory_order_relaxed) == 1 && slot.n.factor < 1.5f) return -1;   // "runs 1": the full-size run is left alone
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
        if (mark[k] == nullptr) return -1;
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
    // b154, "part 1": the copies into the markers carry the slot too (from-x = slot, from-y = 1), so the RHI thread can
    // copy only the view's part of each picture instead of all of it
    if (g_part.load(std::memory_order_relaxed) != 0) { const int32_t at[2] = {slot_no, 1}; std::memcpy(info + settings::WIREPAINT_INFO_FROM_X, at, sizeof at); }
    for (int k = 0; k < KINDS; ++k) copy(builder, g_cur.tex[k], mark[k], info);
    { const int32_t at[2] = {0, 0}; std::memcpy(info + settings::WIREPAINT_INFO_FROM_X, at, sizeof at); }
    const int32_t from_x = slot_no;
    std::memcpy(info + settings::WIREPAINT_INFO_FROM_X, &from_x, sizeof from_x);
    copy(builder, mark[RADIANCE], g_cur.tex[RADIANCE], info);
    *g_cull_flag = settings::WIREPAINT_PASS_FLAG_GAME;
    g_added.fetch_add(1, std::memory_order_relaxed);
    return slot_no;
}

// ---- b154: the second pass's two copy passes, added where the reflections function's filter branch ends ----
struct Last { void* builder = nullptr; const void* frame = nullptr; int slot = -1; void* picture = nullptr; uint8_t desc[settings::WIREPAINT_DESC_BYTES] = {}; };
Last g_last;   // the reflections call the first pass's copies were last added for (render thread)

void on_after(void* builder, const uint8_t* frame) {
    const Last last = g_last;
    g_last = Last{};
    if (!g_on.load(std::memory_order_relaxed) || g_after.load(std::memory_order_relaxed) == 0 || last.slot < 0 || builder == nullptr || frame == nullptr) return;
    void* fin = nullptr;
    if (last.builder != builder || last.frame != frame || !copy_guarded(&fin, frame + settings::WIREPAINT_FRAME_FINAL, sizeof fin) || fin == nullptr || fin != last.picture) { g_after_other.fetch_add(1, std::memory_order_relaxed); return; }
    if (g_slots[last.slot].after == 0 || !cull_flag_ready()) return;
    alignas(8) uint8_t d[settings::WIREPAINT_DESC_BYTES];
    std::memcpy(d, last.desc, sizeof d);
    const int32_t extent[2] = {(int32_t)settings::WIREPAINT_MARK_W, (int32_t)settings::WIREPAINT_MARK_FINAL_H};
    std::memcpy(d + settings::WIREPAINT_DESC_EXTENT, extent, sizeof extent);
    const auto make = reinterpret_cast<MakeFn>(exe() + settings::RDGLIST_CREATE_RVA);
    const auto copy = reinterpret_cast<CopyPassFn>(exe() + settings::WIREPAINT_COPY_PASS_RVA);
    void* mark = make(builder, reinterpret_cast<const uint64_t*>(d), MARK_NAME, 0);
    if (mark == nullptr) return;
    // one pixel of the handed-back picture into the marker (there the RHI thread copies the view's part of it into a
    // picture of ours), one pixel back (there our pass runs and its result is copied over the view's part). Both
    // carry the slot number in their from-x.
    alignas(4) uint8_t info[settings::WIREPAINT_INFO_BYTES] = {};
    const int32_t one[3] = {1, 1, 1};
    std::memcpy(info, one, sizeof one);
    const uint32_t single = 1;
    std::memcpy(info + settings::WIREPAINT_INFO_SLICES, &single, sizeof single);
    std::memcpy(info + settings::WIREPAINT_INFO_MIPS, &single, sizeof single);
    const int32_t from_x = last.slot;
    std::memcpy(info + settings::WIREPAINT_INFO_FROM_X, &from_x, sizeof from_x);
    *g_cull_flag = settings::WIREPAINT_PASS_FLAG_KEPT;
    copy(builder, fin, mark, info);
    copy(builder, mark, fin, info);
    *g_cull_flag = settings::WIREPAINT_PASS_FLAG_GAME;
    g_after_added.fetch_add(1, std::memory_order_relaxed);
}

// the stand-in for the call at exe + 0x3505F0B: the game's own call first, then on_after(r14 = the builder, rbp = the frame)
void after_stand_in(void* builder, const uint8_t* frame) { on_after(builder, frame); }

uint8_t* g_after_stub = nullptr;
bool g_after_patched = false, g_after_bad = false;
int32_t g_after_original = 0;

// game thread: the one call written (or put back). Four aligned bytes in one step: no thread can see half of it.
void after_site(bool want) {
    if (want == g_after_patched || g_after_bad) return;
    uint8_t* call = exe() + settings::WIREPAINT_AFTER_CALL_RVA;
    if (g_after_stub == nullptr) {
        static const uint8_t BEFORE[6] = {0x48, 0x8B, 0xD6, 0x49, 0x8B, 0xCE};   // mov rdx, rsi; mov rcx, r14
        uint8_t now[11] = {};
        int32_t rel = 0;
        if (!copy_guarded(now, call - sizeof BEFORE, sizeof now) || std::memcmp(now, BEFORE, sizeof BEFORE) != 0 || now[6] != 0xE8) { g_after_bad = true; LOGW("%s wirepaint: the call the second pass stands in is not the bytes it was found in (another game version): the second pass stays off", TAG); return; }
        std::memcpy(&rel, now + 7, 4);
        if (call + 5 + rel != exe() + settings::WIREPAINT_AFTER_TARGET_RVA || (reinterpret_cast<uintptr_t>(call + 1) & 3) != 0) { g_after_bad = true; LOGW("%s wirepaint: the second pass's call does not go where it did (another game version): the second pass stays off", TAG); return; }
        uint8_t* page = reflwipe::stub_page();
        if (page == nullptr) return;   // reflwipe has not made its page yet: tried again at the next look
        uint8_t* p = page + settings::WIREPAINT_STUB_SPARE;
        // sub rsp, 0x28 ; call [rip + 0x1A] (the game's own) ; mov rcx, r14 ; mov rdx, rbp ; call [rip + 0x16] (ours) ; add rsp, 0x28 ; ret
        static const uint8_t CODE[27] = {0x48, 0x83, 0xEC, 0x28, 0xFF, 0x15, 0x1A, 0x00, 0x00, 0x00, 0x4C, 0x89, 0xF1, 0x48, 0x89, 0xEA,
                                         0xFF, 0x15, 0x16, 0x00, 0x00, 0x00, 0x48, 0x83, 0xC4, 0x28, 0xC3};
        const uintptr_t game = reinterpret_cast<uintptr_t>(exe() + settings::WIREPAINT_AFTER_TARGET_RVA), ours = reinterpret_cast<uintptr_t>(&after_stand_in);
        std::memcpy(p, CODE, sizeof CODE);
        std::memcpy(p + 0x24, &game, 8);
        std::memcpy(p + 0x2C, &ours, 8);
        FlushInstructionCache(GetCurrentProcess(), p, 0x40);
        const int64_t far_ = p - (call + 5);
        if (far_ > INT32_MAX || far_ < INT32_MIN) { g_after_bad = true; return; }
        g_after_original = rel;
        g_after_stub = p;
    }
    const int32_t rel = want ? static_cast<int32_t>(g_after_stub - (call + 5)) : g_after_original;
    DWORD old = 0;
    if (!VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) return;
    InterlockedExchange(reinterpret_cast<volatile LONG*>(call + 1), rel);
    VirtualProtect(call + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call + 1, 4);
    g_after_patched = want;
    LOGI("%s wirepaint: the call at exe + 0x%X %s", TAG, settings::WIREPAINT_AFTER_CALL_RVA, want ? "stood in: the second pass's copies are added after the smoothing filter" : "put back as it was");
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
    g_last = Last{};
    if (whole && gpustate::installed() && !gpu_failed(nullptr) && view != nullptr && frame != nullptr) {
        const int slot = add_passes(builder, static_cast<const uint8_t*>(view), static_cast<const uint8_t*>(frame));
        if (slot >= 0) { g_last.builder = builder; g_last.frame = frame; g_last.slot = slot; g_last.picture = picture; std::memcpy(g_last.desc, description, sizeof g_last.desc); }
    }
    g_cur = Current{};
}

void tick(float delta) {
    g_file_in -= delta;
    if (g_file_in <= 0.0f) { g_file_in = settings::WIREPAINT_FILE_S; read_switch(); after_site(g_on.load() && g_after.load() != 0); }
    if (!g_on.load()) return;
    g_scan_in -= delta;
    if (g_busy_left > 0.0f) g_busy_left -= delta;
    g_levels_in -= delta;
    if (g_levels_in <= 0.0f) {
        g_levels_in = settings::WIREPAINT_LEVELS_S;
        const int n = ue::levels_now();
        if (n >= 0 && n != g_levels) { g_levels = n; g_busy_left = settings::WIREPAINT_SCAN_BUSY_S; if (g_scan_in > settings::WIREPAINT_SCAN_AFTER_LOAD_S) g_scan_in = settings::WIREPAINT_SCAN_AFTER_LOAD_S; }
    }
    if (g_scan_phase != 0) scan_step();   // a scan is under way: a slice of it each frame
    else if (g_scan_in <= 0.0f) {
        // 2027-01-01 (SH2-227): fetching the two lists is itself 4 to 5 ms in one go [measured, b247: "the two lists fetched
        // in 5.33 ms"], so a scan is made only when there is something to find: for WIREPAINT_SCAN_BUSY_S after a part of
        // the world loaded or left (every WIREPAINT_SCAN_S, while cables may still be arriving), else every WIREPAINT_SCAN_IDLE_S.
        g_scan_in = g_busy_left > 0.0f ? settings::WIREPAINT_SCAN_S : settings::WIREPAINT_SCAN_IDLE_S;
        load_table(); if (g_table_ok) scan_begin();
    }
    g_cull_in -= delta;
    if (g_cull_in <= 0.0f) { g_cull_in = settings::WIREPAINT_CULL_S; cull(); }
    g_say_in -= delta;
    if (g_say_in <= 0.0f) {
        g_say_in = settings::WIREPAINT_SAY_S;
        unsigned painted = 0, taken = 0, skip_list = 0, skip_other = 0;
        gpu_counts(painted, taken, skip_list, skip_other);
        const unsigned added = g_added.exchange(0), no_view = g_no_view.exchange(0);
        if (g_after.load() != 0 && g_said < 2000) LOGI("%s wirepaint: the second pass in the same time: copies added for %u views, %u views painted, %u calls not matched", TAG, g_after_added.exchange(0), gpu_after_count(), g_after_other.exchange(0));
        const char* why = nullptr;
        static bool said_fail = false;
        if (gpu_failed(&why) && !said_fail) { said_fail = true; LOGW("%s wirepaint: the pass switched itself off: %s", TAG, why != nullptr ? why : "?"); }
        if (g_said < 2000) { ++g_said; LOGI("%s wirepaint: in the last %.0f s: passes added for %u views (%u views without trustworthy numbers), %u trace pictures copied, %u views painted, %u skipped (the list's state not known), %u skipped (other); %llu list calls noted", TAG, settings::WIREPAINT_SAY_S, added, no_view, taken, painted, skip_list, skip_other, gpustate::calls_noted()); }
        // 2026-12-28: it once stopped painting for the rest of a run and only a number in the line above said so
        if (added > 100 && painted * 10 < added && g_said < 2000) { ++g_said; LOGW("%s wirepaint: ALMOST NOTHING IS PAINTED: %u of %u views in the last %.0f s", TAG, painted, added, settings::WIREPAINT_SAY_S); }
    }
}

} // namespace sh2vr::wirepaint
