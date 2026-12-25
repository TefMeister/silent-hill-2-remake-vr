// cutscreen.cpp -- see cutscreen.h.
// 2026-11-12, first run: setting VR_2DScreenMode from the engine tick (the game thread) the moment the opening cutscene
// began killed the game (access violation in the game under a UEVRBackend frame) [verified-live 2026-11-12, n=1]; the
// pack's own set_2D_mode carries the line "do not execute in game thread". The settings are now written by a short
// thread of our own, never from the tick.
#include "cutscreen.h"
#include "cutscreen_internal.h"

#include <cmath>

#include <windows.h>

#include <atomic>
#include <string>
#include <chrono>
#include <thread>
#include <vector>

#include "bridge.h"
#include "buttons.h"
#include "common.h"
#include "firstperson.h"
#include "realcam.h"
#include "settings.h"
#include "shadows.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::cutscreen {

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
            // b128 (SH2-078): the panel shrunk to a dot first (the flat screen is black now, so nothing shows the
            // shrink), then the switch, then the place, and the size back last once the panel has been redrawn
            vr->set_mod_value(KEY_SIZE, num(settings::CUTSCENE_END_PANEL_DOT).c_str());
            vr->set_mod_value(KEY_FLAT, "false");
            vr->set_mod_value(KEY_FOLLOW, follow.c_str());
            vr->set_mod_value(KEY_DISTANCE, distance.c_str());
            std::this_thread::sleep_for(std::chrono::milliseconds(settings::CUTSCENE_END_PANEL_HOLD_MS));
            vr->set_mod_value(KEY_SIZE, size.c_str());
        }
        g_busy.store(false);
    }).detach();
}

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

int g_player_looks = 0;
bool g_lag_said = false;

