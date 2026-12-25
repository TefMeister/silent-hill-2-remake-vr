// rumblelog.h -- what rumble the game asks of the controllers (XInputSetState), which UEVR turns into a buzz in both hands.
// Written 2026-12-25 (SH2-126): in a test run both hands were sent a buzz about four times a second from the opening of a menu
// until some ten seconds after play went on. Found with this file's log (b186): the game makes rumble out of its SOUND, and the
// fading tail of a sound keeps both motors at 0.0001 to 0.003 of full for seconds.
// It cannot be stopped from here [verified-live 2026-12-25, b187, n=1 run]: a rumble under 0.01 was made nothing in this call, and as
// many buzzes went out as before (206 against 193), because UEVR has sent its buzz before a plugin is asked.
#pragma once
#include <windows.h>
#include <Xinput.h>

namespace sh2vr::rumblelog {

void on_set_state(unsigned user_index, const XINPUT_VIBRATION* vibration);   // every call of the game's; read only

} // namespace sh2vr::rumblelog
