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
#include "wirepaint.h"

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

// 2026-12-22 (SH2-065, wirepaint): the stub keeps the caller's r13 and rbp here before it jumps to make_and_wipe. In
// the reflections function (exe + 0x3504590) r13 is the view and rbp its own frame; the render thread alone comes by.
void** g_kept = nullptr;   // [0] = r13, [1] = rbp (two slots in the stub's page)

// what the making calls reach instead: the same picture, drawable, and wiped before anything fills it. The two
// pictures wirepaint only wants to know about (the ray and depth pictures) are made exactly as the game asked.
void* make_and_wipe(void* builder, uint64_t* description, const wchar_t* name, uint32_t flags) {
    void* const view = g_kept != nullptr ? g_kept[0] : nullptr;
    void* const frame = g_kept != nullptr ? g_kept[1] : nullptr;
    const bool as_is = wirepaint::keeps_as_is(name);
    if (description != nullptr && !as_is) *description |= settings::REFLWIPE_DRAWABLE_BIT;
    void* picture = g_make(builder, description, name, flags);
    if (picture != nullptr && !as_is) { g_wipe(builder, picture, NOUGHT); g_wiped.fetch_add(1, std::memory_order_relaxed); }
    wirepaint::on_make(builder, description, name, picture, view, frame);
    return picture;
}

// one making call: where its E8 byte is, and the bytes before it that it was found with
struct Site { unsigned rva; const uint8_t* before; size_t before_n; const char* what; int32_t original; bool patched; };
const uint8_t BEFORE_COLOUR[10] = {0xC7, 0x85, 0xBC, 0x01, 0x00, 0x00, 0x01, 0x01, 0x0A, 0x00};     // mov dword ptr [rbp + 0x1BC], 0xA0101
const uint8_t BEFORE_VARIANCE[10] = {0xC7, 0x85, 0xF4, 0x01, 0x00, 0x00, 0x01, 0x01, 0x15, 0x00};   // mov dword ptr [rbp + 0x1F4], 0x150101
const uint8_t BEFORE_RADIANCE[10] = {0xC7, 0x85, 0x84, 0x02, 0x00, 0x00, 0x01, 0x01, 0x09, 0x00};   // mov dword ptr [rbp + 0x284], 0x90101 (3 floats)
const uint8_t BEFORE_HIT[10] = {0xC7, 0x85, 0xBC, 0x02, 0x00, 0x00, 0x01, 0x01, 0x15, 0x00};        // mov dword ptr [rbp + 0x2BC], 0x150101 (a half float)
const uint8_t BEFORE_COUNT[7] = {0xC7, 0x45, 0xAC, 0x01, 0x01, 0x03, 0x00};                          // mov dword ptr [rbp - 0x54], 0x30101 (one byte 0..1)
const uint8_t BEFORE_RAY[10] = {0xC7, 0x85, 0x2C, 0x03, 0x00, 0x00, 0x01, 0x01, 0x0A, 0x00};        // mov dword ptr [rbp + 0x32C], 0xA0101 (wirepaint: the ray picture)
const uint8_t BEFORE_DEPTH[10] = {0xC7, 0x85, 0xF4, 0x02, 0x00, 0x00, 0x01, 0x01, 0x0D, 0x00};      // mov dword ptr [rbp + 0x2F4], 0xD0101 (wirepaint: the depth picture)
// b114: the switch file's number says how far the wipe reaches (a level): 1 (or anything else) = the first two, as b113;
// 2 = also the two half-size trace pictures; 3 = also the time blend's count of frames. g_reach[level] = sites patched.
Site g_sites[] = {
    {settings::REFLWIPE_COLOUR_CALL_RVA, BEFORE_COLOUR, sizeof BEFORE_COLOUR, "the resolved reflections picture", 0, false},
    {settings::REFLWIPE_VARIANCE_CALL_RVA, BEFORE_VARIANCE, sizeof BEFORE_VARIANCE, "its variance picture", 0, false},
    {settings::REFLWIPE_RADIANCE_CALL_RVA, BEFORE_RADIANCE, sizeof BEFORE_RADIANCE, "the trace colour picture", 0, false},
    {settings::REFLWIPE_HIT_CALL_RVA, BEFORE_HIT, sizeof BEFORE_HIT, "the trace distance picture", 0, false},
    {settings::REFLWIPE_COUNT_CALL_RVA, BEFORE_COUNT, sizeof BEFORE_COUNT, "the time blend's frame count", 0, false},
    // 2026-12-22 (wirepaint): stood in only while wirepaint is asked for, never wiped (make_and_wipe leaves them as they are)
    {settings::WIREPAINT_RAY_CALL_RVA, BEFORE_RAY, sizeof BEFORE_RAY, "the ray picture (noted for wirepaint)", 0, false},
    {settings::WIREPAINT_DEPTH_CALL_RVA, BEFORE_DEPTH, sizeof BEFORE_DEPTH, "the depth picture (noted for wirepaint)", 0, false},
};
constexpr int SITES = sizeof g_sites / sizeof g_sites[0];
constexpr int WIPE_SITES = 5;        // the first five are the wipe's, by level; the rest are wirepaint's
const int g_reach[4] = {0, 2, 4, 5};
bool g_paint = false;                // wirepaint's two sites are stood in
const uint8_t KNOWN_WIPE[11] = {0x48, 0x83, 0xEC, 0x68, 0x48, 0x8B, 0x05, 0xB5, 0x7B, 0xEF, 0x03};   // sub rsp, 0x68; mov rax, [the stack cookie]

