// wirestandin.cpp -- see wirestandin.h. [compile-verified 2026-12-21, NOT run]
#include "wirestandin.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "common.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::wirestandin {

namespace {
constexpr float SCAN_S = 3.0f;                 // how often the loaded cables are looked for
constexpr double DEFAULT_RANGE_CM = 6000.0;    // a piece within 60 m of James gets its bar (the table's "range N" line, metres)
constexpr double DROP_EXTRA = 1.25;            // and loses it past 1.25 x that (the gap stops on/off at the edge)
constexpr int MAX_NEW_PER_SCAN = 60;           // bars made in one scan at most: a level piece loading does not hitch
constexpr double DEFAULT_THICK_CM = 30.0;      // 2026-12-19: 30 shows as a streak, 20 thinner, 10 faint
constexpr const wchar_t* TABLE_FILE = L"sh2vr_wiretable.txt";
constexpr const wchar_t* OFF_FILE = L"sh2vr_nowires.txt";
constexpr const wchar_t* TRACE_CVAR = L"r.Lumen.TraceMeshSDFs.TraceDistance";
constexpr float TRACE_WHILE_ON = 3000.0f;
constexpr const wchar_t* SHAPES[] = {
    L"StaticMesh /Engine/BasicShapes/Cylinder.Cylinder",
    L"StaticMesh /Engine/BasicShapes/Cube.Cube",
};

struct Piece { ue::Vec3 a, b; double gap = 1e9; };   // gap: cm to the nearest piece of an earlier wire (the table's 7th number)
constexpr int CABLE_GIVE_UP_SCANS = 3;   // F-501
struct Bar { ue::Vec3 a, b; API::UObject* comp = nullptr; double thick = 0.0; double gap = 1e9; };   // thick: what the bar is scaled to now
struct Cable { int mesh = -1; std::vector<Bar> bars; bool placed = false; int fail_scans = 0; bool gave_up = false; };   // fail_scans / gave_up: F-501, a cable whose owner refuses bars is left alone after a few scans

std::vector<std::wstring> g_mesh_names;                    // the table's meshes (short names)
std::vector<std::vector<Piece>> g_mesh_pieces;             // their pieces, in the mesh's own space
std::unordered_map<std::wstring, int> g_mesh_index;
double g_thick = DEFAULT_THICK_CM;
double g_range_cm = DEFAULT_RANGE_CM;          // 2026-12-21 (Tefa: "the ones further behind don't need to show at all")
// 2026-12-21 (Tefa: "introduce a distance mechanic where the wires still exist but get thinner the further away they are
// from the player"; hiding the far ones made them pop in and the sky's tone change): full thickness up to FADE_FROM,
// then thinner in a straight line to FAR_THICK at the range's edge. Table lines "far_thick N" (cm), "fade_from N" (m).
constexpr float RESCALE_S = 0.5f;              // how often standing bars are re-thickened as James moves
constexpr int MAX_RESCALE_PER_PASS = 400;
constexpr double RESCALE_STEP = 0.08;          // a bar is re-scaled only when its thickness should change by 8 % or more
double g_far_thick = -1.0;                     // -1 = a fifth of the near thickness
double g_fade_from_cm = 500.0;
// 2026-12-21 (Tefa: near wires separate "good", far ones "blended together again"): the reflection's blur grows with
// distance, so a piece is left out when its gap to an earlier wire is under merge_per_m cm per metre past merge_from.
double g_merge_per_m = 0.0;                    // the table's "merge_per_m N" (0 = off)
double g_merge_from_cm = 500.0;                // the table's "merge_from N" (metres)
float g_rescale_since = 0.0f;
bool g_show = false;                                       // the table's "show" line: bars drawn for the eyes too (placement check)
FILETIME g_table_time{};
bool g_table_ok = false;

std::unordered_map<API::UObject*, int> g_mesh_seen;        // StaticMesh object -> table index, or -1
std::unordered_map<API::UObject*, Cable> g_cables;         // the cable component -> its bars
int32_t g_mesh_offset = -1;                                // StaticMeshComponent::StaticMesh
float g_since = SCAN_S;
float g_trace_before = -1.0f;
bool g_off = false;
int g_standing = 0;
int g_said = 0;

std::wstring profile(const wchar_t* f) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + f; }
bool exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

