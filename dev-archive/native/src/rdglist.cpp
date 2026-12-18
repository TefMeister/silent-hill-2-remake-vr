// rdglist.cpp -- see rdglist.h.
#include "rdglist.h"

#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "common.h"
#include "settings.h"

namespace sh2vr::rdglist {

namespace {
using addr = uintptr_t;

struct Entry { uint32_t thread; uint8_t desc[settings::RDGLIST_DESC_BYTES]; wchar_t name[settings::RDGLIST_NAME_CHARS]; };

std::vector<Entry> g_list;            // sized once, on the game thread, before the hook can run
std::atomic<int> g_want{0};           // pictures still wanted for this list (0: not listing)
std::atomic<int> g_next{0};           // the next free place
uint8_t* g_stub = nullptr;
bool g_hooked = false, g_gave_up = false;
FILETIME g_seen{};                    // the ask file's time last answered
float g_since = 0.0f, g_listing_s = 0.0f;
bool g_listing = false;

bool copy_guarded(void* to, const void* from, size_t n) {
    __try { std::memcpy(to, from, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// any thread that builds a frame; called from the stub with the function's own second and third arguments
void observe(const void* desc, const wchar_t* name) {
    if (g_want.load(std::memory_order_relaxed) <= 0) return;
    const int k = g_next.fetch_add(1, std::memory_order_relaxed);
    if (k >= static_cast<int>(g_list.size())) { g_want.store(0, std::memory_order_relaxed); return; }
    Entry& e = g_list[k];
    e.thread = GetCurrentThreadId();
    if (desc == nullptr || !copy_guarded(e.desc, desc, sizeof e.desc)) std::memset(e.desc, 0xEE, sizeof e.desc);
    e.name[0] = 0;
    if (name != nullptr) {
        for (size_t c = 0; c + 1 < settings::RDGLIST_NAME_CHARS; ++c) {
            wchar_t w = 0;
            if (!copy_guarded(&w, name + c, sizeof w) || w == 0) { e.name[c] = 0; break; }
            e.name[c] = w; e.name[c + 1] = 0;
        }
    }
    if (g_want.fetch_sub(1, std::memory_order_relaxed) <= 1) g_want.store(0, std::memory_order_relaxed);
}

uint8_t* entry() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)) + settings::RDGLIST_CREATE_RVA; }

// a page within reach of a 32-bit jump from the function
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
    uint8_t* p = page_near(entry());
    if (p == nullptr) return false;
    // at entry the stack is 8 past a 16 boundary; four pushes keep that, 0x28 more makes it level with 0x20 of room
    uint8_t code[] = {
        0x51,                                       //  0 push rcx
        0x52,                                       //  1 push rdx
        0x41, 0x50,                                 //  2 push r8
        0x41, 0x51,                                 //  4 push r9
        0x48, 0x83, 0xEC, 0x28,                     //  6 sub  rsp, 0x28
        0x48, 0x89, 0xD1,                           // 10 mov  rcx, rdx     (the description)
        0x4C, 0x89, 0xC2,                           // 13 mov  rdx, r8      (the name)
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,         // 16 mov  rax, observe
        0xFF, 0xD0,                                 // 26 call rax
        0x48, 0x83, 0xC4, 0x28,                     // 28 add  rsp, 0x28
        0x41, 0x59,                                 // 32 pop  r9
        0x41, 0x58,                                 // 34 pop  r8
        0x5A,                                       // 36 pop  rdx
        0x59,                                       // 37 pop  rcx
        0x40, 0x53, 0x55, 0x56, 0x57,               // 38 the function's own first five bytes: push rbx, rbp, rsi, rdi
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,         // 43 mov  rax, the function + 5
        0xFF, 0xE0,                                 // 53 jmp  rax   (rax is free here: the function loads it first thing after its pushes)
    };
    const addr obs = reinterpret_cast<addr>(&observe);
    const addr back = reinterpret_cast<addr>(entry() + 5);
    std::memcpy(code + 18, &obs, 8);
    std::memcpy(code + 45, &back, 8);
    std::memcpy(p, code, sizeof code);
    DWORD old = 0; VirtualProtect(p, 0x1000, PAGE_EXECUTE_READ, &old);
    FlushInstructionCache(GetCurrentProcess(), p, sizeof code);
    g_stub = p;
    return true;
}

// the five bytes written with every other thread stopped and none of them standing inside the five bytes
bool write_jump() {
    uint8_t* e = entry();
    const int64_t rel = g_stub - (e + 5);
    if (rel > INT32_MAX || rel < INT32_MIN) return false;
    uint8_t jump[5] = {0xE9, 0, 0, 0, 0};
    const int32_t rel32 = static_cast<int32_t>(rel);
    std::memcpy(jump + 1, &rel32, 4);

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
        if (GetThreadContext(t, &c) && c.Rip > reinterpret_cast<addr>(e) && c.Rip < reinterpret_cast<addr>(e) + 5) inside = true;
    } while (Thread32Next(snap, &te));
    CloseHandle(snap);
    bool done = false;
    if (!inside) {
        DWORD old = 0;
        if (VirtualProtect(e, 5, PAGE_EXECUTE_READWRITE, &old)) {
            std::memcpy(e, jump, 5);
            VirtualProtect(e, 5, old, &old);
            FlushInstructionCache(GetCurrentProcess(), e, 5);
            done = true;
        }
    }
    for (HANDLE t : stopped) { ResumeThread(t); CloseHandle(t); }
    return done;
}

