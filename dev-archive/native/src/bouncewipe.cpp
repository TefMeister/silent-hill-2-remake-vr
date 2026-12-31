// bouncewipe.cpp -- see bouncewipe.h.
#include "bouncewipe.h"

#include <windows.h>
#include <tlhelp32.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "bouncewipe_kind.h"
#include "bouncewipe_sites.h"
#include "common.h"
#include "nearpage.h"
#include "settings.h"

namespace sh2vr::bouncewipe {

namespace {
using addr = uintptr_t;
namespace kind = bouncewipe_kind;
namespace sites = bouncewipe_sites;

using MakeFn = void* (*)(void* builder, uint64_t* description, const wchar_t* name, uint32_t flags);
using HandleFn = void* (*)(void* builder, const kind::HandleAsk* ask, uint8_t flags);
using WipeFloatFn = void (*)(void* builder, void* handle, const float* value, uint8_t pass_kind);
using WipeWholeFn = void (*)(void* builder, void* handle, const uint32_t* value, uint8_t pass_kind);

MakeFn g_make = nullptr;
HandleFn g_handle = nullptr;
WipeFloatFn g_wipe_float = nullptr;
WipeWholeFn g_wipe_whole = nullptr;
alignas(16) const float NOUGHT_F[4] = {0.0f, 0.0f, 0.0f, 0.0f};
alignas(16) const uint32_t NOUGHT_W[4] = {0, 0, 0, 0};

std::atomic<int> g_level{0};              // what the stand-in wipes (the render thread reads, the game thread sets)
std::atomic<uint64_t> g_only{0};          // b225: not 0 = only the pictures whose bit is set (one bit a making call): the switch file named ONE picture
std::atomic<unsigned> g_wiped{0};
// one line a picture, said by the game thread: the render thread only notes what it saw the first time
struct Seen { std::atomic<int> state{0}; int32_t w = 0, h = 0; uint8_t format = 0; kind::Kind kind = kind::Kind::LEAVE; };   // state: 0 not seen, 1 noted, 2 said
Seen g_seen[sites::COUNT];

uint8_t* exe() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }

int site_of(const wchar_t* name) {   // a picture is known by where its name lies in the game's program
    const addr rva = reinterpret_cast<addr>(name) - reinterpret_cast<addr>(exe());
    for (int i = 0; i < sites::COUNT; ++i) if (sites::SITES[i].name_rva == rva) return i;
    return -1;
}

// what the making calls reach instead: the same picture, made as the game asked, and wiped before anything fills it
void* make_and_wipe(void* builder, uint64_t* description, const wchar_t* name, uint32_t flags) {
    void* picture = g_make(builder, description, name, flags);
    const int level = g_level.load(std::memory_order_relaxed);
    if (picture == nullptr || description == nullptr || level <= 0) return picture;
    const int i = site_of(name);
    if (i < 0 || sites::SITES[i].level > level) return picture;
    const uint64_t only = g_only.load(std::memory_order_relaxed);
    if (only != 0 && (only & (1ull << i)) == 0) return picture;
    const uint8_t format = kind::format_of(description);
    const kind::Kind k = kind::kind_of(format);
    Seen& s = g_seen[i];
    if (s.state.load(std::memory_order_relaxed) == 0) {
        kind::extent_of(description, s.w, s.h); s.format = format; s.kind = k;
        s.state.store(1, std::memory_order_release);
    }
    if (k == kind::Kind::LEAVE) return picture;
    const kind::HandleAsk ask = kind::handle_ask(picture);
    void* handle = g_handle(builder, &ask, 0);
    if (handle == nullptr) return picture;
    if (k == kind::Kind::FLOAT) g_wipe_float(builder, handle, NOUGHT_F, settings::BOUNCEWIPE_PASS_KIND);
    else g_wipe_whole(builder, handle, NOUGHT_W, settings::BOUNCEWIPE_PASS_KIND);
    g_wiped.fetch_add(1, std::memory_order_relaxed);
    return picture;
}

uint8_t* g_stub = nullptr;   // jmp [rip + 0]; the address of make_and_wipe
bool g_gave_up = false;
bool g_stood_in[sites::COUNT] = {};
int32_t g_original[sites::COUNT] = {};
int g_now = 0;               // the level the calls are written for
float g_since = 0.0f, g_say_in = 0.0f;
unsigned g_said = 0;

bool copy_guarded(void* to, const void* from, size_t n) {
    __try { std::memcpy(to, from, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

bool make_stub() {
    uint8_t* p = page_near(exe() + sites::SITES[0].call_rva, settings::RDGLIST_REACH);
    if (p == nullptr) return false;
    const uint8_t code[6] = {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};   // jmp qword ptr [rip + 0]
    const addr to = reinterpret_cast<addr>(&make_and_wipe);
    std::memcpy(p, code, sizeof code);
    std::memcpy(p + sizeof code, &to, sizeof to);
    DWORD old = 0;
    if (!VirtualProtect(p, 0x1000, PAGE_EXECUTE_READ, &old)) return false;
    FlushInstructionCache(GetCurrentProcess(), p, 0x1000);
    g_stub = p;
    return true;
}

// every call is what this was found in: the bytes before it, a call to the making function; and the three engine functions we call
bool known() {
    uint8_t now[sites::BEFORE_N + 5] = {};
    const uint8_t* make = exe() + settings::RDGLIST_CREATE_RVA;
    for (int i = 0; i < sites::COUNT; ++i) {
        const sites::Site& s = sites::SITES[i];
        const uint8_t* call = exe() + s.call_rva;
        if (!copy_guarded(now, call - sites::BEFORE_N, sizeof now)) return false;
        // `now` is a copy somewhere else, and a call's four bytes count from where the call stands: the making function is moved by the same distance
        const uint8_t* copy = now + sites::BEFORE_N;
        if (!kind::as_found(copy, s.before, sites::BEFORE_N, make - (call - copy), nullptr)) return false;
        std::memcpy(&g_original[i], copy + 1, 4);
    }
    uint8_t head[16] = {};
    return copy_guarded(head, exe() + settings::BOUNCEWIPE_WIPE_FLOAT_RVA, sizeof settings::BOUNCEWIPE_KNOWN_FLOAT) && std::memcmp(head, settings::BOUNCEWIPE_KNOWN_FLOAT, sizeof settings::BOUNCEWIPE_KNOWN_FLOAT) == 0
        && copy_guarded(head, exe() + settings::BOUNCEWIPE_WIPE_WHOLE_RVA, sizeof settings::BOUNCEWIPE_KNOWN_WHOLE) && std::memcmp(head, settings::BOUNCEWIPE_KNOWN_WHOLE, sizeof settings::BOUNCEWIPE_KNOWN_WHOLE) == 0
        && copy_guarded(head, exe() + settings::BOUNCEWIPE_HANDLE_RVA, sizeof settings::BOUNCEWIPE_KNOWN_HANDLE) && std::memcmp(head, settings::BOUNCEWIPE_KNOWN_HANDLE, sizeof settings::BOUNCEWIPE_KNOWN_HANDLE) == 0;
}

// the four bytes after each E8, written with every other thread stopped and none of them standing on one of the calls: the calls
// of `level` and below go to the stand-in, the rest back to the making function. Half done cannot stay: undone.
bool write_all(int level) {
    int32_t rel[sites::COUNT] = {};
    for (int i = 0; i < sites::COUNT; ++i) {
        const int64_t far_ = g_stub - (exe() + sites::SITES[i].call_rva + 5);
        if (far_ > INT32_MAX || far_ < INT32_MIN) return false;
        rel[i] = sites::SITES[i].level <= level ? static_cast<int32_t>(far_) : g_original[i];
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
        for (const sites::Site& s : sites::SITES) {
            const addr call = reinterpret_cast<addr>(exe() + s.call_rva);
            if (c.Rip >= call && c.Rip < call + 5) inside = true;
        }
    } while (Thread32Next(snap, &te));
    CloseHandle(snap);
    bool done = false;
    if (!inside) {
        int32_t before[sites::COUNT] = {};
        int written = 0;
        done = true;
        for (int i = 0; i < sites::COUNT; ++i) {
            uint8_t* at = exe() + sites::SITES[i].call_rva + 1;
            std::memcpy(&before[i], at, 4);
            DWORD old = 0;
            if (!VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) { done = false; break; }
            std::memcpy(at, &rel[i], 4);
            VirtualProtect(at, 4, old, &old);
            FlushInstructionCache(GetCurrentProcess(), at, 4);
            ++written;
        }
        for (int i = 0; i < written && !done; ++i) {   // undo what was written
            uint8_t* at = exe() + sites::SITES[i].call_rva + 1;
            DWORD old = 0;
            if (VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) { std::memcpy(at, &before[i], 4); VirtualProtect(at, 4, old, &old); FlushInstructionCache(GetCurrentProcess(), at, 4); }
        }
        if (done) for (int i = 0; i < sites::COUNT; ++i) g_stood_in[i] = sites::SITES[i].level <= level;
    }
    for (HANDLE t : stopped) { ResumeThread(t); CloseHandle(t); }
    return done;
}

// no file = off; else the first digit in it: 1, 2 or 3 = that level, anything else = off
int asked() {
    const std::wstring file = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::BOUNCEWIPE_FILE;
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return 0;
    char buf[8] = {}; DWORD got = 0;
    ReadFile(h, buf, sizeof buf - 1, &got, nullptr);
    CloseHandle(h);
    for (DWORD i = 0; i < got; ++i) { if (buf[i] >= '1' && buf[i] <= '3') return buf[i] - '0'; if (buf[i] > ' ') break; }
    return 0;
}

// b225 (2026-12-31, after the door test: level 3 is worse, which of its six pictures?): a picture's NAME in the switch file instead of a number
// (as bouncewipe_sites.h spells it, e.g. TraceHit) = every call stood in, and only the picture(s) of that name wiped. Returns the bits, 0 = no name.
uint64_t asked_only() {
    const std::wstring file = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::BOUNCEWIPE_FILE;
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return 0;
    char buf[96] = {}; DWORD got = 0;
    ReadFile(h, buf, sizeof buf - 1, &got, nullptr);
    CloseHandle(h);
    std::string name;
    for (DWORD i = 0; i < got && static_cast<unsigned char>(buf[i]) > ' '; ++i) name += buf[i];
    if (name.empty() || (name[0] >= '0' && name[0] <= '9')) return 0;
    uint64_t bits = 0;
    for (int i = 0; i < sites::COUNT; ++i) if (name == sites::SITES[i].name) bits |= 1ull << i;
    return bits;
}

void say_seen() {
    for (int i = 0; i < sites::COUNT; ++i) {
        Seen& s = g_seen[i];
        if (s.state.load(std::memory_order_acquire) != 1) continue;
        s.state.store(2, std::memory_order_relaxed);
        LOGI("%s bouncewipe: %s: %d x %d, format 0x%02X: %s", TAG, sites::SITES[i].name, s.w, s.h, s.format,
             s.kind == kind::Kind::FLOAT ? "wiped (the float wipe)" : s.kind == kind::Kind::WHOLE ? "wiped (the whole-number wipe)" : "LEFT ALONE: a format this was not written for");
    }
}
} // namespace

void tick(float delta) {
    if (g_gave_up) return;
    if (g_now > 0) {
        say_seen();
        g_say_in -= delta;
        if (g_say_in <= 0.0f) {
            g_say_in = settings::BOUNCEWIPE_SAY_S;
            const unsigned n = g_wiped.load(std::memory_order_relaxed);
            if (n != g_said) { LOGI("%s bouncewipe: on (level %d), %u bounce-light pictures wiped at their making so far", TAG, g_now, n); g_said = n; }
        }
    }
    g_since += delta;
    if (g_since < settings::BOUNCEWIPE_LOOK_S) return;
    g_since = 0.0f;
    const uint64_t only = asked_only();
    const int want = only != 0 ? 3 : asked();
    if (only != g_only.load(std::memory_order_relaxed)) {
        g_only.store(only, std::memory_order_relaxed);
        if (only != 0) LOGI("%s bouncewipe: ONE picture by name: only the making call(s) with bits 0x%llX are wiped", TAG, static_cast<unsigned long long>(only));
        else if (g_now > 0) LOGI("%s bouncewipe: no single picture named any more: back to levels", TAG);
    }
    if (want == g_now) return;
    if (want > 0 && g_stub == nullptr) {
        if (!known()) { g_gave_up = true; LOGW("%s bouncewipe: the making calls or the engine's wipes are not the bytes this was found in (another game version): nothing touched", TAG); return; }
        g_make = reinterpret_cast<MakeFn>(exe() + settings::RDGLIST_CREATE_RVA);
        g_handle = reinterpret_cast<HandleFn>(exe() + settings::BOUNCEWIPE_HANDLE_RVA);
        g_wipe_float = reinterpret_cast<WipeFloatFn>(exe() + settings::BOUNCEWIPE_WIPE_FLOAT_RVA);
        g_wipe_whole = reinterpret_cast<WipeWholeFn>(exe() + settings::BOUNCEWIPE_WIPE_WHOLE_RVA);
        if (!make_stub()) { g_gave_up = true; LOGW("%s bouncewipe: no memory within reach of the calls: nothing touched", TAG); return; }
    }
    if (g_stub == nullptr) return;   // off from the start: nothing was ever touched
    // going up: the stand-in may wipe before the calls reach it; going down: the calls leave it first
    if (want > g_now) g_level.store(want, std::memory_order_relaxed);
    if (!write_all(want)) { g_level.store(g_now, std::memory_order_relaxed); LOGI("%s bouncewipe: the calls were not written this time (a thread stood on one), trying again at the next look", TAG); return; }
    g_level.store(want, std::memory_order_relaxed);
    g_now = want;
    g_say_in = settings::BOUNCEWIPE_SAY_S;
    int n = 0;
    for (bool b : g_stood_in) n += b;
    if (want > 0) LOGI("%s bouncewipe: ON, level %d: %d of the bounce light's %d making calls stood in, each picture wiped at its making (stand-in at %p)", TAG, want, n, sites::COUNT, (void*)g_stub);
    else LOGI("%s bouncewipe: OFF (%ls says 0 or is gone): every making call put back as it was, %u pictures were wiped", TAG, settings::BOUNCEWIPE_FILE, g_wiped.load(std::memory_order_relaxed));
}

} // namespace sh2vr::bouncewipe
