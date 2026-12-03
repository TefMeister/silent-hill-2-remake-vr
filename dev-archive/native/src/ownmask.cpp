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
cbuffer C : register(b0) { float4 k; }   // x: the near line as a depth value, y: which way nearer goes, z: the mode
struct V { float4 p : SV_Position; float2 uv : TEXCOORD0; };
V vs(uint id : SV_VertexID) {
    V o; o.uv = float2((id << 1) & 2, id & 2); o.p = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1); return o;
}
float4 ps(V i) : SV_Target {
    if (k.z < 1.5) return float4(0, 0, 0, 0);            // nothing moves
    if (k.z < 2.5) return float4(1, 0, 0, 0);            // everything moves
    float d = tDepth.SampleLevel(sPt, i.uv, 0).r;
    if ((d - k.x) * k.y <= 0) return float4(0, 0, 0, 0);  // beyond the near line: still, whatever it does
    float e = tVel.SampleLevel(sPt, i.uv, 0).r;
    return e >= 0.01 ? float4(1, 0, 0, 0) : float4(0, 0, 0, 0);   // near, and the game drew it as a moving object
}
)";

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
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; rp[1].Constants.Num32BitValues = 4; rp[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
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

bool before_warp(ID3D12GraphicsCommandList* list, const Tex& mv, const Tex& depth, const Tex& velocity, const float* src_v2c) {
    const int mode = g_mode.load();
    if (mode <= 0 || g_failed.load()) return false;
    if (list == nullptr || mv.r == nullptr || depth.r == nullptr || src_v2c == nullptr) { g_left.fetch_add(1); return false; }
    if (mode == 3 && velocity.r == nullptr) { g_left.fetch_add(1); return false; }   // no velocity picture this call (the ghosting fix is not on yet): the call is left as it was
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
    const float k[4] = {line, sign, (float)mode, 0.0f};
    list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    list->RSSetViewports(1, &vp); list->RSSetScissorRects(1, &all);
    list->SetPipelineState(g_pso); list->SetGraphicsRootSignature(g_root);
    list->SetDescriptorHeaps(1, &g_srv_heap);
    list->SetGraphicsRootDescriptorTable(0, g_srv_heap->GetGPUDescriptorHandleForHeapStart());
    list->SetGraphicsRoot32BitConstants(1, 4, k, 0);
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
    const int d = g_done.exchange(0), s = g_left.exchange(0);
    if (d > 0 || s > 0) LOGI("%s ownmask: %d warp calls made with our own what-moves picture (mode %d, near line %.2f m, %llu x %u), %d left as they were", TAG, d, g_mode.load(), g_near.load(),
                             (unsigned long long)g_desc.Width, (unsigned)g_desc.Height, s);
}

} // namespace sh2vr::ownmask