void drop_all();

// the table, read again whenever it changes (the bars made from the old one are taken down first)
void load_table() {
    const std::wstring p = profile(TABLE_FILE);
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) { g_table_ok = false; return; }
    if (g_table_ok && CompareFileTime(&a.ftLastWriteTime, &g_table_time) == 0) return;
    g_table_time = a.ftLastWriteTime;
    if (!g_cables.empty()) drop_all();
    g_mesh_names.clear(); g_mesh_pieces.clear(); g_mesh_index.clear(); g_mesh_seen.clear();
    g_thick = DEFAULT_THICK_CM;
    g_show = false;
    g_range_cm = DEFAULT_RANGE_CM;
    g_far_thick = -1.0;
    g_fade_from_cm = 500.0;
    g_merge_per_m = 0.0;
    g_merge_from_cm = 500.0;
    std::wifstream f(p.c_str());
    std::wstring line;
    size_t pieces = 0;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == L'#') continue;
        std::wistringstream s(line);
        std::wstring k;
        s >> k;
        if (k == L"show") g_show = true;
        else if (k == L"far_thick") { double t = 0; if (s >> t && t > 0.01 && t < 200.0) g_far_thick = t; }
        else if (k == L"fade_from") { double r = 0; if (s >> r && r >= 0.0 && r < 500.0) g_fade_from_cm = r * 100.0; }
        else if (k == L"merge_per_m") { double m = 0; if (s >> m && m >= 0.0 && m < 100.0) g_merge_per_m = m; }
        else if (k == L"merge_from") { double r = 0; if (s >> r && r >= 0.0 && r < 500.0) g_merge_from_cm = r * 100.0; }
        else if (k == L"range") { double r = 0; if (s >> r && r > 1.0 && r < 500.0) g_range_cm = r * 100.0; }
        else if (k == L"thick") { double t = 0; if (s >> t && t > 0.5 && t < 200.0) g_thick = t; }
        else if (k == L"mesh") {
            std::wstring n; s >> n;
            g_mesh_index[n] = (int)g_mesh_names.size();
            g_mesh_names.push_back(n);
            g_mesh_pieces.emplace_back();
        } else if (k == L"p" && !g_mesh_pieces.empty()) {
            Piece pc;
            if (s >> pc.a.x >> pc.a.y >> pc.a.z >> pc.b.x >> pc.b.y >> pc.b.z) {
                double gap = 0;
                if (s >> gap && gap > 0) pc.gap = gap >= 999.0 ? 1e9 : gap;
                g_mesh_pieces.back().push_back(pc); ++pieces;
            }
        }
    }
    g_table_ok = !g_mesh_names.empty();
    LOGI("%s wires: the table read: %zu cable meshes, %zu pieces, bars %.1f cm thick to %.0f m, thinning to %.2f cm at %.0f m, bunches thinned %.1f cm per m past %.0f m%s", TAG, g_mesh_names.size(), pieces, g_thick, g_fade_from_cm / 100.0, g_far_thick > 0 ? g_far_thick : g_thick * 0.2, g_range_cm / 100.0, g_merge_per_m, g_merge_from_cm / 100.0, g_show ? ", SHOWN to the eyes (the placement check)" : "");
}

void trace_distance(bool ours) {
    auto* cm = API::get()->get_console_manager();
    auto* v = cm != nullptr ? cm->find_variable(TRACE_CVAR) : nullptr;
    if (v == nullptr) return;
    if (ours && g_trace_before < 0.0f) {
        g_trace_before = v->get_float();
        // 2026-12-21: as far as the bars reach (past it the reflection falls to the rough copy, where thin bars turn fat)
        v->set(std::max(TRACE_WHILE_ON, (float)g_range_cm));
        LOGI("%s wires: %ls %g -> %g while bars stand", TAG, TRACE_CVAR, g_trace_before, v->get_float());
    } else if (!ours && g_trace_before >= 0.0f) {
        v->set(g_trace_before);
        LOGI("%s wires: %ls back to the game's %g", TAG, TRACE_CVAR, v->get_float());
        g_trace_before = -1.0f;
    }
}

