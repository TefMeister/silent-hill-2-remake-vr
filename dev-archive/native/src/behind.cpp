// behind.cpp -- see behind.h. Silent Hill 2 pauses itself when its window loses the front. That is right for a player and in
// the way of a test run on a PC somebody is using. With settings::BEHIND_FILE in the profile folder (put there by the test
// tools, never shipped) the three window messages that say "you are not in front any more" are kept from the game.
#include "behind.h"

#include <atomic>

#include "common.h"
#include "settings.h"

namespace sh2vr::behind {

namespace {
std::atomic<bool> g_on{false};
std::atomic<int> g_kept{0};
bool switch_there() {
    const std::wstring path = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::BEHIND_FILE;
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}
} // namespace

bool passes(UINT msg, WPARAM wparam) {
    if (!g_on.load()) return true;
    const bool lost = (msg == WM_ACTIVATEAPP && wparam == FALSE) || (msg == WM_ACTIVATE && LOWORD(wparam) == WA_INACTIVE) || msg == WM_KILLFOCUS;
    if (!lost) return true;
    if (g_kept.fetch_add(1) < 9) LOGI("%s behind: another window came to the front: message 0x%X kept from the game, it runs on", TAG, msg);
    return false;
}

void tick(float delta) {
    static float since = 1.0f;
    if ((since += delta) < 1.0f) return;
    since = 0.0f;
    const bool on = switch_there();
    if (on != g_on.exchange(on)) LOGI("%s behind: the game %s", TAG, on ? "runs on behind other windows (a test run: the switch file is there)" : "pauses behind other windows, as it always did");
}

} // namespace sh2vr::behind
