// wirepaint_gpu.cpp -- the RHI-thread half of wirepaint (see wirepaint.h): our copies of the four trace pictures, the
// compute pass, the copy back. [compile-verified 2026-12-22, NOT run]
#include <windows.h>

#include <d3d12.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cstring>
#include <mutex>

#include "common.h"
#include "gpustate.h"
#include "settings.h"
#include "wirepaint_internal.h"

namespace sh2vr::wirepaint {

namespace {
// The same steps as wirepaint_math.h (tests/wirepaint_test.cpp holds those against a brute-force answer).
const char* SHADER = R"(
Texture2D<float4> tRay : register(t0);     // xyz: the ray's direction in the world
Texture2D<float> tDepth : register(t1);    // the road point's distance along the view, cm; 0 or less: not traced
Texture2D<float> tHit : register(t2);      // how far the ray went, cm (the sign marks a hit)
Texture2D<float4> tRad : register(t3);     // what the ray saw
struct Span { float3 p0; float radius; float3 c; float reach; float3 s; float pad0; float3 centre; float pad1; };
StructuredBuffer<Span> tSpans : register(t4);
RWTexture2D<float4> uOut : register(u0);
cbuffer C : register(b0) {
    float3 cam; float factor;
    float3 ax; float p00;
    float3 ay; float p11;
    float3 az; float p20;
    float2 view_size; float p21; float pix;
    float2 view_min; uint count; uint test;
    float dark; float fog_cm; float radius_scale; float hit_mode;
};
float3 at(Span w, float u) { return w.p0 + w.c * u + w.s * (4.0 * u * (1.0 - u)); }
[numthreads(8, 8, 1)]
void cs(uint3 id : SV_DispatchThreadID) {
    int2 c = int2(id.xy);
    float4 rad = tRad[c];
    float d = tDepth[c];
    float2 vp = (float2(c) - view_min + 0.5) * factor;
    bool inside = vp.x >= 0.0 && vp.y >= 0.0 && vp.x < view_size.x && vp.y < view_size.y;
    float3 dir = tRay[c].xyz;
    float dl = length(dir);
    if (!(d > 0.0) || !inside || !(dl > 0.5) || !(dl < 2.0)) { uOut[c] = rad; return; }
    dir /= dl;
    if (test == 1) { uOut[c] = float4(rad.rgb * float3(1.0, 0.25, 0.25), rad.a); return; }
    if (test == 2) { uOut[c] = float4(rad.rgb * (frac(d / 200.0) < 0.5 ? 1.0 : 0.15), rad.a); return; }
    if (test == 3) { uOut[c] = float4(rad.rgb * (0.15 + 0.85 * saturate(dir * 0.5 + 0.5)), rad.a); return; }
    float2 ndc = float2(vp.x / view_size.x * 2.0 - 1.0, 1.0 - vp.y / view_size.y * 2.0);
    float3 v = float3((ndc.x - p20) / p00, (ndc.y - p21) / p11, 1.0) * d;
    float3 P = cam + ax * v.x + ay * v.y + az * v.z;
    float tmax = hit_mode > 0.5 ? 1e9 : abs(tHit[c]);
    float keep = 1.0;
    for (uint i = 0; i < count; ++i) {
        Span w = tSpans[i];
        float3 oc = w.centre - P;
        float tc = dot(oc, dir);
        float3 off = oc - dir * tc;
        float reach = w.reach + 8.0;
        if (tc < -reach || dot(off, off) > reach * reach) continue;
        float best = 1e9, bt = 0.0;
        float cc = dot(w.c, w.c);
        for (int st = 0; st < 2; ++st) {
            float u = st == 0 ? 0.2 : 0.8;
            for (int k = 0; k < 4; ++k) {
                float3 q = at(w, u) - P;
                float3 tg = w.c + w.s * (4.0 * (1.0 - 2.0 * u));
                float3 qp = q - dir * dot(q, dir);
                float b = dot(dir, tg);
                float slope = dot(qp, tg);
                float curve = dot(tg, tg) - b * b - 8.0 * dot(qp, w.s);
                float du = curve > 1e-9 * cc ? -slope / curve : (slope > 0.0 ? -0.2 : 0.2);
                u = saturate(u + du);
            }
            float3 q2 = at(w, u) - P;
            float tt = dot(q2, dir);
            float dd = length(q2 - dir * tt);
            if (dd < best) { best = dd; bt = tt; }
        }
        if (bt <= 0.0 || bt >= tmax) continue;
        float foot = max((d + bt) * pix, 0.01);
        float r = w.radius * radius_scale;
        float lo = max(best - foot, -r), hi = min(best + foot, r);
        float cover = saturate((hi - lo) / (2.0 * foot));
        keep *= 1.0 - dark * cover * exp(-bt / fog_cm);
    }
    uOut[c] = float4(rad.rgb * keep, rad.a);
}
)";

constexpr UINT CB_SLOT = 256, CB_SLOTS = 64;
constexpr D3D12_RESOURCE_STATES COPY_REST = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, OUT_REST = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;

std::mutex g_lock;                       // the marker copies of a frame come one after the other; two lists may record at once
ID3D12Device* g_dev = nullptr;
ID3D12RootSignature* g_root = nullptr;
ID3D12PipelineState* g_pso = nullptr;
ID3D12DescriptorHeap* g_heap = nullptr;  // 0..3 our copies (read), 4 our result (written)
UINT g_heap_step = 0;
ID3D12Resource* g_cb = nullptr; uint8_t* g_cb_map = nullptr; UINT g_cb_next = 0;
ID3D12Resource* g_copy[KINDS] = {};
D3D12_RESOURCE_DESC g_copy_desc[KINDS] = {};
ID3D12Resource* g_out = nullptr;
D3D12_RESOURCE_DESC g_out_desc{};
struct SpanSet { ID3D12Resource* buf = nullptr; uint8_t* map = nullptr; };
SpanSet g_sets[settings::WIREPAINT_SPAN_SETS];
std::atomic<const char*> g_why{nullptr};
std::atomic<bool> g_failed{false};
std::atomic<unsigned> g_painted{0}, g_taken{0}, g_skip_list{0}, g_skip_other{0};
bool fail(const char* why) { g_why.store(why); g_failed.store(true); return false; }

void transition(ID3D12GraphicsCommandList* l, ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
    D3D12_RESOURCE_BARRIER b{};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r; b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = from; b.Transition.StateAfter = to;
    l->ResourceBarrier(1, &b);
}

// a format a view can name (the engine makes a few pictures typeless)
DXGI_FORMAT typed(DXGI_FORMAT f) {
    switch (f) {
        case DXGI_FORMAT_R16_TYPELESS: return DXGI_FORMAT_R16_FLOAT;
        case DXGI_FORMAT_R32_TYPELESS: return DXGI_FORMAT_R32_FLOAT;
        case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
        case DXGI_FORMAT_R32G32B32A32_TYPELESS: return DXGI_FORMAT_R32G32B32A32_FLOAT;
        default: return f;
    }
}

bool make_basics(ID3D12GraphicsCommandList* l) {
    if (g_root != nullptr) return true;
    if (g_dev == nullptr && FAILED(l->GetDevice(IID_PPV_ARGS(&g_dev)))) return fail("no device from the command list");
    ID3DBlob* code = nullptr; ID3DBlob* err = nullptr;
    if (FAILED(D3DCompile(SHADER, std::strlen(SHADER), "wirepaint", nullptr, nullptr, "cs", "cs_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &err))) return fail("the compute program did not compile");
    D3D12_DESCRIPTOR_RANGE ranges[2]{};
    ranges[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; ranges[0].NumDescriptors = KINDS; ranges[0].BaseShaderRegister = 0; ranges[0].OffsetInDescriptorsFromTableStart = 0;
    ranges[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV; ranges[1].NumDescriptors = 1; ranges[1].BaseShaderRegister = 0; ranges[1].OffsetInDescriptorsFromTableStart = KINDS;
    D3D12_ROOT_PARAMETER rp[3]{};
    rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[0].DescriptorTable.NumDescriptorRanges = 2; rp[0].DescriptorTable.pDescriptorRanges = ranges;
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; rp[1].Descriptor.ShaderRegister = 0;
    rp[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV; rp[2].Descriptor.ShaderRegister = KINDS;   // t4: the spans
    D3D12_ROOT_SIGNATURE_DESC rs{}; rs.NumParameters = 3; rs.pParameters = rp;
    ID3DBlob* blob = nullptr;
    if (FAILED(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err))) return fail("the root signature did not serialise");
    ID3D12RootSignature* root = nullptr;
    if (FAILED(g_dev->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&root)))) return fail("the root signature was refused");
    blob->Release();
    D3D12_COMPUTE_PIPELINE_STATE_DESC p{};
    p.pRootSignature = root; p.CS = {code->GetBufferPointer(), code->GetBufferSize()};
    if (FAILED(g_dev->CreateComputePipelineState(&p, IID_PPV_ARGS(&g_pso)))) return fail("the compute pipeline was refused");
    code->Release();
    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.NumDescriptors = KINDS + 1; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(g_dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&g_heap)))) return fail("no descriptor heap");
    g_heap_step = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    D3D12_HEAP_PROPERTIES up{}; up.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC bd{}; bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; bd.Width = (UINT64)CB_SLOT * CB_SLOTS; bd.Height = 1; bd.DepthOrArraySize = 1; bd.MipLevels = 1;
    bd.SampleDesc.Count = 1; bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(g_dev->CreateCommittedResource(&up, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&g_cb)))) return fail("no buffer for the pass's numbers");
    if (FAILED(g_cb->Map(0, nullptr, (void**)&g_cb_map))) return fail("the numbers' buffer did not map");
    g_root = root;
    LOGI("%s wirepaint: the compute pass is ready (its program compiled, %zu bytes of numbers a view)", TAG, sizeof(ViewNumbers));
    return true;
}

