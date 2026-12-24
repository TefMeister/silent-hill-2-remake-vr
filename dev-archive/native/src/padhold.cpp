// padhold.cpp -- see padhold.h
#include "padhold.h"

#include <atomic>
#include <cstdio>
#include <string>

#include "common.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::padhold {

namespace {
// ---- the hold (XInput callback; read from the tick through atomics) ----
std::atomic<bool> g_hold_on{true};        // sh2vr_padhold_off.txt absent
std::atomic<bool> g_hmd{false};           // the headset up, refreshed by the tick (no API call per poll)
std::atomic<int> g_held_calls{0};         // polls turned from "not connected" into "connected"
std::atomic<int> g_held_spells{0};        // times a run of such polls began (a lapse of UEVR's pretence)
std::atomic<bool> g_holding{false};       // the last poll of the lowest slot was one of ours
std::atomic<bool> g_spell_started{false}, g_spell_ended{false};   // edges, logged by the tick (no logging inside the poll)

// ---- who reads the pad, and which slots (DC-002, 2026-12-23): counted in the poll, said by the tick; it changes nothing ----
std::atomic<DWORD> g_poll_thread{0};          // the thread of the first poll
std::atomic<int> g_polls_elsewhere{0};        // polls on any other thread than that one
std::atomic<int> g_slot_polls[XUSER_MAX_COUNT]{}, g_slot_empty[XUSER_MAX_COUNT]{};   // by slot: polls, and those answered "not connected"
std::atomic<bool> g_slot_held{false};         // the slot in use last had a button or a trigger down
std::atomic<int> g_let_go{0};                 // an answer with nothing down (another slot's, or a lapse) came right after that: read as "let go"
float g_watch_s = 0.0f;
int g_watch_ticks = 0, g_watch_lines = 0, g_said_elsewhere = 0, g_said_let_go = 0;

// ---- the box watch (tick) ----
bool g_dismiss_on = true;                 // sh2vr_padbox_off.txt absent
float g_since_files = settings::PADHOLD_FILES_S;   // read the switch files on the first tick
float g_since_look = 0.0f;
bool g_box_up = false;
float g_box_time = 0.0f;                  // how long the current box has been up
int g_boxes = 0;                          // boxes seen this run
int g_tries = 0;                          // A presses on the current box
float g_since_press = 0.0f;
std::atomic<int> g_press_polls{0};        // polls left with pad A held down (set by the tick, used by press_out)
float g_after_box = -1.0f;                // seconds since a box we saw went; < 0 = no clean-up window
bool g_returned = false;                  // ReturnToGame tried in this window
int g_said_hold = -1, g_said_dismiss = -1;
int g_lines = 0;

bool file_there(const wchar_t* name) {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return false;
    std::fclose(f);
    return true;
}

uint32_t lowest_slot() {
    const auto* vr = API::get()->param()->vr;
    if (vr == nullptr || vr->get_lowest_xinput_index == nullptr) return 0;   // the fork's table may leave it empty
    return vr->get_lowest_xinput_index();
}

bool say_ok() { return g_lines++ < settings::PADHOLD_LOG_MAX; }

void count_poll(DWORD answer, uint32_t slot, uint32_t in_use, const XINPUT_STATE& s) {
    const DWORD me = GetCurrentThreadId();
    DWORD first = 0;
    if (!g_poll_thread.compare_exchange_strong(first, me) && first != me) g_polls_elsewhere.fetch_add(1, std::memory_order_relaxed);
    const bool lapse = answer != ERROR_SUCCESS;
    if (slot < XUSER_MAX_COUNT) {
        g_slot_polls[slot].fetch_add(1, std::memory_order_relaxed);
        if (lapse) g_slot_empty[slot].fetch_add(1, std::memory_order_relaxed);
    }
    const bool held = !lapse && (s.Gamepad.wButtons != 0 || s.Gamepad.bLeftTrigger > settings::TRIGGER_PRESSED_OVER || s.Gamepad.bRightTrigger > settings::TRIGGER_PRESSED_OVER);
    if (slot == in_use && !lapse) g_slot_held.store(held, std::memory_order_relaxed);
    else if (!held && g_slot_held.load(std::memory_order_relaxed)) {
        g_let_go.fetch_add(1, std::memory_order_relaxed);
        if (slot == in_use) g_slot_held.store(false, std::memory_order_relaxed);   // a lapse lets go once, however long it lasts
    }
}

void say_polls(float delta) {
    const DWORD poll = g_poll_thread.load(std::memory_order_relaxed);
    if (poll == 0 || g_watch_lines >= settings::PADWATCH_LINES) return;   // the game has not asked for the pad yet
    g_watch_s += delta;
    ++g_watch_ticks;
    const int elsewhere = g_polls_elsewhere.load(std::memory_order_relaxed), let_go = g_let_go.load(std::memory_order_relaxed);
    const bool news = (elsewhere > 0 && g_said_elsewhere == 0) || let_go > g_said_let_go;
    if (g_watch_lines == 0 ? g_watch_s < settings::PADWATCH_FIRST_S : (!news || g_watch_s < settings::PADWATCH_AGAIN_S)) return;
    ++g_watch_lines;
    g_watch_s = 0.0f;
    g_said_elsewhere = elsewhere;
    g_said_let_go = let_go;
    const DWORD me = GetCurrentThreadId();
    LOGI("%s padwatch: the pad is read on thread %lu, our tick runs on %lu: %s; %d poll(s) on other threads; %d tick(s) since the first poll, polls by slot %d %d %d %d, of them 'not connected' %d %d %d %d, the slot in use is %u; a held button read as let go %d time(s)", TAG,
         poll, me, poll == me ? "THE SAME" : "DIFFERENT", elsewhere, g_watch_ticks, g_slot_polls[0].load(), g_slot_polls[1].load(), g_slot_polls[2].load(), g_slot_polls[3].load(),
         g_slot_empty[0].load(), g_slot_empty[1].load(), g_slot_empty[2].load(), g_slot_empty[3].load(), lowest_slot(), let_go);
}

bool box_visible() {
    auto* cls = ue::find_class(settings::PADBOX_NATIVE_CLASS);   // native: always loaded, so no 85 ms failed lookups
    if (cls == nullptr) return false;
    for (auto* w : cls->get_objects_matching(false)) {
        if (!ue::alive(w)) continue;
        bool vis = false;
        if (ue::call_ret(w, L"IsVisible", {}, vis) && vis) return true;
    }
    return false;
}

bool game_paused(bool& paused) {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) return false;
    return ue::call_ret(ue::cdo(L"Class /Script/Engine.GameplayStatics"), L"IsGamePaused", {pawn}, paused);
}

