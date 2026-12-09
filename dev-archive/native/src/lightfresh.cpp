// lightfresh.cpp -- see lightfresh.h.
#include "lightfresh.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "common.h"
#include "lightshare.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::lightfresh {

namespace {
constexpr const wchar_t* MAP_CVAR = L"r.AOGlobalDistanceFieldForceFullUpdate";   // the blocking map, rebuilt whole
constexpr const wchar_t* STORE_CVAR = L"r.Lumen.RadianceCache.ForceFullUpdate";  // the far-light store, every probe again
constexpr const wchar_t* BOUNCE_CVAR = L"r.Lumen.DiffuseIndirect.Allow";         // bounce.cpp switches this by place

struct Array { void* data; int32_t num; int32_t max; };   // a TArray's header: only `num` is read

enum class Phase { IDLE, WAIT, MAP_ON, GAP, STORE_ON };
Phase g_phase = Phase::IDLE;
float g_left_s = 0.0f;        // WAIT, GAP: seconds to go
int g_left_frames = 0;        // MAP_ON, STORE_ON: frames to go
const char* g_why = "";       // the reason of the refresh that is waiting or running
bool g_again = false;         // asked for again while one was running: one more when it ends
float g_again_delay = 0.0f;
const char* g_again_why = "";

int g_mode = settings::LIGHTFRESH_MODE;
float g_since_check = 0.0f;
bool g_had_pawn = false;
bool g_have_pos = false;
ue::Vec3 g_pos;
float g_second_in = -1.0f;    // after a load or a jump: seconds until the second refresh (the world goes on loading); < 0 none
const char* g_second_why = "";
int g_levels = -1;            // how many parts of the world were loaded at the last look
float g_stream_quiet = 0.0f;  // seconds since the last refresh asked for by a part loading
int g_bounce_on = -1;         // the bounce light as last seen (-1 not seen yet)
int g_done = 0;
bool g_store_only = false;   // b064: this refresh skipped the map (both eyes share one)
// b065: the game's load screen ("PRESS ANY BUTTON TO PLAY") stays up with the player already there; refreshes behind it did
// nothing (play began with both eyes dark). While it is up nothing waiting starts; the load's refreshes run when it goes.
bool g_screen_held = false;   // the load screen is up
float g_screen_s = 0.0f;      // seconds it has been up (counted at the 1 s looks)
int g_lists = 0;              // widget lists logged this run
bool g_class_said = false;    // "class not known" said once

int read_mode() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_lightfresh.txt";
    FILE* f = nullptr; int m = settings::LIGHTFRESH_MODE;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        int a = 0; if (fscanf_s(f, "%d", &a) == 1 && a >= 0 && a <= 2) m = a;
        fclose(f);
    }
    return m;
}

bool put(const wchar_t* name, float value) {
    auto* cm = API::get()->get_console_manager();
    auto* v = cm != nullptr ? cm->find_variable(name) : nullptr;
    if (v == nullptr) return false;
    if (std::fabs(v->get_float() - value) > 0.001f) v->set(value);
    return true;
}

// 1 on, 0 off, -1 not readable
int bounce_now() {
    auto* cm = API::get()->get_console_manager();
    auto* v = cm != nullptr ? cm->find_variable(BOUNCE_CVAR) : nullptr;
    if (v == nullptr) return -1;
    return v->get_float() > 0.5f ? 1 : 0;
}

// how many parts of the world are loaded (the world's Levels list), or -1
int levels_now() {
    API::UObject* engine = reinterpret_cast<API::UObject*>(API::get()->get_engine());
    auto** vp = ue::prop<API::UObject*>(engine, L"GameViewport");
    if (vp == nullptr || *vp == nullptr) return -1;
    auto** world = ue::prop<API::UObject*>(*vp, L"World");
    if (world == nullptr || *world == nullptr) return -1;
    Array* levels = ue::prop<Array>(*world, L"Levels");
    return levels != nullptr ? levels->num : -1;
}

// the game's load screen: 1 on the screen, 0 not, -1 its class is not known to the engine
int load_screen_up() {
    auto* cls = ue::find_class(settings::LOAD_SCREEN_WIDGET_CLASS);
    if (cls == nullptr) return -1;
    for (auto* w : cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(w)) continue;
        bool in = false, vis = false;   // in the viewport AND visible: a widget can linger in the viewport hidden (the pause menu did, b055)
        if (ue::call_ret(w, L"IsInViewport", {}, in) && in && ue::call_ret(w, L"IsVisible", {}, vis) && vis) return 1;
    }
    return 0;
}

