// input.cpp -- see input.h
#include "input.h"

#include "common.h"
#include "settings.h"

namespace sh2vr::input {

namespace {
XINPUT_STATE g_now{}, g_last{};
bool g_any = false;
bool trig(BYTE v) { return v > settings::TRIGGER_PRESSED_OVER; }
bool g_asleep = false;
XINPUT_GAMEPAD g_kept{};                    // asleep, or held since: buttons and triggers the hand modules do not see
bool g_kept_grip[2] = {false, false};
} // namespace

namespace { bool raw_grip(bool right); }

void hands_asleep(bool yes) {
    g_asleep = yes;
    if (yes) { g_kept.wButtons = 0xFFFF; g_kept.bLeftTrigger = g_kept.bRightTrigger = 255; g_kept_grip[0] = g_kept_grip[1] = true; return; }
    g_kept.wButtons &= g_now.Gamepad.wButtons;                            // let go since the menu closed: a button again
    if (!trig(g_now.Gamepad.bLeftTrigger)) g_kept.bLeftTrigger = 0;
    if (!trig(g_now.Gamepad.bRightTrigger)) g_kept.bRightTrigger = 0;
    for (int h = 0; h < 2; ++h) if (g_kept_grip[h] && !raw_grip(h == 1)) g_kept_grip[h] = false;
}
bool asleep() { return g_asleep; }

void on_state(const XINPUT_STATE& state) { g_now = state; g_any = true; }
bool g_grip_last[2] = {false, false};
void end_tick() { g_last = g_now; g_grip_last[0] = grip(false); g_grip_last[1] = grip(true); }

bool held(WORD button) { return g_any && (g_kept.wButtons & button) == 0 && (g_now.Gamepad.wButtons & button) != 0; }
bool pressed(WORD button) { return g_any && (g_kept.wButtons & button) == 0 && (g_now.Gamepad.wButtons & button) != 0 && (g_last.Gamepad.wButtons & button) == 0; }
bool left_trigger() { return g_any && g_kept.bLeftTrigger == 0 && trig(g_now.Gamepad.bLeftTrigger); }
bool right_trigger() { return g_any && g_kept.bRightTrigger == 0 && trig(g_now.Gamepad.bRightTrigger); }
bool left_trigger_pressed() { return left_trigger() && !trig(g_last.Gamepad.bLeftTrigger); }
bool right_trigger_pressed() { return right_trigger() && !trig(g_last.Gamepad.bRightTrigger); }

namespace {
bool raw_grip(bool right) {
    const bool pad = g_any && (g_now.Gamepad.wButtons & (right ? XINPUT_GAMEPAD_RIGHT_SHOULDER : XINPUT_GAMEPAD_LEFT_SHOULDER)) != 0;
    static UEVR_ActionHandle action = nullptr;
    static bool asked = false;
    if (!asked) {
        asked = true;
        action = API::VR::get_action_handle(settings::VR_GRIP_ACTION);
        LOGI("%s input: UEVR's VR grip action %s: %s", TAG, settings::VR_GRIP_ACTION, action != nullptr ? "found" : "NOT found (the pad's LB / RB only)");
    }
    if (action == nullptr) return pad;
    const UEVR_InputSourceHandle src = right ? API::VR::get_right_joystick_source() : API::VR::get_left_joystick_source();
    return pad || API::VR::is_action_active(action, src);
}
} // namespace

bool grip(bool right) { return !g_kept_grip[right ? 1 : 0] && raw_grip(right); }

bool grip_pressed(bool right) { return grip(right) && !g_grip_last[right ? 1 : 0]; }

} // namespace sh2vr::input
