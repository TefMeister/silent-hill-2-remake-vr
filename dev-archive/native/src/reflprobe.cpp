// reflprobe.cpp -- see reflprobe.h.
#include "reflprobe.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "common.h"
#include "pausediff.h"
#include "reflprobe_math.h"
#include "settings.h"

namespace sh2vr::reflprobe {

namespace {
using addr = uintptr_t;
using reflprobe_math::Rect;
using reflprobe_math::ScaleBias;

// ---- what the render thread leaves for the game thread: one record per eye record seen (a seqlock each) ----
struct Seen {
    addr state = 0;                 // the eye record (the engine's scene view state)
    Rect now;                       // the rectangle this eye is drawn with this frame
    int buffer_x = 0, buffer_y = 0; // the scene buffers' size this frame
    Rect stored;                    // the rectangle the step is about to use (written at the end of the frame before)
    ScaleBias stored_scale;         // its four scale numbers, as stored
    Rect drew_before;               // the rectangle THIS module saw this eye record drawn with at its call before
    int drew_buffer_x = 0, drew_buffer_y = 0;
    bool have_before = false;
    int history_x = 0, history_y = 0;   // the stored reflection picture's size (0 = none or unreadable)
    bool camera_cut = false, transforms_reset = false, read_only = false;
    int temporal = -1;              // r.Lumen.Reflections.Temporal as the step reads it
    bool rect_as_drawn = true;      // stored == drew_before
    bool scale_as_expected = true;  // stored_scale == the numbers for (drew_before, its buffer)
    unsigned calls = 0;             // calls since the game thread last looked
    unsigned total = 0;
    unsigned rect_switches = 0;     // times `now` differed from the call before for the same eye record
    unsigned mismatches = 0;        // calls where the stored rectangle or scale was not as drawn
    unsigned corrected = 0;         // mode 2: times they were written back
    Rect corrected_from;            // what stood there at the last correction
};
struct Slot { std::atomic<unsigned> seq{0}; Seen s; };
Slot g_slots[settings::REFLPROBE_SLOTS];
std::atomic<int> g_mode{0};         // 0 off, 1 measure, 2 measure and correct
std::atomic<unsigned> g_unplaced{0};   // calls for an eye record that found no free slot

bool peek(addr from, void* out, size_t n) {
    __try { std::memcpy(out, reinterpret_cast<const void*>(from), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template <typename T> bool rd(addr from, T& out) { return peek(from, &out, sizeof out); }
bool poke(addr to, const void* in, size_t n) {
    __try { std::memcpy(reinterpret_cast<void*>(to), in, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
addr image_base() { static const addr b = reinterpret_cast<addr>(GetModuleHandleW(nullptr)); return b; }

// the stored picture's size: the pooled picture's own "describe yourself" call (the step makes the same call at
// exe + 0x350C51A: function table slot 2, the size at +0x34 / +0x38 of what it returns)
bool history_size(addr picture, int& x, int& y) {
    __try {
        auto** table = *reinterpret_cast<void***>(picture);
        const addr fn = reinterpret_cast<addr>(table[settings::REFLPROBE_DESC_SLOT]);
        if (fn < image_base() || fn >= image_base() + settings::REFLPROBE_IMAGE_SPAN) return false;   // not the game's code: do not call it
        const auto desc = reinterpret_cast<addr>(reinterpret_cast<void* (*)(void*)>(fn)(reinterpret_cast<void*>(picture)));
        if (desc == 0) return false;
        x = *reinterpret_cast<int*>(desc + settings::REFLPROBE_DESC_EXTENT);
        y = *reinterpret_cast<int*>(desc + settings::REFLPROBE_DESC_EXTENT + 4);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// RENDER THREAD, just before the step reads its inputs. Never throws, never blocks, calls nothing of the game's but
// the one describe call above.
void observe(void* /*graph*/, addr view, addr scene_textures, void* /*tiles*/) {
    const int mode = g_mode.load(std::memory_order_relaxed);
    if (mode == 0 || view == 0 || scene_textures == 0) return;
    Seen n;
    uint8_t cut = 0, flags = 0;
    if (!rd(view + settings::REFLPROBE_VIEW_RECT, n.now) || !rd(view + settings::REFLPROBE_VIEW_STATE, n.state) ||
        !rd(view + settings::REFLPROBE_VIEW_CAMERA_CUT, cut) || !rd(view + settings::REFLPROBE_VIEW_FLAGS, flags) ||
        !rd(scene_textures + settings::REFLPROBE_SCENE_EXTENT, n.buffer_x) || !rd(scene_textures + settings::REFLPROBE_SCENE_EXTENT + 4, n.buffer_y)) return;
    if (n.state == 0) return;   // a view without a record keeps no history: nothing to look at
    pausediff::sample(view, n.now.min_x > 0 ? 1 : 0);   // the right eye: what does a pause change in its view? (pausediff.h)
    n.camera_cut = cut != 0;
    n.read_only = (flags & settings::REFLPROBE_FLAG_READ_ONLY) != 0;
    n.transforms_reset = (flags & settings::REFLPROBE_FLAG_TRANSFORMS_RESET) != 0;
    int temporal = -1; rd(image_base() + settings::REFLPROBE_TEMPORAL_RVA, temporal); n.temporal = temporal;
    if (!rd(n.state + settings::REFLPROBE_STATE_RECT, n.stored) || !rd(n.state + settings::REFLPROBE_STATE_SCALE, n.stored_scale)) return;
    addr picture = 0;
    if (rd(n.state + settings::REFLPROBE_STATE_HISTORY, picture) && picture != 0) history_size(picture, n.history_x, n.history_y);

    Slot* slot = nullptr;
    for (auto& s : g_slots) if (s.s.state == n.state) { slot = &s; break; }
    if (slot == nullptr) for (auto& s : g_slots) if (s.s.state == 0) { slot = &s; break; }
    if (slot == nullptr) { g_unplaced.fetch_add(1, std::memory_order_relaxed); return; }
    const Seen& was = slot->s;
    const bool known = was.state == n.state;

    // what the engine should have stored: the rectangle this record was drawn with at the call before, unless that
    // call was read-only (then the engine left the record alone and what it holds is older still: keep our older note)
    n.have_before = known && was.have_before;
    n.drew_before = known ? was.drew_before : Rect{};
    n.drew_buffer_x = known ? was.drew_buffer_x : 0;
    n.drew_buffer_y = known ? was.drew_buffer_y : 0;
    n.total = (known ? was.total : 0) + 1;
    n.calls = (known ? was.calls : 0) + 1;
    n.rect_switches = (known ? was.rect_switches : 0) + ((known && was.total > 0 && !reflprobe_math::same(was.now, n.now)) ? 1 : 0);
    n.mismatches = known ? was.mismatches : 0;
    n.corrected = known ? was.corrected : 0;
    n.corrected_from = known ? was.corrected_from : Rect{};

    if (n.have_before) {
        const ScaleBias expect = reflprobe_math::scale_bias(n.drew_buffer_x, n.drew_buffer_y, n.drew_before);
        n.rect_as_drawn = reflprobe_math::same(n.stored, n.drew_before);
        n.scale_as_expected = reflprobe_math::close_to(n.stored_scale, expect, settings::REFLPROBE_SCALE_TOLERANCE);
        if (!n.rect_as_drawn || !n.scale_as_expected) {
            ++n.mismatches;
            if (mode == 2) {   // the TEST: write back what this eye record really drew with, right before the read
                n.corrected_from = n.stored;
                if (poke(n.state + settings::REFLPROBE_STATE_RECT, &n.drew_before, sizeof n.drew_before) &&
                    poke(n.state + settings::REFLPROBE_STATE_SCALE, &expect, sizeof expect)) ++n.corrected;
            }
        }
    }
    // our note for the next call: what the engine will store at this call's end (it stores only when not read-only)
    if (!n.read_only) { n.drew_before = n.now; n.drew_buffer_x = n.buffer_x; n.drew_buffer_y = n.buffer_y; n.have_before = true; }

    slot->seq.fetch_add(1, std::memory_order_acq_rel);   // odd: being written
    slot->s = n;
    slot->seq.fetch_add(1, std::memory_order_release);
}

// ---- the stub and the call ----
uint8_t* g_stub = nullptr;
bool g_refused = false;
int g_installed = 0;     // 0 the game's own call, 1 ours
float g_check_in = 0.0f;
float g_since_line = 0.0f;
unsigned g_last_total[settings::REFLPROBE_SLOTS] = {};
unsigned g_last_marks[settings::REFLPROBE_SLOTS] = {};

int read_switch() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_reflprobe.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) return 0;
    int n = 0; const int got = fscanf_s(f, "%d", &n); fclose(f);
    return got == 1 && (n == 1 || n == 2) ? n : 0;
}

uint8_t* call_site() { return reinterpret_cast<uint8_t*>(image_base()) + settings::REFLPROBE_CALL_RVA; }
uint8_t* step() { return reinterpret_cast<uint8_t*>(image_base()) + settings::REFLPROBE_STEP_RVA; }

bool bytes_ok() {
    __try {
        const uint8_t* c = call_site();
        if (c[0] != 0xE8) return false;
        int32_t rel = 0; std::memcpy(&rel, c + 1, 4);
        const uint8_t* target = c + 5 + rel;
        if (target != step() && target != g_stub) return false;   // neither the game's own target nor ours
        return std::memcmp(step(), settings::REFLPROBE_STEP_HEAD, sizeof settings::REFLPROBE_STEP_HEAD) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// a page within reach of a 32-bit call from the call site
uint8_t* page_near(const uint8_t* near_to) {
    SYSTEM_INFO si{}; GetSystemInfo(&si);
    const addr gran = si.dwAllocationGranularity;
    const addr from = reinterpret_cast<addr>(near_to);
    const addr reach = settings::REFLPROBE_REACH;
    for (int dir = 0; dir < 2; ++dir) {
        addr at = (from & ~(gran - 1));
        for (addr gone = 0; gone < reach; gone += gran) {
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
    if (g_stub != nullptr) return true;
    uint8_t* p = page_near(call_site());
    if (p == nullptr) return false;
    // at entry the stack is 8 past a 16 boundary; four pushes keep that, 0x28 more makes it level with 0x20 of room
    uint8_t code[] = {
        0x51,                                       // push rcx
        0x52,                                       // push rdx
        0x41, 0x50,                                 // push r8
        0x41, 0x51,                                 // push r9
        0x48, 0x83, 0xEC, 0x28,                     // sub  rsp, 0x28
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,         // mov  rax, observe
        0xFF, 0xD0,                                 // call rax
        0x48, 0x83, 0xC4, 0x28,                     // add  rsp, 0x28
        0x41, 0x59,                                 // pop  r9
        0x41, 0x58,                                 // pop  r8
        0x5A,                                       // pop  rdx
        0x59,                                       // pop  rcx
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,         // mov  rax, the real step
        0xFF, 0xE0,                                 // jmp  rax
    };
    const addr obs = reinterpret_cast<addr>(&observe);
    const addr real = reinterpret_cast<addr>(step());
    std::memcpy(code + 12, &obs, 8);
    std::memcpy(code + 34, &real, 8);
    std::memcpy(p, code, sizeof code);
    DWORD old = 0; VirtualProtect(p, 0x1000, PAGE_EXECUTE_READ, &old);
    FlushInstructionCache(GetCurrentProcess(), p, sizeof code);
    g_stub = p;
    return true;
}

bool point_call_at(const uint8_t* target) {
    uint8_t* c = call_site();
    const int64_t rel = target - (c + 5);
    if (rel > INT32_MAX || rel < INT32_MIN) return false;
    const int32_t rel32 = static_cast<int32_t>(rel);
    DWORD old = 0;
    if (!VirtualProtect(c + 1, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
    *reinterpret_cast<volatile int32_t*>(c + 1) = rel32;   // one store; the four bytes sit in one cache line (0x3505B96..99)
    VirtualProtect(c + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), c, 5);
    return true;
}

bool copy_out(Slot& slot, Seen& out) {
    for (int tries = 0; tries < 8; ++tries) {
        const unsigned a = slot.seq.load(std::memory_order_acquire);
        if (a & 1u) continue;
        out = slot.s;
        if (slot.seq.load(std::memory_order_acquire) == a) return true;
    }
    return false;
}

void print_lines(float seconds, bool all) {
    for (int i = 0; i < settings::REFLPROBE_SLOTS; ++i) {
        Seen s;
        if (!copy_out(g_slots[i], s) || s.state == 0 || s.total == g_last_total[i]) continue;
        const unsigned marks = s.mismatches + s.rect_switches + s.corrected;
        const bool news = marks != g_last_marks[i];
        const unsigned calls = s.total - g_last_total[i];
        if (!all && !news) { continue; }
        g_last_total[i] = s.total; g_last_marks[i] = marks;
        const bool size_same = s.history_x == s.buffer_x && s.history_y == s.buffer_y;
        const bool used = s.temporal != 0 && s.history_x != 0 && !s.camera_cut && !s.transforms_reset && size_same;
        LOGI("%s reflprobe: eye record 0x%llX (%s): drawn now at %d,%d to %d,%d in a %d x %d buffer; the step's stored rectangle %d,%d to %d,%d "
             "(%s; this record drew %d,%d to %d,%d the call before); its scale numbers %.5f %.5f %.5f %.5f (%s); stored picture %d x %d (%s); "
             "camera cut %d, transforms reset %d, read-only %d, temporal %d: history %s; columns inside the stored bounds %d %%, rows %d %%; "
             "%u call(s) in %.1f s; so far: not-as-drawn %u, rectangle changed between calls %u, corrected %u%s",
             TAG, static_cast<unsigned long long>(s.state), s.now.min_x > 0 ? "its picture starts right of column 0" : "its picture starts at column 0",
             s.now.min_x, s.now.min_y, s.now.max_x, s.now.max_y, s.buffer_x, s.buffer_y,
             s.stored.min_x, s.stored.min_y, s.stored.max_x, s.stored.max_y,
             !s.have_before ? "nothing to compare yet" : (s.rect_as_drawn ? "AS DRAWN" : "NOT AS DRAWN"),
             s.drew_before.min_x, s.drew_before.min_y, s.drew_before.max_x, s.drew_before.max_y,
             s.stored_scale.v[0], s.stored_scale.v[1], s.stored_scale.v[2], s.stored_scale.v[3],
             !s.have_before ? "nothing to compare yet" : (s.scale_as_expected ? "as expected" : "NOT as expected"),
             s.history_x, s.history_y, s.history_x == 0 ? "none" : (size_same ? "the buffer's size" : "NOT the buffer's size: history thrown away"),
             s.camera_cut ? 1 : 0, s.transforms_reset ? 1 : 0, s.read_only ? 1 : 0, s.temporal, used ? "USED" : "not used",
             reflprobe_math::percent_inside(s.now.min_x, s.now.max_x, s.stored.min_x, s.stored.max_x),
             reflprobe_math::percent_inside(s.now.min_y, s.now.max_y, s.stored.min_y, s.stored.max_y),
             calls, seconds, s.mismatches, s.rect_switches, s.corrected,
             g_mode.load() == 2 ? " (correcting is ON)" : "");
        if (s.corrected != 0 && news)
            LOGI("%s reflprobe: the last correction: %d,%d to %d,%d stood there; %d,%d to %d,%d was written just before the step read it",
                 TAG, s.corrected_from.min_x, s.corrected_from.min_y, s.corrected_from.max_x, s.corrected_from.max_y,
                 s.drew_before.min_x, s.drew_before.min_y, s.drew_before.max_x, s.drew_before.max_y);
    }
    const unsigned lost = g_unplaced.exchange(0);
    if (lost != 0) LOGI("%s reflprobe: %u call(s) came for more eye records than the %d this keeps: not shown", TAG, lost, settings::REFLPROBE_SLOTS);
}
} // namespace

void tick(float delta) {
    pausediff::tick(delta, g_installed == 1 && g_mode.load() != 0);
    g_check_in -= delta;
    g_since_line += delta;
    if (g_installed == 1 && g_mode.load() != 0) print_lines(g_since_line, false);   // news at once
    if (g_check_in > 0.0f) return;
    g_check_in = settings::REFLPROBE_CHECK_S;
    if (g_refused) return;
    const int want = read_switch();
    if (want == 0 && g_installed == 0) return;
    if (!bytes_ok()) {
        g_refused = true; g_mode.store(0);
        LOGI("%s reflprobe: the call at exe+0x%X or the step at exe+0x%X is not what this was found in (another game version?): nothing touched",
             TAG, settings::REFLPROBE_CALL_RVA, settings::REFLPROBE_STEP_RVA);
        return;
    }
    if (want != 0 && g_installed == 0) {
        if (!make_stub()) { g_refused = true; LOGI("%s reflprobe: no memory within reach of the call: nothing touched", TAG); return; }
        g_mode.store(want);
        if (!point_call_at(g_stub)) { g_mode.store(0); g_refused = true; LOGI("%s reflprobe: the call could not be written: nothing touched", TAG); return; }
        g_installed = 1;
        LOGI("%s reflprobe: ON, %s (sh2vr_reflprobe.txt %d): the reflections' blend step is looked at before every run of it (the call at exe+0x%X goes through us)",
             TAG, want == 2 ? "measuring AND correcting (a TEST)" : "measuring only", want, settings::REFLPROBE_CALL_RVA);
    } else if (want == 0 && g_installed == 1) {
        g_mode.store(0);
        if (point_call_at(step())) { g_installed = 0; LOGI("%s reflprobe: off, the game's own call is back", TAG); }
    } else if (want != g_mode.load()) {
        g_mode.store(want);
        LOGI("%s reflprobe: now %s (sh2vr_reflprobe.txt %d)", TAG, want == 2 ? "measuring AND correcting (a TEST)" : "measuring only", want);
    }
    if (g_installed == 1) { print_lines(g_since_line, true); g_since_line = 0.0f; }
}

} // namespace sh2vr::reflprobe