// one line naming the widget classes on the screen at a load (the first 8 loads of a run): the evidence for the class above
void list_widgets() {
    if (++g_lists > 8) return;
    auto* cls = ue::find_class(L"Class /Script/UMG.UserWidget");
    if (cls == nullptr) return;
    std::string line; int n = 0, seen = 0;
    for (auto* w : cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(w)) continue;
        bool in = false;
        if (!ue::call_ret(w, L"IsInViewport", {}, in) || !in) continue;
        ++seen;
        if (n >= settings::LIGHTFRESH_WIDGET_LIST_MAX) continue;
        std::string c = ue::name_of(reinterpret_cast<API::UObject*>(w->get_class()));
        const size_t dot = c.rfind('.');
        if (dot != std::string::npos) c = c.substr(dot + 1);
        if (("," + line + ",").find("," + c + ",") != std::string::npos) continue;
        line += (n++ ? "," : "") + c;
    }
    LOGI("%s lightfresh: at this load %d widget(s) on the screen: %s", TAG, seen, line.empty() ? "none" : line.c_str());
}

// a refresh in `delay` seconds; one already waiting keeps the earlier time, one running is followed by another
void ask(float delay, const char* why) {
    if (g_phase == Phase::IDLE) { g_phase = Phase::WAIT; g_left_s = delay; g_why = why; return; }
    if (g_phase == Phase::WAIT) { if (delay < g_left_s) { g_left_s = delay; g_why = why; } return; }
    g_again = true; g_again_delay = delay; g_again_why = why;
}

void stand_down() {   // both switches off, nothing waiting
    put(MAP_CVAR, 0.0f); put(STORE_CVAR, 0.0f);
    g_phase = Phase::IDLE; g_again = false; g_second_in = -1.0f;
    g_screen_held = false; g_screen_s = 0.0f;
}

// b065: a look at the load screen. Up: anything waiting is held (a refresh behind it does nothing). Gone after being up:
// the load's two refreshes from now. Its class unknown: refreshes go by time, as up to b064.
void screen_look(float since_last) {
    if (g_class_said) return;   // not known at a load = never will be (a native class): a failed lookup walks every object (~85 ms, ue.cpp), so it is not asked again
    const int s = load_screen_up();
    if (s < 0) {
        if (!g_class_said) { g_class_said = true; LOGI("%s lightfresh: the load screen's class is not known to the engine: the after-load refreshes go by time (as up to b064)", TAG); }
        g_screen_held = false;
        return;
    }
    if (s == 1) {
        if (g_screen_held) {
            g_screen_s += since_last;
            if (g_screen_s < settings::LIGHTFRESH_SCREEN_MAX_HOLD_S) return;
            LOGI("%s lightfresh: the load screen has been up %.0f s: let go by time (the class may not be the press screen, or it stays up hidden)", TAG, g_screen_s);
            g_screen_s = -1e9f;   // not held again until it has gone once
            g_screen_held = false;
            ask(0.0f, "the load screen was held too long");
            return;
        }
        if (g_screen_s < 0.0f) return;   // let go by time and still up: wait for it to go
        g_screen_held = true; g_screen_s = 0.0f;
        g_second_in = -1.0f;
        if (g_phase == Phase::WAIT) g_phase = Phase::IDLE;   // asked again when the screen goes
        g_again = false;
        LOGI("%s lightfresh: the load screen is up with the player there: the refreshes wait for it to go", TAG);
        return;
    }
    if (g_screen_s < 0.0f) { g_screen_s = 0.0f; return; }   // gone after a let-go by time: armed again, the refresh already ran
    if (!g_screen_held) return;
    g_screen_held = false;
    LOGI("%s lightfresh: the load screen went away after about %.0f s: both eyes' light refreshed in %.0f s and again %.0f s later", TAG,
         g_screen_s, settings::LIGHTFRESH_AFTER_LOAD_S, settings::LIGHTFRESH_SECOND_S);
    if (g_phase == Phase::WAIT) g_phase = Phase::IDLE;   // whatever was held: the fresh timing below replaces it
    ask(settings::LIGHTFRESH_AFTER_LOAD_S, "the load screen went away");
    g_second_in = settings::LIGHTFRESH_SECOND_S; g_second_why = "the world settled after the load screen";
}

