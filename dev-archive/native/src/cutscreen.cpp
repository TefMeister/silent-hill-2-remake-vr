// cutscreen.cpp -- see cutscreen.h.
// 2026-11-12, first run: setting VR_2DScreenMode from the engine tick (the game thread) the moment the opening cutscene
// began killed the game (access violation in the game under a UEVRBackend frame) [verified-live 2026-11-12, n=1]; the
// pack's own set_2D_mode carries the line "do not execute in game thread". The settings are now written by a short
// thread of our own, never from the tick.
#include "cutscreen.h"

#include <cmath>

#include <windows.h>

#include <atomic>
#include <string>
#include <thread>

#include "bridge.h"
#include "common.h"
#include "firstperson.h"
#include "realcam.h"
#include "settings.h"
#include "shadows.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::cutscreen {

namespace {
constexpr const char* KEY_FLAT = "VR_2DScreenMode";
constexpr const char* KEY_FOLLOW = "UI_FollowView";
constexpr const char* KEY_SIZE = "UI_Size";
constexpr const char* KEY_DISTANCE = "UI_Distance";
float g_since = 0.0f;
bool g_flat = false;                 // the flat screen is on by our doing
std::atomic<bool> g_busy{false};     // the writer thread is at work
std::string g_follow, g_size, g_distance;   // what the screen's settings held before the cutscene
int g_said = 0;

// dev: a file named sh2vr_flat.txt in the profile forces the flat screen on in play (to try the injector's settings
// against the flat mode without waiting for a cutscene); looked for once a second, no file = nothing.
bool dev_forced() {
    static float since = 1.0f;
    static bool forced = false;
    since += settings::CUTSCENE_CHECK_S;
    if (since >= 1.0f) {
        since = 0.0f;
        const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_flat.txt";
        forced = GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
    }
    return forced;
}

bool in_cutscene() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return false;
    if (dev_forced()) return true;
    API::UObject* statics = ue::cdo(L"Class /Script/SHProto.SHCharacterStatics");
    if (statics == nullptr) return false;
    bool in = false;
    if (!ue::call_ret(statics, L"IsCharacterInCutscene", {ue::Arg(pawn)}, in)) return false;
    return in;
}

std::string num(float v) { return std::to_string(v); }

// Off the game thread: the screen's place first (a big screen that stays put, in front after a recentre), then the mode.
void write(bool on, std::string follow, std::string size, std::string distance) {
    std::thread([on, follow, size, distance] {
        auto* vr = API::get()->param()->vr;
        if (on) {
            vr->set_mod_value(KEY_FOLLOW, "false");
            vr->set_mod_value(KEY_SIZE, num(settings::CUTSCENE_SCREEN_SIZE).c_str());
            vr->set_mod_value(KEY_DISTANCE, num(settings::CUTSCENE_SCREEN_DISTANCE).c_str());
            vr->recenter_view();
            vr->set_mod_value(KEY_FLAT, "true");
            realcam::set_active(true);
        } else {
            realcam::set_active(false);
            vr->set_mod_value(KEY_FLAT, "false");
            vr->set_mod_value(KEY_FOLLOW, follow.c_str());
            vr->set_mod_value(KEY_SIZE, size.c_str());
            vr->set_mod_value(KEY_DISTANCE, distance.c_str());
        }
        g_busy.store(false);
    }).detach();
}
} // namespace

bool active() { return g_flat; }


namespace {
// 2026-12-04, b057 (Tefa's two pictures of 2026-12-04 01:17: "double vision comes back with some flickering neon
// lights"): in them a flat, darker copy of the game's picture lies over the menu layer's rectangle (it ends in a
// straight edge at the right, the 3D picture goes on beyond it), with the syringe hint and the red hurt edge showing.
// Not reproduced on the simulator. This writes down, with the time, every change of the things that can put a flat
// picture or a dark sheet on that layer, so the next time he says "now" the log says which one moved:
// the injector's flat-screen switch and the menu layer's settings (whoever changed them), the game's "in a cutscene"
// answer, and the player's health crossing the hurt effect's range.
std::string g_w_flat, g_w_follow, g_w_size, g_w_dist;
int g_w_cut = -1, g_w_said = 0;
void watch() {
    if (g_w_said >= 400) return;
    const std::string flat = API::VR::get_mod_value<std::string>(KEY_FLAT), follow = API::VR::get_mod_value<std::string>(KEY_FOLLOW);
    const std::string size = API::VR::get_mod_value<std::string>(KEY_SIZE), dist = API::VR::get_mod_value<std::string>(KEY_DISTANCE);
    if (flat != g_w_flat || follow != g_w_follow || size != g_w_size || dist != g_w_dist) {
        if (!g_w_flat.empty()) { ++g_w_said; LOGI("%s watch: the menu layer changed: flat screen %s -> %s, follows the head %s -> %s, size %s -> %s, distance %s -> %s%s", TAG, g_w_flat.c_str(), flat.c_str(), g_w_follow.c_str(), follow.c_str(), g_w_size.c_str(), size.c_str(), g_w_dist.c_str(), dist.c_str(), g_busy.load() ? " (our cutscene screen at work)" : " (our cutscene screen was not at work)"); }
        g_w_flat = flat; g_w_follow = follow; g_w_size = size; g_w_dist = dist;
    }
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return;
    API::UObject* statics = ue::cdo(L"Class /Script/SHProto.SHCharacterStatics");
    bool in = false;
    const int cut = (statics != nullptr && ue::call_ret(statics, L"IsCharacterInCutscene", {ue::Arg(pawn)}, in) && in) ? 1 : 0;
    if (cut != g_w_cut) { if (g_w_cut >= 0) { ++g_w_said; LOGI("%s watch: the game says the player is %s a cutscene", TAG, cut ? "IN" : "out of"); } g_w_cut = cut; }
    // the pawn's health component, by its native class (the pawn has no property of that name to read it from)
    API::UObject* health = nullptr;
    if (auto* hc = ue::find_class(L"Class /Script/SHProto.SHCharacterPlayHealthComponent"))
        for (auto* o : hc->get_objects_matching<API::UObject>(false)) { API::UObject* owner = nullptr; if (ue::alive(o) && ue::call_ret(o, L"GetOwner", {}, owner) && owner == pawn) { health = o; break; } }
    static int said_found = 0;
    if (said_found == 0) { said_found = 1; LOGI("%s watch: the player's health component %s", TAG, health != nullptr ? "found" : "NOT found (no health lines)"); }
    float hp = 100.0f;
    static float last_hp = -1000.0f;
    // read from the component's own field: the game's GetHealthValue called from here gave nothing usable (seen live: 15 by the connector, no line from us)
    const float* hv = health != nullptr ? ue::prop<float>(health, L"HealthValue") : nullptr;
    if (hv != nullptr) hp = *hv;
    if (hv != nullptr && (hp - last_hp >= 10.0f || last_hp - hp >= 10.0f)) {
        if (last_hp > -999.0f) { ++g_w_said; LOGI("%s watch: health %.0f (was %.0f)%s", TAG, hp, last_hp, hp < 25.0f ? ": badly hurt, the game's red hurt effect at its strongest" : ""); }
        last_hp = hp;
    }
}
} // namespace

