// buttons.cpp -- ONE button layer for the whole mod (2026-10-29, Fable; Tefa 2026-10-25: "the first thing to sort out").
//
// Before this, three layers touched the pad and one press could reach two things (Tefa: "X did this and dodged at the
// same time"): the game (B = dodge), the pack's main.lua (right stick down pressed B, the stick click became LB, LT
// became the flashlight's R3) and our C++ (reload.cpp read B for the magazine without hiding it). Now the pack's button
// rules stand down (SH2VR_PORTED.buttons, scripts/sh2vr_ported.lua) and THIS file alone decides what the game sees.
// The other modules keep reading the REAL controller through input.h (input::on_state runs before this), so the hand
// reload, the rack and the lowered-trigger fire are untouched.
//
// The game's own pad, vanilla (read live from its RebindableInput binding list, 2026-10-29; the rebinding save holds
// "None", so these are the defaults) [verified-live 2026-10-29]:
//   A = Interact / InvestigationFlip / Struggling     B = Dodge / Cancel / Skip      X = Reload
//   Y = ActionHealing / InvestigationTranscript        LB = Sprint / InvestigationPreviousItem
//   RB = QuickTurn / InvestigationNextItem             LT = RangedAim / InvestigationZoom   RT = Fire / MeleeAttack
//   right stick click = FlashlightToggle   BACK = InventoryToggle   START = MainMenu   D-pad up = MapToggle
//   D-pad left/down/right = pistol / shotgun / rifle   left stick click = nothing
//
// Tefa's layout (mod-ideas games/silent-hill-2-remake.md, "The full VR button and body layout"), in play:
//   left stick click  -> run on / off (a toggle): the game sees LB held while it is on
//   (2026-10-31: the plan's letters are QUEST letters; UEVR gives Quest X as the pad's B and Quest B as the pad's X)
//   Quest B (pad X)   -> the pistol's magazine out (reload.cpp reads it); the game never sees it
//   A                 -> interact, vault, flip an item (the game's A, as is)
//   Quest X (pad B)   -> nothing in play; back in the menus (it is the game's own B = Cancel)
//   Y                 -> the inventory (the game's BACK = InventoryToggle)
//   menu button       -> tap = the inventory (memos, notes), held 0.3 s = the pause menu (2026-11-15, the shared layout)
//   left stick + right stick CLICK -> dodge that way (the game's B while the click is held). 2026-11-15, the shared
//                     Visceral layout (Tefa 2026-11-14: "DODGE = left stick direction + right stick click"); until
//                     then right stick down. Right stick down / up held = crouch / jump in that layout: Silent Hill 2
//                     has neither (Tefa 2026-11-15), so right stick down does nothing now
//   right stick up    -> quick turn (the game's RB), a setting, OFF by default
//   LT alone          -> the flashlight (the game's right stick click); LT with the left grip = the rack (rack.cpp).
//                     b055 (2026-12-04): only with the flashlight in the left hand or the hand at the left shoulder
//   grips             -> the hands (rack, magazine, holsters); the game never sees LB / RB from them
//   RT                -> fire (fire.cpp decides, after this)
// In a menu (the inventory, map, notes, examine, pause): A, Y as above; Quest X = back; the grips -> LB / RB (previous /
// next item in examine); LT / RT pass (zoom); the sticks pass; Quest B is kept from the game.
// [compile-verified] at most until it has run.

#include "buttons.h"

#include <atomic>
#include <cstdio>
#include <cstring>

#include "common.h"
#include "cutscreen.h"
#include "input.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::buttons {