D3D12_CPU_DESCRIPTOR_HANDLE heap_at(UINT i) {
    D3D12_CPU_DESCRIPTOR_HANDLE h = g_heap->GetCPUDescriptorHandleForHeapStart();
    h.ptr += (SIZE_T)i * g_heap_step;
    return h;
}

bool same(const D3D12_RESOURCE_DESC& a, const D3D12_RESOURCE_DESC& b) { return a.Width == b.Width && a.Height == b.Height && a.Format == b.Format; }

// our own copy of the trace picture `kind`, the size and format of the engine's. A picture replaced by a new size is
// NOT released: a list recorded earlier and not yet run may still name it (a size change is rare: a few in a run).
bool make_copy(int kind, const D3D12_RESOURCE_DESC& d) {
    if (g_copy[kind] != nullptr && same(g_copy_desc[kind], d)) return true;
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d.SampleDesc.Count != 1) return false;
    D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC t = d; t.Flags = D3D12_RESOURCE_FLAG_NONE; t.MipLevels = 1; t.DepthOrArraySize = 1; t.Alignment = 0;
    ID3D12Resource* r = nullptr;
    if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, COPY_REST, nullptr, IID_PPV_ARGS(&r)))) return fail("no picture for a copy of a trace picture");
    g_copy[kind] = r; g_copy_desc[kind] = d;
    D3D12_SHADER_RESOURCE_VIEW_DESC v{};
    v.Format = typed(d.Format); v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; v.Texture2D.MipLevels = 1;
    g_dev->CreateShaderResourceView(r, &v, heap_at((UINT)kind));
    LOGI("%s wirepaint: our copy of trace picture %d: %llu x %u, format %d", TAG, kind, (unsigned long long)d.Width, d.Height, (int)d.Format);
    return true;
}