// after a box we saw went: the pause menu's own way back first, then the engine's switch (padbox.py's order, which
// works from outside [verified-live 2026-12-10, n=3, KNOWN.md])
void clean_up(float delta) {
    g_after_box += delta;
    if (g_after_box > settings::PADBOX_CLEANUP_S) { g_after_box = -1.0f; return; }
    if (g_after_box < settings::PADBOX_SETTLE_S) return;   // let the game finish closing the box first
    bool paused = false;
    if (!game_paused(paused)) return;
    if (!paused) {
        if (say_ok()) LOGI("%s padbox: back in play %.1f s after the box went", TAG, g_after_box);
        g_after_box = -1.0f;
        return;
    }
    if (!g_returned) {
        g_returned = true;
        int menus = 0;
        if (auto* cls = ue::find_class(settings::PAUSE_WIDGET_CLASS)) {
            for (auto* m : cls->get_objects_matching(false)) {
                if (!ue::alive(m)) continue;
                ++menus;
                ue::call(m, L"ReturnToGame", {});
            }
        }
        if (say_ok()) LOGI("%s padbox: still paused after the box: ReturnToGame on %d pause menu(s)", TAG, menus);
        return;
    }
    if (g_after_box >= settings::PADBOX_SETTLE_S * 2.0f) {
        API::UObject* pawn = API::get()->get_local_pawn(0);
        const bool ok = pawn != nullptr && ue::call(ue::cdo(L"Class /Script/Engine.GameplayStatics"), L"SetGamePaused", {pawn, false});
        if (say_ok()) LOGI("%s padbox: still paused: the engine's SetGamePaused(false) %s", TAG, ok ? "called" : "FAILED");
        g_after_box = -1.0f;
    }
}
} // namespace

