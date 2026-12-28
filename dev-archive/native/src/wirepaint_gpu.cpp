// wirepaint_gpu.cpp -- the RHI-thread half of wirepaint (see wirepaint.h): our copies of the four trace pictures, the
// compute pass, the copy back. [compile-verified 2026-12-22, NOT run]
#include <windows.h>

#include <d3d12.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "common.h"
#include "gpustate.h"
#include "pictureseats.h"
#include "settings.h"
#include "wirepaint_internal.h"

namespace sh2vr::wirepaint {

namespace {
// The same steps as wirepaint_math.h (tests/wirepaint_test.cpp holds those against a brute-force answer).
const char* SHADER = R"(
Texture2D<float4> tRay : register(t0);     // xyz: the ray's direction in the world
Texture2D<float> tDepth : register(t1);    // the road point's distance along the view, cm; negative: not traced (read back live 2026-12-22)
Texture2D<float> tHit : register(t2);      // how far the ray went, cm: negative = it hit something there, positive = a miss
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
    float dark; float fog_cm; float znear; float hit_mode;   // znear > 0: the depth picture holds the device's z (near / distance)
    float sharp; float sharp_cos; float second; float pad3;   // second > 0.5: the pass after the engine's smoothing (c = a full-size pixel of the view)
};
float3 at(Span w, float u) { return w.p0 + w.c * u + w.s * (4.0 * u * (1.0 - u)); }
[numthreads(8, 8, 1)]
void cs(uint3 id : SV_DispatchThreadID) {
    int2 c = int2(id.xy);
    int2 tc = second > 0.5 ? int2(float2(c) / factor) : c;   // the trace pictures' pixel
    float4 rad = tRad[c];
    float d = tDepth[tc];
    if (znear > 0.0 && d > 0.0) d = znear / d;
    float2 vp = second > 0.5 ? float2(c) + 0.5 : (float2(c) - view_min + 0.5) * factor;
    bool inside = vp.x >= 0.0 && vp.y >= 0.0 && vp.x < view_size.x && vp.y < view_size.y;
    float3 dir = tRay[tc].xyz;
    float dl = length(dir);
    if (test == 8) {   // who is who: a traced pixel (depth over 0) red, a pixel with a NEGATIVE distance (under -1.5) green, the rest as it is
        if (d > 0.0) uOut[c] = float4(rad.rgb * float3(1.0, 0.2, 0.2), rad.a);
        else if (d < -1.5) uOut[c] = float4(rad.rgb * float3(0.2, 1.0, 0.2) + float3(0.0, 0.05, 0.0), rad.a);
        else uOut[c] = rad;
        return;
    }
    if (test == 9) { uOut[c] = float4(0.6, 0.0, 0.6, rad.a); return; }   // every pixel of the part purple, whatever it holds: does ANY of this picture reach the eye?
    if (!(d > 0.0) || !inside || !(dl > 0.5) || !(dl < 2.0)) { uOut[c] = rad; return; }
    dir /= dl;
    if (test == 1) { uOut[c] = float4(rad.rgb * float3(1.0, 0.25, 0.25), rad.a); return; }
    if (test == 2) { uOut[c] = float4(rad.rgb * (frac(d / 200.0) < 0.5 ? 1.0 : 0.15), rad.a); return; }
    if (test == 3) { uOut[c] = float4(rad.rgb * (0.15 + 0.85 * saturate(dir * 0.5 + 0.5)), rad.a); return; }
    float2 ndc = float2(vp.x / view_size.x * 2.0 - 1.0, 1.0 - vp.y / view_size.y * 2.0);
    float3 v = float3((ndc.x - p20) / p00, (ndc.y - p21) / p11, 1.0) * d;
    float3 P = cam + ax * v.x + ay * v.y + az * v.z;
    // 2026-12-22, real headset: the engine's ray is one random pick out of the wet road's whole shine lobe, so a thin
    // wire tested against it is smeared over the lobe and all but gone (right, and not what the eye expects of a wet
    // road). Where the ray lies near the direction a FLAT, level mirror would send it (the road, a puddle), the wire is
    // tested against that mirror direction instead: a crisp line, the same in both eyes. Elsewhere (walls, slopes) the
    // engine's own ray stays. sharp = 0 keeps the engine's ray everywhere.
    {
        float3 vdir = normalize(P - cam);
        float3 mirror = float3(vdir.x, vdir.y, -vdir.z);
        bool level = vdir.z < -0.02 && dot(dir, mirror) > sharp_cos;
        if (second > 0.5) {   // b154: after the smoothing only level, mirror-like ground is painted, with the mirror direction itself
            if (!level) { uOut[c] = rad; return; }
            dir = mirror;
            if (test == 10) { uOut[c] = float4(rad.rgb * float3(0.25, 1.0, 0.25) + float3(0.0, 0.02, 0.0), rad.a); return; }
        } else if (sharp > 0.0 && level) dir = normalize(lerp(dir, mirror, sharp));
    }
    float hd = tHit[tc];
    float tmax = (hit_mode > 0.5 || hd >= 0.0) ? 1e9 : -hd;   // 2026-12-22, read back live: a hit is stored negative, a miss positive (the ray went on to the sky)
    if (test == 5) { uOut[c] = float4(rad.rgb * (frac(P.z / 50.0) < 0.5 ? 1.0 : 0.15), rad.a); return; }   // the road point's height, bands of 25 cm: a flat road is one tone
    if (test == 6) { uOut[c] = float4(rad.rgb * ((frac(P.x / 200.0) < 0.5) != (frac(P.y / 200.0) < 0.5) ? 1.0 : 0.15), rad.a); return; }   // a 1 m chequer on the ground, in the world
    if (test == 7) { uOut[c] = float4(rad.rgb * (frac(abs(tHit[tc]) / 1000.0) < 0.5 ? 1.0 : 0.15), rad.a); return; }   // the ray's own reach, bands of 5 m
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
        float r = w.radius;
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
ID3D12DescriptorHeap* g_heap = nullptr;  // per picture set: 0..3 our copies (read), 4 our result (written)
UINT g_heap_step = 0;
ID3D12Resource* g_cb = nullptr; uint8_t* g_cb_map = nullptr; UINT g_cb_next = 0;
// Our pictures, one set per SIZE of trace pictures. 2026-12-22, the first live run: the reflections function runs
// several times a frame at different sizes (1672 x 920 and 836 x 460 on the pretend headset); one set remade at every
// change made 3,358 pictures in 40 s. A set is made once and kept; SETS sizes at a time. 2026-12-28: a further size takes
// the seat idle longest (pictureseats.h has the why).
constexpr int SETS = 6;
struct PicSet { ID3D12Resource* copy[KINDS] = {}; DXGI_FORMAT fmt[KINDS] = {}; ID3D12Resource* out = nullptr; DXGI_FORMAT out_fmt = DXGI_FORMAT_UNKNOWN; };
PicSet g_pics[SETS];
seats::Seat g_seats[SETS];
int g_seat_said = 0;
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
    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.NumDescriptors = SETS * (KINDS + 1) + 4 * (KINDS + 1) /* the picture sets, then the second pass's four sets */; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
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

template <typename T> void let_go(T*& p) { if (p != nullptr) { p->Release(); p = nullptr; } }
void forget_afters_of(const PicSet* trace);

// the set for pictures of this size: made on first ask; nullptr = none yet, and every seat was in use a moment ago
PicSet* set_for(UINT64 w, UINT h, bool make) {
    const uint64_t now = GetTickCount64();
    int i = seats::find(g_seats, SETS, w, h);
    if (i < 0) {
        if (!make) return nullptr;
        i = seats::seat_for_new(g_seats, SETS, now);
        if (i < 0) return nullptr;
        if (g_seats[i].taken) {
            if (g_seat_said < 100) { ++g_seat_said; LOGI("%s wirepaint: picture set %d (%llu x %u, not used for %.1f s) is given to %llu x %u", TAG, i, (unsigned long long)g_seats[i].w, g_seats[i].h, (now - g_seats[i].used_ms) / 1000.0, (unsigned long long)w, h); }
            forget_afters_of(&g_pics[i]);
            for (ID3D12Resource*& r : g_pics[i].copy) let_go(r);
            let_go(g_pics[i].out);
        }
        g_pics[i] = {}; g_seats[i] = {};
        g_seats[i].taken = true; g_seats[i].w = w; g_seats[i].h = h;
    }
    g_seats[i].used_ms = now;
    return &g_pics[i];
}
UINT heap_slot(const PicSet* p, int k) { return (UINT)(p - g_pics) * (KINDS + 1) + (UINT)k; }

// our own copy of the trace picture `kind` in the set of its size. Made once per size and format.
ID3D12Resource* make_copy(int kind, const D3D12_RESOURCE_DESC& d) {
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d.SampleDesc.Count != 1) return nullptr;
    PicSet* p = set_for(d.Width, d.Height, true);
    if (p == nullptr) return nullptr;
    if (p->copy[kind] != nullptr && p->fmt[kind] != d.Format) {   // the game changed the format (a menu setting): a new set, the old one goes when idle
        g_seats[p - g_pics].stale = true;
        p = set_for(d.Width, d.Height, true);
        if (p == nullptr) return nullptr;
    }
    if (p->copy[kind] != nullptr) return p->copy[kind];
    D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC t = d; t.Flags = D3D12_RESOURCE_FLAG_NONE; t.MipLevels = 1; t.DepthOrArraySize = 1; t.Alignment = 0;
    ID3D12Resource* r = nullptr;
    if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, COPY_REST, nullptr, IID_PPV_ARGS(&r)))) { fail("no picture for a copy of a trace picture"); return nullptr; }
    p->copy[kind] = r; p->fmt[kind] = d.Format;
    D3D12_SHADER_RESOURCE_VIEW_DESC v{};
    v.Format = typed(d.Format); v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; v.Texture2D.MipLevels = 1;
    g_dev->CreateShaderResourceView(r, &v, heap_at(heap_slot(p, kind)));
    LOGI("%s wirepaint: our copy of trace picture %d: %llu x %u, format %d (picture set %d)", TAG, kind, (unsigned long long)d.Width, d.Height, (int)d.Format, (int)(p - g_pics));
    return r;
}