bool make_out(const D3D12_RESOURCE_DESC& d) {
    if (g_out != nullptr && same(g_out_desc, d)) return true;
    const DXGI_FORMAT f = typed(d.Format);
    D3D12_FEATURE_DATA_FORMAT_SUPPORT fs{}; fs.Format = f;
    if (FAILED(g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &fs, sizeof fs)) || (fs.Support1 & D3D12_FORMAT_SUPPORT1_TYPED_UNORDERED_ACCESS_VIEW) == 0)
        return fail("this GPU cannot write the radiance picture's format from a compute pass");
    D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC t = d; t.Format = f; t.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS; t.MipLevels = 1; t.DepthOrArraySize = 1; t.Alignment = 0;
    ID3D12Resource* r = nullptr;
    if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, OUT_REST, nullptr, IID_PPV_ARGS(&r)))) return fail("no picture for the pass's result");
    g_out = r; g_out_desc = d;
    D3D12_UNORDERED_ACCESS_VIEW_DESC v{}; v.Format = f; v.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
    g_dev->CreateUnorderedAccessView(r, nullptr, &v, heap_at(KINDS));
    LOGI("%s wirepaint: the pass's result picture: %llu x %u, format %d", TAG, (unsigned long long)d.Width, d.Height, (int)f);
    return true;
}

