// farstore.cpp -- see farstore.h.
#include "farstore.h"

#include <cstdio>
#include <string>

#include "common.h"
#include "settings.h"
#include "uevr/API.hpp"

namespace sh2vr::farstore {
namespace {
float g_look_in = 0.0f;
int g_every = 1, g_said = -1;
unsigned g_frame = 0;
int g_last_set = -1;

int wanted() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_farstore.txt";
    FILE* f = nullptr; int n = settings::FARSTORE_EVERY;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        int a = 0; if (fscanf_s(f, "%d", &a) == 1 && a >= 1 && a <= settings::FARSTORE_EVERY_MAX) n = a;
        fclose(f);
    }
    return n;
}
} // namespace

void tick(float delta) {
    g_look_in -= delta;
    if (g_look_in <= 0.0f) { g_look_in = 1.0f; g_every = wanted(); }
    auto* cm = API::get()->get_console_manager();
    if (cm == nullptr) return;
    static API::IConsoleVariable* update = nullptr; static API::IConsoleVariable* full = nullptr;
    if (update == nullptr) update = cm->find_variable(L"r.Lumen.RadianceCache.Update");
    if (full == nullptr) full = cm->find_variable(L"r.Lumen.RadianceCache.ForceFullUpdate");
    if (update == nullptr) return;
    ++g_frame;
    // on in one frame of N; always on while a full refresh is asked for (lightfresh after a load or a jump)
    const int want = (g_every <= 1 || g_frame % (unsigned)g_every == 0 || (full != nullptr && full->get_int() != 0)) ? 1 : 0;
    if (want != g_last_set) { update->set(want); g_last_set = want; }
    if (g_every != g_said) {
        g_said = g_every;
        LOGI("%s farstore: the bounce light's far store is brought up to date %s (sh2vr_farstore.txt)", TAG,
             g_every <= 1 ? "every frame (the game's own)" : (std::string("in one frame of ") + std::to_string(g_every)).c_str());
    }
}

} // namespace sh2vr::farstore
