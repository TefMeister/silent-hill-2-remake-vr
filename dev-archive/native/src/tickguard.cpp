// tickguard.cpp -- see tickguard.h.
#include "tickguard.h"

#include <windows.h>

#include <cstdint>
#include <string>

#include "common.h"
#include "settings.h"
#include "tickguard_slots.h"

namespace sh2vr::tickguard {

namespace {
namespace slots = tickguard_slots;

bool g_done = false;
slots::Tick g_real_james = nullptr, g_real_parts = nullptr;
volatile long g_left_out = 0;
long g_said = 0;
float g_since = 0.0f;
unsigned long long g_said_ms = 0;

uint8_t* exe() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }

// the world the game finds for this object and that world's game mode; could not be asked = "there is one" (the game's tick runs)
bool has_mode(void* self) {
    __try {
        using World = void* (*)(void*);
        void* world = (*reinterpret_cast<World**>(self))[settings::MODEGUARD_GETWORLD_SLOT / sizeof(void*)](self);
        return world == nullptr || *reinterpret_cast<void**>(static_cast<uint8_t*>(world) + settings::MODEGUARD_WORLD_MODE) != nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return true; }
}

void james_tick(void* self, float delta, uintptr_t third, uintptr_t fourth) {
    if (has_mode(self)) { g_real_james(self, delta, third, fourth); return; }
    InterlockedIncrement(&g_left_out);
}
void parts_tick(void* self, float delta, uintptr_t third, uintptr_t fourth) {
    if (has_mode(self)) { g_real_parts(self, delta, third, fourth); return; }
    InterlockedIncrement(&g_left_out);
}

void install() {
    void* james = exe() + settings::TICKGUARD_JAMES_RVA;
    void* parts = exe() + settings::TICKGUARD_PARTS_RVA;
    // every entry must hold what it was found with before one is touched
    __try {
        if (*reinterpret_cast<void**>(exe() + settings::TICKGUARD_JAMES_SLOT_RVA) != james) { LOGW("%s tickguard: James's tick is not where it was found (another game version): not installed", TAG); return; }
        for (const unsigned rva : settings::TICKGUARD_PARTS_SLOTS_RVA)
            if (*reinterpret_cast<void**>(exe() + rva) != parts) { LOGW("%s tickguard: a parts tick is not where it was found (another game version): not installed", TAG); return; }
    } __except (EXCEPTION_EXECUTE_HANDLER) { LOGW("%s tickguard: the function tables could not be read: not installed", TAG); return; }
    g_real_james = reinterpret_cast<slots::Tick>(james);
    g_real_parts = reinterpret_cast<slots::Tick>(parts);
    int n = slots::point(reinterpret_cast<void**>(exe() + settings::TICKGUARD_JAMES_SLOT_RVA), james, reinterpret_cast<void*>(&james_tick)) ? 1 : 0;
    for (const unsigned rva : settings::TICKGUARD_PARTS_SLOTS_RVA) n += slots::point(reinterpret_cast<void**>(exe() + rva), parts, reinterpret_cast<void*>(&parts_tick)) ? 1 : 0;
    LOGI("%s tickguard: standing at %d of 12 tick entries (James's own, exe + 0x%X, and the parts tick, exe + 0x%X): without a game mode they are left out for that frame (SH2-145)", TAG, n,
         settings::TICKGUARD_JAMES_RVA, settings::TICKGUARD_PARTS_RVA);
}
} // namespace

void tick(float delta) {
    if (!g_done) {
        g_done = true;
        const std::wstring off = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::TICKGUARD_OFF_FILE;
        if (!settings::TICKGUARD_ON || GetFileAttributesW(off.c_str()) != INVALID_FILE_ATTRIBUTES) { LOGI("%s tickguard: off", TAG); return; }
        install();
        return;
    }
    g_since += delta;
    if (g_since < 1.0f) return;
    g_since = 0.0f;
    const long n = g_left_out;
    if (n == g_said) return;
    const unsigned long long now = GetTickCount64();
    if (g_said != 0 && now - g_said_ms < settings::VOLUMEGUARD_SAY_AGAIN_MS) return;   // the first at once, then now and then
    LOGW("%s tickguard: %ld tick(s) left out so far: the world has NO GAME MODE, James and his parts stand still instead of the game falling (load a save)", TAG, n);
    g_said = n; g_said_ms = now;
}

} // namespace sh2vr::tickguard