bool make_out(PicSet* p, const D3D12_RESOURCE_DESC& d) {
    const DXGI_FORMAT f = typed(d.Format);
    if (p->out != nullptr) return p->out_fmt == f;
    D3D12_FEATURE_DATA_FORMAT_SUPPORT fs{}; fs.Format = f;
    if (FAILED(g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &fs, sizeof fs)) || (fs.Support1 & D3D12_FORMAT_SUPPORT1_TYPED_UNORDERED_ACCESS_VIEW) == 0)
        return fail("this GPU cannot write the radiance picture's format from a compute pass");
    D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC t = d; t.Format = f; t.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS; t.MipLevels = 1; t.DepthOrArraySize = 1; t.Alignment = 0;
    ID3D12Resource* r = nullptr;
    if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, OUT_REST, nullptr, IID_PPV_ARGS(&r)))) return fail("no picture for the pass's result");
    p->out = r; p->out_fmt = f;
    D3D12_UNORDERED_ACCESS_VIEW_DESC v{}; v.Format = f; v.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
    g_dev->CreateUnorderedAccessView(r, nullptr, &v, heap_at(heap_slot(p, KINDS)));
    LOGI("%s wirepaint: the pass's result picture: %llu x %u, format %d (picture set %d)", TAG, (unsigned long long)d.Width, d.Height, (int)f, (int)(p - g_pics));
    return true;
}


