// devcvars.cpp -- see devcvars.h.
#include "devcvars.h"

#include <windows.h>

#include <cmath>
#include <cstdlib>
#include <cwchar>
#include <fstream>
#include <string>
#include <vector>

#include "common.h"
#include "cvarhold.h"
#include "settings.h"
#include "smooth.h"
#include "uevr/API.hpp"

namespace sh2vr::devcvars {

namespace {
constexpr float CHECK_S = 1.0f;
constexpr const wchar_t* FILE_NAME = L"sh2vr_devcvars.txt";
float g_since = CHECK_S;
FILETIME g_seen{};
// SH2-182 (F-760, 2026-12-30): the ONE line of the file that is kept in force. The game writes its DLSS mode's size (58) back
// before each load screen, so the chosen 67 held at the main menu only. The other lines are not kept: play has been judged with
// them as they are, and whether the game takes any of them back is only written to the log (g_put, once a line).
constexpr const wchar_t* HELD_NAME = L"r.ScreenPercentage";
CvarHold g_hold;
struct Put { std::wstring name; API::IConsoleVariable* var; float value; bool said; };
std::vector<Put> g_put;

std::wstring path() { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + FILE_NAME; }

bool changed(const std::wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return false;   // no file: nothing to do
    if (CompareFileTime(&a.ftLastWriteTime, &g_seen) == 0) return false;
    g_seen = a.ftLastWriteTime;
    return true;
}

// once a second, whether or not the file changed
void look_again(float dt) {
    for (Put& p : g_put) {
        const float now = p.var->get_float();
        if (p.name == HELD_NAME) {
            const auto what = g_hold.look(now, dt);
            if (what == CvarHold::Do::PUT) {
                p.var->set(g_hold.want());
                LOGI("%s devcvars: the game put %ls back to %g; the file's value again: it reads %g", TAG, p.name.c_str(), now, p.var->get_float());
            } else if (what == CvarHold::Do::GIVE_UP) {
                LOGW("%s devcvars: %ls is put back to %g again and again (%d times within %g s): left alone until the file is written again", TAG,
                     p.name.c_str(), now, CvarHold::MAX_PUTS, CvarHold::WINDOW_S);
            }
        } else if (!p.said && std::fabs(now - p.value) > 0.001f) {
            p.said = true;
            LOGI("%s devcvars: NOT in force any more: %ls reads %g, the file had put %g (only said, nothing changed)", TAG, p.name.c_str(), now, p.value);
        }
    }
}
} // namespace

void tick(float delta) {
    g_since += delta;
    if (g_since < CHECK_S) return;
    const float dt = g_since;
    g_since = 0.0f;
    const std::wstring p = path();
    if (!changed(p)) { look_again(dt); return; }
    auto* cm = API::get()->get_console_manager();
    if (cm == nullptr) return;
    std::wifstream f(p.c_str());
    std::wstring line;
    int applied = 0, missing = 0;
    g_hold.release();   // the file as it is now decides again
    g_put.clear();
    while (std::getline(f, line)) {
        const size_t hash = line.find(L'#');
        if (hash != std::wstring::npos) line.erase(hash);
        const size_t a = line.find_first_not_of(L" \t\r");
        if (a == std::wstring::npos) continue;
        const size_t b = line.find_first_of(L" \t=", a);
        if (b == std::wstring::npos) continue;
        const std::wstring name = line.substr(a, b - a);
        const size_t c = line.find_first_not_of(L" \t=", b);
        if (c == std::wstring::npos) continue;
        if (name == L"sh2vr") {
            // "sh2vr smooth_gun <0..10>" / "sh2vr smooth_melee <0..10>": the weapon smoothing's strengths, live (2026-11-15)
            const size_t e = line.find_first_of(L" \t=", c);
            const size_t v0 = e == std::wstring::npos ? e : line.find_first_not_of(L" \t=", e);
            if (v0 == std::wstring::npos) continue;
            const std::wstring key = line.substr(c, e - c);
            const double val = std::wcstod(line.c_str() + v0, nullptr);
            if (key == L"smooth_gun") { smooth::set_strength(smooth::Kind::GUN, val); ++applied; }
            else if (key == L"smooth_melee") { smooth::set_strength(smooth::Kind::MELEE, val); ++applied; }
            else { ++missing; LOGW("%s devcvars: sh2vr %ls is not a setting", TAG, key.c_str()); }
            continue;
        }
        if (name == L"uevr") {
            // "uevr <Setting> <value>": one of the VR injector's own settings (the names in its config.txt), set
            // while the game runs. Made for VR_RenderingMethod: its author says to switch the alternate-eye warp on
            // AFTER the inject, and starting with it on crashed on the real headset (2026-11-12).
            const size_t e = line.find_first_of(L" \t=", c);
            const size_t v0 = e == std::wstring::npos ? e : line.find_first_not_of(L" \t=", e);
            if (v0 == std::wstring::npos) continue;
            const size_t v1 = line.find_last_not_of(L" \t\r");
            std::string key, val;
            for (wchar_t ch : line.substr(c, e - c)) key.push_back((char)ch);
            for (wchar_t ch : line.substr(v0, v1 - v0 + 1)) val.push_back((char)ch);
            const std::string before = API::VR::get_mod_value<std::string>(key);
            API::get()->param()->vr->set_mod_value(key.c_str(), val.c_str());   // the header's template only compiles for numbers
            ++applied;
            LOGI("%s devcvars: uevr %s %s -> %s", TAG, key.c_str(), before.c_str(),
                 API::VR::get_mod_value<std::string>(key).c_str());
            continue;
        }
        const float value = (float)std::wcstod(line.c_str() + c, nullptr);
        auto* v = cm->find_variable(name);
        if (v == nullptr) {
            ++missing;
            LOGW("%s devcvars: %ls is not in this build", TAG, name.c_str());
            continue;
        }
        const float before = v->get_float();
        v->set(value);
        ++applied;
        // SH2-157 (2026-12-26): r.Streaming.PoolSize refused the plain set (4096 -> 4096, by this file and by the
        // connector). Read in the exe: the game sizes it ONCE from the card's memory and sets it with the engine's
        // highest setter rank, "by console" (exe + 0x120245B .. + 0x12024C7). WHY the plain set loses is not proven
        // (the injector's setter source is not on this PC), so this is measured, not assumed: only when a value did
        // not take, it is asked again with the console's rank, then as a typed console line; the log says which took.
        const auto took = [&] { return std::fabs(v->get_float() - value) <= 0.0005f; };
        const char* how = "";
        if (!took() && std::fabs(before - value) > 0.0005f) {
            wchar_t text[48];
            swprintf_s(text, L"%g", (double)value);
            v->set_ex(text, settings::CVAR_SET_BY_CONSOLE);
            how = " (the plain set was refused; taken with the console's rank)";
            if (!took()) {
                API::get()->execute_command(name + L" " + text);
                how = took() ? " (refused twice; taken as a typed console line)" : " (REFUSED three ways: plain, the console's rank, a console line)";
            }
        }
        LOGI("%s devcvars: %ls %g -> %g%s", TAG, name.c_str(), before, v->get_float(), how);
        std::erase_if(g_put, [&](const Put& q) { return q.name == name; });   // the same name twice: the last line counts
        g_put.push_back({name, v, v->get_float(), false});
        if (name == HELD_NAME) g_hold.arm(value);
    }
    LOGI("%s devcvars: file read, %d applied, %d not found", TAG, applied, missing);
}

} // namespace sh2vr::devcvars
