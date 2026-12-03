// bounce.cpp -- see bounce.h.
#include "bounce.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "common.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::bounce {

namespace {
constexpr const wchar_t* CVAR = L"r.Lumen.DiffuseIndirect.Allow";
API::UObject* g_ctrl = nullptr;
float g_since = 0.0f;
int g_mode = settings::BOUNCE_MODE;
int g_want_off = -1;        // what the last checks asked for (-1 not known yet)
int g_same = 0;             // checks in a row that asked for it
int g_is_off = -1;          // what we last set
bool g_ours = false;        // we have switched it off: put it back when asked to stand down
int g_said = 0;

int read_mode() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_bounce.txt";
    FILE* f = nullptr; int m = settings::BOUNCE_MODE;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        int a = 0; if (fscanf_s(f, "%d", &a) == 1 && a >= 0 && a <= 2) m = a;
        fclose(f);
    }
    return m;
}

// the game's own weather controller (a static of its class, asked with the pawn as the world's context)
API::UObject* controller(API::UObject* pawn) {
    if (g_ctrl != nullptr && ue::alive(g_ctrl)) return g_ctrl;
    g_ctrl = nullptr;
    API::UObject* statics = ue::cdo(L"Class /Script/PostProcessVolumeEx.PostprocessingCtrlActor");
    if (statics == nullptr) return nullptr;
    API::UObject* found = nullptr;
    if (!ue::call_ret(statics, L"GetAtmosphereController", {pawn}, found)) return nullptr;
    g_ctrl = found;
    return g_ctrl;
}

// the fog's thickness as the controller has set it for this place; false when it cannot be read
bool fog_now(API::UObject* pawn, float& thickness) {
    API::UObject* ctrl = controller(pawn);
    if (ctrl == nullptr) return false;
    auto** fog = ue::prop<API::UObject*>(ctrl, L"ExpHeightFog");
    if (fog == nullptr || *fog == nullptr || !ue::alive(*fog)) return false;
    float* ext = ue::prop<float>(*fog, L"VolumetricFogExtinctionScale");
    if (ext == nullptr) return false;
    thickness = *ext;
    return true;
}

void put(bool off, float thickness, const char* why) {
    auto* cm = API::get()->get_console_manager();
    auto* v = cm != nullptr ? cm->find_variable(CVAR) : nullptr;
    if (v == nullptr) return;
    const float want = off ? 0.0f : 1.0f;
    if (std::fabs(v->get_float() - want) < 0.001f && g_is_off == (off ? 1 : 0)) return;
    v->set(want);
    if (g_is_off != (off ? 1 : 0) && g_said < 60) { ++g_said; LOGI("%s bounce: the bounce light %s (%s; the fog's thickness reads %.2f)", TAG, off ? "OFF" : "on", why, thickness); }
    g_is_off = off ? 1 : 0;
    g_ours = off;
}
} // namespace

void tick(float delta) {
    g_since += delta;
    if (g_since < settings::BOUNCE_CHECK_S) return;
    g_since = 0.0f;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) {   // the menu, a load: the game's own (the menu is too bright with it off)
        if (g_ours) put(false, 0.0f, "no pawn: the menu or a load");
        g_want_off = -1; g_same = 0;
        return;
    }
    g_mode = read_mode();
    if (g_mode == 0) { if (g_ours) put(false, 0.0f, "sh2vr_bounce.txt says the game's own"); return; }
    float thickness = 0.0f;
    const bool known = fog_now(pawn, thickness);
    if (g_mode == 2) { put(true, thickness, "sh2vr_bounce.txt says always off"); return; }
    if (!known) return;   // nothing readable: leave it as it is
    int ask = g_want_off;
    if (thickness < settings::BOUNCE_THIN_BELOW) ask = 1;
    else if (thickness > settings::BOUNCE_THICK_ABOVE) ask = 0;
    if (ask < 0) ask = 0;   // the first look falls between the two lines: the game's own
    if (ask != g_want_off) { g_want_off = ask; g_same = 1; return; }
    if (++g_same < settings::BOUNCE_SAME_CHECKS) return;
    put(ask == 1, thickness, ask == 1 ? "thin fog: indoors" : "thick fog: under open sky");
}

} // namespace sh2vr::bounce
