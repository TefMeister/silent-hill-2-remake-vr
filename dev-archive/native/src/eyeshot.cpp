// eyeshot.cpp -- see eyeshot.h.
#include "eyeshot.h"

#include <windows.h>

#include <d3d12.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "common.h"
#include "settings.h"

namespace sh2vr::eyeshot {

namespace {
constexpr int WAIT_CALLS = 6;                                  // the read-back is opened this many DLSS calls after the copy
constexpr DXGI_FORMAT OUT_FORMAT = DXGI_FORMAT_R8G8B8A8_UNORM;
const char* SHADER = R"(
Texture2D tColor : register(t0);
SamplerState sLin : register(s0);
cbuffer C : register(b0) { float4 k; }   // k.x: brightness multiplier
struct V { float4 p : SV_Position; float2 uv : TEXCOORD0; };
V vs(uint id : SV_VertexID) {
    V o; o.uv = float2((id << 1) & 2, id & 2); o.p = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1); return o;
}
float4 ps(V i) : SV_Target {
    float3 c = max(tColor.SampleLevel(sLin, i.uv, 0).rgb, 0) * k.x;
    if (any(isnan(c)) || any(isinf(c))) return float4(1, 0, 1, 1);   // a broken number shows as plain magenta
    c = c / (1 + c);
    return float4(pow(c, 1.0 / 2.2), 1);
}
)";

std::atomic<bool> g_armed{false};
std::atomic<float> g_gain{1.0f};
std::atomic<bool> g_failed{false};
std::atomic<bool> g_want_out{false};                            // SH2-170: the ask file says "out": the FINISHED picture (after DLSS), full size

// the render thread's own
ID3D12Device* g_dev = nullptr;
ID3D12RootSignature* g_root = nullptr;
ID3D12PipelineState* g_pso = nullptr;
ID3D12DescriptorHeap* g_srv_heap = nullptr; ID3D12DescriptorHeap* g_rtv_heap = nullptr;
ID3D12Resource* g_target = nullptr; ID3D12Resource* g_back = nullptr;
D3D12_PLACED_SUBRESOURCE_FOOTPRINT g_foot{};
UINT g_w = 0, g_h = 0;
int g_parts = 0;                                               // which eyes' parts are drawn into our picture so far: 1 left, 2 right
int g_wait = -1;                                               // calls left before the read-back is opened; -1 = none pending
UINT64 g_src_w = 0; UINT g_src_h = 0; int g_src_format = 0;

bool fail(const char* why) { g_failed.store(true); LOGW("%s eyeshot: off for this run: %s", TAG, why); return false; }

DXGI_FORMAT view_format(DXGI_FORMAT f) {
    switch (f) {
    case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS: return DXGI_FORMAT_R10G10B10A2_UNORM;
    case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_R32G32B32A32_TYPELESS: return DXGI_FORMAT_R32G32B32A32_FLOAT;
    default: return f;
    }
}

void transition(ID3D12GraphicsCommandList* l, ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
    D3D12_RESOURCE_BARRIER b{};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r; b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = from; b.Transition.StateAfter = to;
    l->ResourceBarrier(1, &b);
}

bool make_basics(ID3D12GraphicsCommandList* list) {
    if (g_dev != nullptr) return true;
    if (FAILED(list->GetDevice(IID_PPV_ARGS(&g_dev)))) return fail("no device from the command list");
    ID3DBlob* vs = nullptr; ID3DBlob* ps = nullptr; ID3DBlob* err = nullptr;
    if (FAILED(D3DCompile(SHADER, std::strlen(SHADER), "eyeshot", nullptr, nullptr, "vs", "vs_5_0", 0, 0, &vs, &err))) return fail("the vertex program did not compile");
    if (FAILED(D3DCompile(SHADER, std::strlen(SHADER), "eyeshot", nullptr, nullptr, "ps", "ps_5_0", 0, 0, &ps, &err))) return fail("the pixel program did not compile");
    D3D12_DESCRIPTOR_RANGE range{}; range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; range.NumDescriptors = 1;
    D3D12_ROOT_PARAMETER rp[2]{};
    rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[0].DescriptorTable.NumDescriptorRanges = 1; rp[0].DescriptorTable.pDescriptorRanges = &range;
    rp[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; rp[1].Constants.Num32BitValues = 4; rp[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_STATIC_SAMPLER_DESC samp{};
    samp.Filter = D3D12_FILTER_MIN_MAG_LINEAR_MIP_POINT;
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
    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.NumDescriptors = 1; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(g_dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&g_srv_heap)))) return fail("no descriptor heap");
    D3D12_DESCRIPTOR_HEAP_DESC rd{}; rd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; rd.NumDescriptors = 1;
    if (FAILED(g_dev->CreateDescriptorHeap(&rd, IID_PPV_ARGS(&g_rtv_heap)))) return fail("no target heap");
    return true;
}