// b075: the flat screen waits for the game's camera to come to rest. When a cutscene ends the game brings its camera
// back to James over a moment; with the flat screen already off, that glide was the wearer's own view ("i think the
// game took over my camera again", Tefa worn, 2026-12-09; "you need to see the end of a cutscene"). Measured here each
// look: where the game's camera is against James; at rest = it moved under CUTSCENE_SETTLE_CM against him for two
// looks running, or CUTSCENE_SETTLE_MAX_S has passed. The log says how far it travelled and how long it took.
bool g_settling = false;
float g_settle_s = 0.0f;
int g_settle_still = 0;
double g_settle_first = -1.0, g_settle_travel = 0.0;
ue::Vec3 g_settle_last{};
bool camera_at_rest(float dt) {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    ue::Vec3 c{}, j{};
    if (pawn == nullptr || cm == nullptr || !ue::alive(*cm) || !ue::call_ret(*cm, L"GetCameraLocation", {}, c) || !ue::call_ret(pawn, L"K2_GetActorLocation", {}, j)) return true;
    const ue::Vec3 off{c.x - j.x, c.y - j.y, c.z - j.z};
    g_settle_s += dt;
    if (g_settle_first < 0.0) { g_settle_first = std::sqrt(off.x * off.x + off.y * off.y + off.z * off.z); g_settle_last = off; return false; }
    const double dx = off.x - g_settle_last.x, dy = off.y - g_settle_last.y, dz = off.z - g_settle_last.z, moved = std::sqrt(dx * dx + dy * dy + dz * dz);
    g_settle_last = off; g_settle_travel += moved;
    g_settle_still = moved < settings::CUTSCENE_SETTLE_CM ? g_settle_still + 1 : 0;
    // near him, or it has made its jump back (the headset's own place in the room is part of this distance, so "near" alone may never come)
    const bool near_him = std::sqrt(off.x * off.x + off.y * off.y) < settings::CUTSCENE_NEAR_CM || std::sqrt(off.x * off.x + off.y * off.y + off.z * off.z) < g_settle_first - settings::CUTSCENE_JUMP_CM;
    // b116 (SH2-078): with James holding the view a still camera is at rest wherever it stands (the opening's end:
    // 140 cm behind him and still, the 2 s wait ran out every time) [verified-live 2026-12-19, n=1]
    const bool rest = (g_settle_still >= 2 && (near_him || firstperson::view_is_player())) || g_settle_s >= settings::CUTSCENE_SETTLE_MAX_S;
    if (rest && g_said < 40) { ++g_said; LOGI("%s cutscreen: the game's camera came to rest %.1f s after the cutscene (%.0f cm from James at its end, it travelled %.0f cm against him since, now %.0f cm from him%s): the flat screen goes off now", TAG, g_settle_s, g_settle_first, g_settle_travel, std::sqrt(off.x * off.x + off.y * off.y + off.z * off.z), g_settle_still >= 2 && near_him ? "" : g_settle_still >= 2 ? "; still, James holds the view" : "; NOT at rest near him, the wait ran out"); }
    return rest;
}

// b118 (SH2-078, Tefa 2026-12-19 on b117: "judging by what i saw on the monitor, the 2d view to VR starts more than 5
// seconds too early"): James gets the view back before the cutscene's picture ends, so the view alone is not the end.
// The game's own cutscene players (class /Script/Cutscenes.CutscenePlayer) say IsPlaying: any of them = still on.
// -1 = none found.
API::UObject* g_playing_cp = nullptr;   // the last cutscene player found playing
int cutscene_playing() {
    static API::UClass* cls = nullptr;
    if (cls == nullptr) cls = ue::find_class(L"Class /Script/Cutscenes.CutscenePlayer");
    if (cls == nullptr) return -1;
    int found = 0;
    for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(o)) continue;
        bool on = false;
        if (!ue::call_ret(o, L"IsPlaying", {}, on)) continue;
        ++found;
        if (on) { g_playing_cp = o; return 1; }
    }
    return found > 0 ? 0 : -1;
}

// b119: seconds left in the playing cutscene's sequence (its LevelSequenceActor's SequencePlayer: GetEndTime minus
// GetCurrentTime, each an FQualifiedFrameTime = frame, sub-frame, rate). False when it cannot be read.
struct QualifiedFrameTime { int32_t frame; float sub; int32_t num; int32_t den; };
static_assert(sizeof(QualifiedFrameTime) == 16);
bool sequence_left(double& left) {
    if (cutscene_playing() != 1 || !ue::alive(g_playing_cp)) return false;
    auto** actor = ue::prop<API::UObject*>(g_playing_cp, L"LevelSequenceActor");
    if (actor == nullptr || !ue::alive(*actor)) return false;
    auto** sp = ue::prop<API::UObject*>(*actor, L"SequencePlayer");
    if (sp == nullptr || !ue::alive(*sp)) return false;
    QualifiedFrameTime now{}, end{};
    if (!ue::call_ret(*sp, L"GetCurrentTime", {}, now) || !ue::call_ret(*sp, L"GetEndTime", {}, end)) return false;
    if (now.num <= 0 || now.den <= 0) return false;
    left = ((double)end.frame - (double)now.frame - (double)now.sub) * (double)now.den / (double)now.num;
    return true;
}

// b118: two more answers for the trace: the controller's IsMoveInputIgnored, and whether James's own mesh plays a
// scripted move (AnimInstance.IsAnyMontagePlaying). -1 = could not ask.
int move_ignored() {
    API::UObject* pc = API::get()->get_player_controller(0);
    bool v = false;
    return pc != nullptr && ue::call_ret(pc, L"IsMoveInputIgnored", {}, v) ? (v ? 1 : 0) : -1;
}
int james_montage() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    auto** mesh = pawn != nullptr ? ue::prop<API::UObject*>(pawn, L"Mesh") : nullptr;
    if (mesh == nullptr || !ue::alive(*mesh)) return -1;
    API::UObject* ai = nullptr;
    if (!ue::call_ret(*mesh, L"GetAnimInstance", {}, ai) || !ue::alive(ai)) return -1;
    bool v = false;
    return ue::call_ret(ai, L"IsAnyMontagePlaying", {}, v) ? (v ? 1 : 0) : -1;
}

