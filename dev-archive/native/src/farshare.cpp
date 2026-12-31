// farshare.cpp -- see farshare.h.
#include "farshare.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "common.h"
#include "farshare_core.h"
#include "lightfresh.h"
#include "modeguard_calls.h"
#include "nearpage.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::farshare {

namespace {
using addr = uintptr_t;
namespace core = farshare_core;

bool peek(addr from, void* out, size_t n) {
    __try { std::memcpy(out, reinterpret_cast<const void*>(from), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template <typename T> bool rd(addr from, T& out) { return peek(from, &out, sizeof out); }
uint8_t* exe() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }

// what the render thread reads: the two records and how far the sharing reaches (0 = off: both stand-ins hand everything on)
std::atomic<addr> g_left{0}, g_right{0};
std::atomic<int> g_reach{0};
std::atomic<unsigned> g_lists{0}, g_kept{0}, g_apart{0};

using Update = void* (*)(void* builder, void* inputs, void* outputs, void* fourth, void* fifth, uint8_t sixth, uint8_t seventh);
using Place = uint8_t (*)(void* builder, void* view, void* inputs, void* store);
Update g_update = nullptr;
Place g_place = nullptr;
core::Placed g_placed;   // the render thread's alone

void* update(void* builder, void* inputs, void* outputs, void* fourth, void* fifth, uint8_t sixth, uint8_t seventh) {
    const int reach = g_reach.load(std::memory_order_relaxed);
    if (reach > 0) {
        // 2026-12-31 (the reader, twice): asked again HERE, on the thread that uses it and in this very frame: both records are still eye records.
        // An entry of the store is stamped with the ASKING eye's own frame count (record + 0x5E8, raised once for each view in each drawn frame,
        // exe + 0x386A4D9), and the two counts get one apart for good by any frame that draws one eye alone (the flat menu; seen 2026-12-31: the left
        // one always one ahead). Apart, each eye's entries look a frame old or a frame early to the other. So before a shared update the RIGHT
        // record's count is set to the left one's: both have had this frame's raise already, so they then stay alike. Counted and said.
        const addr left = g_left.load(std::memory_order_relaxed), right = g_right.load(std::memory_order_relaxed);
        const addr table = reinterpret_cast<addr>(exe()) + settings::LIGHTSHARE_VIEWSTATE_VTABLE_RVA;
        addr vl = 0, vr = 0; uint32_t fl = 0, fr = 0;
        if (rd(left, vl) && rd(right, vr) && vl == table && vr == table && rd(left + settings::FARSHARE_FRAME_COUNT, fl) && rd(right + settings::FARSHARE_FRAME_COUNT, fr)) {
            __try {
                if (fl != fr) { *reinterpret_cast<volatile uint32_t*>(right + settings::FARSHARE_FRAME_COUNT) = fl; g_apart.fetch_add(1, std::memory_order_relaxed); }
                if (core::swap_stores(outputs, left, right, reach) > 0) g_lists.fetch_add(1, std::memory_order_relaxed);
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
    }
    return g_update(builder, inputs, outputs, fourth, fifth, sixth, seventh);
}

uint8_t place(void* builder, void* view, void* inputs, void* store) {
    if (g_reach.load(std::memory_order_relaxed) > 0) {
        uint32_t frame = 0;
        const addr left = g_left.load(std::memory_order_relaxed), s = reinterpret_cast<addr>(store);
        (void)view;   // the frame is the LEFT record's count for both eyes (2026-12-31, the reader): the store is the left record's, whoever asks
        if ((s == left + core::STORE_MAIN || s == left + core::STORE_SECOND) && rd(left + settings::FARSHARE_FRAME_COUNT, frame) && g_placed.placed(s, frame)) {
            g_kept.fetch_add(1, std::memory_order_relaxed);
            return 0;   // "nothing about the grids changed"
        }
    }
    return g_place(builder, view, inputs, store);
}

// the local player's two eye records, checked the way lightshare.cpp checks them
bool find_eyes(addr& left, addr& right) {
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** player = ue::prop<API::UObject*>(pc, L"Player");
    if (player == nullptr || *player == nullptr) return false;
    const addr lp = reinterpret_cast<addr>(*player);
    addr data = 0, l = 0, r = 0, vl = 0, vr = 0; int32_t num = 0;
    if (!rd(lp + settings::LIGHTSHARE_VIEWSTATES_OFFSET, data) || !rd(lp + settings::LIGHTSHARE_VIEWSTATES_OFFSET + 8, num) || num != 2 || data == 0) return false;
    if (!rd(data + settings::LIGHTSHARE_REFERENCE_OFFSET, l) || !rd(data + settings::LIGHTSHARE_ELEMENT_SIZE + settings::LIGHTSHARE_REFERENCE_OFFSET, r) || l == 0 || r == 0 || l == r) return false;
    const addr table = reinterpret_cast<addr>(exe()) + settings::LIGHTSHARE_VIEWSTATE_VTABLE_RVA;
    if (!rd(l, vl) || !rd(r, vr) || vl != table || vr != table) return false;
    left = l; right = r;
    return true;
}

int asked() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::FARSHARE_FILE;
    FILE* f = nullptr; int m = 0;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) { int a = 0; if (fscanf_s(f, "%d", &a) == 1 && a >= 0 && a <= 2) m = a; fclose(f); }
    return m;
}

struct Site { unsigned rva; unsigned real_rva; const uint8_t* before; bool is_update; };
const uint8_t BEFORE_GATHER[8] = {0x48, 0x89, 0x4C, 0x24, 0x20, 0x49, 0x8B, 0xCF};
const uint8_t BEFORE_FIELD[8] = {0x48, 0x89, 0x4C, 0x24, 0x20, 0x49, 0x8B, 0xCC};
const uint8_t BEFORE_PLACE[8] = {0x8B, 0xCB, 0x4D, 0x8B, 0xC4, 0x49, 0x8B, 0xCF};
const Site SITES[] = {
    {settings::FARSHARE_UPDATE_CALLS_RVA[0], settings::FARSHARE_UPDATE_RVA, BEFORE_GATHER, true},    // the bounce light
    {settings::FARSHARE_UPDATE_CALLS_RVA[1], settings::FARSHARE_UPDATE_RVA, BEFORE_GATHER, true},    // the see-through things' lighting
    {settings::FARSHARE_UPDATE_CALLS_RVA[2], settings::FARSHARE_UPDATE_RVA, BEFORE_FIELD, true},     // the other bounce-light method (off in this game; stood in all the same)
    {settings::FARSHARE_PLACE_CALL_RVA, settings::FARSHARE_PLACE_RVA, BEFORE_PLACE, false},          // the grids placed around the eye
};

bool g_installed = false, g_gave_up = false;
int g_now = 0, g_agree = 0;
addr g_seen_left = 0, g_seen_right = 0;
float g_since = 0.0f, g_say_in = 0.0f;

bool install() {
    __try {
        for (const Site& s : SITES) {
            const uint8_t* call = exe() + s.rva;
            int32_t rel = 0; std::memcpy(&rel, call + 1, 4);
            if (std::memcmp(call - 8, s.before, 8) != 0 || call[0] != 0xE8 || call + 5 + rel != exe() + s.real_rva) return false;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    uint8_t* page = page_near(exe() + SITES[0].rva, settings::RDGLIST_REACH);
    if (page == nullptr) return false;
    g_update = reinterpret_cast<Update>(exe() + settings::FARSHARE_UPDATE_RVA);
    g_place = reinterpret_cast<Place>(exe() + settings::FARSHARE_PLACE_RVA);
    modeguard_calls::write_jump(page, reinterpret_cast<const void*>(&update));          // mov rax, ours; jmp rax (rax is free at a call)
    modeguard_calls::write_jump(page + 0x20, reinterpret_cast<const void*>(&place));
    DWORD old = 0;
    if (!VirtualProtect(page, 0x1000, PAGE_EXECUTE_READ, &old)) return false;
    FlushInstructionCache(GetCurrentProcess(), page, 0x40);
    int n = 0;
    for (const Site& s : SITES) {   // one 4-byte store each; at all four places the four bytes sit in one cache line
        uint8_t* call = exe() + s.rva;
        const int64_t rel = (s.is_update ? page : page + 0x20) - (call + 5);
        if (rel > INT32_MAX || rel < INT32_MIN || !VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) continue;
        *reinterpret_cast<volatile int32_t*>(call + 1) = static_cast<int32_t>(rel);
        VirtualProtect(call + 1, 4, old, &old);
        FlushInstructionCache(GetCurrentProcess(), call, 5);
        ++n;
    }
    LOGI("%s farshare: standing at %d of 4 calls (the store's update at exe + 0x%X, + 0x%X, + 0x%X; its grids at + 0x%X); they hand everything on until both eye records are known", TAG, n,
         SITES[0].rva, SITES[1].rva, SITES[2].rva, SITES[3].rva);
    return n == 4;
}

void stop(const char* why) {
    if (g_now == 0) return;
    g_reach.store(0, std::memory_order_relaxed);
    g_now = 0; g_agree = 0;
    LOGI("%s farshare: each eye uses its own far-light store again (%s); %u lists were changed, %u grids kept", TAG, why, g_lists.load(), g_kept.load());
    lightfresh::request(settings::LIGHTSHARE_REFRESH_AFTER_S, "the eyes stopped sharing one far-light store");   // the right eye's own store sat unused
}
} // namespace

void tick(float delta) {
    if (g_gave_up) return;
    g_since += delta;
    if (g_now > 0) {
        g_say_in -= delta;
        if (g_say_in <= 0.0f) {
            g_say_in = settings::FARSHARE_SAY_S;
            uint32_t fl = 0, fr = 0;
            rd(g_seen_left + settings::FARSHARE_FRAME_COUNT, fl); rd(g_seen_right + settings::FARSHARE_FRAME_COUNT, fr);
            LOGI("%s farshare: on (%d): %u lists changed, %u grids kept so far, %u time(s) the right record's frame count was set to the left one's; the records' frame counts: left %u, right %u", TAG, g_now, g_lists.load(), g_kept.load(), g_apart.load(), fl, fr);
        }
    }
    if (g_since < settings::LIGHTSHARE_CHECK_S) return;
    g_since = 0.0f;
    const int want = asked();
    if (want == 0) { stop("the switch says 0 or is gone"); return; }
    if (!g_installed) {
        if (!install()) { g_gave_up = true; LOGW("%s farshare: the four calls are not the bytes this was found in, or no memory within reach: nothing shared", TAG); return; }
        g_installed = true;
    }
    addr l = 0, r = 0; uint32_t fl = 0, fr = 0;
    const bool have = find_eyes(l, r) && rd(l + settings::FARSHARE_FRAME_COUNT, fl) && rd(r + settings::FARSHARE_FRAME_COUNT, fr);
    if (!have) { g_agree = 0; return; }   // a load, the menu: decides nothing; the records live on in the player
    if (g_now > 0 && (l != g_seen_left || r != g_seen_right)) { stop("the eye records changed"); return; }
    if (l == g_seen_left && r == g_seen_right && g_agree >= 0) ++g_agree; else { g_seen_left = l; g_seen_right = r; g_agree = 1; }
    if (g_agree < settings::LIGHTSHARE_STABLE_LOOKS || want == g_now) return;
    g_left.store(l, std::memory_order_relaxed); g_right.store(r, std::memory_order_relaxed);
    g_reach.store(want, std::memory_order_relaxed);
    g_now = want; g_say_in = settings::FARSHARE_SAY_S;
    LOGI("%s farshare: ON (%d): the right eye's far-light store%s is the left eye's from now on (records 0x%llX / 0x%llX, frame counts %u / %u)", TAG, want, want >= 2 ? " and its see-through store" : "",
         static_cast<unsigned long long>(l), static_cast<unsigned long long>(r), fl, fr);
}

} // namespace sh2vr::farshare
