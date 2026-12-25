// behind.h -- the game runs on while another window is in front (2026-12-25, Tefa: "can you run sh2 on the background?").
#pragma once

#include <windows.h>

namespace sh2vr::behind {

// From the plugin's on_message, before the game sees it: false = this message is kept from the game.
bool passes(UINT msg, WPARAM wparam);
void tick(float delta);   // looks for the switch file once a second

} // namespace sh2vr::behind