// b115 (row SH2-078, Tefa 2026-12-19: "the cutscene end also ends with the game playing in 2d for a few seconds, with
// default weapon holding like in flat game"): a line whenever one of these changes, from a cutscene's start until
// CUTSCENE_TRACE_AFTER_S after the game's flag drops: the game's flag, who holds the view, James's own input mode
// (the pack's second cutscene switch reads it), the injector's flat screen, ours. The time is from the flag's last change.
int g_t_flag = -1, g_t_mode = -2, g_t_ours = -1, g_t_said = 0, g_t_play = -2, g_t_ign = -2, g_t_mont = -2;
std::string g_t_holder, g_t_flat;
float g_t_since = 0.0f, g_t_after = -1.0f;
void trace(float dt, bool flag) {
    if (g_t_said >= 600) return;
    g_t_since += dt;
    if (flag) g_t_after = 0.0f;
    else if (g_t_after >= 0.0f) { g_t_after += dt; if (g_t_after > settings::CUTSCENE_TRACE_AFTER_S) g_t_after = -1.0f; }
    const int f = flag ? 1 : 0;
    if (f != g_t_flag) g_t_since = 0.0f;
    if (g_t_after < 0.0f && f == g_t_flag) return;   // not around a cutscene
    int mode = -1;
    uint8_t m = 0;
    if (API::UObject* pawn = API::get()->get_local_pawn(0); pawn != nullptr && ue::call_ret(pawn, L"GetGameplayInputMode", {}, m)) mode = m;
    const std::string holder = firstperson::view_holder();
    const std::string flat = API::VR::get_mod_value<std::string>(KEY_FLAT);
    const int ours = g_flat ? 1 : 0;
    const int play = cutscene_playing(), ign = move_ignored(), mont = james_montage();
    if (f == g_t_flag && mode == g_t_mode && holder == g_t_holder && flat == g_t_flat && ours == g_t_ours && play == g_t_play && ign == g_t_ign && mont == g_t_mont) return;
    ++g_t_said;
    LOGI("%s cuttrace: +%.2f s since the flag became %d | the game's cutscene flag %d | the view held by %s%s | James's input mode %d | the injector's flat screen %s | ours %d | a cutscene player playing %d | move input ignored %d | James in a scripted move %d%s",
         TAG, g_t_since, f, f, holder.c_str(), firstperson::view_is_player() ? " (James)" : "", mode, flat.substr(0, 5).c_str(), ours, play, ign, mont, g_busy.load() ? " (switching)" : "");
    g_t_flag = f; g_t_mode = mode; g_t_holder = holder; g_t_flat = flat; g_t_ours = ours; g_t_play = play; g_t_ign = ign; g_t_mont = mont;
}
int g_player_looks = 0;
bool g_lag_said = false;

// b117 (SH2-078): the fade around the switch. The game's own camera fade (PlayerCameraManager.StartCameraFade, as the
// pack's fadeCamera does), so it lies in the game's picture: black in both eyes and on the flat screen alike.
enum class Fade { Idle, ToBlack, Holding, Early, StartBlack, Freeze };   // Freeze (b122): the last gameplay frame held, fading to black; Early (b118): black before the sequence's end, waiting for the game; StartBlack (b119): black from the camera cut, waiting for the flat screen
bool g_early_used = false;   // one early black per cutscene
Fade g_fade = Fade::Idle;
float g_fade_t = 0.0f;
bool g_fade_to = false;   // the switch waiting for the black: true = flat on
bool fade_wanted() {
    if (!settings::CUTSCENE_FADE) return false;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_nofade.txt";
    return GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES;
}
bool camera_fade(float from, float to, float seconds, bool hold) {
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    if (cm == nullptr || !ue::alive(*cm)) return false;
    return ue::call(*cm, L"StartCameraFade", {ue::Arg(from), ue::Arg(to), ue::Arg(seconds), ue::Arg(ue::Color{0.0f, 0.0f, 0.0f, 1.0f}), ue::Arg(false), ue::Arg(hold)});
}
void switch_now(bool want) {
    if (g_said < 40) { ++g_said; LOGI("%s cutscreen: cutscene %s, flat screen going %s", TAG, want ? "began" : "ended", want ? "on" : "off"); }
    g_flat = want;
    g_busy.store(true);
    write(want, g_follow, g_size, g_distance);
}

// ---- b119 (SH2-078): the cutscene player's own events --------------------------------------------------------------
// ACutscenePlayer binds its own native handlers to its sequence player's events with AddDynamic (the exe names them:
// "&ACutscenePlayer::OnLevelSequenceCameraCut", ...Play, ...Pause, ...Stop, ...Finished; and the skip widget's
// "&UCutsceneSkipWidget::OnSkipedFadeOutAnim") [inferred-static 2026-12-19, the exe's strings]. A dynamic delegate calls
// its handlers through ProcessEvent, so UEVR's function hook sees each one on the game thread, in the tick where it
// happens, before that frame is drawn. The hooks only set black and note the time; the switch itself stays in tick()
// and on our own thread (setting the flat screen from the game thread killed the game, 2026-11-12).
struct Ev { const wchar_t* cls; const wchar_t* fn; const char* say; };
const Ev EVENTS[] = {
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequenceCameraCut", "camera cut"},
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequencePlay", "play"},
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequencePause", "pause"},
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequenceStop", "stop"},
    {L"Class /Script/Cutscenes.CutscenePlayer", L"OnLevelSequenceFinished", "finished"},
    {L"Class /Script/Cutscenes.CutsceneSkipWidget", L"OnSkipedFadeOutAnim", "the skip's fade-out ended"},
};
constexpr size_t N_EVENTS = sizeof(EVENTS) / sizeof(EVENTS[0]);
bool g_ev_hooked[N_EVENTS] = {};
int g_ev_tries = 0, g_ev_said = 0;
bool g_ev_start_black = false;   // a camera cut put the picture black and waits for the flat screen (tick: Fade::StartBlack)
bool g_ev_freeze = false;        // b122: a camera cut pinned the view on the last gameplay frame (tick: Fade::Freeze)
bool g_ev_end_black = false;     // Stop / Finished / the skip put it black while flat (tick: Fade::Early)
bool g_ev_now = false;           // something happened: the next tick looks at once, not after CUTSCENE_CHECK_S
bool g_ev_stopped = false;       // Stop / Finished came: a frozen sequence is not to be played on
bool g_ev_goes_on = false;       // a cutscene camera cut or a play while flat: a black before an end is lifted (the cutscene goes on: a sequence after a sequence)
API::UObject* g_ev_player = nullptr;   // the cutscene player of the last camera cut (for the pause switch)
double g_ev_clock = 0.0;               // seconds since the plugin started looking (the event lines' own clock)

bool manual_fade(float amount) {
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    if (cm == nullptr || !ue::alive(*cm)) return false;
    // SetManualCameraFade(FadeAmount, Color, bFadeAudio): set now, no animation, held until the next StartCameraFade.
    // b122: it writes the amount the view reads each frame, so it also works with the world paused (the engine's own
    // timed fade is moved on by the camera update, which a paused world skips [inferred, UE 5.1 source])
    return ue::call(*cm, L"SetManualCameraFade", {ue::Arg(amount), ue::Arg(ue::Color{0.0f, 0.0f, 0.0f, 1.0f}), ue::Arg(false)});
}
bool manual_black() { return manual_fade(1.0f); }