// which marker a picture is, by its odd size: -1 = none
int marker_kind(const D3D12_RESOURCE_DESC& d) {
    if (d.Width != settings::WIREPAINT_MARK_W || d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D) return -1;
    if (d.Height < settings::WIREPAINT_MARK_H0) return -1;
    const UINT k = d.Height - settings::WIREPAINT_MARK_H0;
    if (k % settings::WIREPAINT_MARK_H_STEP != 0 || k / settings::WIREPAINT_MARK_H_STEP >= KINDS) return -1;
    return (int)(k / settings::WIREPAINT_MARK_H_STEP);
}

void whole_copy(ID3D12GraphicsCommandList* l, ID3D12Resource* to, ID3D12Resource* from, UINT w, UINT h, CopyFn real) {
    D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = to; dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = from; src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    const D3D12_BOX box{0, 0, 0, w, h, 1};
    real(l, &dst, 0, 0, 0, &src, &box);
}

// the engine's TraceRadiance (`rad`, in a state a copy may write) gets our pass's result for the view in `slot`
bool paint(ID3D12GraphicsCommandList* l, ID3D12Resource* rad, const D3D12_RESOURCE_DESC& rd, unsigned slot_no, CopyFn real) {
    if (slot_no >= (unsigned)settings::WIREPAINT_SLOTS) return false;
    const Slot& slot = g_slots[slot_no];
    if (slot.ready.load(std::memory_order_acquire) == 0 || slot.span_set < 0 || slot.span_set >= settings::WIREPAINT_SPAN_SETS) return false;
    const SpanSet& set = g_sets[slot.span_set];
    if (set.buf == nullptr && slot.n.count > 0) return false;
    for (int k = 0; k < KINDS; ++k) if (g_copy[k] == nullptr || g_copy_desc[k].Width != rd.Width || g_copy_desc[k].Height != rd.Height) return false;
    if (!make_out(rd)) return false;
    const UINT w = slot.region_w < rd.Width ? slot.region_w : (UINT)rd.Width, h = slot.region_h < rd.Height ? slot.region_h : rd.Height;
    if (w == 0 || h == 0) return false;
    uint8_t* at = g_cb_map + (size_t)g_cb_next * CB_SLOT;
    std::memcpy(at, &slot.n, sizeof(ViewNumbers));
    const D3D12_GPU_VIRTUAL_ADDRESS cb_at = g_cb->GetGPUVirtualAddress() + (UINT64)g_cb_next * CB_SLOT;
    g_cb_next = (g_cb_next + 1) % CB_SLOTS;
    {
        gpustate::Ours ours;   // these calls are ours: passed through the stand-ins, not noted
        l->SetDescriptorHeaps(1, &g_heap);
        l->SetComputeRootSignature(g_root);
        l->SetPipelineState(g_pso);
        l->SetComputeRootDescriptorTable(0, g_heap->GetGPUDescriptorHandleForHeapStart());
        l->SetComputeRootConstantBufferView(1, cb_at);
        l->SetComputeRootShaderResourceView(2, set.buf != nullptr ? set.buf->GetGPUVirtualAddress() : cb_at);   // no spans (a test view): any buffer, never read
        l->Dispatch((w + 7) / 8, (h + 7) / 8, 1);
        transition(l, g_out, OUT_REST, D3D12_RESOURCE_STATE_COPY_SOURCE);
        whole_copy(l, rad, g_out, w, h, real);
        transition(l, g_out, D3D12_RESOURCE_STATE_COPY_SOURCE, OUT_REST);
    }
    gpustate::put_back(l);
    return true;
}
} // namespace

