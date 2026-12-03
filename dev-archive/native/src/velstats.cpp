// velstats.cpp -- see velstats.h.
#include "velstats.h"

#include <windows.h>
#include <share.h>

#include <d3d12.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "common.h"
#include "settings.h"

namespace sh2vr::velstats {

namespace {
constexpr int GRID = 8;          // the picture is cut into GRID x GRID blocks, one output pixel each
constexpr int RING = 4;          // read-back buffers: a call's numbers are read three calls later
const char* SHADER = R"(
Texture2D tDepth : register(t0);   // the drawn eye's depth
Texture2D tVel   : register(t1);   // the game's velocity picture for it
Texture2D tMv    : register(t2);   // the motion vectors the call carries
SamplerState sPt : register(s0);
cbuffer C : register(b0) { float4 k; float4 s; }   // k.x: the near line as a depth value, y: which way nearer goes, z: blocks a side; s.xy: a motion vector's pixel -> picture units, s.z: "far longer" (times), s.w: the floor
struct V { float4 p : SV_Position; float2 uv : TEXCOORD0; };
V vs(uint id : SV_VertexID) {
    V o; o.uv = float2((id << 1) & 2, id & 2); o.p = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1); return o;
}
// per block: near pixels drawn as moving; of those, how many have a velocity FAR LONGER than their motion vector
// (+ 4096 x how many far shorter); the summed velocity length (picture units, the picture is 2 wide); the summed
// motion-vector length of the same pixels, in the same units
float4 ps(V i) : SV_Target {
    float2 block = floor(i.p.xy);
    float4 sum = 0;
    for (int y = 0; y < 24; y++) for (int x = 0; x < 24; x++) {
        float2 uv = (block + (float2(x, y) + 0.5) / 24.0) / k.z;
        float d = tDepth.SampleLevel(sPt, uv, 0).r;
        if ((d - k.x) * k.y <= 0) continue;
        float2 e = tVel.SampleLevel(sPt, uv, 0).rg;
        if (e.r < 0.01) continue;
        float2 v = e * 4.008 - 2.004; v = v * abs(v) * 0.5;
        float lv = length(v), lm = length(tMv.SampleLevel(sPt, uv, 0).rg * s.xy);
        sum.x += 1; sum.z += lv; sum.w += lm;
        if (lv > lm * s.z + s.w) sum.y += 1;
        else if (lm > lv * s.z + s.w) sum.y += 4096;
    }
    return sum;
}
)";

// THE CANDIDATE FIX (file value 2): a copy of the velocity picture in which a near pixel whose velocity is far longer
// than its motion vector says is cut back to the motion vector's length (its own direction kept). Everything else
// is copied as it is. The warp is handed the copy for this one call.
const char* FIX_SHADER = R"(
Texture2D tDepth : register(t0);
Texture2D tVel   : register(t1);
Texture2D tMv    : register(t2);
SamplerState sPt : register(s0);
cbuffer C : register(b0) { float4 k; float4 s; }
struct V { float4 p : SV_Position; float2 uv : TEXCOORD0; };
V vs(uint id : SV_VertexID) {
    V o; o.uv = float2((id << 1) & 2, id & 2); o.p = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1); return o;
}
float4 ps(V i) : SV_Target {
    float4 e = tVel.SampleLevel(sPt, i.uv, 0);
    if (e.r < 0.01) return e;
    float d = tDepth.SampleLevel(sPt, i.uv, 0).r;
    if ((d - k.x) * k.y <= 0) return e;
    float2 v = e.rg * 4.008 - 2.004; v = v * abs(v) * 0.5;
    float lv = length(v), lm = length(tMv.SampleLevel(sPt, i.uv, 0).rg * s.xy);
    if (lv <= lm * s.z + s.w) return e;
    v *= lm / lv;
    float2 u = sign(v) * sqrt(2 * abs(v));
    e.rg = (u + 2.004) / 4.008;
    return e;
}
)";

std::atomic<bool> g_on{false};
std::atomic<bool> g_fix{false};
std::atomic<int> g_fixed{0};
std::atomic<bool> g_failed{false};
float g_timer = 1.0f;

