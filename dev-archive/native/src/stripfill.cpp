// stripfill.cpp -- see stripfill.h. The game thread (the switch file, the two calls) and the render thread (the turn,
// the marker, the two copy passes). [compile-verified 2027-01-02, NOT run]
#include "stripfill.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "callpatch.h"
#include "common.h"
#include "deband.h"
#include "nearpage.h"
#include "settings.h"
#include "stripfill_internal.h"
#include "viewshape.h"

namespace sh2vr::stripfill {

namespace {
using addr = uintptr_t;
namespace math = stripfill_math;

uint8_t* exe() { return reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)); }

bool copy_guarded(void* to, const void* from, size_t n) {
    __try { std::memcpy(to, from, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// ---- what the switch file says (the game thread writes, the render thread reads) ----
std::atomic<bool> g_on{false};
std::atomic<int> g_fog{1}, g_grid{0}, g_pad{settings::STRIPFILL_PAD}, g_test{0};
std::atomic<float> g_max{settings::STRIPFILL_MAX_SHARE};

// ---- the render thread's counts, said by the game thread ----
std::atomic<unsigned> g_calls[2], g_still[2], g_added[2], g_no_view{0}, g_cut{0}, g_stale{0}, g_not_3d{0}, g_no_hook{0};
std::atomic<int> g_widest{0};

// =====================================================================================================================
// the render thread
// =====================================================================================================================
using MakeFn = void* (*)(void* builder, const uint64_t* description, const wchar_t* name, uint32_t flags);
using CopyPassFn = void (*)(void* builder, void* from, void* to, const void* info);
const wchar_t* const MARK_NAME = L"sh2vr.StripFillMark";

// the one byte of the engine's copy step that says whether its pass may be dropped (wirepaint.cpp turns the same byte,
// on this same thread, one after the other): 8 = "copy", 0x18 = "copy, never dropped" for the length of our calls
uint8_t* g_cull_flag = nullptr;
bool g_cull_flag_bad = false;
bool cull_flag_ready() {
    if (g_cull_flag != nullptr) return true;
    if (g_cull_flag_bad) return false;
    uint8_t* at = exe() + settings::WIREPAINT_PASS_FLAG_RVA;
    uint8_t now[3] = {};
    DWORD old = 0;
    if (!copy_guarded(now, at, sizeof now) || now[0] != 0x41 || now[1] != 0xB1 || now[2] != settings::WIREPAINT_PASS_FLAG_GAME || !VirtualProtect(at + 2, 1, PAGE_EXECUTE_READWRITE, &old)) {
        g_cull_flag_bad = true;
        LOGW("%s stripfill: the copy step's flag byte is not what it was found as (another game version): no pass is added", TAG);
        return false;
    }
    g_cull_flag = at + 2;
    return true;
}

// ---- the view ----
int g_proj_at = -1;
ULONGLONG g_proj_looked = 0;
bool g_view_said = false;

bool read_view(const uint8_t* view, math::View& out) {
    double e[16], v[16], p[16];
    if (!copy_guarded(e, view + settings::STRIPFILL_VIEW_EYE_TO_WORLD, sizeof e) || !copy_guarded(v, view + settings::STRIPFILL_VIEW_WORLD_TO_EYE, sizeof v)) return false;
    if (!viewshape::is_rigid(e) || !viewshape::is_rigid(v) || !viewshape::turns_back(v, e)) return false;
    if (g_proj_at < 0 || !copy_guarded(p, view + g_proj_at, sizeof p) || !viewshape::is_projection(p)) {
        const ULONGLONG now = GetTickCount64();
        if (g_proj_at >= 0 || now - g_proj_looked >= settings::STRIPFILL_SCAN_MS) {
            g_proj_looked = now; g_proj_at = -1;
            static uint8_t bytes[settings::STRIPFILL_VIEW_SCAN_TO];
            if (!copy_guarded(bytes, view, sizeof bytes)) return false;
            for (unsigned o = settings::STRIPFILL_VIEW_SCAN_FROM; o + 128 <= settings::STRIPFILL_VIEW_SCAN_TO; o += 8) {
                std::memcpy(p, bytes + o, sizeof p);
                if (viewshape::is_projection(p)) { g_proj_at = static_cast<int>(o); break; }
            }
        }
        if (g_proj_at < 0) return false;
    }
    for (int i = 0; i < 3; ++i) { out.ax[i] = e[i]; out.ay[i] = e[4 + i]; out.az[i] = e[8 + i]; }
    out.p00 = p[0]; out.p11 = p[5]; out.p20 = p[8]; out.p21 = p[9];
    if (!g_view_said) {
        g_view_said = true;
        LOGI("%s stripfill: the view read: projection at view + 0x%X (%.4f, %.4f, off-centre %.4f, %.4f), the eye looks along %.3f, %.3f, %.3f", TAG, g_proj_at, out.p00, out.p11, out.p20, out.p21, out.az[0], out.az[1], out.az[2]);
    }
    return true;
}

// last frame's view, per place we stand in and per eye (an eye is known by which way its view is off-centre)
struct Last { math::View v; ULONGLONG at = 0; bool have = false; unsigned calls = 0; };
Last g_last[2][3];
int g_next_slot = 0;

// site 0 = the fog's light picture, 1 = the light grid's two pictures
void add_fills(int site, void* builder, void* const* pics, int n_pics, const uint8_t* view) {
    g_calls[site].fetch_add(1, std::memory_order_relaxed);
    if (!deband::copies_stood_in()) { g_no_hook.fetch_add(1, std::memory_order_relaxed); return; }   // without it a marker copy would be made as it stands
    if (gpu_failed(nullptr) || !cull_flag_ready()) return;
    math::View now;
    if (!read_view(view, now)) { g_no_view.fetch_add(1, std::memory_order_relaxed); return; }
    Last& last = g_last[site][now.p20 > 0.02 ? 0 : now.p20 < -0.02 ? 1 : 2];
    const ULONGLONG t = GetTickCount64();
    const bool fresh = last.have && t - last.at <= settings::STRIPFILL_STALE_MS;
    const math::View before = last.v;
    last.v = now; last.at = t; last.have = true;
    const unsigned call_no = last.calls++;
    const int test = g_test.load(std::memory_order_relaxed);
    const bool forced = test == 1 || (test == 2 && call_no % settings::STRIPFILL_TEST_EVERY == 0);
    if (!forced && !fresh) { g_stale.fetch_add(1, std::memory_order_relaxed); return; }
    const auto make = reinterpret_cast<MakeFn>(exe() + settings::RDGLIST_CREATE_RVA);
    const auto copy = reinterpret_cast<CopyPassFn>(exe() + settings::WIREPAINT_COPY_PASS_RVA);
    for (int i = 0; i < n_pics; ++i) {
        if (pics[i] == nullptr) continue;
        alignas(8) uint8_t d[settings::STRIPFILL_DESC_BYTES];
        if (!copy_guarded(d, static_cast<const uint8_t*>(pics[i]) + settings::STRIPFILL_PICTURE_DESC, sizeof d)) continue;
        int32_t extent[2] = {}; uint16_t depth = 0;
        std::memcpy(extent, d + settings::STRIPFILL_DESC_EXTENT, sizeof extent);
        std::memcpy(&depth, d + settings::STRIPFILL_DESC_DEPTH, sizeof depth);
        if ((d[settings::STRIPFILL_DESC_KIND] >> 5) != settings::STRIPFILL_DESC_KIND_3D || extent[0] < 8 || extent[1] < 8 || extent[0] > 4096 || extent[1] > 4096 || depth < 1) { g_not_3d.fetch_add(1, std::memory_order_relaxed); continue; }
        math::Strips s;
        if (forced) s.right = extent[0] / settings::STRIPFILL_TEST_SHARE;
        else {
            s = math::strips(now, before, extent[0], extent[1]);
            if (s.none()) { g_still[site].fetch_add(1, std::memory_order_relaxed); continue; }
            if (!math::padded(s, g_pad.load(std::memory_order_relaxed), extent[0], extent[1], g_max.load(std::memory_order_relaxed))) { g_cut.fetch_add(1, std::memory_order_relaxed); continue; }
        }
        if (s.none()) continue;
        const int slot_no = g_next_slot;
        Job& job = g_jobs[slot_no];
        job.ready.store(0, std::memory_order_release);
        job.w = static_cast<uint32_t>(extent[0]); job.h = static_cast<uint32_t>(extent[1]); job.d = depth; job.kind = site == 0 ? FOG : GRID0 + i; job.s = s;
        // the marker: the picture's own description, tiny, one cell deep
        const int32_t mark_extent[2] = {static_cast<int32_t>(settings::STRIPFILL_MARK_W), static_cast<int32_t>(settings::STRIPFILL_MARK_H0 + settings::STRIPFILL_MARK_H_STEP * job.kind)};
        const uint16_t one_deep = 1;
        std::memcpy(d + settings::STRIPFILL_DESC_EXTENT, mark_extent, sizeof mark_extent);
        std::memcpy(d + settings::STRIPFILL_DESC_DEPTH, &one_deep, sizeof one_deep);
        void* mark = make(builder, reinterpret_cast<const uint64_t*>(d), MARK_NAME, 0);
        if (mark == nullptr) continue;
        job.ready.store(1, std::memory_order_release);
        g_next_slot = (slot_no + 1) % settings::STRIPFILL_SLOTS;
        // one cell of the picture into the marker at x = the slot (there the RHI thread takes the source column and
        // row), then one cell of the marker at x = the slot back (there it writes the strips)
        alignas(4) uint8_t info[settings::WIREPAINT_INFO_BYTES] = {};
        const int32_t one[3] = {1, 1, 1};
        std::memcpy(info, one, sizeof one);
        const uint32_t single = 1;
        std::memcpy(info + settings::WIREPAINT_INFO_SLICES, &single, sizeof single);
        std::memcpy(info + settings::WIREPAINT_INFO_MIPS, &single, sizeof single);
        const int32_t at = slot_no, nought = 0;
        *g_cull_flag = settings::WIREPAINT_PASS_FLAG_KEPT;
        std::memcpy(info + settings::STRIPFILL_INFO_TO_X, &at, sizeof at);
        copy(builder, pics[i], mark, info);
        std::memcpy(info + settings::STRIPFILL_INFO_TO_X, &nought, sizeof nought);
        std::memcpy(info + settings::WIREPAINT_INFO_FROM_X, &at, sizeof at);
        copy(builder, mark, pics[i], info);
        *g_cull_flag = settings::WIREPAINT_PASS_FLAG_GAME;
        g_added[site].fetch_add(1, std::memory_order_relaxed);
        const int wide = s.left > s.right ? s.left : s.right;
        if (site == 0 && wide > g_widest.load(std::memory_order_relaxed)) g_widest.store(wide, std::memory_order_relaxed);
    }
}

// the stand-in's second half for the call at exe + 0x39727BF: the game's own call is done; r12 = the builder, rbp = the fog function's frame
void fog_stand_in(void* builder, const uint8_t* frame) {
    if (!g_on.load(std::memory_order_relaxed) || g_fog.load(std::memory_order_relaxed) == 0 || builder == nullptr || frame == nullptr) return;
    void* picture = nullptr; const uint8_t* view = nullptr; void* kept_builder = nullptr;
    if (!copy_guarded(&picture, frame + settings::STRIPFILL_FOG_FRAME_PICTURE, sizeof picture) || !copy_guarded(&view, frame + settings::STRIPFILL_FOG_FRAME_VIEW, sizeof view) ||
        !copy_guarded(&kept_builder, frame + settings::STRIPFILL_FOG_FRAME_BUILDER, sizeof kept_builder)) return;
    if (picture == nullptr || view == nullptr || kept_builder != builder) { g_no_view.fetch_add(1, std::memory_order_relaxed); return; }
    add_fills(0, builder, &picture, 1, view);
}

// ... for the call at exe + 0x358B9B6: r15 = the builder, rbp = the light grid function's frame, r14 = the view
void grid_stand_in(void* builder, const uint8_t* frame, const uint8_t* view) {
    if (!g_on.load(std::memory_order_relaxed) || g_grid.load(std::memory_order_relaxed) == 0 || builder == nullptr || frame == nullptr || view == nullptr) return;
    void* pictures[2] = {};
    if (!copy_guarded(&pictures[0], frame + settings::STRIPFILL_GRID_FRAME_PICTURE0, sizeof(void*)) || !copy_guarded(&pictures[1], frame + settings::STRIPFILL_GRID_FRAME_PICTURE1, sizeof(void*))) return;
    add_fills(1, builder, pictures, 2, view);
}

// =====================================================================================================================
// the game thread: the two calls, the switch file, the count line
// =====================================================================================================================
struct Site { unsigned call_rva, target_rva; const uint8_t* before; size_t before_n; const char* what; int32_t original = 0; uint8_t* stub = nullptr; };
Site g_sites[2] = {
    {settings::STRIPFILL_FOG_CALL_RVA, settings::STRIPFILL_FOG_TARGET_RVA, settings::STRIPFILL_FOG_BEFORE, sizeof settings::STRIPFILL_FOG_BEFORE, "the fog function, after its lighting pass"},
    {settings::STRIPFILL_GRID_CALL_RVA, settings::STRIPFILL_GRID_TARGET_RVA, settings::STRIPFILL_GRID_BEFORE, sizeof settings::STRIPFILL_GRID_BEFORE, "the mist light grid's function, after its last pass"},
};
bool g_gave_up = false, g_stood_in = false;
uint8_t* g_page = nullptr;

// both calls are what this was found in: the bytes before each, and where each goes
bool known() {
    for (Site& s : g_sites) {
        uint8_t now[16] = {};
        const uint8_t* call = exe() + s.call_rva;
        if (!copy_guarded(now, call - s.before_n, s.before_n + 5) || std::memcmp(now, s.before, s.before_n) != 0 || now[s.before_n] != 0xE8) return false;
        int32_t rel = 0; std::memcpy(&rel, now + s.before_n + 1, 4);
        if (call + 5 + rel != exe() + s.target_rva) return false;
        s.original = rel;
    }
    return true;
}

// Each stub: the game's own call first, its answer kept; then ours with the caller's registers; the answer handed back.
//   sub rsp, 0x28 ; call [game] ; mov [rsp + 0x20], rax ; mov rcx, <builder> ; mov rdx, rbp ; (mov r8, r14) ; call [ours] ;
//   mov rax, [rsp + 0x20] ; add rsp, 0x28 ; ret       -- the two addresses stand at stub + 0x30 and + 0x38
bool make_stubs() {
    uint8_t* p = page_near(exe() + g_sites[0].call_rva, settings::RDGLIST_REACH);
    if (p == nullptr) return false;
    static const uint8_t FOG[37] = {0x48, 0x83, 0xEC, 0x28, 0xFF, 0x15, 0x26, 0x00, 0x00, 0x00, 0x48, 0x89, 0x44, 0x24, 0x20,
                                    0x4C, 0x89, 0xE1,               // mov rcx, r12
                                    0x48, 0x89, 0xEA,               // mov rdx, rbp
                                    0xFF, 0x15, 0x1D, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x44, 0x24, 0x20, 0x48, 0x83, 0xC4, 0x28, 0xC3};
    static const uint8_t GRID[40] = {0x48, 0x83, 0xEC, 0x28, 0xFF, 0x15, 0x26, 0x00, 0x00, 0x00, 0x48, 0x89, 0x44, 0x24, 0x20,
                                     0x4C, 0x89, 0xF9,              // mov rcx, r15
                                     0x48, 0x89, 0xEA,              // mov rdx, rbp
                                     0x4D, 0x89, 0xF0,              // mov r8, r14
                                     0xFF, 0x15, 0x1A, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x44, 0x24, 0x20, 0x48, 0x83, 0xC4, 0x28, 0xC3};
    const addr ours[2] = {reinterpret_cast<addr>(&fog_stand_in), reinterpret_cast<addr>(&grid_stand_in)};
    for (int i = 0; i < 2; ++i) {
        uint8_t* stub = p + i * 0x40;
        if (i == 0) std::memcpy(stub, FOG, sizeof FOG); else std::memcpy(stub, GRID, sizeof GRID);
        const addr game = reinterpret_cast<addr>(exe() + g_sites[i].target_rva);
        std::memcpy(stub + 0x30, &game, sizeof game);
        std::memcpy(stub + 0x38, &ours[i], sizeof(addr));
        const int64_t far_ = stub - (exe() + g_sites[i].call_rva + 5);
        if (far_ > INT32_MAX || far_ < INT32_MIN) return false;
        g_sites[i].stub = stub;
    }
    DWORD old = 0;
    if (!VirtualProtect(p, 0x1000, PAGE_EXECUTE_READ, &old)) return false;
    FlushInstructionCache(GetCurrentProcess(), p, 0x1000);
    g_page = p;
    return true;
}

bool write_calls(bool want) {
    callpatch::Write w[2];
    for (int i = 0; i < 2; ++i) {
        uint8_t* call = exe() + g_sites[i].call_rva;
        w[i].call = call;
        w[i].rel = want ? static_cast<int32_t>(g_sites[i].stub - (call + 5)) : g_sites[i].original;
    }
    return callpatch::write_all(w, 2);
}

// the switch file: there = on. Only its entry is asked for at a look; it is opened when it is new or was written since.
unsigned long long g_written = 0;
bool read_switch() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_stripfill.txt";
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d) || (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) { g_written = 0; return false; }
    const unsigned long long w = (static_cast<unsigned long long>(d.ftLastWriteTime.dwHighDateTime) << 32) | d.ftLastWriteTime.dwLowDateTime;
    if (w == g_written) return true;
    g_written = w;
    int fog = 1, grid = 0, pad = settings::STRIPFILL_PAD, test = 0;
    float max_share = settings::STRIPFILL_MAX_SHARE;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        char word[32] = {}; float v = 0.0f;
        while (fscanf_s(f, "%31s %f", word, static_cast<unsigned>(sizeof word), &v) == 2) {
            if (std::strcmp(word, "fog") == 0) fog = v != 0.0f;
            else if (std::strcmp(word, "grid") == 0) grid = v != 0.0f;
            else if (std::strcmp(word, "pad") == 0 && v >= 0.0f && v <= 8.0f) pad = static_cast<int>(v);
            else if (std::strcmp(word, "max") == 0 && v > 0.0f && v <= 0.5f) max_share = v;
            else if (std::strcmp(word, "test") == 0 && v >= 0.0f && v <= 2.0f) test = static_cast<int>(v);
        }
        fclose(f);
    }
    g_fog.store(fog); g_grid.store(grid); g_pad.store(pad); g_max.store(max_share); g_test.store(test);
    LOGI("%s stripfill: the switch file says: the fog's light picture %s, the mist light grid %s, pad %d, a strip wider than %.2f of the picture is left alone, test view %d", TAG, fog ? "FILLED" : "left alone", grid ? "FILLED" : "left alone", pad, max_share, test);
    return true;
}