// ---- b122 (SH2-081): the last gameplay frame, frozen, a world to look around in --------------------------------------
// At the cutscene's first camera cut (before that frame is drawn) the camera manager still holds the last gameplay
// frame's place and direction [inferred, UE 5.1: the camera cache is written at the end of the world's tick, the cut
// comes in the sequence's evaluation before it]. James's own camera part is cut loose (the vaults' way, traversalview)
// and pinned there, and the view is handed back to James, so this frame and the following ones are drawn from the last
// gameplay spot whatever the cutscene does to him; the head stays free (the injector turns the view by the headset).
API::UObject* g_fz_cam = nullptr;      // James's camera part, cut loose
API::UObject* g_fz_cine = nullptr;     // the cutscene's camera actor, handed the view in the black
ue::Vec3 g_fz_rel{}; ue::Rot g_fz_relrot{};
ue::Vec3 g_fz_pin{};
bool g_fz_world_paused = false;
float g_fz_t = 0.0f;
// b123 (the reader's review of b122, 2026-12-19l): the view is checked every frame of the freeze, not only after the
// camera-cut handler; a proof line says who held the view and how far the drawn view was from the pin; the guard runs
// on the wall clock; an unpause that failed is retried; the camera part's return is read back.
// b124: the eye's base (before the head) kept every view outside a freeze, written back during one (on_pre_view)
std::atomic<bool> g_eye_hold{false};
double g_eye_pos[2][3] = {}, g_eye_rot[2][3] = {};
bool g_eye_have[2] = {false, false};
std::atomic<float> g_eye_moved{-1.0f};   // how far the eye would have gone without the hold (view 0, the first held view)
int g_fz_retakes = 0;
ULONGLONG g_fz_start_ms = 0;
float g_fz_unpause_retry = 0.0f;   // seconds left to retry an unpause that was refused
bool g_fz_proof[2] = {false, false};
bool in_move(API::UObject* pawn) {   // a vault, squeeze or crawl under way (traversalview.cpp's playing())
    auto** t = pawn != nullptr ? ue::prop<API::UObject*>(pawn, L"Traversal") : nullptr;
    if (t == nullptr || !ue::alive(*t)) return false;
    auto** cur = ue::prop<API::UObject*>(*t, L"CurrentlyPlayingTraversal");
    return cur != nullptr && *cur != nullptr && ue::alive(*cur);
}
int g_fz_said = 0;
bool fz_say() { return g_fz_said < 40 && ++g_fz_said > 0; }
int lastframe_wanted() {   // 0 off, 1 frozen world, 2 the world moving on; read at each call (only camera cuts call it)
    int mode = 0;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::CUTSCENE_LASTFRAME_FILE;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) { mode = 0; return mode; }
    int v = 1; if (fscanf_s(f, "%d", &v) != 1) v = 1;
    std::fclose(f);
    mode = v == 2 ? 2 : 1;
    return mode;
}
bool view_to(API::UObject* target) {
    API::UObject* pc = API::get()->get_player_controller(0);
    return pc != nullptr && ue::alive(target) && ue::call(pc, L"SetViewTargetWithBlend", {ue::Arg(target), ue::Arg(0.0f), ue::Arg((int32_t)0), ue::Arg(0.0f), ue::Arg(false)});
}
bool world_pause(bool on) {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* gs = ue::cdo(L"Class /Script/Engine.GameplayStatics");
    bool ok = false;
    if (pawn == nullptr || gs == nullptr || !ue::call_ret(gs, L"SetGamePaused", {ue::Arg(pawn), ue::Arg(on)}, ok)) return false;
    return ok;
}
// in the hook: pin the view; false = nothing done (the caller goes the b120 way: black at once)
bool freeze_begin(API::UObject* cine) {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    auto** c = pawn != nullptr ? ue::prop<API::UObject*>(pawn, L"Camera") : nullptr;
    ue::Vec3 at{}; ue::Rot rot{}; ue::Vec3 james{};
    if (in_move(pawn)) {   // the move's ride rewrites the camera part every frame, and its arm offset would be wrong after
        if (fz_say()) LOGI("%s cutfreeze: a vault, squeeze or crawl is under way: no freeze, black at once instead", TAG);
        return false;
    }
    if (cm == nullptr || !ue::alive(*cm) || c == nullptr || !ue::alive(*c) ||
        !ue::call_ret(*cm, L"GetCameraLocation", {}, at) || !ue::call_ret(*cm, L"GetCameraRotation", {}, rot)) {
        if (fz_say()) LOGW("%s cutfreeze: the last frame's camera or James's camera part could not be read: black at once instead", TAG);
        return false;
    }
    g_fz_cam = *c;
    if (auto* rel = ue::prop<ue::Vec3>(g_fz_cam, L"RelativeLocation")) g_fz_rel = *rel;
    if (auto* rr = ue::prop<ue::Rot>(g_fz_cam, L"RelativeRotation")) g_fz_relrot = *rr;
    const bool a = ue::call(g_fz_cam, L"SetAbsolute", {true, true, false});
    if (a) ue::call(g_fz_cam, L"K2_SetWorldLocationAndRotation", {at, rot, false});   // at once, in this tick (b074's lesson: never a frame at the origin)
    const bool v = a && view_to(pawn);
    ue::call_ret(pawn, L"K2_GetActorLocation", {}, james);
    const double dx = james.x - at.x, dy = james.y - at.y;
    if (fz_say()) LOGI("%s cutfreeze: the view pinned on the last gameplay frame at %.0f %.0f %.0f (pitch %.1f yaw %.1f; James now %.0f cm away across the ground: more than a step = the cutscene moved him); camera part cut loose %s, view handed back to James %s", TAG,
                       at.x, at.y, at.z, rot.pitch, rot.yaw, std::sqrt(dx * dx + dy * dy), a ? "made" : "REFUSED", v ? "made" : "REFUSED");
    if (!a || !v) { if (a) { if (auto* rel = ue::prop<ue::Vec3>(g_fz_cam, L"RelativeLocation")) *rel = g_fz_rel; ue::call(g_fz_cam, L"SetAbsolute", {false, false, false}); ue::call(g_fz_cam, L"K2_SetRelativeLocationAndRotation", {g_fz_rel, g_fz_relrot, false}); } g_fz_cam = nullptr; return false; }
    g_fz_cine = cine;
    g_fz_pin = at;
    g_eye_moved.store(-1.0f);
    g_eye_hold.store(g_eye_have[0]);   // b124: from the next view on, the eye stays where the player last saw from
    bridge::tell_lua("sh2vr_freeze", "1");   // b124: the pack takes it as a cutscene from this frame: the VR hands go at once
    if (fz_say()) LOGI("%s cutfreeze: the eye held where the player last saw from (%s)", TAG, g_eye_have[0] ? "kept" : "NOTHING KEPT: the eye follows the game");
    g_fz_retakes = 0; g_fz_proof[0] = g_fz_proof[1] = false;
    g_fz_start_ms = GetTickCount64();
    return true;
}
// b123: every frame of the freeze. The view back to James if anything took it (the play handler, a sequence track, a
// later tick), and twice a proof line: who holds the view, and how far the camera manager's view is from the pin.
void freeze_hold() {
    API::UObject* pc = API::get()->get_player_controller(0);
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* vt = nullptr;
    if (pc == nullptr || pawn == nullptr || !ue::call_ret(pc, L"GetViewTarget", {}, vt)) return;
    if (vt != pawn) {
        const bool v = view_to(pawn);
        if (++g_fz_retakes <= 3 && fz_say()) LOGI("%s cutfreeze: %.2f s, the view had gone to %s: back to James (%s; re-take %d)", TAG, g_fz_t, ue::name_of(vt).c_str(), v ? "made" : "REFUSED", g_fz_retakes);
    }
    const int k = g_fz_t < 0.1f ? -1 : (g_fz_t < 0.4f ? 0 : 1);
    if (k < 0 || g_fz_proof[k]) return;
    g_fz_proof[k] = true;
    auto** cm = ue::prop<API::UObject*>(pc, L"PlayerCameraManager");
    ue::Vec3 at{};
    if (cm == nullptr || !ue::alive(*cm) || !ue::call_ret(*cm, L"GetCameraLocation", {}, at)) return;
    const double dx = at.x - g_fz_pin.x, dy = at.y - g_fz_pin.y, dz = at.z - g_fz_pin.z;
    const float em = g_eye_moved.load();
    if (fz_say()) LOGI("%s cutfreeze: %.2f s PROOF: the view held by %s, the camera manager's view %.0f cm from the pin (%d re-take(s) so far); the eye held: %s, it would have jumped %.0f cm without the hold", TAG, g_fz_t, ue::name_of(vt == pawn ? pawn : vt).c_str(), std::sqrt(dx * dx + dy * dy + dz * dz), g_fz_retakes, g_eye_hold.load() ? "yes" : "NO", em < 0.0f ? -1.0 : (double)em);
}
// in black (or given up): the world on again, the camera part back on its arm (place first, tie second: b089), the
// view to the cutscene's camera
void freeze_end(bool to_cutscene) {
    if (g_fz_world_paused) {
        const bool ok = world_pause(false); g_fz_world_paused = false;
        if (!ok) g_fz_unpause_retry = settings::CUTSCENE_FREEZE_UNPAUSE_RETRY_S;   // b123: retried every frame (tick)
        if (fz_say()) LOGI("%s cutfreeze: the world on again (%s)", TAG, ok ? "made" : "REFUSED: retried every frame");
    }
    double off = -1.0;
    if (ue::alive(g_fz_cam)) {
        if (auto* rel = ue::prop<ue::Vec3>(g_fz_cam, L"RelativeLocation")) *rel = g_fz_rel;
        if (auto* rr = ue::prop<ue::Rot>(g_fz_cam, L"RelativeRotation")) *rr = g_fz_relrot;
        ue::call(g_fz_cam, L"SetAbsolute", {false, false, false});
        ue::call(g_fz_cam, L"K2_SetRelativeLocationAndRotation", {g_fz_rel, g_fz_relrot, false});
        if (auto* rel = ue::prop<ue::Vec3>(g_fz_cam, L"RelativeLocation")) {   // b123: read back
            const double dx = rel->x - g_fz_rel.x, dy = rel->y - g_fz_rel.y, dz = rel->z - g_fz_rel.z;
            off = std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    }
    if (fz_say()) LOGI("%s cutfreeze: the camera part's arm offset read back %s (%.0f cm from the one it had before the freeze)", TAG, off < 0.0 ? "UNREADABLE" : off < 1.0 ? "right" : "WRONG", off);
    g_fz_cam = nullptr;
    g_eye_hold.store(false);   // b124
    bridge::tell_lua("sh2vr_freeze", "0");
    const bool v = to_cutscene && view_to(g_fz_cine);
    if (fz_say()) LOGI("%s cutfreeze: %.2f s, the freeze ended (%s); the camera part back on its arm%s", TAG, g_fz_t, to_cutscene ? "in black" : "GIVEN UP or the cutscene stopped",
                       to_cutscene ? (v ? ", the view to the cutscene's camera" : ", the view to the cutscene's camera REFUSED (the camera is gone?)") : "");
    g_fz_cine = nullptr;
}

// The first parameter of a hooked function called through ProcessEvent. The hook is handed the FFrame (UE5: the
// FOutputDevice part 0x10, Node 0x10, Object 0x18, Code 0x20, Locals 0x28), and Locals holds the parameters. Node and
// Object are checked against what the hook was handed, so a different layout reads nothing rather than garbage.
API::UObject* first_object_param(API::UFunction* fn, API::UObject* obj, void* frame) {
    if (frame == nullptr) return nullptr;
    auto* f = static_cast<uint8_t*>(frame);
    if (*reinterpret_cast<void**>(f + 0x10) != (void*)fn || *reinterpret_cast<void**>(f + 0x18) != (void*)obj) return nullptr;
    uint8_t* locals = *reinterpret_cast<uint8_t**>(f + 0x28);
    if (locals == nullptr) return nullptr;
    API::UObject* o = *reinterpret_cast<API::UObject**>(locals);
    return ue::alive(o) ? o : nullptr;
}

size_t event_index(API::UFunction* fn) {
    for (size_t k = 0; k < N_EVENTS; ++k) {
        auto* cls = ue::find_class(EVENTS[k].cls);
        if (cls != nullptr && cls->find_function(EVENTS[k].fn) == fn) return k;
    }
    return N_EVENTS;
}

bool on_event_pre(API::UFunction* fn, API::UObject* obj, void* frame, void*) {
    const size_t k = event_index(fn);
    if (k >= N_EVENTS) return true;
    g_ev_now = true;
    std::string extra;
    if (k == 0) {   // the camera cut: black at once when it cuts to a camera that is not James's, and the flat screen is not on yet
        API::UObject* cam = first_object_param(fn, obj, frame);
        API::UObject* owner = nullptr;
        if (cam != nullptr) ue::call_ret(cam, L"GetOwner", {}, owner);
        API::UObject* pawn = API::get()->get_local_pawn(0);
        const bool cine = cam != nullptr && owner != nullptr && owner != pawn;
        extra = cam == nullptr ? " (the camera could not be read: nothing done)" : (" to " + ue::name_of(owner != nullptr ? owner : cam) + (cine ? "" : " (James: nothing done)"));
        if (cine && g_flat) g_ev_goes_on = true;
        if (cine && !g_flat && !g_ev_start_black && !g_ev_freeze && g_fade != Fade::Freeze && fade_wanted() && !dev_forced()) {
            if (g_fade == Fade::Idle && lastframe_wanted() != 0 && freeze_begin(owner)) {   // b123: only from idle   // b122: the last gameplay frame, frozen
                g_ev_freeze = true;
                g_ev_player = obj;
                extra += ": THE LAST GAMEPLAY FRAME HELD, a fade to black over it follows";
            } else if (manual_black()) {
                g_ev_start_black = true;
                g_ev_player = obj;
                extra += ": BLACK NOW, the flat screen follows";
            }
        }
    } else if (k == 1) {
        if (g_flat) g_ev_goes_on = true;
    } else if (k == 3 || k == 4 || k == 5) {
        if (k != 5) g_ev_stopped = true;   // a frozen sequence is not played on after this
        if (g_flat && !g_ev_end_black && g_fade != Fade::Holding && g_fade != Fade::ToBlack && fade_wanted() && manual_black()) {
            g_ev_end_black = true;   // the last frame, a stop or a skip, while flat: black at once
            extra = ": BLACK NOW, the flat screen goes off in it";
        }
    }
    if (g_ev_said < 200) { ++g_ev_said; LOGI("%s cutevent: %.2f s, %s (%s)%s | the game's flag %d | ours %d", TAG, g_ev_clock, EVENTS[k].say, ue::name_of(obj).c_str(), extra.c_str(), in_cutscene() ? 1 : 0, g_flat ? 1 : 0); }
    return true;   // the game's own handler runs as always
}

// b122: after the game's own camera-cut handler. If it handed the view to the cutscene's camera again while the last
// gameplay frame is to be held, the view goes back to James before this frame is drawn (else one cutscene frame shows).
void on_event_post(API::UFunction* fn, API::UObject*, void*, void*) {
    const size_t k = event_index(fn);
    // b124: the game's own handler of a stop, the finish or a skip may lift the black we set just before it (pre)
    if ((k == 3 || k == 4 || k == 5) && (g_ev_end_black || g_fade == Fade::Early || g_fade == Fade::Holding)) { manual_black(); return; }
    if (!g_ev_freeze || k != 0) return;
    API::UObject* pc = API::get()->get_player_controller(0);
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* vt = nullptr;
    if (pc == nullptr || pawn == nullptr || !ue::call_ret(pc, L"GetViewTarget", {}, vt) || vt == pawn) return;
    const bool v = view_to(pawn);
    if (fz_say()) LOGI("%s cutfreeze: the game's own camera-cut handler gave the view to %s: back to James (%s)", TAG, ue::name_of(vt).c_str(), v ? "made" : "REFUSED");
}

void hook_events() {
    if (!settings::CUTSCENE_EVENTS || g_ev_tries >= 600) return;   // looked for once a check for a minute, then left
    bool all = true;
    for (size_t k = 0; k < N_EVENTS; ++k) {
        if (g_ev_hooked[k]) continue;
        auto* cls = ue::find_class(EVENTS[k].cls);
        auto* fn = cls != nullptr ? cls->find_function(EVENTS[k].fn) : nullptr;
        if (fn == nullptr) { all = false; continue; }
        g_ev_hooked[k] = fn->hook_ptr(on_event_pre, on_event_post);
        LOGI("%s cutevent: hook on %ls::%ls %s", TAG, EVENTS[k].cls, EVENTS[k].fn, g_ev_hooked[k] ? "set" : "FAILED");
        if (!g_ev_hooked[k]) g_ev_tries = 600;   // a refused hook is not retried
        all = all && g_ev_hooked[k];
    }
    if (!all && ++g_ev_tries == 600) LOGW("%s cutevent: not every cutscene event could be hooked (see the lines above): the 0.1 s look does those", TAG);
}

// The frozen first frame (settings::CUTSCENE_NOPAUSE_FILE turns it off): the sequence held from its first camera cut
// until the fade back in.
API::UObject* g_paused_sp = nullptr;
float g_frozen_grace = 0.0f;   // b120: seconds after the frozen sequence plays on in which the game's flag may still be off
bool pause_wanted() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::CUTSCENE_NOPAUSE_FILE;
    return GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES;
}
API::UObject* sequence_player_of(API::UObject* cp) {
    if (!ue::alive(cp)) return nullptr;
    auto** actor = ue::prop<API::UObject*>(cp, L"LevelSequenceActor");
    if (actor == nullptr || !ue::alive(*actor)) return nullptr;
    auto** sp = ue::prop<API::UObject*>(*actor, L"SequencePlayer");
    return sp != nullptr && ue::alive(*sp) ? *sp : nullptr;
}
void pause_sequence() {
    if (g_paused_sp != nullptr || !pause_wanted()) return;
    API::UObject* sp = sequence_player_of(g_ev_player);
    if (sp == nullptr || !ue::call(sp, L"Pause", {})) { LOGI("%s cutevent: the sequence could not be paused (it plays on in the black)", TAG); return; }
    g_paused_sp = sp;
    LOGI("%s cutevent: %.2f s, the sequence frozen on its first frame while the flat screen comes on", TAG, g_ev_clock);
}
void resume_sequence() {
    if (g_paused_sp == nullptr) return;
    // only a sequence still paused plays on: Play on one that was stopped or skipped meanwhile would start it again
    bool paused = false;
    if (!ue::alive(g_paused_sp) || !ue::call_ret(g_paused_sp, L"IsPaused", {}, paused) || !paused) {
        LOGI("%s cutevent: %.2f s, the frozen sequence is no longer paused (stopped or skipped): left alone", TAG, g_ev_clock);
        g_paused_sp = nullptr;
        return;
    }
    const bool ok = ue::call(g_paused_sp, L"Play", {});
    LOGI("%s cutevent: %.2f s, the sequence plays on%s", TAG, g_ev_clock, ok ? "" : " (the Play call was REFUSED or the player is gone)");
    g_paused_sp = nullptr;
    if (ok) g_frozen_grace = settings::CUTSCENE_FROZEN_GRACE_S;   // b120: the game's flag follows the Play a moment later
}
// b116 (SH2-078): the pack's own cutscene state (main.lua: the flat game's arms, no VR hands) reads the same lingering
// flag. "sh2vr_cutover" = 1 tells it the cutscene is over: the flag still on, a real cutscene camera held the view in
// this flag's time (so never a vault), and James has held the view CUTSCENE_PLAYER_VIEW_LOOKS looks running.
// Sent on a change and once a second.
bool g_saw_real = false;
int g_over_sent = -1;
float g_over_tell = 0.0f;
void tell_over(float dt, bool flag) {
    if (!flag) g_saw_real = false;
    else if (firstperson::real_cutscene_camera()) g_saw_real = true;
    const int over = (flag && g_saw_real && g_player_looks >= settings::CUTSCENE_PLAYER_VIEW_LOOKS) ? 1 : 0;
    g_over_tell -= dt;
    if (over == g_over_sent && g_over_tell > 0.0f) return;
    if (over != g_over_sent && g_said < 40) { ++g_said; LOGI("%s cutscreen: told the pack the cutscene is %s", TAG, over ? "OVER (the game's flag lingers, James holds the view)" : "not over by the view"); }
    g_over_sent = over; g_over_tell = 1.0f;
    bridge::tell_lua("sh2vr_cutover", over ? "1" : "0");
}