// the render thread's own
ID3D12Device* g_dev = nullptr;
ID3D12RootSignature* g_root = nullptr;
ID3D12PipelineState* g_pso = nullptr;
ID3D12DescriptorHeap* g_srv_heap = nullptr; ID3D12DescriptorHeap* g_rtv_heap = nullptr;
UINT g_srv_size = 0;
ID3D12Resource* g_target = nullptr;
ID3D12PipelineState* g_fix_pso = nullptr; ID3D12Resource* g_fix_target = nullptr; ID3D12DescriptorHeap* g_fix_rtv = nullptr;
D3D12_RESOURCE_DESC g_fix_desc{};
bool g_fix_failed = false;
ID3D12Resource* g_back[RING]{};
D3D12_PLACED_SUBRESOURCE_FOOTPRINT g_foot{};
struct Meta { bool used = false; unsigned call = 0; int eye = 0, mode = 0; double ms = 0; };
Meta g_meta[RING];
unsigned g_call = 0;
FILE* g_out = nullptr;
bool g_map_said = false;
constexpr DXGI_FORMAT OUT_FORMAT = DXGI_FORMAT_R32G32B32A32_FLOAT;

bool fail(const char* why) { g_failed.store(true); LOGW("%s velstats: off for this run: %s", TAG, why); return false; }

DXGI_FORMAT view_format(DXGI_FORMAT f) {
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

float at(const float* m, int row, int col) { return m[col * 4 + row]; }
bool depth_line(const float* v2c, float metres, float& line, float& sign) {   // as ownmask.cpp's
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

bool make(ID3D12GraphicsCommandList* list) {
    if (g_dev != nullptr) return true;
    if (FAILED(list->GetDevice(IID_PPV_ARGS(&g_dev)))) return fail("no device from the command list");
    ID3DBlob* vs = nullptr; ID3DBlob* ps = nullptr; ID3DBlob* err = nullptr;
    if (FAILED(D3DCompile(SHADER, std::strlen(SHADER), "velstats", nullptr, nullptr, "vs", "vs_5_0", 0, 0, &vs, &err))) return fail("the vertex program did not compile");
    if (FAILED(D3DCompile(SHADER, std::strlen(SHADER), "velstats", nullptr, nullptr, "ps", "ps_5_0", 0, 0, &ps, &err))) return fail("the pixel program did not compile");
    D3D12_DESCRIPTOR_RANGE range{}; range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; range.NumDescriptors = 3;
    D3D12_ROOT_PARAMETER rp[2]{};
    rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[0].DescriptorTable.NumDescriptorRanges = 1; rp[0].DescriptorTable.pDescriptorRanges = &range;
    rp[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; rp[1].Constants.Num32BitValues = 8; rp[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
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
    d.NumRenderTargets = 1; d.RTVFormats[0] = OUT_FORMAT; d.SampleDesc.Count = 1;
    if (FAILED(g_dev->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&g_pso)))) return fail("the pipeline was refused");
    vs->Release(); ps->Release();
    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.NumDescriptors = 3; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(g_dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&g_srv_heap)))) return fail("no descriptor heap");
    D3D12_DESCRIPTOR_HEAP_DESC rd{}; rd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; rd.NumDescriptors = 1;
    if (FAILED(g_dev->CreateDescriptorHeap(&rd, IID_PPV_ARGS(&g_rtv_heap)))) return fail("no target heap");
    g_srv_size = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC t{};
    t.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; t.Width = GRID; t.Height = GRID; t.DepthOrArraySize = 1; t.MipLevels = 1;
    t.Format = OUT_FORMAT; t.SampleDesc.Count = 1; t.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&g_target)))) return fail("no target");
    D3D12_RENDER_TARGET_VIEW_DESC rv{}; rv.Format = OUT_FORMAT; rv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    g_dev->CreateRenderTargetView(g_target, &rv, g_rtv_heap->GetCPUDescriptorHandleForHeapStart());
    UINT64 total = 0;
    g_dev->GetCopyableFootprints(&t, 0, 1, 0, &g_foot, nullptr, nullptr, &total);
    D3D12_HEAP_PROPERTIES rb{}; rb.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC b{};
    b.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; b.Width = total; b.Height = 1; b.DepthOrArraySize = 1; b.MipLevels = 1;
    b.SampleDesc.Count = 1; b.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    for (auto& r : g_back)
        if (FAILED(g_dev->CreateCommittedResource(&rb, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&r)))) return fail("no read-back buffer");

    const std::wstring path = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_velstats.tsv";
    g_out = _wfsopen(path.c_str(), L"w", _SH_DENYNO);   // others may read it while the game runs
    if (g_out == nullptr) return fail("the table could not be opened");
    std::fprintf(g_out, "call\tms\teye\tmode\tnear_moving\tvel_far_longer\tvel_far_shorter\tvel_sum\tmv_sum\tblocks_moving\tworst_block_vel_per_px\n"); std::fflush(g_out);
    LOGI("%s velstats: the probe is on, writing sh2vr_velstats.tsv", TAG);
    return true;
}