// our half-size picture and its read-back buffer, made again when the game's picture changes its size
bool make_pictures(UINT w, UINT h) {
    if (g_target != nullptr && w == g_w && h == g_h) return true;
    if (g_target != nullptr) { g_target->Release(); g_target = nullptr; }
    if (g_back != nullptr) { g_back->Release(); g_back = nullptr; }
    g_wait = -1;
    D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC t{};
    t.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; t.Width = w; t.Height = h; t.DepthOrArraySize = 1; t.MipLevels = 1;
    t.Format = OUT_FORMAT; t.SampleDesc.Count = 1; t.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    if (FAILED(g_dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &t, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&g_target)))) return fail("no picture to draw into");
    D3D12_RENDER_TARGET_VIEW_DESC rv{}; rv.Format = OUT_FORMAT; rv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
    g_dev->CreateRenderTargetView(g_target, &rv, g_rtv_heap->GetCPUDescriptorHandleForHeapStart());
    UINT64 total = 0;
    g_dev->GetCopyableFootprints(&t, 0, 1, 0, &g_foot, nullptr, nullptr, &total);
    D3D12_HEAP_PROPERTIES rb{}; rb.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC b{};
    b.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; b.Width = total; b.Height = 1; b.DepthOrArraySize = 1; b.MipLevels = 1;
    b.SampleDesc.Count = 1; b.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(g_dev->CreateCommittedResource(&rb, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&g_back)))) return fail("no read-back buffer");
    g_w = w; g_h = h;
    return true;
}

std::wstring in_profile(const wchar_t* name) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name; }

void write_out() {
    void* p = nullptr;
    if (FAILED(g_back->Map(0, nullptr, &p)) || p == nullptr) { LOGW("%s eyeshot: the read-back buffer could not be opened", TAG); return; }
    const UINT row = (g_w * 3 + 3) & ~3u;
    std::vector<uint8_t> out((size_t)row * g_h);
    double sum[3] = {0, 0, 0};
    for (UINT y = 0; y < g_h; ++y) {
        const uint8_t* src = (const uint8_t*)p + (size_t)y * g_foot.Footprint.RowPitch;
        uint8_t* dst = out.data() + (size_t)(g_h - 1 - y) * row;   // a BMP is stored bottom row first
        for (UINT x = 0; x < g_w; ++x) {
            dst[x * 3 + 0] = src[x * 4 + 2]; dst[x * 3 + 1] = src[x * 4 + 1]; dst[x * 3 + 2] = src[x * 4 + 0];
            sum[0] += src[x * 4]; sum[1] += src[x * 4 + 1]; sum[2] += src[x * 4 + 2];
        }
    }
    const D3D12_RANGE none{0, 0};
    g_back->Unmap(0, &none);
    BITMAPFILEHEADER fh{}; BITMAPINFOHEADER ih{};
    fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + (DWORD)out.size();
    ih.biSize = sizeof ih; ih.biWidth = (LONG)g_w; ih.biHeight = (LONG)g_h; ih.biPlanes = 1; ih.biBitCount = 24; ih.biSizeImage = (DWORD)out.size();
    const std::wstring tmp = in_profile(L"sh2vr_eyeshot.tmp"), path = in_profile(L"sh2vr_eyeshot.bmp");
    FILE* f = nullptr;
    if (_wfopen_s(&f, tmp.c_str(), L"wb") != 0 || f == nullptr) { LOGW("%s eyeshot: the picture file could not be opened", TAG); return; }
    std::fwrite(&fh, sizeof fh, 1, f); std::fwrite(&ih, sizeof ih, 1, f); std::fwrite(out.data(), 1, out.size(), f);
    std::fclose(f);
    MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);   // whole or not at all: a reader never sees half a picture
    const double n = (double)g_w * g_h;
    LOGI("%s eyeshot: saved sh2vr_eyeshot.bmp, %u x %u (the game's picture: %llu x %u, kind %d), mean red %.0f green %.0f blue %.0f of 255",
         TAG, g_w, g_h, (unsigned long long)g_src_w, g_src_h, g_src_format, sum[0] / n, sum[1] / n, sum[2] / n);
}
} // namespace