namespace {

int g_run_pulse = 0;                // polls left to hold the game's Sprint
bool g_ls_was = false;             // edges of the real controller, poll to poll
bool g_lt_was = false, g_rs_up_was = false;
int g_flash_pulse = 0;             // polls left to hold the flashlight click
int g_turn_pulse = 0;              // polls left to hold the quick turn
// the menu button: tap = inventory, hold = pause (2026-11-15). A press that starts in play is ours until it is let go,
// so the still-held button never reaches the pause menu it just opened (which would close it again)
bool g_start_was = false, g_start_ours = false, g_start_fired = false;
unsigned long long g_start_t = 0;
// b055: the button itself is the injector's own action (see settings.h MENU_TAP_HOLD_ON)
bool g_act_was = false, g_act_proven = false;
unsigned long long g_act_t = 0, g_pad_start_t = 0, g_strip_until = 0;
int g_menu_button_logs = 0;
std::atomic<bool> g_flash_ok{true};      // LT alone may switch the flashlight (holsters.cpp says)
int g_pause_pulse = 0, g_inv_pulse = 0;
bool g_menu = false;               // the frame's menu-or-gameplay answer (set on the game thread)
WORD g_queued = 0;                 // press_for_game: what the game must see next
int g_queued_polls = 0;
// press_for_game_ms (2026-12-05, the healing action): a press that lasts a TIME, not a count of polls (the game tells a
// tap from a hold by time, its ActionHealingRequiredHoldTime); set on the game thread, read on the input thread
std::atomic<unsigned long long> g_timed_until{0};
std::atomic<WORD> g_timed_buttons{0};
bool g_keep_lg = false;            // keep_left_grip: the map is out (holsters.cpp)
bool g_map_showing = false;        // the map widget is visible (game thread)
bool g_page_lt_was = false, g_page_rt_was = false;
int g_page_prev = 0, g_page_next = 0;   // polls left of a page turn press
bool g_menu_was = false;
// 2026-12-04 (Tefa: "the button layout kept changing from pressing X to go back or skip cutscenes to right thumb
// click, also run button changed from left thumb click to LG and back"). Two causes in this file, both from the
// menu-or-play split: (1) a cutscene, and anything else the widget checks do not know, counted as PLAY, where Quest X
// was dead and only the right stick's click gave the game its B (skip / back); (2) in MENU the grips passed to the
// game as LB / RB for every kind of menu, and the game's LB is also Sprint, so whenever the split said MENU while the
// game was really in play, the left grip ran and the stick click did not. Now: Quest X is the game's B in play too
// whenever the game says the player is in a cutscene or has no movement control (a dodge cannot happen then); the
// grips reach LB / RB only in the gameplay menu (examine: previous / next item) and the held map; and the run toggle
// is the left stick's click in every state.
std::atomic<bool> g_x_back{false};       // in play: Quest X = the game's B (set on the game thread)
std::atomic<bool> g_grips_page{false};   // in a menu: the grips reach LB / RB (the gameplay menu only)
bool g_x_back_was = false, g_qx_was = false;
int g_mode_logs = 0;
int g_logs = 0;
uint32_t g_polls = 0, g_rewrites = 0;
char g_why[48] = "not checked yet";

void say(const char* line) {
    if (g_logs >= settings::BUTTONS_LOG_MAX) return;
    ++g_logs;
    LOGI("%s buttons: %s", TAG, line);
}

inline bool down(const XINPUT_STATE& s, WORD b) { return (s.Gamepad.wButtons & b) != 0; }
inline void set(XINPUT_STATE& s, WORD b, bool on) { if (on) s.Gamepad.wButtons |= b; else s.Gamepad.wButtons &= (WORD)~b; }

// the menu button's tap / hold: read every poll before the menu-or-play split, written into the game's state by
// menu_button_out in both branches
bool menu_action_down() {
    static UEVR_ActionHandle action = nullptr;
    static int asked = 0;
    static uint32_t ask_again_at = 0;
    if (action == nullptr && asked < 20 && g_polls >= ask_again_at) {   // the runtime may not be up at the first polls
        ++asked; ask_again_at = g_polls + 500;
        action = API::VR::get_action_handle(settings::MENU_BUTTON_ACTION);
        if (action != nullptr || asked == 1 || asked == 20)
            LOGI("%s buttons: the injector's menu-button action %s: %s (asked %d time(s))", TAG, settings::MENU_BUTTON_ACTION, action != nullptr ? "found" : "NOT found (the pad's START passes as the game's pause)", asked);
    }
    return action != nullptr && API::VR::is_action_active_any_joystick(action);
}
void menu_button_in(const XINPUT_STATE& raw, bool in_menu, void (*tell)(const char*)) {
    if (!settings::MENU_TAP_HOLD_ON) return;   // START passes as it is: the game's pause (see settings.h)
    const bool start = (raw.Gamepad.wButtons & XINPUT_GAMEPAD_START) != 0;
    const bool act = menu_action_down();
    const unsigned long long now = GetTickCount64();
    // how the button arrives, for the log: how long the action and the pad's START were each down
    if (start && !g_start_was) g_pad_start_t = now;
    if (!start && g_start_was && g_menu_button_logs < settings::MENU_BUTTON_LOG_MAX) {
        ++g_menu_button_logs;
        LOGI("%s buttons: the pad's START was down %llu ms (%s)", TAG, now - g_pad_start_t, g_act_proven ? "the menu button is read from the injector's action" : "the action has not been seen: START passes as the game's pause");
    }
    if (act && !g_act_was) {
        if (!g_act_proven) { g_act_proven = true; LOGI("%s buttons: the injector's menu-button action seen pressed: tap = inventory, held %llu ms = pause, from now on", TAG, settings::MENU_HOLD_MS); }
        g_act_t = now;
        g_start_ours = !in_menu; g_start_t = now; g_start_fired = false;   // a press begun in a menu passes as the pad has it
    }
    if (!act && g_act_was && g_menu_button_logs < settings::MENU_BUTTON_LOG_MAX) {
        ++g_menu_button_logs;
        LOGI("%s buttons: the menu button (the injector's action) was down %llu ms", TAG, now - g_act_t);
    }
    if (g_start_ours) {
        if (act && !g_start_fired && now - g_start_t >= settings::MENU_HOLD_MS) {
            g_start_fired = true; g_pause_pulse = settings::BUTTONS_PULSE_POLLS; tell("menu button held -> the pause menu (the game's START)");
        }
        if (!act) {
            if (!g_start_fired) { g_inv_pulse = settings::BUTTONS_PULSE_POLLS; tell("menu button tapped -> the inventory, memos and notes (the game's BACK)"); }
            g_start_ours = false;
            g_strip_until = now + settings::MENU_GRACE_MS;
        }
    }
    g_act_was = act;
    g_start_was = start;
}
void menu_button_out(XINPUT_STATE& state) {
    if (!settings::MENU_TAP_HOLD_ON) return;
    const bool ours = g_start_ours || g_pause_pulse > 0 || GetTickCount64() < g_strip_until;
    if (ours) set(state, XINPUT_GAMEPAD_START, g_pause_pulse > 0);   // else the pad's own START passes as it is
    if (g_inv_pulse > 0) set(state, XINPUT_GAMEPAD_BACK, true);
    if (g_pause_pulse > 0) --g_pause_pulse;
    if (g_inv_pulse > 0) --g_inv_pulse;
}

// A menu widget has the controls when it has the user's focus: the gameplay menu (inventory, map, memos, examine)
// answered HasAnyUserFocus true with the inventory open and false after it closed [verified-live 2026-10-29, n=1 each,
// simulator]. (Its InputComponent stayed null both ways, and IsInViewport / IsVisible are true all the time.)
// The pause menu is different: its widget is CREATED when it opens and DESTROYED when it closes (it answered focus false
// while open, and "object no longer valid" after B closed it) [verified-live 2026-10-29, n=1], so for it alive = open.
[[maybe_unused]] bool widget_alive(const wchar_t* class_path) {
    auto* cls = ue::find_class(class_path);
    if (cls == nullptr) return false;
    for (auto* w : cls->get_objects_matching<API::UObject>(false))
        if (ue::alive(w)) return true;
    return false;
}
// 2026-12-04, b055: "alive = open" was wrong for the pause menu. Its widget is not destroyed when the menu closes: it
// lingers until the engine's next clean-up (10 s and more, seen live: closed with X at 13:53:21, "PLAY buttons" only at
// 13:53:31; and still alive 30 s after the next close). All that time the layer stayed on its MENU rules in play: the
// dodge and the flashlight dead and, before b054, the left grip running (Tefa: "run button changed from left thumb
// click to LG and back"). While it lingers it answers IsInViewport() false; on screen, true [verified-live
// 2026-12-04, simulator, n=1 each]. So: open = alive AND in the viewport.
bool widget_in_viewport(const wchar_t* class_path) {
    auto* cls = ue::find_class(class_path);
    if (cls == nullptr) return false;
    for (auto* w : cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(w)) continue;
        bool in = false;
        if (ue::call_ret(w, L"IsInViewport", {}, in) && in) return true;
    }
    return false;
}
// The map is a section widget that answers IsVisible() true only while the map is open (its parent, the gameplay menu,
// reports no focus for it) [verified-live 2026-10-29, n=1 open / close].
bool widget_visible(const wchar_t* class_path) {
    auto* cls = ue::find_class(class_path);
    if (cls == nullptr) return false;
    for (auto* w : cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(w)) continue;
        bool vis = false;
        if (ue::call_ret(w, L"IsVisible", {}, vis) && vis) return true;
    }
    return false;
}
bool widget_focused(const wchar_t* class_path) {
    auto* cls = ue::find_class(class_path);
    if (cls == nullptr) return false;
    for (auto* w : cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(w)) continue;
        bool focused = false;
        if (ue::call_ret(w, L"HasAnyUserFocus", {}, focused) && focused) return true;
    }
    return false;
}

