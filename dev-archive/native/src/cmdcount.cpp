// cmdcount.cpp -- see cmdcount.h.
#include "cmdcount.h"

#include <windows.h>
#include <d3d12.h>

#include <atomic>
#include <string>

#include "common.h"
#include "settings.h"
#include "uevr/API.hpp"

namespace sh2vr::cmdcount {

namespace {
// function-table places: IUnknown 3, ID3D12Object 4, DeviceChild 1, then the interface's own
constexpr int Q_EXECUTE = 10;                                             // ID3D12CommandQueue (Pageable adds none; UpdateTileMappings, CopyTileMappings, then this)
constexpr int L_CLOSE = 9, L_RESET = 10, L_DRAW = 12, L_DRAW_INDEXED = 13, L_DISPATCH = 14, L_VIEWPORTS = 21, L_SET_PSO = 25, L_BARRIER = 26, L_SET_TARGETS = 46, L_EXEC_INDIRECT = 59;

enum { EXEC, LISTS, RESET, CLOSE, BARRIER_CALLS, BARRIERS, DRAWS, DISPATCHES, INDIRECT, PSO, N };
const char* const NAMES[N] = {"submits", "lists submitted", "lists opened", "lists closed", "barrier calls", "barriers", "draws", "compute jobs", "indirect draws", "pipeline changes"};
std::atomic<unsigned> g_all[N], g_rhi[N];    // every thread / the presenting thread (the RHI thread) only
std::atomic<DWORD> g_present_thread{0};
std::atomic<unsigned> g_frames{0};
std::atomic<bool> g_hooked{false}, g_failed{false};
ULONGLONG g_last_ms = 0;

inline void count(int what, unsigned n = 1) {
    g_all[what].fetch_add(n, std::memory_order_relaxed);
    if (GetCurrentThreadId() == g_present_thread.load(std::memory_order_relaxed)) g_rhi[what].fetch_add(n, std::memory_order_relaxed);
}

// ---- the draws split by STAGE: the size and place of the picture being drawn into, and how many colour targets ----
// A list remembers its last viewport and target count (a list is used by one thread at a time); every draw adds to
// the bucket of that key. Key: width, height, left edge (so the two eyes of one wide picture come apart), colour
// targets, depth yes/no.
struct ListState { std::atomic<void*> list{nullptr}; std::atomic<unsigned long long> key{0}; unsigned vp = 0; unsigned targets = 0; };
ListState g_lists[512];
struct Bucket { std::atomic<unsigned long long> key{0}; std::atomic<unsigned> draws{0}, indirect{0}; };
constexpr unsigned BUCKETS = 4096;   // shadow pictures come in many sizes and places: 96 filled up at once (b082)
Bucket g_buckets[BUCKETS];
std::atomic<unsigned> g_unplaced{0};

ListState* state_of(void* l) {
    unsigned i = (unsigned)(((uintptr_t)l >> 4) * 2654435761u) & 511;
    for (int n = 0; n < 512; ++n, i = (i + 1) & 511) {
        void* have = g_lists[i].list.load(std::memory_order_relaxed);
        if (have == l) return &g_lists[i];
        if (have == nullptr) { void* none = nullptr; if (g_lists[i].list.compare_exchange_strong(none, l)) return &g_lists[i]; if (none == l) return &g_lists[i]; }
    }
    return nullptr;
}
void add_to_stage(void* l, bool indirect) {
    ListState* st = state_of(l);
    const unsigned long long key = st != nullptr ? st->key.load(std::memory_order_relaxed) : 0;
    unsigned i = (unsigned)((key * 0x9E3779B97F4A7C15ull) >> 52) % BUCKETS;
    for (unsigned n = 0; n < 64; ++n, i = (i + 1) % BUCKETS) {
        unsigned long long have = g_buckets[i].key.load(std::memory_order_relaxed);
        if (have != key + 1) {
            if (have != 0) continue;
            unsigned long long none = 0;
            if (!g_buckets[i].key.compare_exchange_strong(none, key + 1) && none != key + 1) continue;
        }
        (indirect ? g_buckets[i].indirect : g_buckets[i].draws).fetch_add(1, std::memory_order_relaxed);
        return;
    }
    g_unplaced.fetch_add(1, std::memory_order_relaxed);
}
void remake_key(ListState* st) { st->key.store(((unsigned long long)st->vp << 8) | st->targets, std::memory_order_relaxed); }

using L = ID3D12GraphicsCommandList;
void (STDMETHODCALLTYPE* r_exec)(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*) = nullptr;
HRESULT (STDMETHODCALLTYPE* r_close)(L*) = nullptr;
HRESULT (STDMETHODCALLTYPE* r_reset)(L*, ID3D12CommandAllocator*, ID3D12PipelineState*) = nullptr;
void (STDMETHODCALLTYPE* r_draw)(L*, UINT, UINT, UINT, UINT) = nullptr;
void (STDMETHODCALLTYPE* r_drawi)(L*, UINT, UINT, UINT, INT, UINT) = nullptr;
void (STDMETHODCALLTYPE* r_dispatch)(L*, UINT, UINT, UINT) = nullptr;
void (STDMETHODCALLTYPE* r_pso)(L*, ID3D12PipelineState*) = nullptr;
void (STDMETHODCALLTYPE* r_barrier)(L*, UINT, const D3D12_RESOURCE_BARRIER*) = nullptr;
void (STDMETHODCALLTYPE* r_indirect)(L*, ID3D12CommandSignature*, UINT, ID3D12Resource*, UINT64, ID3D12Resource*, UINT64) = nullptr;

void STDMETHODCALLTYPE h_exec(ID3D12CommandQueue* q, UINT n, ID3D12CommandList* const* l) { count(EXEC); count(LISTS, n); r_exec(q, n, l); }
HRESULT STDMETHODCALLTYPE h_close(L* l) { count(CLOSE); return r_close(l); }
HRESULT STDMETHODCALLTYPE h_reset(L* l, ID3D12CommandAllocator* a, ID3D12PipelineState* p) { count(RESET); if (ListState* st = state_of(l)) { st->vp = 0; st->targets = 0; remake_key(st); } return r_reset(l, a, p); }
void (STDMETHODCALLTYPE* r_viewports)(L*, UINT, const D3D12_VIEWPORT*) = nullptr;
void (STDMETHODCALLTYPE* r_targets)(L*, UINT, const D3D12_CPU_DESCRIPTOR_HANDLE*, BOOL, const D3D12_CPU_DESCRIPTOR_HANDLE*) = nullptr;
void STDMETHODCALLTYPE h_viewports(L* l, UINT n, const D3D12_VIEWPORT* v) {
    if (n > 0 && v != nullptr) if (ListState* st = state_of(l)) {   // width 14 bits, height 14, left edge 14 (in 4-pixel steps)
        st->vp = ((unsigned)v->Width & 0x3FFF) | (((unsigned)v->Height & 0x3FFF) << 14) | ((((unsigned)v->TopLeftX >> 2) & 0xFFF) << 28) ;
        st->key.store(((unsigned long long)(((unsigned)v->TopLeftX >> 2) & 0x3FFF) << 36) | ((unsigned long long)((unsigned)v->Height & 0x3FFF) << 22) | ((unsigned long long)((unsigned)v->Width & 0x3FFF) << 8) | st->targets, std::memory_order_relaxed);
    }
    r_viewports(l, n, v);
}
void STDMETHODCALLTYPE h_targets(L* l, UINT n, const D3D12_CPU_DESCRIPTOR_HANDLE* c, BOOL single, const D3D12_CPU_DESCRIPTOR_HANDLE* d) {
    if (ListState* st = state_of(l)) {
        st->targets = (n & 0xF) | (d != nullptr ? 0x10 : 0);
        st->key.store((st->key.load(std::memory_order_relaxed) & ~0xFFull) | st->targets, std::memory_order_relaxed);
    }
    r_targets(l, n, c, single, d);
}
void STDMETHODCALLTYPE h_draw(L* l, UINT a, UINT b, UINT c, UINT d) { count(DRAWS); add_to_stage(l, false); r_draw(l, a, b, c, d); }
void STDMETHODCALLTYPE h_drawi(L* l, UINT a, UINT b, UINT c, INT d, UINT e) { count(DRAWS); add_to_stage(l, false); r_drawi(l, a, b, c, d, e); }
void STDMETHODCALLTYPE h_dispatch(L* l, UINT a, UINT b, UINT c) { count(DISPATCHES); r_dispatch(l, a, b, c); }
void STDMETHODCALLTYPE h_pso(L* l, ID3D12PipelineState* p) { count(PSO); r_pso(l, p); }
void STDMETHODCALLTYPE h_barrier(L* l, UINT n, const D3D12_RESOURCE_BARRIER* b) { count(BARRIER_CALLS); count(BARRIERS, n); r_barrier(l, n, b); }
void STDMETHODCALLTYPE h_indirect(L* l, ID3D12CommandSignature* s, UINT n, ID3D12Resource* a, UINT64 ao, ID3D12Resource* c, UINT64 co) { count(INDIRECT); add_to_stage(l, true); r_indirect(l, s, n, a, ao, c, co); }

template <typename F>
bool swap_in(void** table, int slot, F hook, F* real) {
    DWORD was = 0;
    if (!VirtualProtect(&table[slot], sizeof(void*), PAGE_READWRITE, &was)) return false;
    *real = (F)table[slot];
    table[slot] = (void*)hook;
    VirtualProtect(&table[slot], sizeof(void*), was, &was);
    return true;
}

bool wanted() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_cmdcount.txt";
    return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES;
}

void install() {
    const auto* r = API::get()->param()->renderer;
    if (r == nullptr || r->renderer_type != UEVR_RENDERER_D3D12 || r->device == nullptr || r->command_queue == nullptr) { g_failed.store(true); LOGW("%s cmdcount: no DirectX 12 device or queue from the injector", TAG); return; }
    auto* dev = (ID3D12Device*)r->device;
    ID3D12CommandAllocator* alloc = nullptr; ID3D12GraphicsCommandList* list = nullptr;
    if (FAILED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc))) ||
        FAILED(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&list)))) {
        if (alloc != nullptr) alloc->Release();
        g_failed.store(true); LOGW("%s cmdcount: no command list of our own", TAG); return;
    }
    list->Close();   // kept for good, like deband's: the table must stay loaded
    void** lt = *(void***)list;
    void** qt = *(void***)r->command_queue;
    bool ok = swap_in(qt, Q_EXECUTE, &h_exec, &r_exec);
    ok = swap_in(lt, L_CLOSE, &h_close, &r_close) && ok;
    ok = swap_in(lt, L_RESET, &h_reset, &r_reset) && ok;
    ok = swap_in(lt, L_DRAW, &h_draw, &r_draw) && ok;
    ok = swap_in(lt, L_DRAW_INDEXED, &h_drawi, &r_drawi) && ok;
    ok = swap_in(lt, L_DISPATCH, &h_dispatch, &r_dispatch) && ok;
    ok = swap_in(lt, L_SET_PSO, &h_pso, &r_pso) && ok;
    ok = swap_in(lt, L_BARRIER, &h_barrier, &r_barrier) && ok;
    ok = swap_in(lt, L_EXEC_INDIRECT, &h_indirect, &r_indirect) && ok;
    ok = swap_in(lt, L_VIEWPORTS, &h_viewports, &r_viewports) && ok;
    ok = swap_in(lt, L_SET_TARGETS, &h_targets, &r_targets) && ok;
    g_hooked.store(true);
    LOGI("%s cmdcount: counting the graphics commands of every frame%s (sh2vr_cmdcount.txt is in the profile)", TAG, ok ? "" : " (some could not be counted)");
}
} // namespace