// ---- the probe: a grid of pixels of our four copies read back and written to the log, on ask ("probe N" in the switch
// file, a new N = a new ask). 2026-12-22: two test views in a row showed nothing; what the pictures HOLD is read, not guessed.
constexpr int PROBE_COLS = 6, PROBE_ROWS = 4, PROBE_PIXELS = PROBE_COLS * PROBE_ROWS, PROBE_STEP = 512, PROBE_WAIT = 12;
std::atomic<int> g_probe_asked{0};
int g_probe_done = 0, g_probe_wait = -1;
ID3D12Resource* g_probe_buf = nullptr;
DXGI_FORMAT g_probe_fmt[KINDS] = {};
UINT g_probe_xy[PROBE_PIXELS][2] = {};
ViewNumbers g_probe_numbers{};

float half_to_float(uint16_t h) {
    const uint32_t s = (h >> 15) & 1, e = (h >> 10) & 0x1F, m = h & 0x3FF;
    float v;
    if (e == 0) v = (float)m * (1.0f / 16777216.0f);            // 2^-24: a denormal
    else if (e == 31) v = m != 0 ? NAN : INFINITY;
    else v = (1.0f + (float)m / 1024.0f) * (float)std::pow(2.0, (int)e - 15);
    return s != 0 ? -v : v;
}
float small_float(uint32_t bits, int mant_bits) {   // the 11- and 10-bit floats of R11G11B10: 5 bits of exponent, no sign
    const uint32_t e = bits >> mant_bits, m = bits & ((1u << mant_bits) - 1);
    const float scale = (float)(1u << mant_bits);
    if (e == 0) return (float)m / scale * (float)std::pow(2.0, -14);
    if (e == 31) return m != 0 ? NAN : INFINITY;
    return (1.0f + (float)m / scale) * (float)std::pow(2.0, (int)e - 15);
}