// a loose thing taken for the first time is shown close up (Zoom, Rotate, Back) without the gameplay menu having the focus and with
// the movement input not ignored [verified-live 2026-12-29, the syringe and the handgun]. The map is such an "executive" too: it has its own rule
bool close_up() {
    auto** items = ue::prop<API::UObject*>(API::get()->get_local_pawn(0), L"Items");
    auto** exec = items != nullptr && ue::alive(*items) ? ue::prop<API::UObject*>(*items, L"ItemExecutive") : nullptr;
    return exec != nullptr && ue::alive(*exec) && ue::name_of(*exec).compare(0, 4, "Map_") != 0;
}

// the game's own answer (the same question cutscreen.cpp asks)
bool game_says_cutscene() {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* statics = ue::cdo(L"Class /Script/SHProto.SHCharacterStatics");
    bool in = false;
    return pawn != nullptr && statics != nullptr && ue::call_ret(statics, L"IsCharacterInCutscene", {ue::Arg(pawn)}, in) && in;
}

} // namespace

bool menu_open() { return g_menu; }
bool may_bring_weapon() { return g_menu || g_x_back.load() || input::right_trigger() || input::held(XINPUT_GAMEPAD_A); }
bool map_showing() { return g_map_showing; }
void press_for_game(WORD buttons, int polls) { g_queued = buttons; g_queued_polls = polls; }
void press_for_game_ms(WORD buttons, int ms) { g_timed_buttons.store(buttons); g_timed_until.store(GetTickCount64() + (unsigned long long)ms); }
void keep_left_grip(bool keep) { g_keep_lg = keep; }
void flashlight_reachable(bool yes) { g_flash_ok.store(yes); }

