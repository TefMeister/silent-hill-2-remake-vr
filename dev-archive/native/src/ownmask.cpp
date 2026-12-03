// ownmask.cpp -- see ownmask.h.
#include "ownmask.h"

#include <windows.h>

#include <d3d12.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cmath>
#include <cstring>

#include "common.h"
#include "settings.h"

namespace sh2vr::ownmask {

namespace {
const char* SHADER = R"(
Texture2D tDepth : register(t0);   // the drawn eye's depth
Texture2D tVel   : register(t1);   // the game's velocity picture for it (red > 0: a moving object was drawn here)
SamplerState sPt : register(s0);
cbuffer C : register(b0) {
    float4 k;                               // x: the near line as a depth value, y: which way nearer goes, z: the mode, w: the near line in metres
    float4 pj0; float4 pj1;                 // the drawn eye's projection: (m00, m02, m11, m12), (m22, m23, m32, m33)
    float4 cam0; float4 cam1; float4 cam2;  // a point in front of the eye now -> where this eye's view of the time before saw it (rows x, y, w)
    float4 bar;                             // x: the hand test's bar (picture units, the picture is 2 wide), y: the far bar's growth per metre beyond the near line, z: the most it grows to (times), w: 1 = cam is known
    float4 more;                            // x: how many times the hand test's bar the far bar is right beyond the near line
}
struct V { float4 p : SV_Position; float2 uv : TEXCOORD0; };
V vs(uint id : SV_VertexID) {
    V o; o.uv = float2((id << 1) & 2, id & 2); o.p = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1); return o;
}
// a pixel as a point in front of the eye (as handpaste.cpp's)
float3 unproject(float2 uv, float d) {
    float2 n = float2(uv.x * 2 - 1, 1 - uv.y * 2);
    float z = (pj1.y - d * pj1.w) / (d * pj1.z - pj1.x);
    float w = pj1.z * z + pj1.w;
    return float3((n.x * w - pj0.y * z) / pj0.x, (n.y * w - pj0.w * z) / pj0.z, z);
}
float4 ps(V i) : SV_Target {
    if (k.z < 1.5) return float4(0, 0, 0, 0);            // nothing moves
    if (k.z < 2.5) return float4(1, 0, 0, 0);            // everything moves
    float d = tDepth.SampleLevel(sPt, i.uv, 0).r;
    bool near = (d - k.x) * k.y > 0;
    float2 e = tVel.SampleLevel(sPt, i.uv, 0).rg;
    if (e.r < 0.01) return float4(0, 0, 0, 0);           // not drawn as a moving object: still
    if (near) return float4(1, 0, 0, 0);                 // near and drawn as moving: moving, the WHOLE thing (measured 2026-12-03: a hand cut up by a per-pixel bar is worse than a hand taken whole)
    if (k.z < 3.5 || bar.w < 0.5) return float4(0, 0, 0, 0);   // mode 3 (and mode 4 on a call without this eye's earlier view): beyond the near line everything is still
    // mode 4, the graded bar beyond the near line: the game's own motion of the pixel against the room (worked out as
    // in the hand test of handpaste.cpp) must beat a bar that starts at a multiple of the hand test's and grows with distance
    float2 v = e * 4.008 - 2.004; v = v * abs(v) * 0.5;
    float4 p = float4(unproject(i.uv, d), 1);
    float3 c = float3(dot(cam0, p), dot(cam1, p), dot(cam2, p));
    float2 still = float2(i.uv.x * 2 - 1, 1 - i.uv.y * 2) - c.xy / c.z;
    float2 r = v - still;
    float b = bar.x * clamp(more.x + bar.y * (abs(p.z) - k.w), more.x, max(more.x, bar.z));
    return dot(r, r) > b * b ? float4(1, 0, 0, 0) : float4(0, 0, 0, 0);
}
)";
constexpr int CONSTANTS = 32;   // the floats of the block above

// each eye's own view at its last drawn picture, so the camera's own motion can be taken out of the game's (mode 4)
struct Seen { bool have = false; unsigned call = 0; float w2v[16]{}, v2c[16]{}; };
Seen g_seen[2];
unsigned g_call = 0;
std::atomic<float> g_bar{settings::OWNMASK_BAR}, g_grow{settings::OWNMASK_BAR_GROW_PER_M}, g_cap{settings::OWNMASK_BAR_CAP}, g_first{settings::OWNMASK_BAR_FIRST};
std::atomic<int> g_no_before{0};

std::atomic<int> g_mode{settings::OWNMASK_MODE};
std::atomic<float> g_near{settings::OWNMASK_NEAR_M};
std::atomic<int> g_done{0}, g_left{0};
std::atomic<bool> g_failed{false};
std::atomic<const char*> g_why{nullptr};