void on_present() {
    g_present_thread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    if (!g_hooked.load()) {
        if (g_failed.load()) return;
        const ULONGLONG now = GetTickCount64();
        if (now - g_last_ms < 2000) return;   // the switch file is looked for every 2 s until it is there
        g_last_ms = now;
        if (wanted()) install();
        return;
    }
    const unsigned frames = g_frames.fetch_add(1) + 1;
    const ULONGLONG now = GetTickCount64();
    if (now - g_last_ms < (ULONGLONG)(settings::CMDCOUNT_REPORT_S * 1000.0f) || frames == 0) return;
    g_last_ms = now;
    g_frames.store(0);
    if (!wanted()) { for (int i = 0; i < N; ++i) { g_all[i].store(0); g_rhi[i].store(0); } return; }   // file gone: quiet (the counting itself stays, it costs next to nothing)
    char line[2400]; int at = 0;
    for (int i = 0; i < N; ++i) {
        const unsigned a = g_all[i].exchange(0), b = g_rhi[i].exchange(0);
        at += std::snprintf(line + at, sizeof line - at, "%s%s %.1f (%.1f)", i ? ", " : "", NAMES[i], double(a) / frames, double(b) / frames);
        if (at >= (int)sizeof line - 1) break;
    }
    LOGI("%s cmdcount: per frame, all threads (the presenting thread alone): %s; over %u frames", TAG, line, frames);
    // the stages: "width x height @left, colour targets[+depth]: draws / indirect draws" per frame, biggest first
    struct Row { unsigned long long key; unsigned draws, indirect; }; static Row rows[BUCKETS]; int nrows = 0;
    for (Bucket& b : g_buckets) {
        const unsigned long long k = b.key.load(std::memory_order_relaxed);
        if (k == 0) continue;
        const unsigned d = b.draws.exchange(0), in = b.indirect.exchange(0);
        if (d + in > 0) rows[nrows++] = {k - 1, d, in};
    }
    for (int i = 1; i < nrows; ++i) for (int j = i; j > 0 && rows[j].draws + rows[j].indirect > rows[j - 1].draws + rows[j - 1].indirect; --j) { Row t = rows[j]; rows[j] = rows[j - 1]; rows[j - 1] = t; }
    at = 0;
    for (int i = 0; i < nrows && i < 26 && at < (int)sizeof line - 60; ++i) {
        const unsigned long long k = rows[i].key;
        at += std::snprintf(line + at, sizeof line - at, "%s%ux%u@%u,%u%s: %.0f/%.0f", i ? " | " : "", (unsigned)((k >> 8) & 0x3FFF), (unsigned)((k >> 22) & 0x3FFF), (unsigned)((k >> 36) & 0x3FFF) * 4, (unsigned)(k & 0xF), (k & 0x10) ? "+d" : "", double(rows[i].draws) / frames, double(rows[i].indirect) / frames);
    }
    LOGI("%s cmdcount: stages (%d, %.0f draws a frame not placed): %s", TAG, nrows, double(g_unplaced.exchange(0)) / frames, line);
}

} // namespace sh2vr::cmdcount
