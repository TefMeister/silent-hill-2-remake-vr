// volumeguard.cpp -- see volumeguard.h.
#include "volumeguard.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <string>

#include "common.h"
#include "nearpage.h"
#include "settings.h"
#include "volumeguard_stub.h"

namespace sh2vr::volumeguard {

namespace {
bool g_done = false;                 // tried once a run, whatever came of it
volatile long g_missing = 0;         // the stub counts here
long g_said = 0;
float g_since = 0.0f;
unsigned long long g_said_ms = 0;

uint8_t* exe() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }

// the bytes from "lea rdx, [rsp + 0x38]" to "cmp dl, [rbx + 0x61]", the call's own four left out
bool as_found(const uint8_t* call) {
    const uint8_t* at = call - settings::VOLUMEGUARD_BEFORE;
    __try {
        for (size_t i = 0; i < sizeof settings::VOLUMEGUARD_AROUND; ++i) {
            if (i > settings::VOLUMEGUARD_BEFORE && i <= settings::VOLUMEGUARD_BEFORE + 4u) continue;
            if (at[i] != settings::VOLUMEGUARD_AROUND[i]) return false;
        }
        int32_t rel = 0;
        std::memcpy(&rel, call + 1, 4);
        return call + 5 + rel == exe() + settings::VOLUMEGUARD_REAL_RVA;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void install() {
    uint8_t* call = exe() + settings::VOLUMEGUARD_CALL_RVA;
    if (!as_found(call)) { LOGW("%s volumeguard: the call is not the one this was found in (another game version): not touched", TAG); return; }
    uint8_t* page = page_near(call, settings::RDGLIST_REACH);
    if (page == nullptr) { LOGW("%s volumeguard: no memory within reach: not installed", TAG); return; }
    uint8_t code[volumeguard_stub::SIZE];
    volumeguard_stub::write(code, exe() + settings::VOLUMEGUARD_REAL_RVA, const_cast<const long*>(&g_missing), settings::VOLUMEGUARD_FLAG_OFFSET);
    std::memcpy(page, code, sizeof code);
    DWORD old = 0;
    if (!VirtualProtect(page, 0x1000, PAGE_EXECUTE_READ, &old)) { LOGW("%s volumeguard: the page could not be made to run: not installed", TAG); return; }
    FlushInstructionCache(GetCurrentProcess(), page, sizeof code);
    const int64_t rel = page - (call + 5);
    if (rel > INT32_MAX || rel < INT32_MIN || !VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) { LOGW("%s volumeguard: the call could not be written: not installed", TAG); return; }
    *reinterpret_cast<volatile int32_t*>(call + 1) = static_cast<int32_t>(rel);   // one store; the four bytes (0x2AD1F1E..21) sit in one cache line
    VirtualProtect(call + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    LOGI("%s volumeguard: standing at exe + 0x%X: a missing streaming-volume manager no longer ends the game (SH2-079)", TAG, settings::VOLUMEGUARD_CALL_RVA);
}
} // namespace

void tick(float delta) {
    if (!g_done) {
        g_done = true;
        const std::wstring off = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::VOLUMEGUARD_OFF_FILE;
        if (!settings::VOLUMEGUARD_ON || GetFileAttributesW(off.c_str()) != INVALID_FILE_ATTRIBUTES) { LOGI("%s volumeguard: off", TAG); return; }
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
    LOGW("%s volumeguard: the manager was missing %ld time(s) so far: the crash at exe + 0x2AE8984 did not happen", TAG, n);
    g_said = n; g_said_ms = now;
}

} // namespace sh2vr::volumeguard