void srv(ID3D12Resource* r, int slot) {
    D3D12_SHADER_RESOURCE_VIEW_DESC v{};
    v.Format = view_format(r->GetDesc().Format); v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; v.Texture2D.MipLevels = 1;
    D3D12_CPU_DESCRIPTOR_HANDLE h = g_srv_heap->GetCPUDescriptorHandleForHeapStart(); h.ptr += (SIZE_T)slot * g_srv_size;
    g_dev->CreateShaderResourceView(r, &v, h);
}

// the numbers of the call three calls back: they have long been drawn
void read(int slot) {
    Meta& m = g_meta[slot];
    if (!m.used) return;
    m.used = false;
    void* p = nullptr;   // the whole buffer (a range ending past it, rows times row pitch, was refused: the last row is not padded)
    if (FAILED(g_back[slot]->Map(0, nullptr, &p)) || p == nullptr) { if (!g_map_said) { g_map_said = true; LOGW("%s velstats: a read-back buffer could not be opened", TAG); } return; }
    double a = 0, b = 0, b2 = 0, c = 0, d = 0, worst = 0; int blocks = 0;
    for (int y = 0; y < GRID; ++y) {
        const float* row = (const float*)((const uint8_t*)p + (size_t)y * g_foot.Footprint.RowPitch);
        for (int x = 0; x < GRID; ++x) {
            const float* q = row + x * 4;
            a += q[0]; b += std::fmod((double)q[1], 4096.0); b2 += std::floor((double)q[1] / 4096.0); c += q[2]; d += q[3];
            if (q[0] >= 8.0f) { ++blocks; const double per = q[2] / q[0]; if (per > worst) worst = per; }
        }
    }
    const D3D12_RANGE none{0, 0};
    g_back[slot]->Unmap(0, &none);
    std::fprintf(g_out, "%u\t%.1f\t%d\t%d\t%.0f\t%.0f\t%.0f\t%.5f\t%.5f\t%d\t%.6f\n", m.call, m.ms, m.eye, m.mode, a, b, b2, c, d, blocks, worst);
    if ((m.call & 127) == 0) std::fflush(g_out);
}

constexpr D3D12_RESOURCE_STATES PIXEL_READ = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
} // namespace

void tick(float delta) {
    g_timer += delta;
    if (g_timer < 1.0f) return;
    g_timer = 0.0f;
    const std::wstring path = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_velstats.txt";
    bool on = false; FILE* f = nullptr;
    bool fix = false;
    if (_wfopen_s(&f, path.c_str(), L"r") == 0 && f != nullptr) { int v = 0; if (fscanf_s(f, "%d", &v) == 1) { on = v == 1 || v == 2; fix = v == 2; } std::fclose(f); }
    if (fix != g_fix.load()) LOGI("%s velstats: the velocity fix for the warp (a near pixel's velocity cut back to its motion vector's length) is %s", TAG, fix ? "ON" : "off");
    g_on.store(on); g_fix.store(fix);
    static float report = 0.0f; report += 1.0f;
    if (report >= 10.0f) { report = 0.0f; const int n = g_fixed.exchange(0); if (n > 0) LOGI("%s velstats: %d warp calls were handed the corrected velocity picture", TAG, n); }
}

