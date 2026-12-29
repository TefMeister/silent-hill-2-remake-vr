// modeguard.cpp -- see modeguard.h.
#include "modeguard.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <string>

#include "common.h"
#include "modeguard_calls.h"
#include "nearpage.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::modeguard {

namespace {
using Ask = uint8_t* (*)(void* asker);

bool g_done = false;                 // tried once a run, whatever came of it
Ask g_real = nullptr;
volatile long g_missing = 0;
long g_said = 0;
int g_named = 0;
float g_since = 0.0f;
unsigned long long g_said_ms = 0;
alignas(16) uint8_t g_nothing[modeguard_calls::NOTHING_SIZE] = {};

uint8_t* exe() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }

// The world the game finds for this object (its own virtual question) and that world's game mode. False: it could not be asked.
bool world_of(void* asker, void*& world, void*& mode) {
    __try {
        using World = void* (*)(void*);
        world = (*reinterpret_cast<World**>(asker))[settings::MODEGUARD_GETWORLD_SLOT / sizeof(void*)](asker);
        mode = world != nullptr ? *reinterpret_cast<void**>(static_cast<uint8_t*>(world) + settings::MODEGUARD_WORLD_MODE) : nullptr;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

std::string known(void* o) {   // a name only for what is still a live object
    if (o == nullptr) return "none";
    auto* u = static_cast<API::UObject*>(o);
    return ue::alive(u) ? ue::name_of(u) : "an object that is gone";
}

void name_asker(void* asker) {
    void *world = nullptr, *mode = nullptr;
    const bool asked = ue::alive(static_cast<API::UObject*>(asker)) && world_of(asker, world, mode);
    LOGW("%s modeguard: nobody to ask: %s; its world: %s, that world's game mode: %s (thread %lu)", TAG, known(asker).c_str(),
         asked ? known(world).c_str() : "could not be asked", asked ? known(mode).c_str() : "-", GetCurrentThreadId());
}

uint8_t* ask(void* asker) {   // stands in for the two calls
    if (uint8_t* manager = g_real(asker)) return manager;
    const long n = InterlockedIncrement(&g_missing);
    if (n <= 200 && g_named < settings::MODEGUARD_NAMES) { ++g_named; name_asker(asker); }   // named at once: a moment later it may be gone
    return g_nothing;
}

bool point(uint8_t* call, const uint8_t* to) {
    const int64_t rel = to - (call + 5);
    DWORD old = 0;
    if (rel > INT32_MAX || rel < INT32_MIN || !VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
    *reinterpret_cast<volatile int32_t*>(call + 1) = static_cast<int32_t>(rel);   // one store; at both places the four bytes sit in one cache line
    VirtualProtect(call + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    return true;
}

bool both_found(const uint8_t* real) {
    __try {
        for (const unsigned rva : settings::MODEGUARD_CALLS_RVA) if (!modeguard_calls::as_found(exe() + rva, real)) return false;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void install() {
    uint8_t* real = exe() + settings::MODEGUARD_REAL_RVA;
    if (!both_found(real)) { LOGW("%s modeguard: the calls are not the ones this was found in (another game version): not touched", TAG); return; }
    uint8_t* page = page_near(exe() + settings::MODEGUARD_CALLS_RVA[0], settings::RDGLIST_REACH);
    if (page == nullptr) { LOGW("%s modeguard: no memory within reach: not installed", TAG); return; }
    g_real = reinterpret_cast<Ask>(real);
    modeguard_calls::write_jump(page, reinterpret_cast<const void*>(&ask));
    DWORD old = 0;
    if (!VirtualProtect(page, 0x1000, PAGE_EXECUTE_READ, &old)) { LOGW("%s modeguard: the page could not be made to run: not installed", TAG); return; }
    FlushInstructionCache(GetCurrentProcess(), page, modeguard_calls::JUMP_SIZE);
    int n = 0;
    for (const unsigned rva : settings::MODEGUARD_CALLS_RVA) n += point(exe() + rva, page);
    LOGI("%s modeguard: standing at %d of 2 calls (exe + 0x%X, 0x%X): a character without a game mode no longer ends the game (SH2-145)", TAG, n,
         settings::MODEGUARD_CALLS_RVA[0], settings::MODEGUARD_CALLS_RVA[1]);
}
} // namespace

void tick(float delta) {
    if (!g_done) {
        g_done = true;
        const std::wstring off = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::MODEGUARD_OFF_FILE;
        if (!settings::MODEGUARD_ON || GetFileAttributesW(off.c_str()) != INVALID_FILE_ATTRIBUTES) { LOGI("%s modeguard: off", TAG); return; }
        install();
        return;
    }
    g_since += delta;
    if (g_since < 1.0f) return;
    g_since = 0.0f;
    const long n = g_missing;
    if (n == g_said) return;
    const unsigned long long now = GetTickCount64();
    if (g_said != 0 && now - g_said_ms < settings::VOLUMEGUARD_SAY_AGAIN_MS) return;   // the first at once, then now and then
    LOGW("%s modeguard: %ld time(s) so far nobody to ask: the crash at exe + 0xB8574F did not happen", TAG, n);
    g_said = n; g_said_ms = now;
}

} // namespace sh2vr::modeguard
