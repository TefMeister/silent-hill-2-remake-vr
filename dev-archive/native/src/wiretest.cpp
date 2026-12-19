// wiretest.cpp -- see wiretest.h. [compile-verified 2026-12-19, nothing run]
#include "wiretest.h"

#include <windows.h>

#include <cmath>
#include <cwchar>
#include <fstream>
#include <string>

#include "common.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::wiretest {

namespace {
constexpr float CHECK_S = 1.0f;
constexpr const wchar_t* FILE_NAME = L"sh2vr_wiretest.txt";
constexpr const wchar_t* TRACE_CVAR = L"r.Lumen.TraceMeshSDFs.TraceDistance";
constexpr float TRACE_WHILE_ON = 3000.0f;
// the engine's own 100 cm shapes (the long axis is Z), tried in this order
constexpr const wchar_t* SHAPES[] = {
    L"StaticMesh /Engine/BasicShapes/Cylinder.Cylinder",
    L"StaticMesh /Engine/BasicShapes/Cube.Cube",
    L"StaticMesh /Engine/EngineMeshes/Cube.Cube",
};

float g_since = CHECK_S;
FILETIME g_seen{};
API::UObject* g_piece = nullptr;
float g_trace_before = -1.0f;   // the game's own TraceDistance while ours is set (-1 = not set by us)

std::wstring path() { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + FILE_NAME; }

// 1 = the file is new or changed, -1 = the file is gone (and was there), 0 = nothing new
int changed(const std::wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) {
        const bool was = g_seen.dwLowDateTime != 0 || g_seen.dwHighDateTime != 0;
        g_seen = FILETIME{};
        return was ? -1 : 0;
    }
    if (CompareFileTime(&a.ftLastWriteTime, &g_seen) == 0) return 0;
    g_seen = a.ftLastWriteTime;
    return 1;
}

void trace_distance(bool ours) {
    auto* cm = API::get()->get_console_manager();
    auto* v = cm != nullptr ? cm->find_variable(TRACE_CVAR) : nullptr;
    if (v == nullptr) { LOGI("%s wiretest: %ls not in this build", TAG, TRACE_CVAR); return; }
    if (ours) {
        if (g_trace_before < 0.0f) g_trace_before = v->get_float();
        v->set(TRACE_WHILE_ON);
        LOGI("%s wiretest: %ls %g -> %g", TAG, TRACE_CVAR, g_trace_before, v->get_float());
    } else if (g_trace_before >= 0.0f) {
        v->set(g_trace_before);
        LOGI("%s wiretest: %ls back to the game's %g", TAG, TRACE_CVAR, v->get_float());
        g_trace_before = -1.0f;
    }
}

void clear() {
    if (ue::alive(g_piece)) { ue::call(g_piece, L"K2_DestroyComponent", {g_piece}); LOGI("%s wiretest: the piece removed", TAG); }
    g_piece = nullptr;
    trace_distance(false);
}

API::UObject* shape() {
    for (const wchar_t* s : SHAPES)
        if (auto* m = API::get()->find_uobject<API::UObject>(s)) return m;
    return nullptr;
}

