// reflwipe.cpp -- see reflwipe.h.
#include "reflwipe.h"

#include <windows.h>
#include <tlhelp32.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "common.h"
#include "settings.h"

namespace sh2vr::reflwipe {

namespace {
using addr = uintptr_t;

// FRDGBuilder::CreateTexture(this, description, name, flags) and the engine's whole-picture wipe (builder, picture, colour)
using MakeFn = void* (*)(void* builder, uint64_t* description, const wchar_t* name, uint32_t flags);
using WipeFn = void (*)(void* builder, void* picture, const float* colour);

MakeFn g_make = nullptr;
WipeFn g_wipe = nullptr;
std::atomic<unsigned> g_wiped{0};   // pictures wiped so far (the render thread counts, the game thread says)
const float NOUGHT[4] = {0.0f, 0.0f, 0.0f, 0.0f};

// what the two making calls reach instead: the same picture, drawable, and wiped before anything fills it
void* make_and_wipe(void* builder, uint64_t* description, const wchar_t* name, uint32_t flags) {
    if (description != nullptr) *description |= settings::REFLWIPE_DRAWABLE_BIT;
    void* picture = g_make(builder, description, name, flags);
    if (picture != nullptr) { g_wipe(builder, picture, NOUGHT); g_wiped.fetch_add(1, std::memory_order_relaxed); }
    return picture;
}

// one making call: where its E8 byte is, and the bytes before it that it was found with
struct Site { unsigned rva; const uint8_t* before; size_t before_n; const char* what; int32_t original; bool patched; };
const uint8_t BEFORE_COLOUR[10] = {0xC7, 0x85, 0xBC, 0x01, 0x00, 0x00, 0x01, 0x01, 0x0A, 0x00};     // mov dword ptr [rbp + 0x1BC], 0xA0101
const uint8_t BEFORE_VARIANCE[10] = {0xC7, 0x85, 0xF4, 0x01, 0x00, 0x00, 0x01, 0x01, 0x15, 0x00};   // mov dword ptr [rbp + 0x1F4], 0x150101
Site g_sites[] = {
    {settings::REFLWIPE_COLOUR_CALL_RVA, BEFORE_COLOUR, sizeof BEFORE_COLOUR, "the resolved reflections picture", 0, false},
    {settings::REFLWIPE_VARIANCE_CALL_RVA, BEFORE_VARIANCE, sizeof BEFORE_VARIANCE, "its variance picture", 0, false},
};
const uint8_t KNOWN_WIPE[11] = {0x48, 0x83, 0xEC, 0x68, 0x48, 0x8B, 0x05, 0xB5, 0x7B, 0xEF, 0x03};   // sub rsp, 0x68; mov rax, [the stack cookie]

uint8_t* g_stub = nullptr;   // jmp [rip + 0]; the address of make_and_wipe
bool g_gave_up = false, g_on = false;
float g_since = 0.0f, g_say_in = 0.0f;
unsigned g_said = 0;

uint8_t* exe() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }

bool copy_guarded(void* to, const void* from, size_t n) {
    __try { std::memcpy(to, from, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// a page within reach of a 32-bit call from the spot
uint8_t* page_near(const uint8_t* near_to) {
    SYSTEM_INFO si{}; GetSystemInfo(&si);
    const addr gran = si.dwAllocationGranularity;
    const addr from = reinterpret_cast<addr>(near_to);
    for (int dir = 0; dir < 2; ++dir) {
        addr at = (from & ~(gran - 1));
        for (addr gone = 0; gone < settings::RDGLIST_REACH; gone += gran) {
            at = dir == 0 ? at - gran : at + gran;
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(reinterpret_cast<void*>(at), &mbi, sizeof mbi) == 0) break;
            if (mbi.State != MEM_FREE) continue;
            if (void* p = VirtualAlloc(reinterpret_cast<void*>(at), 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))
                return static_cast<uint8_t*>(p);
        }
    }
    return nullptr;
}

bool make_stub() {
    uint8_t* p = page_near(exe() + g_sites[0].rva);
    if (p == nullptr) return false;
    const uint8_t jump[6] = {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};   // jmp qword ptr [rip + 0]
    const addr to = reinterpret_cast<addr>(&make_and_wipe);
    std::memcpy(p, jump, sizeof jump);
    std::memcpy(p + sizeof jump, &to, sizeof to);
    DWORD old = 0; VirtualProtect(p, 0x1000, PAGE_EXECUTE_READ, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 0x1000);
    g_stub = p;
    return true;
}

// both spots are what this was found in: the bytes before each call, a call to the making function, the wipe's start
bool known() {
    uint8_t now[16] = {};
    for (Site& s : g_sites) {
        const uint8_t* call = exe() + s.rva;
        if (!copy_guarded(now, call - s.before_n, s.before_n + 5) || std::memcmp(now, s.before, s.before_n) != 0 || now[s.before_n] != 0xE8) return false;
        int32_t rel = 0; std::memcpy(&rel, now + s.before_n + 1, 4);
        if (call + 5 + rel != exe() + settings::RDGLIST_CREATE_RVA) return false;
        s.original = rel;
    }
    return copy_guarded(now, exe() + settings::REFLWIPE_WIPE_RVA, sizeof KNOWN_WIPE) && std::memcmp(now, KNOWN_WIPE, sizeof KNOWN_WIPE) == 0;
}

// the four bytes after each E8 written with every other thread stopped and none of them standing on those calls
bool write_all(bool on) {
    int32_t rel[2] = {};
    for (int i = 0; i < 2; ++i) {
        const int64_t far_ = g_stub - (exe() + g_sites[i].rva + 5);
        if (far_ > INT32_MAX || far_ < INT32_MIN) return false;
        rel[i] = on ? static_cast<int32_t>(far_) : g_sites[i].original;
    }
    const DWORD me = GetCurrentThreadId(), pid = GetCurrentProcessId();
    std::vector<HANDLE> stopped;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    THREADENTRY32 te{}; te.dwSize = sizeof te;
    bool inside = false;
    if (Thread32First(snap, &te)) do {
        if (te.th32OwnerProcessID != pid || te.th32ThreadID == me) continue;
        HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, te.th32ThreadID);
        if (t == nullptr) continue;
        if (SuspendThread(t) == static_cast<DWORD>(-1)) { CloseHandle(t); continue; }
        stopped.push_back(t);
        CONTEXT c{}; c.ContextFlags = CONTEXT_CONTROL;
        if (!GetThreadContext(t, &c)) continue;
        for (const Site& s : g_sites) {
            const addr call = reinterpret_cast<addr>(exe() + s.rva);
            if (c.Rip >= call && c.Rip < call + 5) inside = true;
        }
    } while (Thread32Next(snap, &te));
    CloseHandle(snap);
    bool done = false;
    if (!inside) {
        done = true;
        for (int i = 0; i < 2; ++i) {
            uint8_t* at = exe() + g_sites[i].rva + 1;
            DWORD old = 0;
            if (!VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) { done = false; break; }
            std::memcpy(at, &rel[i], 4);
            VirtualProtect(at, 4, old, &old);
            FlushInstructionCache(GetCurrentProcess(), at, 4);
            g_sites[i].patched = on;
        }
        // half done cannot stay: the first spot goes back to what it was
        if (!done && g_sites[0].patched == on && g_sites[1].patched != on) {
            uint8_t* at = exe() + g_sites[0].rva + 1;
            const int32_t back = on ? g_sites[0].original : static_cast<int32_t>(g_stub - (exe() + g_sites[0].rva + 5));
            DWORD old = 0;
            if (VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) { std::memcpy(at, &back, 4); VirtualProtect(at, 4, old, &old); FlushInstructionCache(GetCurrentProcess(), at, 4); g_sites[0].patched = !on; }
        }
    }
    for (HANDLE t : stopped) { ResumeThread(t); CloseHandle(t); }
    return done;
}

bool asked() {
    const std::wstring file = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_reflwipe.txt";
    return GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES;
}
} // namespace

void tick(float delta) {
    if (g_gave_up) return;
    if (g_on) {
        g_say_in -= delta;
        if (g_say_in <= 0.0f) {
            g_say_in = settings::REFLWIPE_SAY_S;
            const unsigned n = g_wiped.load(std::memory_order_relaxed);
            if (n != g_said) { LOGI("%s reflwipe: on, %u reflections pictures wiped at their making so far", TAG, n); g_said = n; }
        }
    }
    g_since += delta;
    if (g_since < settings::REFLWIPE_LOOK_S) return;
    g_since = 0.0f;
    const bool want = asked();
    if (want == g_on) return;
    if (want && g_stub == nullptr) {
        if (!known()) { g_gave_up = true; LOGW("%s reflwipe: the two making calls are not the bytes this was found in (another game version): nothing touched", TAG); return; }
        g_make = reinterpret_cast<MakeFn>(exe() + settings::RDGLIST_CREATE_RVA);
        g_wipe = reinterpret_cast<WipeFn>(exe() + settings::REFLWIPE_WIPE_RVA);
        if (!make_stub()) { g_gave_up = true; LOGW("%s reflwipe: no memory within reach of the two calls: nothing touched", TAG); return; }
    }
    if (!write_all(want)) { LOGI("%s reflwipe: the two calls were not written this time (a thread stood on one), trying again at the next look", TAG); return; }
    g_on = want;
    g_say_in = settings::REFLWIPE_SAY_S;
    if (want) LOGI("%s reflwipe: ON (sh2vr_reflwipe.txt): the Lumen reflections' resolved picture and its variance picture are wiped at their making (exe + 0x%X, + 0x%X), stand-in at %p", TAG, g_sites[0].rva, g_sites[1].rva, (void*)g_stub);
    else LOGI("%s reflwipe: OFF (the switch file is gone): both making calls put back as they were, %u pictures were wiped", TAG, g_wiped.load(std::memory_order_relaxed));
}

} // namespace sh2vr::reflwipe