void hook() {
    if (g_hooked || g_gave_up) return;
    static const uint8_t KNOWN[9] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x68};
    uint8_t now[9] = {};
    if (!copy_guarded(now, entry(), sizeof now) || std::memcmp(now, KNOWN, sizeof KNOWN) != 0) {
        g_gave_up = true; LOGW("%s rdglist: the picture-making function does not start with the bytes this was found in (another game version): nothing touched", TAG); return;
    }
    g_list.resize(settings::RDGLIST_MAX);
    if (!make_stub()) { g_gave_up = true; LOGW("%s rdglist: no memory within reach of the function: nothing touched", TAG); return; }
    if (!write_jump()) { LOGI("%s rdglist: the jump was not written this time (a thread stood in the way), trying again at the next look", TAG); return; }
    g_hooked = true;
    LOGI("%s rdglist: standing in the renderer's picture-making function (exe + 0x%X), stub at %p", TAG, settings::RDGLIST_CREATE_RVA, (void*)g_stub);
}

std::wstring profile_file(const wchar_t* name) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name; }

void save() {
    const int n = std::min(g_next.load(), static_cast<int>(g_list.size()));
    FILE* f = nullptr;
    if (_wfopen_s(&f, profile_file(L"sh2vr_rdglist.tsv").c_str(), L"w") != 0 || f == nullptr) { LOGW("%s rdglist: the list could not be saved", TAG); return; }
    std::fprintf(f, "order\tthread\twidth\theight\tdescription\tname\n");
    for (int k = 0; k < n; ++k) {
        const Entry& e = g_list[k];
        int32_t w = 0, h = 0; std::memcpy(&w, e.desc + settings::RDGLIST_EXTENT_OFFSET, 4); std::memcpy(&h, e.desc + settings::RDGLIST_EXTENT_OFFSET + 4, 4);
        std::fprintf(f, "%d\t%u\t%d\t%d\t", k, e.thread, w, h);
        for (size_t b = 0; b < sizeof e.desc; ++b) std::fprintf(f, "%02x", e.desc[b]);
        std::fprintf(f, "\t");
        for (size_t c = 0; c < settings::RDGLIST_NAME_CHARS && e.name[c] != 0; ++c) std::fputc(e.name[c] < 128 ? static_cast<char>(e.name[c]) : '?', f);
        std::fprintf(f, "\n");
    }
    std::fclose(f);
    LOGI("%s rdglist: %d pictures listed into sh2vr_rdglist.tsv", TAG, n);
}
} // namespace

void tick(float delta) {
    if (g_listing) {
        g_listing_s += delta;
        if (g_want.load() <= 0 || g_listing_s > settings::RDGLIST_MAX_S) { g_want.store(0); g_listing = false; save(); }
        return;
    }
    g_since += delta;
    if (g_since < settings::RDGLIST_LOOK_S) return;
    g_since = 0.0f;
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(profile_file(L"sh2vr_rdglist.txt").c_str(), GetFileExInfoStandard, &d)) return;
    hook();
    if (!g_hooked) return;
    if (CompareFileTime(&d.ftLastWriteTime, &g_seen) == 0) return;
    g_seen = d.ftLastWriteTime;
    int n = settings::RDGLIST_DEFAULT;
    FILE* f = nullptr;
    if (_wfopen_s(&f, profile_file(L"sh2vr_rdglist.txt").c_str(), L"r") == 0 && f != nullptr) { int v = 0; if (fscanf_s(f, "%d", &v) == 1 && v > 0) n = v; fclose(f); }
    n = std::min(n, settings::RDGLIST_MAX);
    g_next.store(0); g_listing_s = 0.0f; g_listing = true;
    g_want.store(n);
}

} // namespace sh2vr::rdglist