void run(float delta) {
    switch (g_phase) {
    case Phase::IDLE: break;
    case Phase::WAIT:
        if (g_screen_held) break;   // b065: behind the load screen a refresh does nothing
        g_left_s -= delta;
        if (g_left_s > 0.0f) break;
        if (bounce_now() == 0) { g_phase = Phase::IDLE; break; }   // the bounce light is off here: nothing reads the stores; its switching on asks again
        if (settings::LIGHTFRESH_STORE_ONLY_WHEN_SHARED && lightshare::shared()) {   // one map, kept up to date once a frame: only the stores
            if (!put(STORE_CVAR, 1.0f)) { g_phase = Phase::IDLE; break; }
            g_phase = Phase::STORE_ON; g_left_frames = settings::LIGHTFRESH_STORE_FRAMES; g_store_only = true;
            break;
        }
        g_store_only = false;
        if (!put(MAP_CVAR, 1.0f)) { g_phase = Phase::IDLE; break; }
        g_phase = Phase::MAP_ON; g_left_frames = settings::LIGHTFRESH_MAP_FRAMES;
        break;
    case Phase::MAP_ON:
        if (--g_left_frames > 0) break;
        put(MAP_CVAR, 0.0f);
        g_phase = Phase::GAP; g_left_s = settings::LIGHTFRESH_GAP_S;
        break;
    case Phase::GAP:
        g_left_s -= delta;
        if (g_left_s > 0.0f) break;
        put(STORE_CVAR, 1.0f);
        g_phase = Phase::STORE_ON; g_left_frames = settings::LIGHTFRESH_STORE_FRAMES;
        break;
    case Phase::STORE_ON:
        if (--g_left_frames > 0) break;
        put(STORE_CVAR, 0.0f);
        g_phase = Phase::IDLE;
        ++g_done;
        if (g_done <= 400) LOGI("%s lightfresh: both eyes' light stores refreshed (%s)%s, %d this run", TAG, g_why, g_store_only ? ", the store only (one shared map)" : "", g_done);
        if (g_again) { g_again = false; ask(g_again_delay, g_again_why); }
        break;
    }
}
} // namespace

void request(float delay, const char* why) { if (g_mode != 0) ask(delay, why); }

void tick(float delta) {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) {   // the menu, a load
        if (g_had_pawn || g_phase != Phase::IDLE) stand_down();
        g_had_pawn = false; g_have_pos = false; g_levels = -1; g_bounce_on = -1;
        return;
    }
    g_since_check += delta;
    g_stream_quiet += delta;
    const bool check = g_since_check >= settings::LIGHTFRESH_CHECK_S;
    if (check) {
        g_since_check = 0.0f;
        const int mode = read_mode();
        if (mode != g_mode) { g_mode = mode; LOGI("%s lightfresh: sh2vr_lightfresh.txt says %d (0 never, 1 loads and jumps, 2 also parts of the world loading)", TAG, mode); }
    }
    if (g_mode == 0) { if (g_phase != Phase::IDLE) stand_down(); g_had_pawn = true; return; }

    // 1. a load: the pawn is there again
    if (!g_had_pawn) {
        g_had_pawn = true;
        ask(settings::LIGHTFRESH_AFTER_LOAD_S, "after a load");
        g_second_in = settings::LIGHTFRESH_SECOND_S; g_second_why = "the world settled after a load";
        if (settings::LIGHTFRESH_WAIT_FOR_LOAD_SCREEN) { list_widgets(); screen_look(0.0f); }   // b065: held at once if the load screen is up
    }
    if (g_second_in >= 0.0f) {
        g_second_in -= delta;
        if (g_second_in < 0.0f) ask(0.0f, g_second_why);
    }

    // 2. a big jump of the player in one frame (a cut, a door to another place, a respawn)
    ue::Vec3 pos;
    if (ue::call_ret(pawn, L"K2_GetActorLocation", {}, pos)) {
        if (g_have_pos) {
            const double dx = pos.x - g_pos.x, dy = pos.y - g_pos.y, dz = pos.z - g_pos.z;
            if (dx * dx + dy * dy + dz * dz > static_cast<double>(settings::LIGHTFRESH_JUMP_CM) * settings::LIGHTFRESH_JUMP_CM)
            {   // and once more when the new place has finished arriving: the first alone left one eye behind (3 of 3, 2026-12-05)
                ask(settings::LIGHTFRESH_AFTER_JUMP_S, "a big jump");
                g_second_in = settings::LIGHTFRESH_JUMP_SECOND_S; g_second_why = "the world settled after a jump";
            }
        }
        g_pos = pos; g_have_pos = true;
    }

    if (check) {
        // 2b. the load screen ("PRESS ANY BUTTON TO PLAY") up or gone (b065)
        if (settings::LIGHTFRESH_WAIT_FOR_LOAD_SCREEN) screen_look(settings::LIGHTFRESH_CHECK_S);
        // 3. the bounce light switched on by place (bounce.cpp): its stores start from nothing
        const int b = bounce_now();
        if (b == 1 && g_bounce_on == 0) ask(settings::LIGHTFRESH_AFTER_JUMP_S, "the bounce light came on");
        if (b >= 0) g_bounce_on = b;
        // 4. a part of the world loaded or unloaded
        const int n = levels_now();
        if (n >= 0 && g_levels < 0) g_levels = n;
        else if (n >= 0 && n != g_levels) {
            if (g_mode < 2) g_levels = n;
            else if (g_stream_quiet >= settings::LIGHTFRESH_STREAM_QUIET_S) {   // inside the quiet time the change is kept for later
                g_levels = n; g_stream_quiet = 0.0f;
                ask(settings::LIGHTFRESH_AFTER_STREAM_S, "a part of the world loaded");
            }
        }
    }
    run(delta);
}

} // namespace sh2vr::lightfresh
