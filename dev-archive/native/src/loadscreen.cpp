// loadscreen.cpp -- see loadscreen.h.
#include "loadscreen.h"

#include <string>

#include "common.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::loadscreen {

namespace {
int g_lists = 0;   // widget lists logged this run
}

int up() {
    auto* cls = ue::find_class(settings::LOAD_SCREEN_WIDGET_CLASS);
    if (cls == nullptr) return -1;
    for (auto* w : cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(w)) continue;
        bool in = false, vis = false;   // in the viewport AND visible: a widget can linger in the viewport hidden (the pause menu did, b055)
        if (ue::call_ret(w, L"IsInViewport", {}, in) && in && ue::call_ret(w, L"IsVisible", {}, vis) && vis) return 1;
    }
    return 0;
}

// the evidence for the class above, and for what fades at the main menu's Continue (SH2-089)
void list_widgets(const char* when) {
    if (++g_lists > settings::LOADSCREEN_LISTS_MAX) return;
    auto* cls = ue::find_class(L"Class /Script/UMG.UserWidget");
    if (cls == nullptr) return;
    std::string line; int n = 0, seen = 0;
    for (auto* w : cls->get_objects_matching<API::UObject>(false)) {
        if (!ue::alive(w)) continue;
        bool in = false;
        if (!ue::call_ret(w, L"IsInViewport", {}, in) || !in) continue;
        ++seen;
        if (n >= settings::LIGHTFRESH_WIDGET_LIST_MAX) continue;
        std::string c = ue::name_of(reinterpret_cast<API::UObject*>(w->get_class()));
        const size_t dot = c.rfind('.');
        if (dot != std::string::npos) c = c.substr(dot + 1);
        if (("," + line + ",").find("," + c + ",") != std::string::npos) continue;
        line += (n++ ? "," : "") + c;
    }
    LOGI("%s loadscreen: %s, %d widget(s) on the screen: %s", TAG, when, seen, line.empty() ? "none" : line.c_str());
}

} // namespace sh2vr::loadscreen