void probe_write() {
    uint8_t* map = nullptr;
    const D3D12_RANGE all{0, (SIZE_T)KINDS * PROBE_PIXELS * PROBE_STEP};
    if (FAILED(g_probe_buf->Map(0, &all, (void**)&map)) || map == nullptr) { LOGW("%s wirepaint probe: the read-back buffer could not be opened", TAG); return; }
    const ViewNumbers& n = g_probe_numbers;
    LOGI("%s wirepaint probe: the view: eye (rel. anchor) %.0f %.0f %.0f; right %.3f %.3f %.3f; up %.3f %.3f %.3f; forward %.3f %.3f %.3f; projection %.4f %.4f %.4f %.4f; znear %.3f; size %.0f x %.0f; factor %.0f; %u spans", TAG,
         n.cam[0], n.cam[1], n.cam[2], n.ax[0], n.ax[1], n.ax[2], n.ay[0], n.ay[1], n.ay[2], n.az[0], n.az[1], n.az[2], n.p00, n.p11, n.p20, n.p21, n.znear, n.view_size[0], n.view_size[1], n.factor, n.count);
    static const char* NAMES[KINDS] = {"ray", "depth", "hit", "radiance"};
    for (int k = 0; k < KINDS; ++k) {
        for (int row = 0; row < PROBE_ROWS; ++row) {
            char line[900]; int at = 0;
            for (int col = 0; col < PROBE_COLS; ++col) {
                const int i = row * PROBE_COLS + col;
                const uint8_t* px = map + ((size_t)k * PROBE_PIXELS + i) * PROBE_STEP;
                char one[140] = "?";
                switch (g_probe_fmt[k]) {
                    case DXGI_FORMAT_R16G16B16A16_FLOAT: { uint16_t h[4]; std::memcpy(h, px, 8); snprintf(one, sizeof one, "(%.3f %.3f %.3f | %.4g)", half_to_float(h[0]), half_to_float(h[1]), half_to_float(h[2]), half_to_float(h[3])); break; }
                    case DXGI_FORMAT_R32_FLOAT: { float f; std::memcpy(&f, px, 4); snprintf(one, sizeof one, "%.6g", f); break; }
                    case DXGI_FORMAT_R16_FLOAT: { uint16_t h; std::memcpy(&h, px, 2); snprintf(one, sizeof one, "%.5g", half_to_float(h)); break; }
                    case DXGI_FORMAT_R11G11B10_FLOAT: { uint32_t v; std::memcpy(&v, px, 4); snprintf(one, sizeof one, "(%.3g %.3g %.3g)", small_float(v & 0x7FF, 6), small_float((v >> 11) & 0x7FF, 6), small_float(v >> 22, 5)); break; }
                    default: { uint32_t v; std::memcpy(&v, px, 4); snprintf(one, sizeof one, "raw %08X (format %d)", v, (int)g_probe_fmt[k]); break; }
                }
                at += snprintf(line + at, sizeof line - (size_t)at, "%s[%u,%u] %s", col ? "  " : "", g_probe_xy[i][0], g_probe_xy[i][1], one);
                if (at > 760) break;
            }
            LOGI("%s wirepaint probe: %s row %d: %s", TAG, NAMES[k], row, line);
        }
    }
    g_probe_buf->Unmap(0, nullptr);
}

