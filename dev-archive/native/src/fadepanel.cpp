// fadepanel.cpp -- see fadepanel.h
#include "fadepanel.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "common.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::fadepanel {

namespace {
std::vector<API::UObject*> g_widgets;    // the fade panels alive at the last look
std::set<API::UObject*> g_reported;      // one log line per panel
float g_since_find = settings::FADEPANEL_FIND_S;   // look on the first tick
int g_shown_again = 0;
int g_vis_offset = -1;                   // where the widget keeps its visibility byte (looked up once)
bool g_vis_looked = false;
bool g_keep = false;                     // the switch file: leave the game's panel alone
int g_keep_said = -1;

bool keep_wanted() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::FADEPANEL_KEEP_FILE;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return false;
    std::fclose(f);
    return true;
}
} // namespace

void find(float delta) {
    g_since_find += delta;
    if (g_since_find < settings::FADEPANEL_FIND_S) return;
    g_since_find = 0.0f;
    g_widgets.clear();
    if (API::get()->get_local_pawn(0) == nullptr) return;   // no gameplay HUD without a character (crosshair.cpp, 2026-11-11)
    g_keep = keep_wanted();
    if ((int)g_keep != g_keep_said) {
        g_keep_said = (int)g_keep;
        LOGI("%s fadepanel: the game's HUD fade panel is %s", TAG,
             g_keep ? "LEFT ALONE (sh2vr_fadepanel_keep.txt): the dim box can show" : "kept collapsed (no dim box after a cutscene)");
    }
    if (g_keep) return;
    auto* cls = ue::find_class(settings::FADEPANEL_WIDGET_CLASS);   // loaded with the gameplay HUD
    if (cls == nullptr) return;
    for (auto* w : cls->get_objects_matching(false)) {
        if (!ue::alive(w)) continue;
        g_widgets.push_back(w);
        if (g_reported.insert(w).second)
            LOGI("%s fadepanel: collapsing %s (shown again by the game so far: %d)", TAG, ue::name_of(w).c_str(), g_shown_again);
    }
}

// Every engine tick, after the game's own; the visibility byte read straight from memory as in crosshair.cpp.
void hide() {
    if (g_keep) return;
    for (auto* w : g_widgets) {
        if (!ue::alive(w)) continue;
        uint8_t vis = settings::SLATE_COLLAPSED;
        if (g_vis_offset < 0 && !g_vis_looked) {
            g_vis_looked = true;
            auto* prop = w->get_class()->find_property(L"Visibility");
            if (prop != nullptr) g_vis_offset = prop->get_offset();
        }
        if (g_vis_offset >= 0) {
            vis = *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(w) + g_vis_offset);
            if (vis == settings::SLATE_COLLAPSED) continue;
        } else if (!ue::call_ret(w, L"GetVisibility", {}, vis) || vis == settings::SLATE_COLLAPSED) {
            continue;
        }
        ++g_shown_again;
        ue::call(w, L"SetVisibility", {(int32_t)settings::SLATE_COLLAPSED});
    }
}

int shown_again() { return g_shown_again; }

} // namespace sh2vr::fadepanel
