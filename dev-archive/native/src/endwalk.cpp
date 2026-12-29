// endwalk.cpp -- see endwalk.h.
#include "endwalk.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <string>

#include "common.h"
#include "cutscreen.h"
#include "endwalk_code.h"
#include "loadscreen.h"
#include "nearpage.h"
#include "settings.h"

namespace sh2vr::endwalk {

namespace {
bool g_done = false;                       // tried once a run, whatever came of it
volatile long g_past = 0, g_gone = 0;      // counted by the few bytes in the loop
long g_said_past = 0, g_said_gone = 0;
int g_lines = 0;

uint8_t* exe() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }

bool found(const uint8_t* loop) {
    __try { return endwalk_code::as_found(loop); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void install() {
    uint8_t* loop = exe() + settings::ENDWALK_LOOP_RVA;
    if (!found(loop)) { LOGW("%s endwalk: the loop is not the one this was found in (another game version): not touched", TAG); return; }
    uint8_t* page = page_near(loop, settings::RDGLIST_REACH);
    if (page == nullptr) { LOGW("%s endwalk: no memory within reach: not installed", TAG); return; }
    const size_t size = endwalk_code::write_stub(page, loop + endwalk_code::BACK, exe() + settings::ENDWALK_OVER_RVA, &g_past, &g_gone);
    DWORD old = 0;
    if (!VirtualProtect(page, 0x1000, PAGE_EXECUTE_READ, &old)) { LOGW("%s endwalk: the page could not be made to run: not installed", TAG); return; }
    FlushInstructionCache(GetCurrentProcess(), page, size);
    uint8_t *site = loop + endwalk_code::SITE, bytes[endwalk_code::SITE_SIZE];
    endwalk_code::write_site(bytes, site, page);
    if (!VirtualProtect(site, sizeof bytes, PAGE_EXECUTE_READWRITE, &old)) { LOGW("%s endwalk: the loop could not be written: not installed", TAG); return; }
    std::memcpy(site, bytes, sizeof bytes);   // the loop runs on this thread only, and not now
    VirtualProtect(site, sizeof bytes, old, &old);
    FlushInstructionCache(GetCurrentProcess(), site, sizeof bytes);
    LOGI("%s endwalk: standing in the engine's end-of-frame loop (exe + 0x%X): a list that grew under its walk no longer ends the game (SH2-142)", TAG,
         settings::ENDWALK_LOOP_RVA + static_cast<unsigned>(endwalk_code::SITE));
}
} // namespace

void tick(float) {
    if (!g_done) {
        g_done = true;
        const std::wstring off = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::ENDWALK_OFF_FILE;
        if (!settings::ENDWALK_ON || GetFileAttributesW(off.c_str()) != INVALID_FILE_ATTRIBUTES) { LOGI("%s endwalk: off", TAG); return; }
        install();
        return;
    }
    const long past = g_past, gone = g_gone;
    if (past == g_said_past && gone == g_said_gone) return;
    if (g_lines < settings::ENDWALK_LINES) {
        ++g_lines;
        LOGW("%s endwalk: the end-of-frame loop walked past its list %ld time(s) so far (+%ld), met %ld place(s) no longer in use (+%ld): the crash at exe + 0x4C60C37 did not happen (load screen %s, cutscene %s)",
             TAG, past, past - g_said_past, gone, gone - g_said_gone, loadscreen::up() == 1 ? "up" : "no", cutscreen::active() ? "on" : "no");
    }
    g_said_past = past; g_said_gone = gone;
}

} // namespace sh2vr::endwalk