uint8_t* g_stub = nullptr;   // jmp [rip + 0]; the address of make_and_wipe
bool g_gave_up = false;
int g_level = 0;   // 0 = off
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
    // mov [rip + 25], r13 ; mov [rip + 26], rbp ; jmp qword ptr [rip + 0] ; (8 bytes: make_and_wipe) ; pad ; (8: r13) ; (8: rbp)
    const uint8_t code[20] = {0x4C, 0x89, 0x2D, 0x19, 0x00, 0x00, 0x00,     // 0: the slot at 32 = 7 + 25
                              0x48, 0x89, 0x2D, 0x1A, 0x00, 0x00, 0x00,     // 7: the slot at 40 = 14 + 26
                              0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};          // 14: the address at 20
    const addr to = reinterpret_cast<addr>(&make_and_wipe);
    std::memcpy(p, code, sizeof code);
    std::memcpy(p + sizeof code, &to, sizeof to);
    FlushInstructionCache(GetCurrentProcess(), p, 0x1000);   // the page stays writable: the stub writes its two slots
    g_kept = reinterpret_cast<void**>(p + 32);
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

// the four bytes after each E8 written with every other thread stopped and none of them standing on those calls;
// the first `n` wipe sites go to the stand-in (and wirepaint's two when `paint`), the rest back to the making function.
// Half done cannot stay: undone.
bool write_all(int n, bool paint) {
    int32_t rel[SITES] = {};
    for (int i = 0; i < SITES; ++i) {
        const int64_t far_ = g_stub - (exe() + g_sites[i].rva + 5);
        if (far_ > INT32_MAX || far_ < INT32_MIN) return false;
        rel[i] = (i < WIPE_SITES ? i < n : paint) ? static_cast<int32_t>(far_) : g_sites[i].original;
    }
    const DWORD me = GetCurrentThreadId(), pid = GetCurrentProcessId();
    std::vector<HANDLE> stopped;
    stopped.reserve(4096);   // 2026-12-31 (the reader): no memory may be asked for once a thread is stopped: it could hold the heap's lock, and we would wait for ever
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
        int32_t before[SITES] = {};
        int written = 0;
        done = true;
        for (int i = 0; i < SITES; ++i) {
            uint8_t* at = exe() + g_sites[i].rva + 1;
            std::memcpy(&before[i], at, 4);
            DWORD old = 0;
            if (!VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) { done = false; break; }
            std::memcpy(at, &rel[i], 4);
            VirtualProtect(at, 4, old, &old);
            FlushInstructionCache(GetCurrentProcess(), at, 4);
            ++written;
        }
        for (int i = 0; i < written && !done; ++i) {   // undo what was written
            uint8_t* at = exe() + g_sites[i].rva + 1;
            DWORD old = 0;
            if (VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) { std::memcpy(at, &before[i], 4); VirtualProtect(at, 4, old, &old); FlushInstructionCache(GetCurrentProcess(), at, 4); }
        }
        if (done) for (int i = 0; i < SITES; ++i) g_sites[i].patched = i < WIPE_SITES ? i < n : paint;
    }
    for (HANDLE t : stopped) { ResumeThread(t); CloseHandle(t); }
    return done;
}

