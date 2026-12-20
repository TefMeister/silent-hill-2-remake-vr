// camshake.cpp -- see camshake.h
#include "camshake.h"

#include <cstdio>
#include <set>
#include <string>

#include "common.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::camshake {

namespace {
float g_since = settings::CAMSHAKE_CHECK_S;   // look on the first tick
std::set<API::UObject*> g_ours;               // modifiers we disabled (enabled again when the headset goes off)
std::set<API::UObject*> g_reported;
int g_keep_said = -1, g_lines = 0;

bool keep_wanted() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::CAMSHAKE_KEEP_FILE;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return false;
    std::fclose(f);
    return true;
}

void give_back() {
    for (auto* m : g_ours)
        if (ue::alive(m)) ue::call(m, L"EnableModifier", {});
    if (!g_ours.empty() && g_lines++ < settings::CAMSHAKE_LOG_MAX) LOGI("%s camshake: %zu shake modifier(s) given back", TAG, g_ours.size());
    g_ours.clear();
}
} // namespace

void tick(float delta) {
    g_since += delta;
    if (g_since < settings::CAMSHAKE_CHECK_S) return;
    g_since = 0.0f;
    const bool keep = keep_wanted();
    if ((int)keep != g_keep_said) {
        g_keep_said = (int)keep;
        LOGI("%s camshake: camera shake in VR is %s", TAG, keep ? "LEFT ON (sh2vr_camshake_keep.txt)" : "off (the shake modifier disabled)");
    }
    const auto* vr = API::get()->param()->vr;
    const bool hmd = vr != nullptr && vr->is_hmd_active();
    if (keep || !hmd) { give_back(); return; }
    auto* cls = ue::find_class(settings::CAMSHAKE_MODIFIER_CLASS);   // native, Engine: always loaded
    if (cls == nullptr) return;
    for (auto* m : cls->get_objects_matching(false)) {
        if (!ue::alive(m)) continue;
        bool before = false;
        if (!ue::call_ret(m, L"IsDisabled", {}, before)) continue;
        if (before) continue;   // already off (ours, or the game's own)
        ue::call(m, L"DisableModifier", {true});   // immediately, no blend out
        bool after = false;
        ue::call_ret(m, L"IsDisabled", {}, after);
        g_ours.insert(m);
        if (g_reported.insert(m).second && g_lines++ < settings::CAMSHAKE_LOG_MAX)
            LOGI("%s camshake: %s disabled: before %s, after %s", TAG, ue::name_of(m).c_str(), before ? "off" : "ON", after ? "off" : "STILL ON");
    }
}

} // namespace sh2vr::camshake