// UE's FRotator to its three axes (FRotationMatrix)
void axes(const ue::Rot& r, ue::Vec3& x, ue::Vec3& y, ue::Vec3& z) {
    const double d = 3.14159265358979 / 180.0;
    const double sp = std::sin(r.pitch * d), cp = std::cos(r.pitch * d);
    const double sy = std::sin(r.yaw * d), cy = std::cos(r.yaw * d);
    const double sr = std::sin(r.roll * d), cr = std::cos(r.roll * d);
    x = {cp * cy, cp * sy, sp};
    y = {sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp};
    z = {-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp};
}

ue::Vec3 to_world(const ue::Vec3& p, const ue::Vec3& at, const ue::Rot& r, const ue::Vec3& sc) {
    ue::Vec3 x, y, z;
    axes(r, x, y, z);
    const double px = p.x * sc.x, py = p.y * sc.y, pz = p.z * sc.z;
    return {at.x + x.x * px + y.x * py + z.x * pz, at.y + x.y * px + y.y * py + z.y * pz, at.z + x.z * px + y.z * py + z.z * pz};
}

double dist_to_piece(const ue::Vec3& q, const ue::Vec3& a, const ue::Vec3& b) {
    const double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
    const double len2 = dx * dx + dy * dy + dz * dz;
    double t = len2 > 0 ? ((q.x - a.x) * dx + (q.y - a.y) * dy + (q.z - a.z) * dz) / len2 : 0;
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    const double ex = a.x + dx * t - q.x, ey = a.y + dy * t - q.y, ez = a.z + dz * t - q.z;
    return std::sqrt(ex * ex + ey * ey + ez * ez);
}

// the gap under which a piece at distance d is blurred into its neighbour (0 = never)
double merge_at(double d) {
    if (g_merge_per_m <= 0.0 || d <= g_merge_from_cm) return 0.0;
    return (d - g_merge_from_cm) / 100.0 * g_merge_per_m;
}

double thick_at(double d) {
    const double thin = g_far_thick > 0 ? g_far_thick : g_thick * 0.2;
    if (d <= g_fade_from_cm || g_range_cm <= g_fade_from_cm) return g_thick;
    double t = (d - g_fade_from_cm) / (g_range_cm - g_fade_from_cm);
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    return g_thick + (thin - g_thick) * t;
}

void scale_bar(Bar& b, double thick) {
    const double dx = b.b.x - b.a.x, dy = b.b.y - b.a.y, dz = b.b.z - b.a.z;
    const double len = std::sqrt(dx * dx + dy * dy + dz * dz);
    ue::call(b.comp, L"SetRelativeScale3D", {ue::Vec3{thick / 100.0, thick / 100.0, (len + thick * 0.5) / 100.0}});
    b.thick = thick;
}

API::UObject* shape() {
    for (const wchar_t* s : SHAPES)
        if (auto* m = API::get()->find_uobject<API::UObject>(s)) return m;
    return nullptr;
}

void drop(Bar& b) {
    if (b.comp != nullptr && ue::alive(b.comp)) ue::call(b.comp, L"K2_DestroyComponent", {b.comp});
    if (b.comp != nullptr) --g_standing;
    b.comp = nullptr;
}

void drop_all() {
    for (auto& [c, cab] : g_cables) for (auto& b : cab.bars) drop(b);
    g_cables.clear();
    g_standing = 0;
    trace_distance(false);
}

