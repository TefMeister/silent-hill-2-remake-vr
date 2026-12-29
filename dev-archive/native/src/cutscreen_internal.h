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
extern API::UObject* g_playing_cp;   // the last cutscene player found playing
int move_ignored();                  // 1 the player cannot move, 0 he can, -1 could not ask
bool sequence_left(double& left);
void trace(float dt, bool flag);

// cutevents.cpp
extern bool g_ev_start_black, g_ev_freeze, g_ev_end_black, g_ev_now, g_ev_stopped, g_ev_goes_on;
extern API::UObject* g_ev_player;
extern double g_ev_clock;
void hook_events();

// cutfade.cpp (b198): this frame's darkness, set in the tick and put back at the last step before the view is drawn
bool manual_fade(float amount);   // this dark now; a timed fade under way ends
bool manual_black();
bool darken(float amount);        // at least this dark; a timed fade under way goes on
bool camera_fade(float from, float to, float seconds, bool hold);   // over some seconds; hold = stays there
int black_frames();               // b216: fully dark frames running up to now
bool fade_running();              // a timed fade is under way or holds its last darkness
void hold_report(const char* which);   // one line: was the black touched by the game?
void note_game_fade();
void new_cutscene();
void end_colour();
bool start_fade_in(float seconds); // b216: the picture in at a cutscene's start: from black, or through the game's own light colour where it had one under our black

// cutskip.cpp (b198)
void skip_dim(float delta);
float skip_dark();
void skip_over(const char* how);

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