void before_warp(ID3D12GraphicsCommandList* list, const ownmask::Tex& mv, const ownmask::Tex& depth, const ownmask::Tex& velocity, const float* src_v2c, int eye, int mode) {
    if (!g_on.load() || g_failed.load()) return;
    if (list == nullptr || mv.r == nullptr || depth.r == nullptr || velocity.r == nullptr || src_v2c == nullptr) return;
    if (!make(list)) return;
    float line = 0.0f, sign = 1.0f;
    if (!depth_line(src_v2c, settings::OWNMASK_NEAR_M, line, sign)) return;
    const int slot = (int)(g_call % RING);
    read((slot + 1) % RING);

    const auto ds = (D3D12_RESOURCE_STATES)depth.state, vs = (D3D12_RESOURCE_STATES)velocity.state, ms = (D3D12_RESOURCE_STATES)mv.state;
    const bool d_ok = (ds & PIXEL_READ) != 0, v_ok = (vs & PIXEL_READ) != 0, m_ok = (ms & PIXEL_READ) != 0;
    if (!d_ok) transition(list, depth.r, ds, PIXEL_READ);
    if (!v_ok) transition(list, velocity.r, vs, PIXEL_READ);
    if (!m_ok) transition(list, mv.r, ms, PIXEL_READ);
    srv(depth.r, 0); srv(velocity.r, 1); srv(mv.r, 2);
    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = g_rtv_heap->GetCPUDescriptorHandleForHeapStart();
    const D3D12_VIEWPORT vp{0.0f, 0.0f, (float)GRID, (float)GRID, 0.0f, 1.0f};
    const D3D12_RECT all{0, 0, GRID, GRID};
    const D3D12_RESOURCE_DESC mvd = mv.r->GetDesc();
    const float k[8] = {line, sign, (float)GRID, 0.0f, 2.0f / (float)mvd.Width, 2.0f / (float)mvd.Height, settings::VELFIX_TIMES, settings::VELFIX_FLOOR};
    list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    list->RSSetViewports(1, &vp); list->RSSetScissorRects(1, &all);
    list->SetPipelineState(g_pso); list->SetGraphicsRootSignature(g_root);
    list->SetDescriptorHeaps(1, &g_srv_heap);
    list->SetGraphicsRootDescriptorTable(0, g_srv_heap->GetGPUDescriptorHandleForHeapStart());
    list->SetGraphicsRoot32BitConstants(1, 8, k, 0);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3, 1, 0, 0);
    if (!d_ok) transition(list, depth.r, PIXEL_READ, ds);
    if (!v_ok) transition(list, velocity.r, PIXEL_READ, vs);
    if (!m_ok) transition(list, mv.r, PIXEL_READ, ms);

    transition(list, g_target, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = g_back[slot]; dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; dst.PlacedFootprint = g_foot;
    D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = g_target; src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    transition(list, g_target, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

    FILETIME ft{}; GetSystemTimePreciseAsFileTime(&ft);   // the clock a recording script can read too (milliseconds since 1970)
    const unsigned long long t100 = ((unsigned long long)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    g_meta[slot] = {true, g_call, eye, mode, (double)(t100 - 116444736000000000ULL) / 10000.0};
    ++g_call;
}

// The corrected copy of the velocity picture for this call, or null (the fix is off, or it could not be made).
ID3D12Resource* fixed_velocity(ID3D12GraphicsCommandList* list, const ownmask::Tex& mv, const ownmask::Tex& depth, const ownmask::Tex& velocity, const float* src_v2c) {
    if (!g_fix.load() || g_failed.load() || g_fix_failed || g_dev == nullptr) return nullptr;   // the probe's pass makes the basics first
    if (list == nullptr || mv.r == nullptr || depth.r == nullptr || velocity.r == nullptr || src_v2c == nullptr) return nullptr;
    const D3D12_RESOURCE_DESC vd = velocity.r->GetDesc();
    if (vd.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || vd.SampleDesc.Count != 1) return nullptr;
    const DXGI_FORMAT fmt = view_format(vd.Format);
    if (g_fix_target == nullptr || g_fix_desc.Width != vd.Width || g_fix_desc.Height != vd.Height || g_fix_desc.Format != fmt) {
        if (g_fix_target != nullptr) { g_fix_failed = true; LOGW("%s velstats: the velocity picture changed its size or kind, the fix stays off for this run", TAG); return nullptr; }
        ID3DBlob* vs = nullptr; ID3DBlob* ps = nullptr; ID3DBlob* err = nullptr;
        if (FAILED(D3DCompile(FIX_SHADER, std::strlen(FIX_SHADER), "velfix", nullptr, nullptr, "vs", "vs_5_0", 0, 0, &vs, &err)) ||
            FAILED(D3DCompile(FIX_SHADER, std::strlen(FIX_SHADER), "velfix", nullptr, nullptr, "ps", "ps_5_0", 0, 0, &ps, &err))) { g_fix_failed = true; LOGW("%s velstats: the fix's program did not compile", TAG); return nullptr; }
        D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};
        d.pRootSignature = g_root;
        d.VS = {vs->GetBufferPointer(), vs->GetBufferSize()}; d.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
        d.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        d.SampleMask = 0xFFFFFFFF;
        d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        d.NumRenderTargets = 1; d.RTVFormats[0] = fmt; d.SampleDesc.Count = 1;
        D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC t = vd; t.Format = fmt; t.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET; t.MipLevels = 1; t.Alignment = 0; t.DepthOrArraySize = 1;
        D3D12_DESCRIPTOR_HEAP_DESC rd{}; rd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; rd.NumDescriptors = 1;
        if (FAILED(g_dev->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&g_fix_pso))) ||
            FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, PIXEL_READ, nullptr, IID_PPV_ARGS(&g_fix_target))) ||
            FAILED(g_dev->CreateDescriptorHeap(&rd, IID_PPV_ARGS(&g_fix_rtv)))) { g_fix_failed = true; LOGW("%s velstats: the fix's picture could not be made (the velocity picture's kind is %d)", TAG, (int)fmt); return nullptr; }
        vs->Release(); ps->Release();
        D3D12_RENDER_TARGET_VIEW_DESC rv{}; rv.Format = fmt; rv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        g_dev->CreateRenderTargetView(g_fix_target, &rv, g_fix_rtv->GetCPUDescriptorHandleForHeapStart());
        g_fix_desc = t;
        LOGI("%s velstats: the fix's own velocity picture made, %llu x %u, kind %d", TAG, (unsigned long long)t.Width, (unsigned)t.Height, (int)fmt);
    }
    float line = 0.0f, sign = 1.0f;
    if (!depth_line(src_v2c, settings::OWNMASK_NEAR_M, line, sign)) return nullptr;
    const auto ds = (D3D12_RESOURCE_STATES)depth.state, vs_ = (D3D12_RESOURCE_STATES)velocity.state, ms = (D3D12_RESOURCE_STATES)mv.state;
    const bool d_ok = (ds & PIXEL_READ) != 0, v_ok = (vs_ & PIXEL_READ) != 0, m_ok = (ms & PIXEL_READ) != 0;
    if (!d_ok) transition(list, depth.r, ds, PIXEL_READ);
    if (!v_ok) transition(list, velocity.r, vs_, PIXEL_READ);
    if (!m_ok) transition(list, mv.r, ms, PIXEL_READ);
    transition(list, g_fix_target, PIXEL_READ, D3D12_RESOURCE_STATE_RENDER_TARGET);
    srv(depth.r, 0); srv(velocity.r, 1); srv(mv.r, 2);
    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = g_fix_rtv->GetCPUDescriptorHandleForHeapStart();
    const D3D12_VIEWPORT vp{0.0f, 0.0f, (float)g_fix_desc.Width, (float)g_fix_desc.Height, 0.0f, 1.0f};
    const D3D12_RECT all{0, 0, (LONG)g_fix_desc.Width, (LONG)g_fix_desc.Height};
    const D3D12_RESOURCE_DESC mvd = mv.r->GetDesc();
    const float k[8] = {line, sign, (float)GRID, 0.0f, 2.0f / (float)mvd.Width, 2.0f / (float)mvd.Height, settings::VELFIX_TIMES, settings::VELFIX_FLOOR};
    list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    list->RSSetViewports(1, &vp); list->RSSetScissorRects(1, &all);
    list->SetPipelineState(g_fix_pso); list->SetGraphicsRootSignature(g_root);
    list->SetDescriptorHeaps(1, &g_srv_heap);
    list->SetGraphicsRootDescriptorTable(0, g_srv_heap->GetGPUDescriptorHandleForHeapStart());
    list->SetGraphicsRoot32BitConstants(1, 8, k, 0);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3, 1, 0, 0);
    transition(list, g_fix_target, D3D12_RESOURCE_STATE_RENDER_TARGET, PIXEL_READ);
    if (!d_ok) transition(list, depth.r, PIXEL_READ, ds);
    if (!v_ok) transition(list, velocity.r, PIXEL_READ, vs_);
    if (!m_ok) transition(list, mv.r, PIXEL_READ, ms);
    g_fixed.fetch_add(1);
    return g_fix_target;
}

} // namespace sh2vr::velstats
