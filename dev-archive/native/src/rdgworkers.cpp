// rdgworkers.cpp -- see rdgworkers.h.
#include "rdgworkers.h"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "common.h"
#include "settings.h"

namespace sh2vr::rdgworkers {

namespace {
float g_check_in = 0.0f;
int g_state = -1;        // -1 not looked yet, 0 the game's own, 1 the worker way
bool g_refused = false;  // the bytes around were not the ones expected: never touched in this run

int read_switch() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_rdgworkers.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return 0;
    int n = 0; const int got = fscanf_s(f, "%d", &n); fclose(f);
    return got == 1 && n == 1 ? 1 : 0;
}

uint8_t* site() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)) + settings::RDGWORKERS_RVA; }

// the 31 bytes from "mov eax, 1" to the call's opcode, with the two bytes that change left out of the comparison
bool surroundings_ok() {
    const uint8_t* at = site() - settings::RDGWORKERS_BEFORE;
    __try {
        for (size_t i = 0; i < sizeof(settings::RDGWORKERS_AROUND); ++i) {
            if (i == settings::RDGWORKERS_BEFORE || i == settings::RDGWORKERS_BEFORE + 1) continue;
            if (at[i] != settings::RDGWORKERS_AROUND[i]) return false;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return true;
}

bool put(uint16_t two) {
    uint8_t* at = site();
    DWORD old = 0;
    if (!VirtualProtect(at, 2, PAGE_EXECUTE_READWRITE, &old)) return false;
    *reinterpret_cast<volatile uint16_t*>(at) = two;   // one store: both bytes or neither (they sit in one cache line)
    VirtualProtect(at, 2, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, 2);
    return true;
}
} // namespace

void tick(float delta) {
    g_check_in -= delta;
    if (g_check_in > 0.0f) return;
    g_check_in = settings::RDGWORKERS_CHECK_S;
    if (g_refused) return;
    const int want = read_switch();
    if (want == g_state || (g_state == -1 && want == 0)) { if (g_state == -1) g_state = 0; return; }
    if (!surroundings_ok()) {
        g_refused = true;
        LOGI("%s rdgworkers: the code around exe+0x%X is not what this was found in (another game version?): nothing touched", TAG, settings::RDGWORKERS_RVA);
        return;
    }
    uint16_t now = 0; memcpy(&now, site(), 2);
    const uint16_t to = want == 1 ? settings::RDGWORKERS_ON : settings::RDGWORKERS_OFF;
    if (now != settings::RDGWORKERS_ON && now != settings::RDGWORKERS_OFF) {
        g_refused = true;
        LOGI("%s rdgworkers: the two bytes read %04X, neither the game's own nor ours: nothing touched", TAG, now);
        return;
    }
    if (now != to && !put(to)) { LOGI("%s rdgworkers: the bytes could not be written", TAG); return; }
    g_state = want;
    LOGI("%s rdgworkers: %s (sh2vr_rdgworkers.txt %d; exe+0x%X was %04X, now %04X)", TAG,
         want == 1 ? "the render graph's pass lists go to worker threads (a TEST)" : "the game's own one-thread way is back", want, settings::RDGWORKERS_RVA, now, to);
}

} // namespace sh2vr::rdgworkers