// one bar along a..b (world), owned by the cable's actor, seen only by the reflection
API::UObject* make_bar(API::UObject* owner, API::UObject* mesh, API::UClass* cls, const ue::Vec3& a, const ue::Vec3& b) {
    const double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
    const double len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 1.0) return nullptr;
    const double r2d = 180.0 / 3.14159265358979;
    // the cylinder's long axis is its own Z: pitch = elevation - 90 turns Z onto the piece's direction
    const ue::Rot rot{std::atan2(dz, std::sqrt(dx * dx + dy * dy)) * r2d - 90.0, std::atan2(dy, dx) * r2d, 0.0};
    const ue::Vec3 mid{(a.x + b.x) * 0.5, (a.y + b.y) * 0.5, (a.z + b.z) * 0.5};
    ue::Transform t;
    API::UObject* comp = nullptr;
    // manual attachment, never attached: the bar stands where it is put
    if (!ue::call_ret(owner, L"AddComponentByClass", {(API::UObject*)cls, true, t, false}, comp) || comp == nullptr) return nullptr;
    ue::call(comp, L"SetStaticMesh", {mesh});
    ue::call(comp, L"SetCollisionEnabled", {(int32_t)0});
    ue::call(comp, L"SetCastShadow", {false});
    ue::call(comp, L"SetAffectDistanceFieldLighting", {true});
    ue::call(comp, L"K2_SetRelativeLocationAndRotation", {mid, rot, false});
    // the 100 cm shape is scaled by the caller (scale_bar): its thickness by distance, its length plus a little so joins close
    if (g_show) return comp;   // the placement check: drawn like any mesh
    // drawn for no eye: main AND depth pass off (2026-12-19 live: the main pass alone left a dark bar in the fog)
    auto* dp = comp->get_class()->find_property(L"bRenderInDepthPass");
    if (dp != nullptr) static_cast<API::FBoolProperty*>(dp)->set_value_in_object(comp, false);
    ue::call(comp, L"SetRenderInMainPass", {true});
    ue::call(comp, L"SetRenderInMainPass", {false});
    return comp;
}