// called after a painted view: an ask is taken (its pixels copied into the read-back buffer), an ask in flight is counted down
void probe_step(ID3D12GraphicsCommandList* l, PicSet* pics, const ViewNumbers& n, UINT w, UINT h, CopyFn real) {
    if (g_probe_wait >= 0) { if (g_probe_wait-- == 0) { g_probe_wait = -1; probe_write(); } return; }
    const int asked = g_probe_asked.load(std::memory_order_relaxed);
    if (asked == g_probe_done) return;
    if ((asked & 1) != (int)((pics - g_pics) & 1)) return;   // an even ask reads picture set 0 (the half-size run's), an odd one set 1 (the full-size run's)
    g_probe_done = asked;
    if (g_probe_buf == nullptr) {
        D3D12_HEAP_PROPERTIES back{}; back.Type = D3D12_HEAP_TYPE_READBACK;
        D3D12_RESOURCE_DESC bd{}; bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; bd.Width = (UINT64)KINDS * PROBE_PIXELS * PROBE_STEP; bd.Height = 1; bd.DepthOrArraySize = 1; bd.MipLevels = 1;
        bd.SampleDesc.Count = 1; bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        if (FAILED(g_dev->CreateCommittedResource(&back, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&g_probe_buf)))) { LOGW("%s wirepaint probe: no read-back buffer", TAG); return; }
    }
    for (int i = 0; i < PROBE_PIXELS; ++i) {
        g_probe_xy[i][0] = (UINT)((i % PROBE_COLS + 0.5f) * (float)w / PROBE_COLS);
        g_probe_xy[i][1] = (UINT)((i / PROBE_COLS + 0.5f) * (float)h / PROBE_ROWS);
    }
    for (int k = 0; k < KINDS; ++k) {
        g_probe_fmt[k] = typed(pics->fmt[k]);
        transition(l, pics->copy[k], COPY_REST, D3D12_RESOURCE_STATE_COPY_SOURCE);
        for (int i = 0; i < PROBE_PIXELS; ++i) {
            D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = g_probe_buf; dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            dst.PlacedFootprint.Offset = ((UINT64)k * PROBE_PIXELS + (UINT64)i) * PROBE_STEP;
            dst.PlacedFootprint.Footprint.Format = pics->fmt[k]; dst.PlacedFootprint.Footprint.Width = 1; dst.PlacedFootprint.Footprint.Height = 1; dst.PlacedFootprint.Footprint.Depth = 1; dst.PlacedFootprint.Footprint.RowPitch = 256;
            D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = pics->copy[k]; src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            const D3D12_BOX box{g_probe_xy[i][0], g_probe_xy[i][1], 0, g_probe_xy[i][0] + 1, g_probe_xy[i][1] + 1, 1};
            real(l, &dst, 0, 0, 0, &src, &box);
        }
        transition(l, pics->copy[k], D3D12_RESOURCE_STATE_COPY_SOURCE, COPY_REST);
    }
    g_probe_numbers = n;
    g_probe_wait = PROBE_WAIT;
    LOGI("%s wirepaint probe: ask %d taken on pictures of %llu x %u (the part looked at: %u x %u); the numbers follow in a few frames", TAG, asked, (unsigned long long)g_seats[pics - g_pics].w, g_seats[pics - g_pics].h, w, h);
}