float g_since = 0.0f, g_say_in = 0.0f;
int g_said = 0;
bool g_said_fail = false;

void say_counts() {
    const GpuCounts c = gpu_counts();
    const unsigned fog_calls = g_calls[0].exchange(0), grid_calls = g_calls[1].exchange(0), fog_still = g_still[0].exchange(0), grid_still = g_still[1].exchange(0);
    const unsigned fog_added = g_added[0].exchange(0), grid_added = g_added[1].exchange(0);
    const unsigned no_view = g_no_view.exchange(0), cut = g_cut.exchange(0), stale = g_stale.exchange(0), not_3d = g_not_3d.exchange(0), no_hook = g_no_hook.exchange(0);
    const int widest = g_widest.exchange(0);
    const char* why = nullptr;
    if (gpu_failed(&why) && !g_said_fail) { g_said_fail = true; LOGW("%s stripfill: switched itself off: %s", TAG, why != nullptr ? why : "?"); }
    if (g_said >= settings::STRIPFILL_MAX_SAID || fog_calls + grid_calls == 0) return;
    ++g_said;
    LOGI("%s stripfill: in the last %.0f s: the fog: %u calls, %u with no turn, %u fills ordered (widest strip %d columns); the light grid: %u calls, %u with no turn, %u fills ordered; on the card: %u sources taken, %u fills done, %u columns and %u rows written; "
         "left alone: %u view not readable, %u a cut or jump, %u no fresh last frame, %u not a 3D picture, %u the copies not stood in yet, %u another size than ordered, %u no room for a new size",
         TAG, settings::STRIPFILL_SAY_S, fog_calls, fog_still, fog_added, widest, grid_calls, grid_still, grid_added, c.taken, c.filled, c.columns, c.rows, no_view, cut, stale, not_3d, no_hook, c.other_size, c.no_seat);
    const unsigned ordered = fog_added + grid_added;
    if (ordered > 50 && c.filled * 10 < ordered) LOGW("%s stripfill: ALMOST NOTHING IS FILLED: %u of %u ordered fills in the last %.0f s", TAG, c.filled, ordered, settings::STRIPFILL_SAY_S);
}
} // namespace