namespace {
void apply_queued(XINPUT_STATE& state) {
    if (GetTickCount64() < g_timed_until.load()) state.Gamepad.wButtons |= g_timed_buttons.load();
    if (g_queued_polls <= 0) return;
    state.Gamepad.wButtons |= g_queued;
    if (--g_queued_polls == 0) g_queued = 0;
}
} // namespace

// 2026-12-25 (SH2-117 / SH2-118): what the game last saw, for the line when a weapon comes by itself
std::atomic<unsigned long long> g_seen_at{0};
std::atomic<unsigned> g_seen{0};        // the pad's buttons, 0x10000 = LT, 0x20000 = RT
std::atomic<int> g_dpad_kept{0};
unsigned long long g_keys_at[6] = {};
constexpr int KEYS[6] = {VK_LBUTTON, VK_RBUTTON, '1', '2', '3', '4'};
void note_seen(const XINPUT_STATE& s) {
    const unsigned now = s.Gamepad.wButtons | (s.Gamepad.bLeftTrigger > settings::TRIGGER_PRESSED_OVER ? 0x10000u : 0u) | (s.Gamepad.bRightTrigger > settings::TRIGGER_PRESSED_OVER ? 0x20000u : 0u);
    if (now != 0) { g_seen.store(now); g_seen_at.store(GetTickCount64()); }
}
void keys_tick() { for (int i = 0; i < 6; ++i) if (GetAsyncKeyState(KEYS[i]) & 0x8000) g_keys_at[i] = GetTickCount64(); }
std::string last_seen_by_game() {
    const unsigned long long now = GetTickCount64();
    char a[200];
    if (g_seen_at.load() == 0) std::snprintf(a, sizeof a, "the game saw no pad button yet");
    else std::snprintf(a, sizeof a, "the last pad button the game saw: 0x%X, %.1f s ago", g_seen.load(), (now - g_seen_at.load()) / 1000.0);
    std::string out = a;
    static const char* names[6] = {"left mouse button", "right mouse button", "key 1", "key 2", "key 3", "key 4"};
    for (int i = 0; i < 6; ++i)
        if (g_keys_at[i] != 0 && now - g_keys_at[i] < 30000) { std::snprintf(a, sizeof a, ", %s %.1f s ago", names[i], (now - g_keys_at[i]) / 1000.0); out += a; }
    return out;
}
// the injector's thumb-rest rule, looked at every few seconds (its settings are read in some time after our start)
void injector_dpad_tick(float delta) {
    static float since = 0.0f; static int said = 0;
    if (!settings::DPAD_KEPT_IN_PLAY || (since += delta) < 5.0f) return;
    since = 0.0f;
    if (API::VR::get_mod_value<std::string>(settings::INJECTOR_DPAD_KEY).rfind("true", 0) != 0) return;
    API::get()->param()->vr->set_mod_value(settings::INJECTOR_DPAD_KEY, "false");
    if (said++ < 3) LOGI("%s buttons: the injector's 'thumb on the rest = the left stick is the direction buttons' was on: switched off (it stops the walk and draws a weapon)", TAG);
}
std::atomic<bool> g_skip_down{false};
bool skip_button_down() { return g_skip_down.load(); }
void on_input(XINPUT_STATE& state) {
    ++g_polls;
    if (!settings::BUTTONS_LAYER_ON) return;
    const XINPUT_STATE raw = state;
    const bool lg = down(raw, XINPUT_GAMEPAD_LEFT_SHOULDER), rg = down(raw, XINPUT_GAMEPAD_RIGHT_SHOULDER);
    const bool lt = raw.Gamepad.bLeftTrigger > settings::TRIGGER_PRESSED_OVER;
    const bool ls_click = down(raw, XINPUT_GAMEPAD_LEFT_THUMB);
    const bool rs_click = down(raw, XINPUT_GAMEPAD_RIGHT_THUMB);
    const bool rs_up = raw.Gamepad.sThumbRY > settings::STICK_DODGE_AT;
    char line[120];

    static WORD faces_was = 0;
    const WORD faces = raw.Gamepad.wButtons & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_Y);
    const WORD fresh = (WORD)(faces & ~faces_was);
    faces_was = faces;
    if (fresh != 0) {
        std::snprintf(line, sizeof line, "pressed:%s%s%s%s (Quest letters; the pad's A B X Y = Quest A X B Y)", (fresh & XINPUT_GAMEPAD_A) ? " Quest A" : "",
                      (fresh & settings::QUEST_X) ? " Quest X" : "", (fresh & settings::QUEST_B) ? " Quest B" : "", (fresh & XINPUT_GAMEPAD_Y) ? " Quest Y" : "");
        say(line);
    }

    menu_button_in(raw, g_menu, say);
    if (g_menu) {
        // the menus: the game's own buttons, with Tefa's two (in QUEST letters, settings.h): Quest X = back (it IS the pad's
        // B, the game's Cancel, so it passes as it is), Quest Y = inventory; Quest B (the pad's X) kept out
        set(state, XINPUT_GAMEPAD_B, down(raw, settings::QUEST_X));
        g_skip_down.store(down(raw, settings::QUEST_X));
        if (cutscreen::skip_press()) set(state, XINPUT_GAMEPAD_B, true); else if (cutscreen::skip_keep_out()) set(state, XINPUT_GAMEPAD_B, false);   // b198 (SH2-092): cutskip.cpp
        set(state, XINPUT_GAMEPAD_X, false);
        set(state, XINPUT_GAMEPAD_BACK, down(raw, XINPUT_GAMEPAD_BACK) || down(raw, XINPUT_GAMEPAD_Y));
        set(state, XINPUT_GAMEPAD_Y, false);
        set(state, XINPUT_GAMEPAD_LEFT_THUMB, false);
        set(state, XINPUT_GAMEPAD_RIGHT_THUMB, false);
        // 2026-12-04: the left grip is never the game's Sprint: the
        // grips are previous / next item only where the gameplay menu has the controls
        if (!g_grips_page.load()) {
            set(state, XINPUT_GAMEPAD_LEFT_SHOULDER, false);    // not the run either: a held LB flips tabs in the pause menu's pages
            set(state, XINPUT_GAMEPAD_RIGHT_SHOULDER, false);
        }
        if (g_keep_lg) {
            // the map is out (2026-10-31, Tefa): the grips hold it and never reach the game; LT / RT turn its pages
            // (the game's previous / next map = LB / RB); the triggers themselves never reach the game
            const bool rt = raw.Gamepad.bRightTrigger > settings::TRIGGER_PRESSED_OVER;
            if (lt && !g_page_lt_was) { g_page_prev = settings::BUTTONS_PULSE_POLLS; say("map: LT -> previous page (the game's LB)"); }
            if (rt && !g_page_rt_was) { g_page_next = settings::BUTTONS_PULSE_POLLS; say("map: RT -> next page (the game's RB)"); }
            g_page_lt_was = lt; g_page_rt_was = rt;
            set(state, XINPUT_GAMEPAD_LEFT_SHOULDER, g_page_prev > 0);
            set(state, XINPUT_GAMEPAD_RIGHT_SHOULDER, g_page_next > 0);
            if (g_page_prev > 0) --g_page_prev;
            if (g_page_next > 0) --g_page_next;
            state.Gamepad.bLeftTrigger = 0;
            state.Gamepad.bRightTrigger = 0;
        }
        menu_button_out(state);
        apply_queued(state);
        note_seen(state);
        g_ls_was = ls_click; g_lt_was = lt; g_rs_up_was = rs_up;
        g_flash_pulse = g_turn_pulse = g_run_pulse = 0;
        ++g_rewrites;
        return;
    }

    // ---- in play ----
    // run: each stick click = ONE press of the game's Sprint (LB; the grips never reach LB / RB). The game counts for itself: its option
    // SprintToggleable is on (the pack writes it at every start; Tefa 2026-12-20: "toggle") and it ends the run when James stops. Until b192
    // we held LB down as a second toggle on top: after a stop the next click only let go of it, and the one after that ran (SH2-037)
    if (ls_click && !g_ls_was) { g_run_pulse = settings::BUTTONS_PULSE_POLLS; say("left stick click -> run on / off (one press of the game's LB)"); }
    g_ls_was = ls_click;
    set(state, XINPUT_GAMEPAD_LEFT_SHOULDER, g_run_pulse > 0);
    if (g_run_pulse > 0) --g_run_pulse;
    set(state, XINPUT_GAMEPAD_LEFT_THUMB, false);

    // the face buttons
    // Quest X: nothing in play, never the game's dodge; but back / skip (the game's B) while the game says the player
    // is in a cutscene or cannot move (2026-12-04)
    const bool qx = down(raw, settings::QUEST_X), x_back = g_x_back.load();
    set(state, XINPUT_GAMEPAD_B, x_back && qx);
    if (x_back && qx && !g_qx_was) say("Quest X -> back / skip (the game's B: a cutscene, or the player has no movement control)");
    g_qx_was = qx;
    g_skip_down.store((x_back && qx) || rs_click);
    set(state, XINPUT_GAMEPAD_X, false);                 // Quest B: the magazine (reload.cpp reads it); never the game's reload
    set(state, XINPUT_GAMEPAD_BACK, down(raw, XINPUT_GAMEPAD_BACK) || down(raw, XINPUT_GAMEPAD_Y));   // Y = inventory
    set(state, XINPUT_GAMEPAD_Y, false);
    if (down(raw, XINPUT_GAMEPAD_Y) && !input::held(XINPUT_GAMEPAD_Y)) say("Y -> the inventory (the game's BACK)");

    // dodge: the left stick gives the direction, the right stick's click is the press (the game's B)
    if (rs_click) set(state, XINPUT_GAMEPAD_B, true);
    if (cutscreen::skip_press()) set(state, XINPUT_GAMEPAD_B, true); else if (cutscreen::skip_keep_out()) set(state, XINPUT_GAMEPAD_B, false);   // b198 (SH2-092): cutskip.cpp; both only while a cutscene is on the flat screen
    if (rs_click && g_polls % settings::BUTTONS_LOG_EVERY_POLLS == 0) say("right stick click -> dodge (the game's B)");

    // quick turn: right stick up, a setting
    if (settings::QUICK_TURN_ON && rs_up && !g_rs_up_was) { g_turn_pulse = settings::BUTTONS_PULSE_POLLS; say("right stick up -> quick turn (the game's RB)"); }
    g_rs_up_was = rs_up;
    set(state, XINPUT_GAMEPAD_RIGHT_SHOULDER, g_turn_pulse > 0);
    if (g_turn_pulse > 0) --g_turn_pulse;
    state.Gamepad.sThumbRY = 0;                          // the right stick's up / down is ours; the pack keeps its turn (X)

    // the flashlight: LT alone (with the left grip it is the rack, rack.cpp); the game's aim stance is never asked for
    // b055: only with the flashlight in the hand or the left hand at its spot (the settled list; settings.h)
    if (lt && !g_lt_was && !lg) {
        if (g_flash_ok.load()) { g_flash_pulse = settings::BUTTONS_PULSE_POLLS; say("left trigger alone -> flashlight (the game's right stick click)"); }
        else say("left trigger alone, the flashlight not in the hand and the hand not at the left shoulder: nothing");
    }
    g_lt_was = lt;
    set(state, XINPUT_GAMEPAD_RIGHT_THUMB, g_flash_pulse > 0);
    if (g_flash_pulse > 0) --g_flash_pulse;
    state.Gamepad.bLeftTrigger = 0;
    menu_button_out(state);
    if (constexpr WORD DPAD = XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT; settings::DPAD_KEPT_IN_PLAY && down(state, DPAD)) {
        static bool was = false; static WORD last = 0;
        const WORD d = state.Gamepad.wButtons & DPAD;
        if ((!was || d != last) && g_dpad_kept.fetch_add(1) < 12) LOGI("%s buttons: a direction button of the pad (0x%X) in play: kept from the game (left / down / right would draw the pistol, the shotgun, the rifle)", TAG, d);
        was = true; last = d;
        set(state, DPAD, false);
    }
    apply_queued(state);
    note_seen(state);
    (void)rg;
    ++g_rewrites;
    (void)line;
}