// which marker a picture is, by its odd size: -1 = none
int marker_kind(const D3D12_RESOURCE_DESC& d) {
    if (d.Width != settings::WIREPAINT_MARK_W || d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D) return -1;
    if (d.Height < settings::WIREPAINT_MARK_H0) return -1;
    const UINT k = d.Height - settings::WIREPAINT_MARK_H0;
    if (k % settings::WIREPAINT_MARK_H_STEP != 0 || k / settings::WIREPAINT_MARK_H_STEP >= MARKS) return -1;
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
    if (slot.first == 0) return true;   // "after 2": the second pass alone, the first paints nothing
    const SpanSet& set = g_sets[slot.span_set];
    if (set.buf == nullptr && slot.n.count > 0) return false;
    PicSet* pics = set_for(rd.Width, rd.Height, false);
    if (pics == nullptr) return false;
    for (int k = 0; k < KINDS; ++k) if (pics->copy[k] == nullptr) return false;   // a trace picture of this size never came: nothing to go by
    if (!make_out(pics, rd)) return false;
    D3D12_GPU_DESCRIPTOR_HANDLE table = g_heap->GetGPUDescriptorHandleForHeapStart();
    table.ptr += (UINT64)heap_slot(pics, 0) * g_heap_step;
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
        l->SetComputeRootDescriptorTable(0, table);
        l->SetComputeRootConstantBufferView(1, cb_at);
        l->SetComputeRootShaderResourceView(2, set.buf != nullptr ? set.buf->GetGPUVirtualAddress() : cb_at);   // no spans (a test view): any buffer, never read
        l->Dispatch((w + 7) / 8, (h + 7) / 8, 1);
        transition(l, pics->out, OUT_REST, D3D12_RESOURCE_STATE_COPY_SOURCE);
        whole_copy(l, rad, pics->out, w, h, real);
        transition(l, pics->out, D3D12_RESOURCE_STATE_COPY_SOURCE, OUT_REST);
        probe_step(l, pics, slot.n, w, h, real);
    }
    gpustate::put_back(l);
    return true;
}

// ---- b154: the second pass, after the engine's smoothing. Its pictures are the size of the VIEW (not of the buffer):
// our copy of the view's part of the handed-back picture, and the pass's result, which is copied back over that part.
// The trace pictures it reads are the first pass's copies of the same view (the passes of one view run in a row).
constexpr int AFTERS = 4;
struct AfterSet { ID3D12Resource* fin = nullptr; ID3D12Resource* out = nullptr; DXGI_FORMAT fmt = DXGI_FORMAT_UNKNOWN; };
AfterSet g_afters[AFTERS];
seats::Seat g_after_seats[AFTERS];
std::atomic<unsigned> g_after_painted{0};
UINT after_heap(const AfterSet* a, int k) { return (UINT)SETS * (KINDS + 1) + (UINT)(a - g_afters) * (KINDS + 1) + (UINT)k; }
AfterSet* after_for(UINT w, UINT h, const PicSet* trace, bool make) {
    const uint64_t now = GetTickCount64();
    int i = seats::find(g_after_seats, AFTERS, w, h, trace);
    if (i < 0) {
        if (!make) return nullptr;
        i = seats::seat_for_new(g_after_seats, AFTERS, now);
        if (i < 0) return nullptr;
        let_go(g_afters[i].fin); let_go(g_afters[i].out);
        g_afters[i] = {}; g_after_seats[i] = {};
        g_after_seats[i].taken = true; g_after_seats[i].w = w; g_after_seats[i].h = h; g_after_seats[i].with = trace;
    }
    g_after_seats[i].used_ms = now;
    return &g_afters[i];
}
// the trace pictures of this set are about to go: the second pass's sets that read them go too (they were used with them, so are as idle)
void forget_afters_of(const PicSet* trace) {
    for (int i = 0; i < AFTERS; ++i) {
        if (!g_after_seats[i].taken || g_after_seats[i].with != trace) continue;
        let_go(g_afters[i].fin); let_go(g_afters[i].out);
        g_afters[i] = {}; g_after_seats[i] = {};
    }
}