// the render thread's own
ID3D12Device* g_dev = nullptr;
ID3D12RootSignature* g_root = nullptr;
ID3D12PipelineState* g_pso = nullptr;
ID3D12DescriptorHeap* g_srv_heap = nullptr; ID3D12DescriptorHeap* g_rtv_heap = nullptr;
UINT g_srv_size = 0;
ID3D12Resource* g_target = nullptr;
D3D12_RESOURCE_DESC g_desc{};
constexpr DXGI_FORMAT MV_FORMAT = DXGI_FORMAT_R16G16_FLOAT;   // what the injector makes its private copy as (public source)

bool fail(const char* why) { g_why.store(why); g_failed.store(true); return false; }

DXGI_FORMAT view_format(DXGI_FORMAT f) {   // a format a picture can be read through
    switch (f) {
    case DXGI_FORMAT_R32_TYPELESS: case DXGI_FORMAT_D32_FLOAT: return DXGI_FORMAT_R32_FLOAT;
    case DXGI_FORMAT_R24G8_TYPELESS: case DXGI_FORMAT_D24_UNORM_S8_UINT: return DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    case DXGI_FORMAT_R32G8X24_TYPELESS: case DXGI_FORMAT_D32_FLOAT_S8X24_UINT: return DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
    case DXGI_FORMAT_R16_TYPELESS: case DXGI_FORMAT_D16_UNORM: return DXGI_FORMAT_R16_UNORM;
    case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
    case DXGI_FORMAT_R16G16_TYPELESS: return DXGI_FORMAT_R16G16_FLOAT;
    default: return f;
    }
}

void transition(ID3D12GraphicsCommandList* l, ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
    if (from == to) return;
    D3D12_RESOURCE_BARRIER b{};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r; b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = from; b.Transition.StateAfter = to;
    l->ResourceBarrier(1, &b);
}

float at(const float* m, int row, int col) { return m[col * 4 + row]; }   // glm layout
// the depth-picture value of a point `metres` straight ahead, and which way "nearer" goes (as handpaste.cpp's)
bool depth_line(const float* v2c, float metres, float& line, float& sign) {
    auto value = [&](float z, float& out) {
        const float cz = at(v2c, 2, 2) * z + at(v2c, 2, 3), cw = at(v2c, 3, 2) * z + at(v2c, 3, 3);
        if (std::fabs(cw) < 1e-9f) return false;
        out = cz / cw; return true;
    };
    const float ahead = (at(v2c, 3, 2) < 0.0f) ? -1.0f : 1.0f;
    float far_value = 0.0f;
    if (!value(ahead * metres, line) || !value(ahead * metres * 50.0f, far_value) || line == far_value) return false;
    sign = line > far_value ? 1.0f : -1.0f;
    return true;
}

bool make_basics(ID3D12GraphicsCommandList* list) {
    if (g_dev != nullptr) return true;
    if (FAILED(list->GetDevice(IID_PPV_ARGS(&g_dev)))) return fail("no device from the command list");
    ID3DBlob* vs = nullptr; ID3DBlob* ps = nullptr; ID3DBlob* err = nullptr;
    if (FAILED(D3DCompile(SHADER, std::strlen(SHADER), "ownmask", nullptr, nullptr, "vs", "vs_5_0", 0, 0, &vs, &err))) return fail("the vertex program did not compile");
    if (FAILED(D3DCompile(SHADER, std::strlen(SHADER), "ownmask", nullptr, nullptr, "ps", "ps_5_0", 0, 0, &ps, &err))) return fail("the pixel program did not compile");

    D3D12_DESCRIPTOR_RANGE range{}; range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; range.NumDescriptors = 2;
    D3D12_ROOT_PARAMETER rp[2]{};
    rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[0].DescriptorTable.NumDescriptorRanges = 1; rp[0].DescriptorTable.pDescriptorRanges = &range;
    rp[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; rp[1].Constants.Num32BitValues = CONSTANTS; rp[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_STATIC_SAMPLER_DESC samp{};
    samp.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    samp.AddressU = samp.AddressV = samp.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    samp.MaxLOD = D3D12_FLOAT32_MAX; samp.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rs{}; rs.NumParameters = 2; rs.pParameters = rp; rs.NumStaticSamplers = 1; rs.pStaticSamplers = &samp;
    ID3DBlob* blob = nullptr;
    if (FAILED(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err))) return fail("the root signature did not serialise");
    if (FAILED(g_dev->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&g_root)))) return fail("the root signature was refused");
    blob->Release();

    D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};
    d.pRootSignature = g_root;
    d.VS = {vs->GetBufferPointer(), vs->GetBufferSize()}; d.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
    d.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    d.SampleMask = 0xFFFFFFFF;
    d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1; d.RTVFormats[0] = MV_FORMAT; d.SampleDesc.Count = 1;
    if (FAILED(g_dev->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&g_pso)))) return fail("the pipeline was refused");
    vs->Release(); ps->Release();

    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.NumDescriptors = 2; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(g_dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&g_srv_heap)))) return fail("no descriptor heap");
    D3D12_DESCRIPTOR_HEAP_DESC rd{}; rd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; rd.NumDescriptors = 1;
    if (FAILED(g_dev->CreateDescriptorHeap(&rd, IID_PPV_ARGS(&g_rtv_heap)))) return fail("no target heap");
    g_srv_size = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    return true;
}