bool tick(float delta) {
    static float acc = 1.0f;
    static bool exists = false;
    acc += delta;
    if (acc < 0.25f) return exists;
    acc = 0.0f;
    WIN32_FILE_ATTRIBUTE_DATA a{};
    exists = GetFileAttributesExW(in_profile(L"sh2vr_eyeshot.txt").c_str(), GetFileExInfoStandard, &a) != 0;
    if (!exists) return false;
    static ULONGLONG last_write = 0;
    const ULONGLONG w = ((ULONGLONG)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime;
    if (w == last_write) return true;
    last_write = w;
    float gain = 1.0f; FILE* f = nullptr; bool out = false;
    if (_wfopen_s(&f, in_profile(L"sh2vr_eyeshot.txt").c_str(), L"r") == 0 && f != nullptr) {
        float v = 0; if (fscanf_s(f, "%f", &v) == 1 && v > 0.0f && v < 1000.0f) gain = v;
        char word[8] = {0}; if (fscanf_s(f, "%7s", word, (unsigned)sizeof word) == 1 && std::strcmp(word, "out") == 0) out = true;
        std::fclose(f); }
    g_gain.store(gain); g_want_out.store(out); g_armed.store(true);
    return true;
}

void on_evaluate(ID3D12GraphicsCommandList* list, ID3D12Resource* color, unsigned base_x, unsigned base_y, unsigned part_w, unsigned part_h, ID3D12Resource* output) {
    if (g_failed.load(std::memory_order_relaxed)) return;
    if (g_wait >= 0 && g_wait-- == 0) { g_wait = -1; write_out(); }
    if (!g_armed.load(std::memory_order_relaxed) || g_wait >= 0 || list == nullptr || color == nullptr) return;
    // SH2-170 (2026-12-27): "out" = the picture DLSS hands back, both eyes, FULL size. Each eye's call writes its own half
    // of the same double-wide picture, so at the LEFT eye's call the whole picture of the frame before is still in it.
    // DLSS wants its output in the unordered-access state: switched to readable for our one draw, and back.
    const bool out = g_want_out.load(std::memory_order_relaxed);
    if (out) {
        if (output == nullptr) { g_armed.store(false); LOGW("%s eyeshot: no output picture in this DLSS call", TAG); return; }
        if (base_x > 0) return;   // wait for a left-eye call
        color = output; base_x = base_y = part_w = part_h = 0; g_parts = 0;
    }
    const D3D12_RESOURCE_DESC d = color->GetDesc();
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d.SampleDesc.Count != 1) return;
    if (d.Width < 1500) return;   // not the double-wide picture of both eyes (a small render of the game's own): wait for the next call. 2026-12-22: was 2000, which shut out the pretend headset's 1672-wide picture
    if (part_w == 0 || part_h == 0) { part_w = (unsigned)d.Width; part_h = d.Height; base_x = base_y = 0; }
    const int part = base_x > 0 ? 2 : 1;
    if ((g_parts & part) != 0) return;   // this eye is in already: wait for the other eye's call
    const unsigned div = out ? 1u : 2u;   // the drawn picture at half size, the finished one whole
    if (!make_basics(list) || !make_pictures((UINT)(d.Width / div), d.Height / div)) { g_armed.store(false); return; }
    if (out) transition(list, color, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    g_src_w = d.Width; g_src_h = d.Height; g_src_format = (int)d.Format;

    D3D12_SHADER_RESOURCE_VIEW_DESC v{};
    v.Format = view_format(d.Format); v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; v.Texture2D.MipLevels = 1;
    g_dev->CreateShaderResourceView(color, &v, g_srv_heap->GetCPUDescriptorHandleForHeapStart());
    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = g_rtv_heap->GetCPUDescriptorHandleForHeapStart();
    const D3D12_VIEWPORT vp{0.0f, 0.0f, (float)g_w, (float)g_h, 0.0f, 1.0f};
    const D3D12_RECT all{(LONG)(base_x / div), (LONG)(base_y / div), (LONG)((base_x + part_w) / div), (LONG)((base_y + part_h) / div)};   // only this call's own part
    const float k[4] = {g_gain.load(), 0.0f, 0.0f, 0.0f};
    list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    if (g_parts == 0) { const float black[4] = {0, 0, 0, 1}; list->ClearRenderTargetView(rtv, black, 0, nullptr); }
    list->RSSetViewports(1, &vp); list->RSSetScissorRects(1, &all);
    list->SetPipelineState(g_pso); list->SetGraphicsRootSignature(g_root);
    list->SetDescriptorHeaps(1, &g_srv_heap);
    list->SetGraphicsRootDescriptorTable(0, g_srv_heap->GetGPUDescriptorHandleForHeapStart());
    list->SetGraphicsRoot32BitConstants(1, 4, k, 0);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3, 1, 0, 0);
    if (out) transition(list, color, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    g_parts |= part;
    if (g_parts != 3 && part_w < (unsigned)d.Width) return;   // the other eye's part comes with its own call
    g_parts = 0; g_armed.store(false);

    transition(list, g_target, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = g_back; dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; dst.PlacedFootprint = g_foot;
    D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = g_target; src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    transition(list, g_target, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    g_wait = WAIT_CALLS;
}

} // namespace sh2vr::eyeshot