void scan() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return;
    ue::Vec3 james{};
    if (!ue::call_ret(pawn, L"K2_GetActorLocation", {}, james)) return;
    auto* smc = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    auto* sm = ue::find_class(L"Class /Script/Engine.StaticMesh");
    API::UObject* bar_mesh = shape();
    if (smc == nullptr || sm == nullptr || bar_mesh == nullptr) return;
    if (g_mesh_offset < 0) {
        auto* p = smc->find_property(L"StaticMesh");
        if (p == nullptr) { LOGW("%s wires: StaticMeshComponent has no StaticMesh field: off", TAG); g_off = true; return; }
        g_mesh_offset = p->get_offset();
    }
    // the cable meshes that are loaded: named once each
    for (API::UObject* m : API::UObjectHook::get_objects_by_class(sm, false)) {
        if (g_mesh_seen.count(m)) continue;
        const std::string n = ue::name_of(m);
        const size_t dot = n.rfind('.');
        int idx = -1;
        if (dot != std::string::npos && n.find("CableConnect") != std::string::npos) {
            const std::string s = n.substr(dot + 1);
            const auto it = g_mesh_index.find(std::wstring(s.begin(), s.end()));
            if (it != g_mesh_index.end()) idx = it->second;
            else if (g_said < 40) { ++g_said; LOGI("%s wires: a cable mesh not in the table: %s", TAG, n.c_str()); }
        }
        g_mesh_seen[m] = idx;
    }
    // forget cables that went with their level
    for (auto it = g_cables.begin(); it != g_cables.end();) {
        if (!ue::alive(it->first)) { for (auto& b : it->second.bars) { if (b.comp != nullptr) --g_standing; b.comp = nullptr; } it = g_cables.erase(it); }
        else ++it;
    }
    // the components showing a cable mesh
    for (API::UObject* c : API::UObjectHook::get_objects_by_class(smc, false)) {
        auto* m = *reinterpret_cast<API::UObject**>(reinterpret_cast<uintptr_t>(c) + g_mesh_offset);
        if (m == nullptr) continue;
        const auto it = g_mesh_seen.find(m);
        if (it == g_mesh_seen.end() || it->second < 0) continue;
        Cable& cab = g_cables[c];
        if (cab.placed) continue;
        ue::Vec3 at{}, sc{1, 1, 1};
        ue::Rot r{};
        if (!ue::call_ret(c, L"K2_GetComponentLocation", {}, at) || !ue::call_ret(c, L"K2_GetComponentRotation", {}, r)) continue;
        ue::call_ret(c, L"K2_GetComponentScale", {}, sc);
        cab.mesh = it->second;
        for (const Piece& p : g_mesh_pieces[cab.mesh]) cab.bars.push_back({to_world(p.a, at, r, sc), to_world(p.b, at, r, sc), nullptr, 0.0, p.gap});
        cab.placed = true;
        if (g_said < 40) { ++g_said; LOGI("%s wires: %ls found, %zu pieces", TAG, g_mesh_names[cab.mesh].c_str(), cab.bars.size()); }
    }
    // bars near James on, far ones off
    int made = 0, failed = 0;
    for (auto& [c, cab] : g_cables) {
        if (cab.gave_up) continue;
        API::UObject* owner = nullptr;
        bool refused = false, made_here = false;
        for (auto& b : cab.bars) {
            const double d = dist_to_piece(james, b.a, b.b);
            if (b.comp != nullptr && !ue::alive(b.comp)) { b.comp = nullptr; --g_standing; }
            const double merge = merge_at(d);
            if (b.comp == nullptr && d < g_range_cm && b.gap >= merge && made < MAX_NEW_PER_SCAN) {
                if (owner == nullptr && !ue::call_ret(c, L"GetOwner", {}, owner)) break;
                if (owner == nullptr) break;
                b.comp = make_bar(owner, bar_mesh, smc, b.a, b.b);
                if (b.comp != nullptr) { scale_bar(b, thick_at(d)); ++made; ++g_standing; made_here = true; }
                else { ++failed; refused = true; break; }   // F-501: one refusal ends this cable's turn (its owner refuses them all: 122 tries a scan at one spot, 2026-12-21)
            } else if (b.comp != nullptr && (d > g_range_cm * DROP_EXTRA || b.gap < merge * 0.85)) drop(b);
        }
        if (made_here) cab.fail_scans = 0;
        else if (refused && ++cab.fail_scans >= CABLE_GIVE_UP_SCANS) {
            cab.gave_up = true;
            LOGI("%s wires: the cable %ls takes no bars (its owner refused %d scans in a row): left alone until its level loads again", TAG, cab.mesh >= 0 ? g_mesh_names[cab.mesh].c_str() : L"?", cab.fail_scans);
        }
    }
    trace_distance(g_standing > 0);
    static int s_last_failed = -1;
    if ((made > 0 || failed != s_last_failed) && g_said < 2000) { ++g_said; LOGI("%s wires: %d bars made, %d failed, %d standing, %zu cables loaded", TAG, made, failed, g_standing, g_cables.size()); s_last_failed = failed; }
}
// the standing bars re-thickened for where James is now, a bounded number per pass
void rescale() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    ue::Vec3 james{};
    if (pawn == nullptr || !ue::call_ret(pawn, L"K2_GetActorLocation", {}, james)) return;
    int done = 0;
    for (auto& [c, cab] : g_cables) {
        for (auto& b : cab.bars) {
            if (b.comp == nullptr || !ue::alive(b.comp)) continue;
            const double want = thick_at(dist_to_piece(james, b.a, b.b));
            if (b.thick > 0 && std::fabs(want - b.thick) < RESCALE_STEP * b.thick) continue;
            scale_bar(b, want);
            if (++done >= MAX_RESCALE_PER_PASS) return;
        }
    }
}
} // namespace

void tick(float delta) {
    g_rescale_since += delta;
    if (g_rescale_since >= RESCALE_S && !g_off && g_table_ok) { g_rescale_since = 0.0f; rescale(); }
    g_since += delta;
    if (g_since < SCAN_S) return;
    g_since = 0.0f;
    load_table();
    if (!g_table_ok) { if (!g_cables.empty()) drop_all(); return; }
    const bool off = exists(profile(OFF_FILE));
    if (off != g_off) { g_off = off; LOGI("%s wires: %s", TAG, off ? "sh2vr_nowires.txt is in the profile: the bars removed" : "sh2vr_nowires.txt gone: the bars come back"); if (off) drop_all(); }
    if (g_off) return;
    scan();
}

} // namespace sh2vr::wirestandin
