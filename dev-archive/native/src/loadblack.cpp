// loadblack.cpp -- see loadblack.h.
#include "loadblack.h"

#include <windows.h>

#include <string>

#include "common.h"
#include "cutscreen.h"
#include "lightfresh.h"
#include "loadscreen.h"
#include "loadwatch.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::loadblack {

namespace {
LoadWatch g_watch{settings::LOADBLACK_LOOK_S, settings::LOADBLACK_GONE_LOOKS, settings::LOADBLACK_MAX_S};
bool g_unknown = false;     // the class is not there: never asked again (a failed lookup walks every object, ue.cpp)
bool g_off = false;         // the switch file, read when a load screen comes
int g_said = 0;
int g_frames = 0, g_refused = 0;
AfterHold g_after{settings::LOADBLACK_AFTER_REFRESH_S, settings::LOADBLACK_REFRESH_MAX_S};   // b240: black until the light is fresh

bool say() { return g_said < settings::LOADBLACK_LOG_MAX && ++g_said; }

bool off_file() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::LOADBLACK_OFF_FILE;
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}
} // namespace

void tick(float delta) {
    if (!settings::LOADBLACK_ON || g_unknown) return;
    int seen = LoadWatch::NOT_LOOKED;
    if (g_watch.look_due(delta)) {
        seen = loadscreen::up();
        if (seen < 0) {
            g_unknown = true;
            LOGW("%s loadblack: the load screen's class is not known to the engine: the world is not blacked out at loads", TAG);
            return;
        }
    }
    switch (g_watch.step(delta, seen)) {
    case LoadWatch::Say::CAME:
        g_off = off_file();
        g_after.drop();
        g_frames = 0; g_refused = 0;
        if (say()) LOGI("%s loadblack: the load screen is up (%s): %s", TAG, API::get()->get_local_pawn(0) != nullptr ? "the player is there" : "no player yet", g_off ? "left as it is (sh2vr_noloadblack.txt)" : "the world goes black");
        loadscreen::list_widgets("the load screen came");
        break;
    case LoadWatch::Say::WENT:
    case LoadWatch::Say::TOO_LONG: {
        if (g_off) break;
        const bool theirs = cutscreen::holds_black();   // a cutscene right behind the load: its own black, its own way back
        if (!theirs && lightfresh::after_load_waiting()) {   // b240: the far light is stale until the refresh has run
            g_after.start();
            if (say()) LOGI("%s loadblack: the load screen went away after %.1f s: the black stays until the light is refreshed", TAG, g_watch.seconds());
            break;
        }
        const bool ok = !theirs && cutscreen::fade(1.0f, 0.0f, settings::LOADBLACK_FADE_IN_S, false);
        if (say()) LOGI("%s loadblack: %s after %.1f s (%d frame(s) of black, %d refused): %s", TAG, g_watch.up() ? "held too long, let go by time" : "the load screen went away", g_watch.seconds(), g_frames, g_refused,
                        theirs ? "a cutscene holds the black now" : ok ? "the world fades in" : "the fade in was REFUSED");
        break;
    }
    case LoadWatch::Say::NOTHING: break;
    }
    if (g_after.on && !g_off) {
        if (cutscreen::holds_black()) g_after.drop();   // a cutscene took the black over
        else if (g_after.step(delta, lightfresh::after_load_waiting())) {
            const bool ok = cutscreen::fade(1.0f, 0.0f, settings::LOADBLACK_FADE_IN_S, false);
            if (say()) LOGI("%s loadblack: %s, %.1f s after the load screen: %s", TAG, g_after.timed_out() ? "the light refresh did not come, let go by time" : "the light is refreshed", g_after.s, ok ? "the world fades in" : "the fade in was REFUSED");
            return;
        } else { cutscreen::black_now(); return; }
    }
    if (!g_watch.black() || g_off) return;
    if (!cutscreen::black_now()) { ++g_refused; return; }   // no camera manager in this frame: a world on its way out or in
    if (g_frames++ == 0 && say()) {
        API::UObject* pc = API::get()->get_player_controller(0);
        auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
        const float* a = cm != nullptr && ue::alive(*cm) ? ue::prop<float>(*cm, L"FadeAmount") : nullptr;
        if (a != nullptr) LOGI("%s loadblack: black set, the camera says %.2f", TAG, *a);
        else LOGI("%s loadblack: black set (the camera's amount cannot be read by name)", TAG);
    }
}

} // namespace sh2vr::loadblack
