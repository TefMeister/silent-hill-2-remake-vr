// loadscreen.h -- the game's load screen ("PRESS ANY BUTTON TO PLAY"): is it on the screen right now, and what else is. Moved out of
// lightfresh.cpp 2026-12-25 (b196) so that loadblack.cpp asks the same question the same way.
#pragma once

namespace sh2vr::loadscreen {

int up();                              // 1 on the screen, 0 not, -1 its class is not known to the engine
void list_widgets(const char* when);   // one log line naming the widget classes on the screen (the first few of a run)

} // namespace sh2vr::loadscreen