void on_state(uint32_t* retval, uint32_t user_index, XINPUT_STATE* state) {
    if (retval == nullptr || state == nullptr) return;
    const uint32_t in_use = lowest_slot();
    count_poll(*retval, user_index, in_use, *state);   // DC-002: before anything is changed
    if (user_index != in_use) return;
    const bool lapse = *retval != ERROR_SUCCESS;
    if (lapse && g_hold_on.load(std::memory_order_relaxed) && g_hmd.load(std::memory_order_relaxed)) {
        const DWORD packet = state->dwPacketNumber;
        ZeroMemory(state, sizeof(XINPUT_STATE));
        state->dwPacketNumber = packet;   // unchanged packet = "nothing new" to the game
        *retval = ERROR_SUCCESS;
        g_held_calls.fetch_add(1, std::memory_order_relaxed);
        if (!g_holding.exchange(true)) { g_held_spells.fetch_add(1, std::memory_order_relaxed); g_spell_started = true; }
    } else if (!lapse && g_holding.exchange(false)) {
        g_spell_ended = true;   // the slot answered "connected" by itself again (UEVR's pretence back, or a real pad)
    }
}

void press_out(uint32_t user_index, XINPUT_STATE* state) {
    if (state == nullptr || user_index != lowest_slot()) return;
    const int left = g_press_polls.load(std::memory_order_relaxed);
    if (left <= 0) return;
    g_press_polls.store(left - 1, std::memory_order_relaxed);
    state->Gamepad.wButtons |= XINPUT_GAMEPAD_A;
}

void tick(float delta) {
    const auto* vr = API::get()->param()->vr;
    const bool hmd = vr != nullptr && vr->is_hmd_active();
    g_hmd = hmd;
    say_polls(delta);

    g_since_files += delta;
    if (g_since_files >= settings::PADHOLD_FILES_S) {
        g_since_files = 0.0f;
        g_hold_on = !file_there(settings::PADHOLD_OFF_FILE);
        g_dismiss_on = !file_there(settings::PADBOX_OFF_FILE);
        if ((int)g_hold_on.load() != g_said_hold || (int)g_dismiss_on != g_said_dismiss) {
            g_said_hold = (int)g_hold_on.load();
            g_said_dismiss = (int)g_dismiss_on;
            LOGI("%s padhold: the pad slot is %s in VR; the 'controller disconnected' box is %s", TAG,
                 g_hold_on ? "HELD connected" : "NOT held (sh2vr_padhold_off.txt)",
                 g_dismiss_on ? "dismissed by itself" : "only logged (sh2vr_padbox_off.txt)");
        }
    }

    if (g_spell_started.exchange(false) && say_ok())
        LOGI("%s padhold: the slot said 'not connected': held as connected (lapse %d, %d polls held so far)", TAG,
             g_held_spells.load(), g_held_calls.load());
    if (g_spell_ended.exchange(false) && say_ok())
        LOGI("%s padhold: the slot answers 'connected' by itself again (%d polls held so far)", TAG, g_held_calls.load());

    if (g_after_box >= 0.0f) clean_up(delta);
    if (!hmd) { g_box_up = false; return; }

    g_since_look += delta;
    g_since_press += delta;
    if (g_box_up) g_box_time += delta;
    const float every = g_box_up ? settings::PADBOX_LOOK_UP_S : settings::PADBOX_LOOK_S;
    if (g_since_look < every) return;
    g_since_look = 0.0f;

    const bool up = box_visible();
    if (up && !g_box_up) {
        g_box_up = true; g_box_time = 0.0f; g_tries = 0; g_since_press = settings::PADBOX_RETRY_S; ++g_boxes;
        if (say_ok()) LOGI("%s padbox: the 'controller disconnected' box is UP (box %d this run; pad held %d polls in %d lapse(s))", TAG,
                           g_boxes, g_held_calls.load(), g_held_spells.load());
    } else if (!up && g_box_up) {
        g_box_up = false;
        if (say_ok()) LOGI("%s padbox: the box is gone after %.1f s (%d A press(es) of ours)", TAG, g_box_time, g_tries);
        if (g_dismiss_on) { g_after_box = 0.0f; g_returned = false; }
    }
    if (g_box_up && g_dismiss_on && g_tries < settings::PADBOX_TRIES && g_since_press >= settings::PADBOX_RETRY_S) {
        g_since_press = 0.0f;
        ++g_tries;
        g_press_polls = settings::PADBOX_PRESS_POLLS;
        if (say_ok()) LOGI("%s padbox: pad A pressed for the box (try %d of %d)", TAG, g_tries, settings::PADBOX_TRIES);
    }
}

} // namespace sh2vr::padhold