bool on_copy(ID3D12GraphicsCommandList* l, const D3D12_TEXTURE_COPY_LOCATION* dst, const D3D12_TEXTURE_COPY_LOCATION* src, const D3D12_BOX* box, CopyFn real) {
    // our copies are all of one pixel: anything else is not looked at further
    if (box == nullptr || box->right - box->left != 1 || box->bottom - box->top != 1 || dst == nullptr || src == nullptr || dst->pResource == nullptr || src->pResource == nullptr) return false;
    const D3D12_RESOURCE_DESC dd = dst->pResource->GetDesc();
    const int into = marker_kind(dd);
    D3D12_RESOURCE_DESC sd{};
    int from = -1;
    if (into < 0) { sd = src->pResource->GetDesc(); from = marker_kind(sd); if (from < 0) return false; }
    std::lock_guard<std::mutex> hold(g_lock);
    if (g_failed.load()) return true;
    if (!make_basics(l)) return true;
    if (into >= 0) {
        // the engine's picture `into`, readable by a copy right now: all of it into ours
        sd = src->pResource->GetDesc();
        if (!make_copy(into, sd)) return true;
        transition(l, g_copy[into], COPY_REST, D3D12_RESOURCE_STATE_COPY_DEST);
        whole_copy(l, g_copy[into], src->pResource, (UINT)sd.Width, sd.Height, real);
        transition(l, g_copy[into], D3D12_RESOURCE_STATE_COPY_DEST, COPY_REST);
        g_taken.fetch_add(1, std::memory_order_relaxed);
        return true;
    }
    if (from != RADIANCE) return true;   // the three keep-alive copies back: nothing to do
    if (!gpustate::known(l)) { g_skip_list.fetch_add(1, std::memory_order_relaxed); return true; }
    if (paint(l, dst->pResource, dd, box->left, real)) g_painted.fetch_add(1, std::memory_order_relaxed);
    else g_skip_other.fetch_add(1, std::memory_order_relaxed);
    return true;
}

bool gpu_write_spans(int set, const GpuSpan* spans, int count) {
    if (set < 0 || set >= settings::WIREPAINT_SPAN_SETS || count > settings::WIREPAINT_MAX_SPANS) return false;
    SpanSet& s = g_sets[set];
    if (s.buf == nullptr) {
        const auto* r = API::get()->param()->renderer;
        if (r == nullptr || r->renderer_type != UEVR_RENDERER_D3D12 || r->device == nullptr) return false;
        auto* dev = (ID3D12Device*)r->device;
        D3D12_HEAP_PROPERTIES up{}; up.Type = D3D12_HEAP_TYPE_UPLOAD;
        D3D12_RESOURCE_DESC bd{}; bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; bd.Width = (UINT64)sizeof(GpuSpan) * settings::WIREPAINT_MAX_SPANS; bd.Height = 1; bd.DepthOrArraySize = 1; bd.MipLevels = 1;
        bd.SampleDesc.Count = 1; bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ID3D12Resource* buf = nullptr; uint8_t* map = nullptr;
        if (FAILED(dev->CreateCommittedResource(&up, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buf)))) return false;
        if (FAILED(buf->Map(0, nullptr, (void**)&map))) { buf->Release(); return false; }
        s.map = map; s.buf = buf;
    }
    if (count > 0) std::memcpy(s.map, spans, sizeof(GpuSpan) * (size_t)count);
    return true;
}

bool gpu_failed(const char** why) { if (why != nullptr) *why = g_why.load(); return g_failed.load(); }

void gpu_counts(unsigned& painted, unsigned& taken, unsigned& skipped_list, unsigned& skipped_other) {
    painted = g_painted.exchange(0); taken = g_taken.exchange(0); skipped_list = g_skip_list.exchange(0); skipped_other = g_skip_other.exchange(0);
}

} // namespace sh2vr::wirepaint