// our own picture, the size of the one the call carries
bool make_target(const D3D12_RESOURCE_DESC& like) {
    if (g_target != nullptr && g_desc.Width == like.Width && g_desc.Height == like.Height) return true;
    if (g_target != nullptr) { g_target->Release(); g_target = nullptr; }
    D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC d = like;
    d.Format = MV_FORMAT; d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET; d.MipLevels = 1; d.Alignment = 0; d.DepthOrArraySize = 1;
    if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&g_target)))) return fail("our own picture could not be made");
    g_desc = d;
    D3D12_RENDER_TARGET_VIEW_DESC rv{}; rv.Format = MV_FORMAT; rv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    g_dev->CreateRenderTargetView(g_target, &rv, g_rtv_heap->GetCPUDescriptorHandleForHeapStart());
    return true;
}

void srv(ID3D12Resource* r, int slot) {
    D3D12_SHADER_RESOURCE_VIEW_DESC v{};
    v.Format = view_format(r->GetDesc().Format); v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; v.Texture2D.MipLevels = 1;
    D3D12_CPU_DESCRIPTOR_HANDLE h = g_srv_heap->GetCPUDescriptorHandleForHeapStart(); h.ptr += (SIZE_T)slot * g_srv_size;
    g_dev->CreateShaderResourceView(r, &v, h);
}

constexpr D3D12_RESOURCE_STATES PIXEL_READ = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
} // namespace

void set_mode(int mode) { g_mode.store(mode); }
void set_near(float metres) { g_near.store(metres); }
void set_bar(float hand_bar, float first, float grow_per_m, float cap) { g_bar.store(hand_bar); g_first.store(first); g_grow.store(grow_per_m); g_cap.store(cap); }