void build(const std::wstring& p) {
    if (ue::alive(g_piece)) { ue::call(g_piece, L"K2_DestroyComponent", {g_piece}); g_piece = nullptr; }
    double thick = 30.0, fwd = 6.0, up = 8.0, len = 20.0;
    bool hidden = false;
    {
        std::wifstream f(p.c_str());
        std::wstring line;
        std::getline(f, line);
        const size_t hash = line.find(L'#');
        if (hash != std::wstring::npos) line.erase(hash);
        hidden = line.find(L"hidden") != std::wstring::npos;
        double v[4];
        const int n = swscanf_s(line.c_str(), L"%lf %lf %lf %lf", &v[0], &v[1], &v[2], &v[3]);
        if (n >= 1) thick = v[0];
        if (n >= 2) fwd = v[1];
        if (n >= 3) up = v[2];
        if (n >= 4) len = v[3];
    }
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    API::UObject* mesh = shape();
    auto* cls = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    ue::Vec3 at{};
    ue::Rot look{};
    if (pawn == nullptr || cm == nullptr || !ue::alive(*cm) || mesh == nullptr || cls == nullptr ||
        !ue::call_ret(pawn, L"K2_GetActorLocation", {}, at) || !ue::call_ret(*cm, L"GetCameraRotation", {}, look)) {
        LOGW("%s wiretest: not built (pawn %d, camera %d, a basic shape %d, the component class %d): tried again in a second", TAG, pawn != nullptr, cm != nullptr, mesh != nullptr, cls != nullptr);
        g_seen = FILETIME{};
        return;
    }
    // where the view looks, flat on the ground: forward and up from James; the piece lies across the view
    const double yaw = look.yaw * 3.14159265358979 / 180.0;
    const ue::Vec3 pos{at.x + std::cos(yaw) * fwd * 100.0, at.y + std::sin(yaw) * fwd * 100.0, at.z + up * 100.0};
    const ue::Rot rot{0.0, look.yaw, 90.0};   // roll 90: the shape's long axis (Z) across the view
    ue::Transform t;
    API::UObject* comp = nullptr;
    // manual attachment, never attached: the piece stands where it is put, whatever James does
    if (!ue::call_ret(pawn, L"AddComponentByClass", {(API::UObject*)cls, true, t, false}, comp) || comp == nullptr) { LOGW("%s wiretest: the piece could not be added", TAG); return; }
    ue::call(comp, L"SetStaticMesh", {mesh});
    ue::call(comp, L"SetCollisionEnabled", {(int32_t)0});
    ue::call(comp, L"SetCastShadow", {false});
    ue::call(comp, L"SetAffectDistanceFieldLighting", {true});
    ue::call(comp, L"K2_SetRelativeLocationAndRotation", {pos, rot, false});
    ue::call(comp, L"SetRelativeScale3D", {ue::Vec3{thick / 100.0, thick / 100.0, len}});
    ue::call(comp, L"SetVisibility", {true});
    ue::call(comp, L"SetHiddenInGame", {false});
    // b121 (2026-12-19 live, pretend headset): main pass off alone still left a dark bar in the sky (the depth pass
    // drew it and the fog took it for solid); depth pass off too and the eyes see nothing, the reflection still shows it
    // (set by hand through the connector: bRenderInDepthPass false, then SetRenderInMainPass true/false to redo the
    // render state). The depth flag has no setter function: written as the property, then the main-pass call redoes it.
    if (hidden) {
        auto* dp = ue::alive(comp) ? comp->get_class()->find_property(L"bRenderInDepthPass") : nullptr;   // a bitfield bool: through its own mask
        if (dp != nullptr) static_cast<API::FBoolProperty*>(dp)->set_value_in_object(comp, false);
        else LOGW("%s wiretest: bRenderInDepthPass not found: the piece may show as a dark bar", TAG);
        ue::call(comp, L"SetRenderInMainPass", {true});
        ue::call(comp, L"SetRenderInMainPass", {false});
    }
    g_piece = comp;
    trace_distance(true);
    ue::Vec3 got{};
    ue::call_ret(comp, L"K2_GetComponentLocation", {}, got);
    LOGI("%s wiretest: a %s %.0f cm thick, %.0f m long, %.1f m ahead and %.1f m up from James (at %.0f %.0f %.0f; it reads %.0f %.0f %.0f), across the view (yaw %.0f)%s", TAG,
         ue::name_of(mesh).c_str(), thick, len, fwd, up, pos.x, pos.y, pos.z, got.x, got.y, got.z, look.yaw, hidden ? ", NOT drawn for the eyes (the reflection's own test)" : "");
}
} // namespace

void tick(float delta) {
    g_since += delta;
    if (g_since < CHECK_S) return;
    g_since = 0.0f;
    if (ue::alive(g_piece) == false && g_piece != nullptr) { g_piece = nullptr; LOGI("%s wiretest: the piece went with its owner (a new level or pawn): the file's next change puts it back", TAG); }
    const std::wstring p = path();
    const int c = changed(p);
    if (c > 0) build(p);
    else if (c < 0) clear();
}

} // namespace sh2vr::wiretest