bool wanted() { return g_on.load(std::memory_order_relaxed); }

void tick(float delta) {
    if (g_gave_up) return;
    if (g_stood_in) {
        g_say_in -= delta;
        if (g_say_in <= 0.0f) { g_say_in = settings::STRIPFILL_SAY_S; say_counts(); }
    }
    g_since += delta;
    if (g_since < settings::STRIPFILL_FILE_S) return;
    g_since = 0.0f;
    const bool want = read_switch();
    g_on.store(want, std::memory_order_relaxed);
    if (want == g_stood_in) return;
    if (want && g_page == nullptr) {
        if (!known()) { g_gave_up = true; g_on.store(false); LOGW("%s stripfill: the two calls are not the bytes they were found as (another game version): nothing touched", TAG); return; }
        if (!make_stubs()) { g_gave_up = true; g_on.store(false); LOGW("%s stripfill: no memory within reach of the two calls: nothing touched", TAG); return; }
    }
    if (g_page == nullptr) return;   // off from the start: nothing was ever touched
    if (!write_calls(want)) { LOGI("%s stripfill: the calls were not written this time (a thread stood on one), trying again at the next look", TAG); return; }
    g_stood_in = want;
    g_say_in = settings::STRIPFILL_SAY_S;
    if (want) LOGI("%s stripfill: ON: standing in %s (exe + 0x%X) and %s (exe + 0x%X), stubs at %p", TAG, g_sites[0].what, g_sites[0].call_rva, g_sites[1].what, g_sites[1].call_rva, (void*)g_page);
    else LOGI("%s stripfill: off again (sh2vr_stripfill.txt is gone): both calls put back as they were", TAG);
}

} // namespace sh2vr::stripfill
