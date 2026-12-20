// cutscreen_internal.h -- what the cutscreen files share (split move-only from cutscreen.cpp, 2026-12-20; tag
// pre-split-2026-12-20). Not for other modules: they use cutscreen.h.
#pragma once

#include <atomic>
#include <string>

#include <windows.h>

#include "common.h"
#include "uevr/API.hpp"

namespace sh2vr::cutscreen {

constexpr const char* KEY_FLAT = "VR_2DScreenMode";
constexpr const char* KEY_FOLLOW = "UI_FollowView";
constexpr const char* KEY_SIZE = "UI_Size";
constexpr const char* KEY_DISTANCE = "UI_Distance";

// cutscreen.cpp
extern bool g_flat;
extern std::atomic<bool> g_busy;
extern int g_said;
bool dev_forced();
bool in_cutscene();
enum class Fade { Idle, ToBlack, Holding, Early, StartBlack, Freeze };   // Freeze (b122): the last gameplay frame held, fading to black; Early (b118): black before the sequence's end, waiting for the game; StartBlack (b119): black from the camera cut, waiting for the flat screen
extern Fade g_fade;
bool fade_wanted();

// cutwatch.cpp
extern bool g_settling;
extern float g_settle_s;
extern int g_settle_still;
extern double g_settle_first, g_settle_travel;
bool camera_at_rest(float dt);
int cutscene_playing();
bool sequence_left(double& left);
void trace(float dt, bool flag);

// cutevents.cpp
extern bool g_ev_start_black, g_ev_freeze, g_ev_end_black, g_ev_now, g_ev_stopped, g_ev_goes_on;
extern API::UObject* g_ev_player;
extern double g_ev_clock;
bool manual_fade(float amount);
bool manual_black();
void hook_events();

// cutfreeze.cpp
extern bool g_fz_world_paused;
extern float g_fz_t;
extern ULONGLONG g_fz_start_ms;
extern float g_fz_unpause_retry;
bool fz_say();
int lastframe_wanted();
bool view_to(API::UObject* target);
bool world_pause(bool on);
bool freeze_begin(API::UObject* cine);
void freeze_hold();
void freeze_end(bool to_cutscene);

} // namespace sh2vr::cutscreen
