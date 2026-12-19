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

// kind 'T': every picture of the frame, at its record's constructor (so an 'M' or 'R' line is followed by its 'T' line,
// and a 'T' line alone is a picture whose making is built into its caller); 'M': made in the frame (desc = its description); 'R': a kept picture handed in from outside (desc = the kept
// picture's own description, picture = the kept picture, rhi = the card's texture behind it)
struct Entry { uint32_t thread; char kind; addr picture, rhi; uint8_t desc[settings::RDGLIST_KEPT_BYTES]; wchar_t name[settings::RDGLIST_NAME_CHARS]; };
static_assert(settings::RDGLIST_KEPT_BYTES >= settings::RDGLIST_DESC_BYTES, "one line holds either description");

// one function stood in: where it is, the bytes it must start with, how many whole instructions the jump replaces
struct Hook { unsigned rva; const uint8_t* known; size_t known_n; size_t stolen; void* observer; const char* what; uint8_t* stub; bool hooked, gave_up; };

std::vector<Entry> g_list;            // sized once, on the game thread, before the hook can run
std::atomic<int> g_want{0};           // pictures still wanted for this list (0: not listing)
std::atomic<int> g_next{0};           // the next free place
FILETIME g_seen{};                    // the ask file's time last answered
float g_since = 0.0f, g_listing_s = 0.0f;
bool g_listing = false;

bool copy_guarded(void* to, const void* from, size_t n) {
    __try { std::memcpy(to, from, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// the kept picture behind a reference, the card's texture behind it, and its own description (asked of the picture
// itself, its third virtual function, as the engine does at exe + 0x3FFF3BC); all guarded: a bad pointer gives nulls
bool kept_parts(const void* ref, addr& picture, addr& rhi, const void*& desc) {
    __try {
        picture = *static_cast<const addr*>(ref);
        if (picture == 0) return false;
        rhi = *reinterpret_cast<const addr*>(picture + 8);
        using GetDesc = const void* (*)(void*);
        desc = (*reinterpret_cast<GetDesc**>(picture))[2](reinterpret_cast<void*>(picture));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void record(char kind, addr picture, addr rhi, const void* desc, size_t desc_n, const wchar_t* name) {
    if (g_want.load(std::memory_order_relaxed) <= 0) return;
    const int k = g_next.fetch_add(1, std::memory_order_relaxed);
    if (k >= static_cast<int>(g_list.size())) { g_want.store(0, std::memory_order_relaxed); return; }
    Entry& e = g_list[k];
    e.thread = GetCurrentThreadId(); e.kind = kind; e.picture = picture; e.rhi = rhi;
    std::memset(e.desc, 0, sizeof e.desc);
    if (desc == nullptr || !copy_guarded(e.desc, desc, desc_n)) std::memset(e.desc, 0xEE, sizeof e.desc);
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

// any thread that builds a frame; each called from its stub with the function's own second and third arguments
void observe_made(const void* desc, const wchar_t* name) {
    if (g_want.load(std::memory_order_relaxed) <= 0) return;
    record('M', 0, 0, desc, settings::RDGLIST_DESC_BYTES, name);
}
void observe_kept(const void* ref, const wchar_t* name) {
    if (g_want.load(std::memory_order_relaxed) <= 0) return;
    addr picture = 0, rhi = 0; const void* desc = nullptr;
    if (ref == nullptr || !kept_parts(ref, picture, rhi, desc)) desc = nullptr;
    record('R', picture, rhi, desc, settings::RDGLIST_KEPT_BYTES, name);
}

void observe_every(const wchar_t* name, const void* desc) {   // the constructor takes the name second and the description third
    if (g_want.load(std::memory_order_relaxed) <= 0) return;
    record('T', 0, 0, desc, settings::RDGLIST_DESC_BYTES, name);
}

const uint8_t KNOWN_EVERY[10] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18};         // mov [rsp + 0x10], rbx; mov [rsp + 0x18], rbp
const uint8_t KNOWN_MADE[9] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x68};                   // push rbx, rbp, rsi, rdi; sub rsp, 0x68
const uint8_t KNOWN_KEPT[15] = {0x40, 0x55, 0x53, 0x56, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0x6C, 0x24, 0xD1};   // push rbp, rbx, rsi, r12, r14, r15; lea rbp, [rsp - 0x2f]
Hook g_hooks[3] = {
    {settings::RDGLIST_CREATE_RVA, KNOWN_MADE, sizeof KNOWN_MADE, 5, &observe_made, "the picture-making function", nullptr, false, false},
    {settings::RDGLIST_REGISTER_RVA, KNOWN_KEPT, sizeof KNOWN_KEPT, 6, &observe_kept, "the function that takes a kept picture in", nullptr, false, false},
    {settings::RDGLIST_EVERY_RVA, KNOWN_EVERY, sizeof KNOWN_EVERY, 5, &observe_every, "the frame-picture record's constructor", nullptr, false, false},
};

uint8_t* entry(const Hook& h) { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)) + h.rva; }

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

// all three functions take what is listed in rdx and r8, start with pushes or a save relative to the stack (nothing in
// the stolen bytes depends on where it runs; the stack is back where it was when they run) and load rax before using
// it, so one stub shape serves them all
bool make_stub(Hook& h) {
    uint8_t* p = page_near(entry(h));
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
    };                                              // 38 then: the function's own first whole instructions (its pushes)
    uint8_t tail[] = {
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,         //    mov  rax, the function past the stolen bytes
        0xFF, 0xE0,                                 //    jmp  rax   (rax is free here: the function loads it first thing after its pushes)
    };
    const addr obs = reinterpret_cast<addr>(h.observer);
    const addr back = reinterpret_cast<addr>(entry(h) + h.stolen);
    std::memcpy(code + 18, &obs, 8);
    std::memcpy(tail + 2, &back, 8);
    std::memcpy(p, code, sizeof code);
    std::memcpy(p + sizeof code, h.known, h.stolen);
    std::memcpy(p + sizeof code + h.stolen, tail, sizeof tail);
    DWORD old = 0; VirtualProtect(p, 0x1000, PAGE_EXECUTE_READ, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 0x100);
    h.stub = p;
    return true;
}

// the stolen bytes written over (a jump, then a no-op when six were stolen) with every other thread stopped and none
// of them standing inside those bytes
bool write_jump(const Hook& h) {
    uint8_t* e = entry(h);
    const int64_t rel = h.stub - (e + 5);
    if (rel > INT32_MAX || rel < INT32_MIN || h.stolen < 5 || h.stolen > 8) return false;
    uint8_t jump[8] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90};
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
        if (GetThreadContext(t, &c) && c.Rip > reinterpret_cast<addr>(e) && c.Rip < reinterpret_cast<addr>(e) + h.stolen) inside = true;
    } while (Thread32Next(snap, &te));
    CloseHandle(snap);
    bool done = false;
    if (!inside) {
        DWORD old = 0;
        if (VirtualProtect(e, h.stolen, PAGE_EXECUTE_READWRITE, &old)) {
            std::memcpy(e, jump, h.stolen);
            VirtualProtect(e, h.stolen, old, &old);
            FlushInstructionCache(GetCurrentProcess(), e, h.stolen);
            done = true;
        }
    }
    for (HANDLE t : stopped) { ResumeThread(t); CloseHandle(t); }
    return done;
}