void tick(float delta) {
    if (!settings::CUTSCENE_FLAT_SCREEN) return;
    g_since += delta;
    g_ev_clock += delta;
    // b122 (SH2-081): the freeze, every frame (the fade over the frozen world must be smooth)
    if (g_ev_freeze) {
        g_ev_freeze = false;
        g_fade = Fade::Freeze; g_fz_t = 0.0f;
        pause_sequence();
        if (lastframe_wanted() != 2) { g_fz_world_paused = world_pause(true); if (fz_say()) LOGI("%s cutfreeze: the world paused (%s)", TAG, g_fz_world_paused ? "made" : "REFUSED: it moves on"); }
    }
    // b124 (SH2-078, Tefa's clip "cutscene end 1", frames 42-129): the game lifts the camera's black itself when its
    // cutscene finishes, so the hold showed the play view for 1.45 s and then our fade-in dipped it to black again. The
    // black of a hold and of a start is set again every frame until our own fade-in.
    if (g_fade == Fade::Holding || g_fade == Fade::StartBlack) manual_black();
    if (g_fz_unpause_retry > 0.0f) {   // b123: an unpause that was refused, again every frame for a while
        g_fz_unpause_retry -= delta;
        if (world_pause(false)) { g_fz_unpause_retry = 0.0f; if (fz_say()) LOGI("%s cutfreeze: the world on again on a retry (made)", TAG); }
        else if (g_fz_unpause_retry <= 0.0f && fz_say()) LOGW("%s cutfreeze: the world could NOT be put on again: the game may stay paused", TAG);
    }
    if (g_fade == Fade::Freeze) {
        g_fz_t += delta;
        freeze_hold();
        const float wall = (float)(GetTickCount64() - g_fz_start_ms) / 1000.0f;   // b123: the guard on the wall clock
        if (g_ev_stopped) {   // stopped or skipped while frozen: the freeze ends where it is and the picture comes back
            g_ev_stopped = false; g_paused_sp = nullptr;
            freeze_end(false);
            camera_fade(1.0f, 0.0f, settings::CUTSCENE_FADE_IN_S, false);
            g_fade = Fade::Idle;
            return;
        }
        const float a = (g_fz_t - settings::CUTSCENE_FREEZE_HOLD_S) / settings::CUTSCENE_FREEZE_FADE_S;
        manual_fade(a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a);
        if (a < 1.0f && wall < settings::CUTSCENE_FREEZE_MAX_S) return;
        if (a < 1.0f && fz_say()) LOGW("%s cutfreeze: the 3 s guard ended the freeze (the fade was at %.2f)", TAG, a);
        manual_fade(1.0f);
        freeze_end(true);
        g_fade = Fade::StartBlack; g_fade_t = 0.0f;   // from here b120's way: frozen sequence, the switch in black, the hold, the fade in
        g_ev_now = true;
    }
    if (g_since < settings::CUTSCENE_CHECK_S && !g_ev_now) return;   // b119: an event of the cutscene player = look now
    g_ev_now = false;
    const float looked = g_since;
    g_since = 0.0f;
    hook_events();
    watch();
    bool want = in_cutscene();
    trace(looked, want && !dev_forced());
    // b120 (SH2-078, the first live run of b119): the game raises its cutscene flag only once the sequence PLAYS, so the
    // freeze held the flag back and the switch waited for it until the 1.5 s give-up; the cutscene's first 1.5 s then
    // went by in the black. While frozen after a cutscene camera cut, it is a cutscene by our own word, and for a moment
    // after it plays on, until the game's flag comes on.
    if (want) g_frozen_grace = 0.0f;
    else if (g_paused_sp != nullptr && (g_fade == Fade::StartBlack || g_fade == Fade::Holding)) want = true;
    else if (g_frozen_grace > 0.0f) { g_frozen_grace -= looked; want = true; }
    // b119: what the cutscene player's events did since the last look (on_event_pre)
    if (g_ev_stopped) { g_ev_stopped = false; if (g_paused_sp != nullptr) { LOGI("%s cutevent: the frozen sequence was stopped: it will not be played on", TAG); g_paused_sp = nullptr; } }
    if (g_ev_start_black) {
        g_ev_start_black = false;
        if (!g_flat && g_fade != Fade::Holding) { g_fade = Fade::StartBlack; g_fade_t = 0.0f; pause_sequence(); }
    }
    if (g_ev_end_black) {
        g_ev_end_black = false;
        g_ev_goes_on = false;
        if (g_flat && (g_fade == Fade::Idle || g_fade == Fade::Early)) { g_fade = Fade::Early; g_fade_t = 0.0f; g_early_used = true; }
    }
    if (g_ev_goes_on) {
        g_ev_goes_on = false;
        if (g_flat && g_fade == Fade::Early && want) {
            camera_fade(1.0f, 0.0f, settings::CUTSCENE_FADE_IN_S, false);
            if (g_said < 40) { ++g_said; LOGI("%s cutscreen: a cutscene camera came back while black before an end: the cutscene goes on, fading back in", TAG); }
            g_fade = Fade::Idle; g_early_used = false;
        }
    }
    if (g_fade == Fade::StartBlack) {
        g_fade_t += looked;
        if (!g_flat && g_fade_t > settings::CUTSCENE_START_BLACK_MAX_S) {
            camera_fade(1.0f, 0.0f, settings::CUTSCENE_FADE_IN_S, false);
            resume_sequence();
            if (g_said < 40) { ++g_said; LOGI("%s cutscreen: black for %.1f s from a camera cut and the flat screen did not come on (the game's flag %d): fading back in", TAG, g_fade_t, want ? 1 : 0); }
            g_fade = Fade::Idle;
        }
    }
    // b117: a switch under way in black: first the fade out, then the switch, then the hold and the fade back
    if (g_fade == Fade::ToBlack) {
        g_fade_t += looked;
        if (g_fade_t < settings::CUTSCENE_FADE_OUT_S) return;
        switch_now(g_fade_to);
        g_fade = Fade::Holding; g_fade_t = 0.0f;
        return;
    }
    if (g_fade == Fade::Holding) {
        if (g_busy.load()) return;
        g_fade_t += looked;
        // b119: a long hold when nothing of the cutscene is lost by it (frozen, or the cutscene over); else b117's short one
        const float hold = (g_flat && g_paused_sp == nullptr) ? settings::CUTSCENE_FADE_HOLD_S : settings::CUTSCENE_SETTLE_HOLD_S;
        if (g_fade_t < hold) return;
        // b119 (SH2-078, Tefa on b118: "James is without a head"): at a cutscene's start the black stays until his head is shown
        const bool head = !g_flat || shadows::head_shown();
        if (!head && g_fade_t < settings::CUTSCENE_HEAD_WAIT_MAX_S) return;
        const bool ok = camera_fade(1.0f, 0.0f, settings::CUTSCENE_FADE_IN_S, false);
        if (g_said < 40) { ++g_said; LOGI("%s cutscreen: the switch is done, fading back in after %.2f s of black since the switch (%s%s)", TAG, g_fade_t, ok ? "the game's camera fade" : "the fade call was REFUSED", g_flat ? (head ? ", James's head shown" : ", James's head NOT shown yet: the wait ran out") : ""); }
        resume_sequence();
        g_fade = Fade::Idle;
        return;
    }
    // b119: black ahead of the sequence's end while flat; held until the game lets go (below), or given up
    if (!want) g_early_used = g_early_used && g_flat;
    if (g_fade == Fade::Early) {
        g_fade_t += looked;
        if (want && g_fade_t > settings::CUTSCENE_EARLY_MAX_S) {
            camera_fade(1.0f, 0.0f, settings::CUTSCENE_FADE_IN_S, false);
            if (g_said < 40) { ++g_said; LOGI("%s cutscreen: black for %.1f s before the end and the game did not let go: fading back in", TAG, g_fade_t); }
            g_fade = Fade::Idle;
        }
    } else if (g_fade == Fade::Idle && g_flat && want && !g_early_used && fade_wanted() && !g_busy.load()) {
        double left = 0.0;
        if (sequence_left(left) && left <= settings::CUTSCENE_FADE_LEAD_S && left > -1.0 && camera_fade(0.0f, 1.0f, settings::CUTSCENE_FADE_OUT_S, true)) {
            if (g_said < 40) { ++g_said; LOGI("%s cutscreen: %.2f s left in the cutscene: black now, held until the game lets go", TAG, left); }
            g_fade = Fade::Early; g_fade_t = 0.0f; g_early_used = true;
        }
    }
    if (g_busy.load()) return;
    // b115 (SH2-078): the game's flag can outlast the cutscene; once James has held the view for
    // CUTSCENE_PLAYER_VIEW_LOOKS looks running, the cutscene is over for the flat screen (the start rule below keeps
    // it first person while the flag lingers; a real cutscene camera coming back puts it flat again).
    // b118: James holding the view counts only once no cutscene player is playing any more
    g_player_looks = (want && firstperson::view_is_player() && cutscene_playing() != 1 && !dev_forced()) ? g_player_looks + 1 : 0;
    tell_over(looked, want && !dev_forced());
    if (want && g_flat && g_player_looks >= settings::CUTSCENE_PLAYER_VIEW_LOOKS) {
        if (!g_lag_said && g_said < 40) { ++g_said; LOGI("%s cutscreen: the game still says cutscene, but no cutscene player plays and James has held the view for %.1f s: the cutscene is over for the flat screen", TAG, g_player_looks * settings::CUTSCENE_CHECK_S); }
        g_lag_said = true;
        want = false;
    }
    if (!in_cutscene()) g_lag_said = false;
    // 2026-12-05 (row SH2-008, firstperson.cpp): the game calls a vault a cutscene too. Only a real cutscene's camera
    // puts the picture on the flat screen; while James or the camera-animation actor holds the view it stays first
    // person. Once flat, flat to the cutscene's end, as before.
    static bool said_kept = false;
    if (want && !g_flat && firstperson::on() && !firstperson::real_cutscene_camera() && g_fade != Fade::StartBlack && !dev_forced()) {
        if (!said_kept && g_said < 40) { ++g_said; LOGI("%s cutscreen: the game says cutscene, but no cutscene camera holds the view: first person (a vault or an interaction)", TAG); }
        said_kept = true;
        want = false;
    }
    if (!want && !in_cutscene()) said_kept = false;
    // b119 (SH2-078, Tefa's wear of b118: "i could see the game already in 2d and move my head"; the log: the flag dropped,
    // James had the view 0.1 s later, this wait then held the flat screen 1.0 s): no wait once James holds the view, and
    // none in black (nothing of the camera's way back is seen)
    const bool no_settle = firstperson::view_is_player() || g_fade == Fade::Early;
    if (!want && g_flat && !no_settle && settings::CUTSCENE_SETTLE_MAX_S > 0.0f) {   // the cutscene is over: wait for the camera
        if (!g_settling) { g_settling = true; g_settle_s = 0.0f; g_settle_still = 0; g_settle_first = -1.0; g_settle_travel = 0.0; }
        if (!camera_at_rest(looked)) return;
    }
    g_settling = false;
    if (want == g_flat) {
        // the pack locks the screen to the head in its own cutscene state: ours stays put
        if (g_flat && API::VR::get_mod_value<std::string>(KEY_FOLLOW).rfind("true", 0) == 0) {
            g_busy.store(true);
            std::thread([] { API::get()->param()->vr->set_mod_value(KEY_FOLLOW, "false"); g_busy.store(false); }).detach();
        }
        return;
    }
    if (want) {
        if (API::VR::get_mod_value<std::string>(KEY_FLAT).rfind("true", 0) == 0) return;   // already flat: not ours
        g_follow = API::VR::get_mod_value<std::string>(KEY_FOLLOW);
        g_size = API::VR::get_mod_value<std::string>(KEY_SIZE);
        g_distance = API::VR::get_mod_value<std::string>(KEY_DISTANCE);
    }
    if (g_fade == Fade::Early || g_fade == Fade::StartBlack) {   // already black (b118: before the end; b119: from the camera cut): switch now, then the hold and the fade back
        switch_now(want);
        g_fade = Fade::Holding; g_fade_t = 0.0f;
        return;
    }
    if (fade_wanted() && camera_fade(0.0f, 1.0f, settings::CUTSCENE_FADE_OUT_S, true)) {
        if (g_said < 40) { ++g_said; LOGI("%s cutscreen: fading to black before the flat screen goes %s", TAG, want ? "on" : "off"); }
        g_fade = Fade::ToBlack; g_fade_t = 0.0f; g_fade_to = want;
        return;
    }
    switch_now(want);
}

void on_pre_view(int view_index, void* position, void* rotation, bool is_double) {
    if (!is_double || position == nullptr || rotation == nullptr || view_index < 0 || view_index > 1) return;
    auto* p = static_cast<double*>(position);   // FVector: x, y, z
    auto* r = static_cast<double*>(rotation);   // FRotator: pitch, yaw, roll
    if (!g_eye_hold.load()) {
        for (int k = 0; k < 3; ++k) { g_eye_pos[view_index][k] = p[k]; g_eye_rot[view_index][k] = r[k]; }
        g_eye_have[view_index] = true;
        return;
    }
    if (!g_eye_have[view_index]) return;
    if (view_index == 0 && g_eye_moved.load() < 0.0f) {
        const double dx = p[0] - g_eye_pos[0][0], dy = p[1] - g_eye_pos[0][1], dz = p[2] - g_eye_pos[0][2];
        g_eye_moved.store((float)std::sqrt(dx * dx + dy * dy + dz * dz));
    }
    for (int k = 0; k < 3; ++k) { p[k] = g_eye_pos[view_index][k]; r[k] = g_eye_rot[view_index][k]; }
}

} // namespace sh2vr::cutscreen