// b134 [ID SH2-092]: the skip button darkens the flat picture as its ring fills (settings: CUTSCENE_SKIP_DIM).
// Which step runs last: SetManualCameraFade writes the amount the view reads when it draws; the game's own fades write
// it only at a cutscene's ends, where this stands down (g_fade not Idle). The proof is the log line with the ring's
// number and the amount set.
std::vector<API::UObject*> g_skip_w;
float g_skip_look = 1000.0f, g_skip_last = 0.0f, g_skip_file_t = 1000.0f;
bool g_skip_dim = false, g_skip_off = false;
float g_skip_held = 0.0f, g_skip_hold_s = 0.0f, g_skip_black_wait = 0.0f;
bool g_skip_said_press = false;
int g_skip_said = 0;
bool camera_fade(float from, float to, float seconds, bool hold);
void skip_dim(float delta) {
    g_skip_file_t += delta;
    if (g_skip_file_t >= 1.0f) { g_skip_file_t = 0.0f; g_skip_off = GetFileAttributesW((appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_noskipdim.txt").c_str()) != INVALID_FILE_ATTRIBUTES; }
    if (!settings::CUTSCENE_SKIP_DIM || g_skip_off || !g_flat || g_fade != Fade::Idle) { g_skip_dim = false; return; }
    g_skip_look += delta;
    if (g_skip_look >= 0.5f) {   // the widgets looked up twice a second, their number read every frame
        g_skip_look = 0.0f;
        g_skip_w.clear();
        if (auto* cls = ue::find_class(settings::CUTSCENE_SKIP_WIDGET_CLASS))
            for (auto* o : cls->get_objects_matching<API::UObject>(false))
                if (ue::alive(o) && ue::name_of(o).find("Default__") == std::string::npos && g_skip_w.size() < 8) g_skip_w.push_back(o);
    }
    // b135: the hold timed here too (the ring's Percent never moved on b134)
    if (g_skip_hold_s <= 0.0f || g_skip_look == 0.0f) {
        g_skip_hold_s = settings::CUTSCENE_SKIP_HOLD_DEFAULT_S;
        if (auto* sc = ue::find_class(L"Class /Script/Cutscenes.CutsceneSkipWidget"))
            for (auto* o : sc->get_objects_matching<API::UObject>(false)) {
                if (!ue::alive(o) || ue::name_of(o).find("Default__") != std::string::npos) continue;
                const float* h = ue::prop<float>(o, L"SkipHoldTime");
                if (h != nullptr && *h > 0.2f && *h < 10.0f) { g_skip_hold_s = *h; break; }
            }
    }
    const bool held = buttons::skip_button_down();
    g_skip_held = held ? g_skip_held + delta : 0.0f;
    float p = held ? g_skip_held / settings::CUTSCENE_SKIP_DARK_S * settings::CUTSCENE_SKIP_DIM_FULL : 0.0f;   // b136: black at CUTSCENE_SKIP_DARK_S
    // b136: let go once black: the game skips anyway a moment later; stay black for it
    if (!held && g_skip_dim && g_skip_last >= 0.999f) {
        g_skip_black_wait += delta;
        if (g_skip_black_wait < settings::CUTSCENE_SKIP_BLACK_WAIT_S) { manual_fade(1.0f); return; }
    }
    if (held || !g_skip_dim) g_skip_black_wait = 0.0f;
    API::UObject* who = nullptr;
    if (held && !g_skip_said_press && g_skip_said < 40) { ++g_skip_said; g_skip_said_press = true; LOGI("%s cutscreen: skip button down: timed against the game's hold of %.2f s; %zu ring widget(s) found", TAG, g_skip_hold_s, g_skip_w.size()); }
    if (!held) g_skip_said_press = false;
    for (auto* w : g_skip_w) {
        if (!ue::alive(w)) continue;
        const float* v = ue::prop<float>(w, L"Percent");
        if (v != nullptr && *v > p) { p = *v; who = w; if (g_skip_said < 40 && !g_skip_dim) { ++g_skip_said; LOGI("%s cutscreen: the ring widget %s says %.2f", TAG, ue::name_of(w).c_str(), *v); } }
    }
    if (p > 1.0f) p = 1.0f;
    if (p > settings::CUTSCENE_SKIP_DIM_FROM) {
        float a = p / settings::CUTSCENE_SKIP_DIM_FULL;
        if (a > 1.0f) a = 1.0f;
        if (manual_fade(a)) {
            if (!g_skip_dim && g_skip_said < 40) { ++g_skip_said; LOGI("%s cutscreen: skip held: at %.2f (%s), the picture darkened to %.2f (black at %.2f)", TAG, p, who != nullptr ? ue::name_of(who).c_str() : "timed hold", a, settings::CUTSCENE_SKIP_DIM_FULL); }
            g_skip_dim = true; g_skip_last = a;
        }
    } else if (g_skip_dim) {
        camera_fade(g_skip_last, 0.0f, 0.25f, false);
        if (g_skip_said < 40) { ++g_skip_said; LOGI("%s cutscreen: skip let go at a darkening of %.2f: the picture comes back", TAG, g_skip_last); }
        g_skip_dim = false;
    }
}

// b117 (SH2-078): the fade around the switch. The game's own camera fade (PlayerCameraManager.StartCameraFade, as the
// pack's fadeCamera does), so it lies in the game's picture: black in both eyes and on the flat screen alike.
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
bool holds_black() { return g_fade != Fade::Idle; }
bool black_now() { return manual_black(); }
bool fade(float from, float to, float seconds, bool hold) { return camera_fade(from, to, seconds, hold); }
void switch_now(bool want) {
    if (g_said < 40) { ++g_said; LOGI("%s cutscreen: cutscene %s, flat screen going %s", TAG, want ? "began" : "ended", want ? "on" : "off"); }
    g_flat = want;
    g_busy.store(true);
    write(want, g_follow, g_size, g_distance);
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
    // b137 [ID SH2-092] (Tefa worn b135: "the cutscene end was still a mess though, many flickers to go through"): the black
    // before a cutscene's end was set once (a timed fade), so anything that writes the camera's fade meanwhile (the
    // sequence's own fade track, the game's end handlers) lifted it for frames. Once the short fade-out is done it is
    // set again every frame, as the hold and the start are (b124).
    static float early_frames_t = 0.0f;
    if (g_fade == Fade::Early) { early_frames_t += delta; if (early_frames_t >= settings::CUTSCENE_END_FADE_OUT_S) manual_black(); }
    else early_frames_t = 0.0f;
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
        g_since = 0.0f;   // b135: the freeze's own time is not the black's (b134's 1.7 s freeze ran the 1.5 s black give-up at once)
        g_ev_now = true;
    }
    skip_dim(delta);   // b134 [ID SH2-092], every frame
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
        const float in_s = g_flat ? settings::CUTSCENE_FADE_IN_S : settings::CUTSCENE_END_FADE_IN_S;   // b134 [ID SH2-092]: the world in slowly at the end
        const bool ok = camera_fade(1.0f, 0.0f, in_s, false);
        if (g_said < 40) { ++g_said; LOGI("%s cutscreen: the switch is done, fading back in over %.1f s after %.2f s of black since the switch (%s%s)", TAG, in_s, g_fade_t, ok ? "the game's camera fade" : "the fade call was REFUSED", g_flat ? (head ? ", James's head shown" : ", James's head NOT shown yet: the wait ran out") : ""); }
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
        if (sequence_left(left) && left <= settings::CUTSCENE_FADE_LEAD_S && left > -1.0 && camera_fade(0.0f, 1.0f, settings::CUTSCENE_END_FADE_OUT_S, true)) {   // b134: a slow fade-out of the flat picture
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


} // namespace sh2vr::cutscreen
