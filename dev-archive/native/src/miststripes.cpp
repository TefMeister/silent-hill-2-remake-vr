// miststripes.cpp -- see miststripes.h.
#include "miststripes.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "common.h"
#include "settings.h"
#include "uevr/API.hpp"

namespace sh2vr::miststripes {

namespace {
struct Value {
    const wchar_t* name; const char* plain;
    float game = 0.0f;      // what the game had when we first changed it
    bool ours = false;      // we have changed it: put `game` back when asked to stand down
};
Value g_memory{L"r.VolumetricFog.HistoryWeight", "the fog's memory"};
Value g_jitter{L"r.Lumen.TranslucencyVolume.Temporal.Jitter", "the mist light grid's jitter"};
float g_since = 0.0f;
int g_on = -1;              // what the last check found (-1 not looked yet)
int g_said = 0;

// the switch file: there = on; it may hold "<fog memory> <jitter>". Only its entry is asked for at a check (cheap); it is opened and
// read only when it is new or was written since the last look (b270: opening it twice a second was a 1.5 ms job on the game thread).
unsigned long long g_written = 0; float g_file_memory = -1.0f, g_file_jitter = -1.0f;
bool read_switch(float& memory, float& jitter) {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_miststripes.txt";
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d) || (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) { g_written = 0; return false; }
    const unsigned long long w = (static_cast<unsigned long long>(d.ftLastWriteTime.dwHighDateTime) << 32) | d.ftLastWriteTime.dwLowDateTime;
    if (w != g_written) {
        g_written = w; g_file_memory = g_file_jitter = -1.0f;
        FILE* f = nullptr;
        if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
            float a = 0.0f, b = 0.0f;
            const int n = fscanf_s(f, "%f %f", &a, &b);
            fclose(f);
            if (n >= 1 && a >= 0.0f && a <= 0.99f) g_file_memory = a;
            if (n >= 2 && (b == 0.0f || b == 1.0f)) g_file_jitter = b;
        }
    }
    if (g_file_memory >= 0.0f) memory = g_file_memory;
    if (g_file_jitter >= 0.0f) jitter = g_file_jitter;
    return true;
}

void put(API::FConsoleManager* cm, Value& v, bool on, float want) {
    if (!on && !v.ours) return;
    auto* c = cm->find_variable(v.name);
    if (c == nullptr) return;
    const float before = c->get_float();
    if (on && !v.ours) { v.game = before; v.ours = true; }
    const float to = on ? want : v.game;
    if (!on) v.ours = false;
    if (std::fabs(before - to) < 0.001f) return;
    c->set(to);
    if (g_said < settings::MISTSTRIPES_MAX_SAID) { ++g_said; LOGI("%s miststripes: %s (%ls) %g -> %g%s", TAG, v.plain, v.name, before, c->get_float(), on ? "" : " (the game's own again)"); }
}
} // namespace

void tick(float delta) {
    g_since += delta;
    if (g_since < settings::MISTSTRIPES_CHECK_S) return;
    g_since = 0.0f;
    float memory = settings::MISTSTRIPES_FOG_MEMORY, jitter = settings::MISTSTRIPES_LIGHT_JITTER;
    const bool on = read_switch(memory, jitter);
    if (!on && g_on <= 0 && !g_memory.ours && !g_jitter.ours) { g_on = 0; return; }
    auto* cm = API::get()->get_console_manager();
    if (cm == nullptr) return;
    if ((on ? 1 : 0) != g_on) {
        g_on = on ? 1 : 0; g_said = 0;
        LOGI("%s miststripes: the cure for the upright stripes in the mist is %s (sh2vr_miststripes.txt %s)%s", TAG, on ? "ON" : "off again", on ? "is in the profile" : "is gone",
             on ? ": the fog's memory shortened and the mist light grid's jitter off" : ": the game's own two values go back");
    }
    put(cm, g_memory, on, memory);
    put(cm, g_jitter, on, jitter);
}

} // namespace sh2vr::miststripes