void hook(Hook& h) {
    if (h.hooked || h.gave_up) return;
    uint8_t now[16] = {};
    if (h.known_n > sizeof now || !copy_guarded(now, entry(h), h.known_n) || std::memcmp(now, h.known, h.known_n) != 0) {
        h.gave_up = true; LOGW("%s rdglist: %s does not start with the bytes this was found in (another game version): not touched", TAG, h.what); return;
    }
    if (h.stub == nullptr && !make_stub(h)) { h.gave_up = true; LOGW("%s rdglist: no memory within reach of %s: not touched", TAG, h.what); return; }
    if (!write_jump(h)) { LOGI("%s rdglist: the jump into %s was not written this time (a thread stood in the way), trying again at the next look", TAG, h.what); return; }
    h.hooked = true;
    LOGI("%s rdglist: standing in %s (exe + 0x%X), stub at %p", TAG, h.what, h.rva, (void*)h.stub);
}

// true once the made list can run; the kept list is tried beside it and may be missing (then the log says so)
bool hook_all() {
    if (g_list.empty()) g_list.resize(settings::RDGLIST_MAX);
    for (Hook& h : g_hooks) hook(h);
    return g_hooks[0].hooked;
}

std::wstring profile_file(const wchar_t* name) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name; }

void save() {
    const int n = std::min(g_next.load(), static_cast<int>(g_list.size()));
    FILE* f = nullptr;
    if (_wfopen_s(&f, profile_file(L"sh2vr_rdglist.tsv").c_str(), L"w") != 0 || f == nullptr) { LOGW("%s rdglist: the list could not be saved", TAG); return; }
    std::fprintf(f, "order\tthread\twidth\theight\tdescription\tname\tkind\tpicture\ttexture\n");
    for (int k = 0; k < n; ++k) {
        const Entry& e = g_list[k];
        const bool kept = e.kind == 'R';
        const size_t at = kept ? settings::RDGLIST_KEPT_EXTENT_OFFSET : settings::RDGLIST_EXTENT_OFFSET;
        const size_t desc_n = kept ? settings::RDGLIST_KEPT_BYTES : settings::RDGLIST_DESC_BYTES;
        int32_t w = 0, h = 0; std::memcpy(&w, e.desc + at, 4); std::memcpy(&h, e.desc + at + 4, 4);
        std::fprintf(f, "%d\t%u\t%d\t%d\t", k, e.thread, w, h);
        for (size_t b = 0; b < desc_n; ++b) std::fprintf(f, "%02x", e.desc[b]);
        std::fprintf(f, "\t");
        for (size_t c = 0; c < settings::RDGLIST_NAME_CHARS && e.name[c] != 0; ++c) std::fputc(e.name[c] < 128 ? static_cast<char>(e.name[c]) : '?', f);
        std::fprintf(f, "\t%c\t%llx\t%llx\n", e.kind, static_cast<unsigned long long>(e.picture), static_cast<unsigned long long>(e.rhi));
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
    if (!hook_all()) return;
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