struct AfterView { const Slot* slot = nullptr; PicSet* trace = nullptr; UINT w = 0, h = 0, x0 = 0, y0 = 0; };
bool after_view(unsigned slot_no, const D3D12_RESOURCE_DESC& fd, AfterView& v) {
    if (slot_no >= (unsigned)settings::WIREPAINT_SLOTS) return false;
    const Slot& s = g_slots[slot_no];
    if (s.ready.load(std::memory_order_acquire) == 0 || s.after == 0 || s.rect[2] <= s.rect[0] || s.rect[3] <= s.rect[1] || s.rect[0] < 0 || s.rect[1] < 0) return false;
    v.slot = &s;
    v.w = (UINT)(s.rect[2] - s.rect[0]); v.h = (UINT)(s.rect[3] - s.rect[1]);
    v.x0 = s.final_rel != 0 ? 0 : (UINT)s.rect[0]; v.y0 = s.final_rel != 0 ? 0 : (UINT)s.rect[1];
    if (fd.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || fd.SampleDesc.Count != 1 || (UINT64)v.x0 + v.w > fd.Width || v.y0 + v.h > fd.Height) return false;
    v.trace = set_for(s.trace_w, s.trace_h, false);
    if (v.trace == nullptr) return false;
    for (int k = 0; k < RADIANCE; ++k) if (v.trace->copy[k] == nullptr) return false;
    return true;
}

// the handed-back picture `fin` (readable by a copy right now): the view's part of it into a picture of ours
bool take_final(ID3D12GraphicsCommandList* l, ID3D12Resource* fin, const D3D12_RESOURCE_DESC& fd, unsigned slot_no, CopyFn real) {
    AfterView v;
    if (!after_view(slot_no, fd, v)) return false;
    AfterSet* a = after_for(v.w, v.h, v.trace, true);
    if (a == nullptr) return false;
    const DXGI_FORMAT f = typed(fd.Format);
    if (a->fin == nullptr) {
        D3D12_FEATURE_DATA_FORMAT_SUPPORT fs{}; fs.Format = f;
        if (FAILED(g_dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &fs, sizeof fs)) || (fs.Support1 & D3D12_FORMAT_SUPPORT1_TYPED_UNORDERED_ACCESS_VIEW) == 0) return false;
        D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC t = fd; t.Width = v.w; t.Height = v.h; t.Format = f; t.Flags = D3D12_RESOURCE_FLAG_NONE; t.MipLevels = 1; t.DepthOrArraySize = 1; t.Alignment = 0;
        ID3D12Resource* in = nullptr; ID3D12Resource* out = nullptr;
        if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, COPY_REST, nullptr, IID_PPV_ARGS(&in)))) return false;
        t.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, OUT_REST, nullptr, IID_PPV_ARGS(&out)))) { in->Release(); return false; }
        for (int k = 0; k <= RADIANCE; ++k) {
            D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
            sv.Format = k < RADIANCE ? typed(v.trace->fmt[k]) : f; sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; sv.Texture2D.MipLevels = 1;
            g_dev->CreateShaderResourceView(k < RADIANCE ? v.trace->copy[k] : in, &sv, heap_at(after_heap(a, k)));
        }
        D3D12_UNORDERED_ACCESS_VIEW_DESC uv{}; uv.Format = f; uv.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
        g_dev->CreateUnorderedAccessView(out, nullptr, &uv, heap_at(after_heap(a, KINDS)));
        a->fin = in; a->out = out; a->fmt = f;
        LOGI("%s wirepaint: the second pass's pictures: %u x %u, format %d (the handed-back picture is %llu x %u; the view's part starts at %u, %u; its trace pictures are set %d)", TAG, v.w, v.h, (int)f, (unsigned long long)fd.Width, fd.Height, v.x0, v.y0, (int)(v.trace - g_pics));
    } else if (a->fmt != f) return false;
    transition(l, a->fin, COPY_REST, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = a->fin; dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = fin; src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    const D3D12_BOX box{v.x0, v.y0, 0, v.x0 + v.w, v.y0 + v.h, 1};
    real(l, &dst, 0, 0, 0, &src, &box);
    transition(l, a->fin, D3D12_RESOURCE_STATE_COPY_DEST, COPY_REST);
    return true;
}