void tick(float delta) {
    keys_tick();
    injector_dpad_tick(delta);
    const bool no_pawn = API::get()->get_local_pawn(0) == nullptr;
    bool open = no_pawn;
    const char* why = no_pawn ? "no player yet" : "play";
    if (!no_pawn) {
        if (widget_focused(settings::MENU_WIDGET_CLASS)) { open = true; why = "the gameplay menu has the focus"; }
        else if (widget_focused(settings::SAVE_MENU_WIDGET_CLASS) || widget_visible(settings::SAVE_MENU_WIDGET_CLASS)) { open = true; why = "the save menu is open"; }   // 2026-10-31: the focus check missed it (X / B were dead in it); IsVisible is false while closed [measured 2026-10-31]
        else if (widget_in_viewport(settings::PAUSE_WIDGET_CLASS)) { open = true; why = "the pause menu is up"; }
        else if (widget_visible(settings::MAP_SECTION_CLASS)) { open = true; why = "the map is open"; }
    }
    g_menu = open;
    input::hands_asleep(open && !no_pawn && !g_keep_lg);   // SH2-131: the grips turn pages now; the map held in the left hand is no such menu
    g_map_showing = !no_pawn && widget_visible(settings::MAP_SECTION_CLASS);
    g_grips_page.store(open && !no_pawn && std::strcmp(why, "the gameplay menu has the focus") == 0);
    // in play: is Quest X the game's back / skip? The game's own cutscene answer, or the controller's movement input
    // switched off (IsMoveInputIgnored: the engine's own; [hypothesis] that this game sets it for its puzzle and
    // reading screens: where it does not, the right stick's click is still the game's B as before)
    bool x_back = false; const char* x_why = "";
    if (!no_pawn && !open) {
        if (game_says_cutscene()) { x_back = true; x_why = "a cutscene"; }
        else if (API::UObject* pc = (API::UObject*)API::get()->get_player_controller(0)) {
            bool ignored = false;
            if (ue::call_ret(pc, L"IsMoveInputIgnored", {}, ignored) && ignored) { x_back = true; x_why = "the player has no movement control"; }
            else if (close_up()) { x_back = true; x_why = "a thing just taken is looked at close up"; }   // F-778: its Back was dead
        }
    }
    g_x_back.store(x_back);
    if (x_back != g_x_back_was && g_mode_logs < settings::BUTTONS_MODE_LOG_MAX) {
        ++g_mode_logs; g_x_back_was = x_back;
        if (x_back) LOGI("%s buttons: Quest X is back / skip now (%s)", TAG, x_why); else LOGI("%s buttons: Quest X is nothing again (play)", TAG);
    }
    if (open != g_menu_was) {
        g_menu_was = open;
        std::snprintf(g_why, sizeof g_why, "%s", why);
        // 2026-12-04: these lines have their own, larger count: with the 80 lines of presses used up, a run's later
        // MENU / PLAY switches went unlogged, and they are what a "the buttons changed" report is read from
        if (g_mode_logs < settings::BUTTONS_MODE_LOG_MAX) {
            ++g_mode_logs;
            LOGI("%s buttons: %s (%s): %u polls, %u rewritten", TAG, open ? "MENU buttons" : "PLAY buttons", why, g_polls, g_rewrites);
        }
    }
}

} // namespace sh2vr::buttons
