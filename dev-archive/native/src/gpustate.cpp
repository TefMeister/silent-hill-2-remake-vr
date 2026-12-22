// gpustate.cpp -- see gpustate.h. [compile-verified 2026-12-22, NOT run]
#include "gpustate.h"

#include <windows.h>

#include <d3d12.h>

#include <atomic>
#include <cstring>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>

#include "common.h"

namespace sh2vr::gpustate {

namespace {
using L = ID3D12GraphicsCommandList;

// the list's function table (ID3D12GraphicsCommandList): IUnknown 0-2, ID3D12Object 3-6, GetDevice 7, GetType 8
constexpr int VT_CLOSE = 9, VT_RESET = 10, VT_CLEAR_STATE = 11, VT_PIPELINE = 25, VT_HEAPS = 28, VT_COMPUTE_SIG = 29,
              VT_COMPUTE_TABLE = 31, VT_COMPUTE_CONST = 33, VT_COMPUTE_CONSTS = 35, VT_COMPUTE_CBV = 37, VT_COMPUTE_SRV = 39, VT_COMPUTE_UAV = 41;
constexpr int MAX_ARGS = 64;   // root parameters a signature can hold
constexpr int MAX_HEAPS = 2;
enum Kind : uint8_t { NONE = 0, TABLE, CBV, SRV, UAV };

struct Shadow {
    bool known = false;      // a Reset was seen and nothing unreplayable since
    bool constants = false;  // root constants were set under this signature: cannot be put back
    ID3D12PipelineState* pso = nullptr;
    ID3D12RootSignature* sig = nullptr;
    ID3D12DescriptorHeap* heaps[MAX_HEAPS] = {};
    UINT n_heaps = 0;
    Kind kind[MAX_ARGS] = {};
    UINT64 arg[MAX_ARGS] = {};
    void clear_args() { std::memset(kind, 0, sizeof kind); constants = false; }
    void clear_all() { clear_args(); pso = nullptr; sig = nullptr; n_heaps = 0; }
};

std::shared_mutex g_lock;
std::unordered_map<L*, Shadow*> g_shadows;   // never freed: lists are pooled, a few dozen in a run
thread_local L* t_list = nullptr;
thread_local Shadow* t_shadow = nullptr;
thread_local int t_ours = 0;
std::atomic<bool> g_installed{false}, g_failed{false};
std::atomic<unsigned long long> g_noted{0};

Shadow* shadow_of(L* l) {
    if (t_list == l) return t_shadow;
    Shadow* s = nullptr;
    {
        std::shared_lock r(g_lock);
        const auto it = g_shadows.find(l);
        if (it != g_shadows.end()) s = it->second;
    }
    if (s == nullptr) {
        std::unique_lock w(g_lock);
        Shadow*& slot = g_shadows[l];
        if (slot == nullptr) slot = new Shadow();
        s = slot;
    }
    t_list = l; t_shadow = s;
    return s;
}

using CloseFn = HRESULT (STDMETHODCALLTYPE*)(L*);
using ResetFn = HRESULT (STDMETHODCALLTYPE*)(L*, ID3D12CommandAllocator*, ID3D12PipelineState*);
using ClearFn = void (STDMETHODCALLTYPE*)(L*, ID3D12PipelineState*);
using PsoFn = void (STDMETHODCALLTYPE*)(L*, ID3D12PipelineState*);
using HeapsFn = void (STDMETHODCALLTYPE*)(L*, UINT, ID3D12DescriptorHeap* const*);
using SigFn = void (STDMETHODCALLTYPE*)(L*, ID3D12RootSignature*);
using TableFn = void (STDMETHODCALLTYPE*)(L*, UINT, D3D12_GPU_DESCRIPTOR_HANDLE);
using ConstFn = void (STDMETHODCALLTYPE*)(L*, UINT, UINT, UINT);
using ConstsFn = void (STDMETHODCALLTYPE*)(L*, UINT, UINT, const void*, UINT);
using VaFn = void (STDMETHODCALLTYPE*)(L*, UINT, D3D12_GPU_VIRTUAL_ADDRESS);

CloseFn r_close = nullptr; ResetFn r_reset = nullptr; ClearFn r_clear = nullptr; PsoFn r_pso = nullptr; HeapsFn r_heaps = nullptr;
SigFn r_sig = nullptr; TableFn r_table = nullptr; ConstFn r_const = nullptr; ConstsFn r_consts = nullptr;
VaFn r_cbv = nullptr, r_srv = nullptr, r_uav = nullptr;

inline void note_arg(L* l, UINT i, Kind k, UINT64 v) {
    if (t_ours != 0) return;
    Shadow* s = shadow_of(l);
    if (i < MAX_ARGS) { s->kind[i] = k; s->arg[i] = v; } else s->known = false;
    g_noted.fetch_add(1, std::memory_order_relaxed);
}

HRESULT STDMETHODCALLTYPE h_close(L* l) { if (t_ours == 0) shadow_of(l)->known = false; return r_close(l); }
HRESULT STDMETHODCALLTYPE h_reset(L* l, ID3D12CommandAllocator* a, ID3D12PipelineState* p) {
    if (t_ours == 0) { Shadow* s = shadow_of(l); s->clear_all(); s->pso = p; s->known = true; }
    return r_reset(l, a, p);
}
void STDMETHODCALLTYPE h_clear(L* l, ID3D12PipelineState* p) {
    if (t_ours == 0) { Shadow* s = shadow_of(l); s->clear_all(); s->pso = p; }
    r_clear(l, p);
}
void STDMETHODCALLTYPE h_pso(L* l, ID3D12PipelineState* p) { if (t_ours == 0) shadow_of(l)->pso = p; r_pso(l, p); }
void STDMETHODCALLTYPE h_heaps(L* l, UINT n, ID3D12DescriptorHeap* const* h) {
    if (t_ours == 0) {
        Shadow* s = shadow_of(l);
        if (n <= MAX_HEAPS && (n == 0 || h != nullptr)) { s->n_heaps = n; for (UINT i = 0; i < n; ++i) s->heaps[i] = h[i]; }
        else s->known = false;
    }
    r_heaps(l, n, h);
}
void STDMETHODCALLTYPE h_sig(L* l, ID3D12RootSignature* sig) {
    if (t_ours == 0) { Shadow* s = shadow_of(l); if (s->sig != sig) s->clear_args(); s->sig = sig; }   // the same signature again keeps its arguments (DirectX's own rule)
    r_sig(l, sig);
}
void STDMETHODCALLTYPE h_table(L* l, UINT i, D3D12_GPU_DESCRIPTOR_HANDLE h) { note_arg(l, i, TABLE, h.ptr); r_table(l, i, h); }
void STDMETHODCALLTYPE h_cbv(L* l, UINT i, D3D12_GPU_VIRTUAL_ADDRESS a) { note_arg(l, i, CBV, a); r_cbv(l, i, a); }
void STDMETHODCALLTYPE h_srv(L* l, UINT i, D3D12_GPU_VIRTUAL_ADDRESS a) { note_arg(l, i, SRV, a); r_srv(l, i, a); }
void STDMETHODCALLTYPE h_uav(L* l, UINT i, D3D12_GPU_VIRTUAL_ADDRESS a) { note_arg(l, i, UAV, a); r_uav(l, i, a); }
void STDMETHODCALLTYPE h_const(L* l, UINT i, UINT v, UINT o) { if (t_ours == 0) shadow_of(l)->constants = true; r_const(l, i, v, o); }
void STDMETHODCALLTYPE h_consts(L* l, UINT i, UINT n, const void* d, UINT o) { if (t_ours == 0) shadow_of(l)->constants = true; r_consts(l, i, n, d, o); }

template <typename F>
bool swap_in(void** table, int slot, F hook, F* real) {
    DWORD was = 0;
    if (!VirtualProtect(&table[slot], sizeof(void*), PAGE_READWRITE, &was)) return false;
    *real = (F)table[slot];
    table[slot] = (void*)hook;
    VirtualProtect(&table[slot], sizeof(void*), was, &was);
    return true;
}
} // namespace

Ours::Ours() { ++t_ours; }
Ours::~Ours() { --t_ours; }

bool installed() { return g_installed.load(std::memory_order_relaxed); }
unsigned long long calls_noted() { return g_noted.load(std::memory_order_relaxed); }

void install() {
    if (g_installed.load() || g_failed.load()) return;
    const auto* r = API::get()->param()->renderer;
    if (r == nullptr || r->renderer_type != UEVR_RENDERER_D3D12 || r->device == nullptr) { g_failed.store(true); LOGW("%s gpustate: no DirectX 12 device from the injector: not installed", TAG); return; }
    auto* dev = (ID3D12Device*)r->device;
    ID3D12CommandAllocator* alloc = nullptr; L* list = nullptr;
    if (FAILED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc))) ||
        FAILED(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&list)))) {
        if (alloc != nullptr) alloc->Release();
        g_failed.store(true); LOGW("%s gpustate: no command list of our own: not installed", TAG); return;
    }
    list->Close();
    void** t = *(void***)list;
    // the real functions are all in place before any stand-in can be reached: each swap fills its own `real` first
    const bool ok = swap_in(t, VT_CLOSE, &h_close, &r_close) && swap_in(t, VT_RESET, &h_reset, &r_reset) && swap_in(t, VT_CLEAR_STATE, &h_clear, &r_clear) &&
                    swap_in(t, VT_PIPELINE, &h_pso, &r_pso) && swap_in(t, VT_HEAPS, &h_heaps, &r_heaps) && swap_in(t, VT_COMPUTE_SIG, &h_sig, &r_sig) &&
                    swap_in(t, VT_COMPUTE_TABLE, &h_table, &r_table) && swap_in(t, VT_COMPUTE_CONST, &h_const, &r_const) && swap_in(t, VT_COMPUTE_CONSTS, &h_consts, &r_consts) &&
                    swap_in(t, VT_COMPUTE_CBV, &h_cbv, &r_cbv) && swap_in(t, VT_COMPUTE_SRV, &h_srv, &r_srv) && swap_in(t, VT_COMPUTE_UAV, &h_uav, &r_uav);
    if (!ok) { g_failed.store(true); LOGW("%s gpustate: the lists' function table could not be opened: not installed (some entries may be stood in; they only pass through)", TAG); return; }
    g_installed.store(true);   // the list and its allocator are kept for good: the table must stay loaded
    LOGI("%s gpustate: noting each command list's compute state (12 list functions stood in); a list counts as known from its next Reset", TAG);
}

bool known(L* l) {
    if (!g_installed.load(std::memory_order_relaxed)) return false;
    const Shadow* s = shadow_of(l);
    return s->known && !s->constants;
}

void put_back(L* l) {
    const Shadow* s = shadow_of(l);
    Ours ours;
    if (s->n_heaps > 0) r_heaps(l, s->n_heaps, s->heaps);
    if (s->sig != nullptr) {
        r_sig(l, s->sig);
        for (UINT i = 0; i < MAX_ARGS; ++i) {
            switch (s->kind[i]) {
                case TABLE: { D3D12_GPU_DESCRIPTOR_HANDLE h; h.ptr = s->arg[i]; r_table(l, i, h); break; }
                case CBV: r_cbv(l, i, s->arg[i]); break;
                case SRV: r_srv(l, i, s->arg[i]); break;
                case UAV: r_uav(l, i, s->arg[i]); break;
                default: break;
            }
        }
    }
    if (s->pso != nullptr) r_pso(l, s->pso);
}

} // namespace sh2vr::gpustate