// the handed-back picture `fin` (writable by a copy right now) gets the second pass's result over the view's part
bool paint_after(ID3D12GraphicsCommandList* l, ID3D12Resource* fin, const D3D12_RESOURCE_DESC& fd, unsigned slot_no, CopyFn real) {
    AfterView v;
    if (!after_view(slot_no, fd, v)) return false;
    AfterSet* a = after_for(v.w, v.h, v.trace, false);
    if (a == nullptr || a->fin == nullptr || a->fmt != typed(fd.Format)) return false;
    const Slot& slot = *v.slot;
    if (slot.span_set < 0 || slot.span_set >= settings::WIREPAINT_SPAN_SETS) return false;
    const SpanSet& set = g_sets[slot.span_set];
    if (set.buf == nullptr && slot.n2.count > 0) return false;
    D3D12_GPU_DESCRIPTOR_HANDLE table = g_heap->GetGPUDescriptorHandleForHeapStart();
    table.ptr += (UINT64)after_heap(a, 0) * g_heap_step;
    uint8_t* at = g_cb_map + (size_t)g_cb_next * CB_SLOT;
    std::memcpy(at, &slot.n2, sizeof(ViewNumbers));
    const D3D12_GPU_VIRTUAL_ADDRESS cb_at = g_cb->GetGPUVirtualAddress() + (UINT64)g_cb_next * CB_SLOT;
    g_cb_next = (g_cb_next + 1) % CB_SLOTS;
    {
        gpustate::Ours ours;
        l->SetDescriptorHeaps(1, &g_heap);
        l->SetComputeRootSignature(g_root);
        l->SetPipelineState(g_pso);
        l->SetComputeRootDescriptorTable(0, table);
        l->SetComputeRootConstantBufferView(1, cb_at);
        l->SetComputeRootShaderResourceView(2, set.buf != nullptr ? set.buf->GetGPUVirtualAddress() : cb_at);
        l->Dispatch((v.w + 7) / 8, (v.h + 7) / 8, 1);
        transition(l, a->out, OUT_REST, D3D12_RESOURCE_STATE_COPY_SOURCE);
        D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = fin; dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = a->out; src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        const D3D12_BOX box{0, 0, 0, v.w, v.h, 1};
        real(l, &dst, v.x0, v.y0, 0, &src, &box);
        transition(l, a->out, D3D12_RESOURCE_STATE_COPY_SOURCE, OUT_REST);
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
    if (into == FINAL) { take_final(l, src->pResource, src->pResource->GetDesc(), box->left, real); return true; }
    if (into >= 0) {
        // the engine's picture `into`, readable by a copy right now: all of it into ours
        sd = src->pResource->GetDesc();
        ID3D12Resource* ours = make_copy(into, sd);
        if (ours == nullptr) return true;
        transition(l, ours, COPY_REST, D3D12_RESOURCE_STATE_COPY_DEST);
        UINT cw = (UINT)sd.Width, ch = sd.Height;
        if (box->top == 1 && box->left < (UINT)settings::WIREPAINT_SLOTS) {   // b154, "part 1": this copy carries its slot: only the view's part
            const Slot& s = g_slots[box->left];
            if (s.ready.load(std::memory_order_acquire) != 0 && s.region_w > 0 && s.region_h > 0 && s.region_w <= cw && s.region_h <= ch) { cw = s.region_w; ch = s.region_h; }
        }
        whole_copy(l, ours, src->pResource, cw, ch, real);
        transition(l, ours, D3D12_RESOURCE_STATE_COPY_DEST, COPY_REST);
        g_taken.fetch_add(1, std::memory_order_relaxed);
        return true;
    }
    if (from == FINAL) {
        if (!gpustate::known(l)) { g_skip_list.fetch_add(1, std::memory_order_relaxed); return true; }
        if (paint_after(l, dst->pResource, dd, box->left, real)) g_after_painted.fetch_add(1, std::memory_order_relaxed);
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

unsigned gpu_after_count() { return g_after_painted.exchange(0); }

void gpu_probe(int ask) { g_probe_asked.store(ask, std::memory_order_relaxed); }

bool gpu_failed(const char** why) { if (why != nullptr) *why = g_why.load(); return g_failed.load(); }

void gpu_counts(unsigned& painted, unsigned& taken, unsigned& skipped_list, unsigned& skipped_other) {
    painted = g_painted.exchange(0); taken = g_taken.exchange(0); skipped_list = g_skip_list.exchange(0); skipped_other = g_skip_other.exchange(0);
}

} // namespace sh2vr::wirepaint