// b115: no file = settings::REFLWIPE_DEFAULT_LEVEL (2, always on); else the number in it: 0 off, 2, 3, anything else 1
int asked() {
    const std::wstring file = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_reflwipe.txt";
    if (GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES) return settings::REFLWIPE_DEFAULT_LEVEL;
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return settings::REFLWIPE_DEFAULT_LEVEL;
    char buf[8] = {}; DWORD got = 0;
    ReadFile(h, buf, sizeof buf - 1, &got, nullptr);
    CloseHandle(h);
    for (DWORD i = 0; i < got; ++i) { if (buf[i] == '0') return 0; if (buf[i] == '2') return 2; if (buf[i] == '3') return 3; if (buf[i] > ' ') break; }
    return 1;
}
} // namespace

unsigned char* stub_page() { return g_stub; }

void tick(float delta) {
    if (g_gave_up) return;
    if (g_level > 0) {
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
    const int want = asked();
    const bool paint = want > 0 && wirepaint::wanted();   // wirepaint rides on the stand-in: it needs the wipe at level 1 or more
    if (want == g_level && paint == g_paint) return;
    if (want > 0 && g_stub == nullptr) {
        if (!known()) { g_gave_up = true; LOGW("%s reflwipe: the making calls are not the bytes this was found in (another game version): nothing touched", TAG); return; }
        g_make = reinterpret_cast<MakeFn>(exe() + settings::RDGLIST_CREATE_RVA);
        g_wipe = reinterpret_cast<WipeFn>(exe() + settings::REFLWIPE_WIPE_RVA);
        if (!make_stub()) { g_gave_up = true; LOGW("%s reflwipe: no memory within reach of the two calls: nothing touched", TAG); return; }
    }
    if (g_stub == nullptr) return;   // level 0 from the start: nothing was ever touched
    if (!write_all(g_reach[want], paint)) { LOGI("%s reflwipe: the calls were not written this time (a thread stood on one), trying again at the next look", TAG); return; }
    if (paint != g_paint) LOGI("%s reflwipe: wirepaint's two making calls (exe + 0x%X, + 0x%X) %s", TAG, settings::WIREPAINT_RAY_CALL_RVA, settings::WIREPAINT_DEPTH_CALL_RVA, paint ? "stood in (the pictures are only noted)" : "put back as they were");
    g_paint = paint;
    if (want == g_level) return;
    g_level = want;
    g_say_in = settings::REFLWIPE_SAY_S;
    if (want == 1) LOGI("%s reflwipe: ON, level 1: the Lumen reflections' resolved picture and its variance picture are wiped at their making (exe + 0x%X, + 0x%X), stand-in at %p", TAG, g_sites[0].rva, g_sites[1].rva, (void*)g_stub);
    else if (want == 2) LOGI("%s reflwipe: ON, level 2: the resolved and variance pictures and the two trace pictures (exe + 0x%X, + 0x%X) are wiped at their making", TAG, g_sites[2].rva, g_sites[3].rva);
    else if (want == 3) LOGI("%s reflwipe: ON, level 3: level 2 and the time blend's frame count (exe + 0x%X) are wiped at their making", TAG, g_sites[4].rva);
    else LOGI("%s reflwipe: OFF (sh2vr_reflwipe.txt says 0): every making call put back as it was, %u pictures were wiped", TAG, g_wiped.load(std::memory_order_relaxed));
}

} // namespace sh2vr::reflwipe
