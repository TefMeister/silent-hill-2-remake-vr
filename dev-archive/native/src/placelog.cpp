// placelog.cpp -- see placelog.h. Where the player stands and looks, once a second, while sh2vr_placelog.txt exists.
#include "placelog.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "common.h"
#include "lightshare.h"
#include "settings.h"
#include "steadylight_math.h"
#include "ue.h"

namespace sh2vr::placelog {
namespace {

float g_check_in = 0.0f;
bool g_on = false;
std::string g_last_volumes = "?";

bool switch_there() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_placelog.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return false;
    fclose(f);
    return true;
}

// the short name: "PostProcessVolume /Game/Maps/X.X:PersistentLevel.PPV_Street_3" -> "X.X:...PPV_Street_3" kept whole
// but the class word in front dropped, so the level the volume sits in stays readable
std::string short_name(API::UObject* o) {
    std::string n = ue::name_of(o);
    const auto sp = n.find(' ');
    return sp == std::string::npos ? n : n.substr(sp + 1);
}

float cvar_f(API::FConsoleManager* cm, const wchar_t* name, bool* found) {
    auto* v = cm != nullptr ? ue::cvar(name) : nullptr;   // 2027-01-01 (SH2-227): looked up once, not every second (3 to 4 ms a line)
    *found = v != nullptr;
    return v != nullptr ? v->get_float() : 0.0f;
}
int cvar_i(API::FConsoleManager* cm, const wchar_t* name) {
    auto* v = cm != nullptr ? ue::cvar(name) : nullptr;
    return v != nullptr ? v->get_int() : -1;
}

void line() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cmp = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    ue::Vec3 j{}, c{};
    ue::Rot r{};
    const bool have_j = pawn != nullptr && ue::call_ret(pawn, L"K2_GetActorLocation", {}, j);
    const bool have_c = cmp != nullptr && ue::alive(*cmp) && ue::call_ret(*cmp, L"GetCameraLocation", {}, c) &&
                        ue::call_ret(*cmp, L"GetCameraRotation", {}, r);
    if (!have_j && !have_c) return;   // no player yet (the menu): nothing to say

    auto* cm = API::get()->get_console_manager();
    bool f1 = false;
    const float rough = cvar_f(cm, L"r.Lumen.Reflections.MaxRoughnessToTrace", &f1);

    // the post-process volumes whose shape holds the camera (the game's per-area settings live in volumes like these)
    std::vector<std::string> in;
    int looked = 0;
    if (have_c) {
        if (auto* cls = ue::find_class(L"Class /Script/Engine.PostProcessVolume")) {
            for (auto* v : API::UObjectHook::get_objects_by_class(cls, false)) {
                if (looked >= settings::PLACELOG_MAX_VOLUMES) break;
                ++looked;
                // by the volume's outer box (its exact shape cannot be asked by name in this build), or everywhere when it has no bounds
                if (v->get_bool_property(L"bUnbound")) { in.push_back(short_name(v) + " (everywhere)"); continue; }
                ue::Vec3 mid, half;
                if (!ue::call(v, L"GetActorBounds", {false, ue::Arg(&mid), ue::Arg(&half), false})) continue;
                if (std::fabs(c.x - mid.x) <= half.x && std::fabs(c.y - mid.y) <= half.y && std::fabs(c.z - mid.z) <= half.z) in.push_back(short_name(v));
            }
        }
    }
    std::string vols;
    for (const auto& s : in) { if (!vols.empty()) vols += ", "; vols += s; }

    // 2026-12-31 (SH2-160): what the adapting brightness really does, second by second: the exposure each eye's picture was
    // drawn with, and the same as steps (halvings). With the camera's yaw and pitch on the same line it shows whether the
    // brightness follows where the player LOOKS, and where it rests on a street and in a room.
    float el = 0.0f, er = 0.0f;
    char expo[96] = "exposure not read";
    if (lightshare::eye_floats(settings::PLACELOG_EXPOSURE_OFFSET, el, er))
        std::snprintf(expo, sizeof expo, "exposure left %.5g right %.5g (%.2f steps)", el, er, steadylight::exposure_steps(el));

    LOGI("%s place: James at %.0f %.0f %.0f; camera at %.0f %.0f %.0f, yaw %.0f pitch %.0f; reflections: Allow %d, DownsampleFactor %d, MaxRoughnessToTrace %s%.2f, Temporal %d, ScreenTraces %d, r.ScreenPercentage %d; post-process volumes around the camera: %d of %d; %s",
         TAG, j.x, j.y, j.z, c.x, c.y, c.z, r.yaw, r.pitch,
         cvar_i(cm, L"r.Lumen.Reflections.Allow"), cvar_i(cm, L"r.Lumen.Reflections.DownsampleFactor"), f1 ? "" : "(none) ", rough,
         cvar_i(cm, L"r.Lumen.Reflections.Temporal"), cvar_i(cm, L"r.Lumen.Reflections.ScreenTraces"), cvar_i(cm, L"r.ScreenPercentage"), (int)in.size(), looked, expo);
    if (vols != g_last_volumes) {
        g_last_volumes = vols;
        LOGI("%s place: the post-process volumes around the camera are now: %s; James is %s", TAG, vols.empty() ? "none" : vols.c_str(),
             pawn != nullptr ? ue::name_of(pawn).c_str() : "not there");
    }
}

} // namespace

void tick(float delta) {
    g_check_in -= delta;
    if (g_check_in > 0.0f) return;
    g_check_in = settings::PLACELOG_EVERY_S;
    const bool on = switch_there();
    if (on != g_on) {
        g_on = on;
        g_last_volumes = "?";
        LOGI("%s place: %s (sh2vr_placelog.txt)", TAG, on ? "ON, one line a second saying where James stands and looks" : "off");
    }
    if (on) line();
}

} // namespace sh2vr::placelog