bool before_warp(ID3D12GraphicsCommandList* list, const Tex& mv, const Tex& depth, const Tex& velocity, const float* src_w2v, const float* src_v2c, int eye) {
    // the drawn eye's view of this call is kept whatever the mode, and its view of the time before (two calls back) worked into `cam`
    ++g_call;
    float cam[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
    bool cam_ok = false;
    if (eye >= 0 && eye <= 1 && src_w2v != nullptr && src_v2c != nullptr) {
        Seen& s = g_seen[eye];
        if (s.have && s.call + 2 == g_call) {
            float v2w[16]{};   // the inverse of an affine view matrix: the rotation turned over, the shift carried back
            for (int r = 0; r < 3; ++r) for (int col = 0; col < 3; ++col) v2w[col * 4 + r] = at(src_w2v, col, r);
            for (int r = 0; r < 3; ++r) v2w[3 * 4 + r] = -(at(src_w2v, 0, r) * at(src_w2v, 0, 3) + at(src_w2v, 1, r) * at(src_w2v, 1, 3) + at(src_w2v, 2, r) * at(src_w2v, 2, 3));
            v2w[15] = 1.0f;
            float a[16]{}, m[16]{};
            for (int col = 0; col < 4; ++col) for (int r = 0; r < 4; ++r) for (int q = 0; q < 4; ++q) a[col * 4 + r] += at(s.w2v, r, q) * v2w[col * 4 + q];
            for (int col = 0; col < 4; ++col) for (int r = 0; r < 4; ++r) for (int q = 0; q < 4; ++q) m[col * 4 + r] += at(s.v2c, r, q) * a[col * 4 + q];
            const int rows[3] = {0, 1, 3};
            for (int i = 0; i < 3; ++i) for (int col = 0; col < 4; ++col) cam[i * 4 + col] = at(m, rows[i], col);
            cam_ok = true;
        }
        s.have = true; s.call = g_call;
        std::memcpy(s.w2v, src_w2v, sizeof(s.w2v)); std::memcpy(s.v2c, src_v2c, sizeof(s.v2c));
    }
    const int mode = g_mode.load();
    if (mode <= 0 || g_failed.load()) return false;
    if (list == nullptr || mv.r == nullptr || depth.r == nullptr || src_v2c == nullptr) { g_left.fetch_add(1); return false; }
    if (mode >= 3 && velocity.r == nullptr) { g_left.fetch_add(1); return false; }   // no velocity picture this call (the ghosting fix is not on yet): the call is left as it was
    const D3D12_RESOURCE_DESC md = mv.r->GetDesc();
    if (md.Format != MV_FORMAT || md.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || md.SampleDesc.Count != 1) { fail("the call's motion-vector picture is not the 16-bit two-number picture expected"); return false; }
    if (!make_basics(list) || !make_target(md)) return false;
    float line = 0.0f, sign = 1.0f;
    if (!depth_line(src_v2c, g_near.load(), line, sign)) { g_left.fetch_add(1); return false; }

    // a picture is read only in a state the pixel program may read it in; put back afterwards
    const auto ds = (D3D12_RESOURCE_STATES)depth.state, vs = (D3D12_RESOURCE_STATES)velocity.state, ms = (D3D12_RESOURCE_STATES)mv.state;
    const bool depth_ok = (ds & PIXEL_READ) != 0, vel_ok = velocity.r == nullptr || (vs & PIXEL_READ) != 0;
    ID3D12Resource* vel = velocity.r != nullptr ? velocity.r : depth.r;
    if (!depth_ok) transition(list, depth.r, ds, PIXEL_READ);
    if (!vel_ok) transition(list, velocity.r, vs, PIXEL_READ);
    srv(depth.r, 0); srv(vel, 1);

    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = g_rtv_heap->GetCPUDescriptorHandleForHeapStart();
    const D3D12_VIEWPORT vp{0.0f, 0.0f, (float)g_desc.Width, (float)g_desc.Height, 0.0f, 1.0f};
    const D3D12_RECT all{0, 0, (LONG)g_desc.Width, (LONG)g_desc.Height};
    if (mode == 4 && !cam_ok) g_no_before.fetch_add(1);
    const float* p = src_v2c;
    const float k[CONSTANTS] = {line, sign, (float)mode, g_near.load(),
                                at(p, 0, 0), at(p, 0, 2), at(p, 1, 1), at(p, 1, 2), at(p, 2, 2), at(p, 2, 3), at(p, 3, 2), at(p, 3, 3),
                                cam[0], cam[1], cam[2], cam[3], cam[4], cam[5], cam[6], cam[7], cam[8], cam[9], cam[10], cam[11],
                                g_bar.load(), g_grow.load(), g_cap.load(), cam_ok ? 1.0f : 0.0f,
                                g_first.load(), 0.0f, 0.0f, 0.0f};
    list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    list->RSSetViewports(1, &vp); list->RSSetScissorRects(1, &all);
    list->SetPipelineState(g_pso); list->SetGraphicsRootSignature(g_root);
    list->SetDescriptorHeaps(1, &g_srv_heap);
    list->SetGraphicsRootDescriptorTable(0, g_srv_heap->GetGPUDescriptorHandleForHeapStart());
    list->SetGraphicsRoot32BitConstants(1, CONSTANTS, k, 0);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3, 1, 0, 0);
    if (!depth_ok) transition(list, depth.r, PIXEL_READ, ds);
    if (!vel_ok) transition(list, velocity.r, PIXEL_READ, vs);

    // over the picture the call carries
    transition(list, g_target, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition(list, mv.r, ms, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = mv.r; dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = g_target; src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    transition(list, mv.r, D3D12_RESOURCE_STATE_COPY_DEST, ms);
    transition(list, g_target, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    g_done.fetch_add(1);
    return true;
}

void report() {
    static bool said_fail = false;
    if (g_failed.load() && !said_fail) { said_fail = true; LOGW("%s ownmask: off for this run: %s", TAG, g_why.load() != nullptr ? g_why.load() : "?"); }
    const int d = g_done.exchange(0), s = g_left.exchange(0), nb = g_no_before.exchange(0);
    if (d > 0 || s > 0) LOGI("%s ownmask: %d warp calls made with our own what-moves picture (mode %d, near line %.2f m, far bar %.4f x %.1f growing %.2f a metre to at most %.1f times, %llu x %u), %d left as they were, %d of mode 4 by the hard line (no earlier view of that eye)", TAG, d, g_mode.load(), g_near.load(),
                             g_bar.load(), g_first.load(), g_grow.load(), g_cap.load(), (unsigned long long)g_desc.Width, (unsigned)g_desc.Height, s, nb);
}

} // namespace sh2vr::ownmask
