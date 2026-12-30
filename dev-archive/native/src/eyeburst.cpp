// eyeburst.cpp -- see eyeburst.h.
#include "eyeburst.h"

#include <windows.h>

#include <d3d12.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>

#include "common.h"
#include "settings.h"

namespace sh2vr::eyeburst {

namespace {
constexpr int MOST = 48, WAIT_CALLS = 8;                        // pictures in one go; left-eye calls between the copy and the reading
constexpr UINT64 MOST_BYTES = 400ull << 20;
const char* SHADER = R"(
Texture2D<float4> tColor : register(t0);
RWByteAddressBuffer oAll : register(u0);
cbuffer C : register(b0) { uint4 box; uint first; float gain; };   // box: x, y, width, height in the finished picture
uint tone(uint2 p) {
    float3 c = max(tColor.Load(int3(p, 0)).rgb, 0) * gain;
    if (any(isnan(c)) || any(isinf(c))) return 255;
    c = pow(c / (1 + c), 1.0 / 2.2);
    return (uint)(saturate(dot(c, float3(0.299, 0.587, 0.114))) * 255 + 0.5);
}
[numthreads(8, 8, 1)]
void cs(uint3 id : SV_DispatchThreadID) {
    const uint x = id.x * 4;
    if (x >= box.z || id.y >= box.w) return;
    uint v = 0;
    for (uint k = 0; k < 4; ++k) v |= tone(box.xy + uint2(x + k, id.y)) << (8 * k);
    oAll.Store(first + id.y * box.z + x, v);
}
)";
struct Consts { UINT box[4]; UINT first; float gain; };
struct Ask { float gain; int n; UINT box[4]; };

std::atomic<bool> g_armed{false}, g_failed{false};
Ask g_ask{};                                                    // written before g_armed goes up, read after it was seen up

// the render thread's own
ID3D12Device* g_dev = nullptr; ID3D12RootSignature* g_root = nullptr; ID3D12PipelineState* g_pso = nullptr; ID3D12DescriptorHeap* g_heap = nullptr;
ID3D12Resource *g_all = nullptr, *g_back = nullptr;
UINT64 g_bytes = 0;
UINT g_step = 0;
int g_taken = 0, g_wait = -1;
Ask g_now{};

bool fail(const char* why) { g_failed.store(true); g_armed.store(false); LOGW("%s eyeburst: off for this run: %s", TAG, why); return false; }
std::wstring in_profile(const wchar_t* name) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name; }

D3D12_RESOURCE_BARRIER change(ID3D12Resource* r, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
    D3D12_RESOURCE_BARRIER b{}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r; b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES; b.Transition.StateBefore = from; b.Transition.StateAfter = to;
    return b;
}

DXGI_FORMAT view_format(DXGI_FORMAT f) {
    switch (f) {
    case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS: return DXGI_FORMAT_R10G10B10A2_UNORM;
    case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_R32G32B32A32_TYPELESS: return DXGI_FORMAT_R32G32B32A32_FLOAT;
    default: return f;
    }
}

bool make_basics(ID3D12GraphicsCommandList* list) {
    if (g_dev != nullptr) return true;
    ID3D12Device* dev = nullptr; if (FAILED(list->GetDevice(IID_PPV_ARGS(&dev)))) return fail("no device from the command list");
    ID3DBlob *cs = nullptr, *err = nullptr, *blob = nullptr;
    if (FAILED(D3DCompile(SHADER, std::strlen(SHADER), "eyeburst", nullptr, nullptr, "cs", "cs_5_0", 0, 0, &cs, &err))) return fail("the program did not compile");
    D3D12_DESCRIPTOR_RANGE range{}; range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; range.NumDescriptors = 1;
    D3D12_ROOT_PARAMETER rp[3]{};
    rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[0].DescriptorTable.NumDescriptorRanges = 1; rp[0].DescriptorTable.pDescriptorRanges = &range;
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    rp[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; rp[2].Constants.Num32BitValues = sizeof(Consts) / 4;
    D3D12_ROOT_SIGNATURE_DESC rs{}; rs.NumParameters = 3; rs.pParameters = rp;
    if (FAILED(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err))) return fail("the root signature did not serialise");
    if (FAILED(dev->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&g_root)))) return fail("the root signature was refused");
    D3D12_COMPUTE_PIPELINE_STATE_DESC d{}; d.pRootSignature = g_root; d.CS = {cs->GetBufferPointer(), cs->GetBufferSize()};
    if (FAILED(dev->CreateComputePipelineState(&d, IID_PPV_ARGS(&g_pso)))) return fail("the pipeline was refused");
    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.NumDescriptors = MOST; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&g_heap)))) return fail("no descriptor heap");   // a place per picture: the card reads them long after the call
    g_step = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    blob->Release(); cs->Release();
    g_dev = dev;
    return true;
}

bool make_buffers(UINT64 bytes) {   // only called with nothing of ours on its way through the card
    if (g_all != nullptr && bytes == g_bytes) return true;
    if (g_all != nullptr) { g_all->Release(); g_all = nullptr; }
    if (g_back != nullptr) { g_back->Release(); g_back = nullptr; }
    D3D12_RESOURCE_DESC b{}; b.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; b.Width = bytes; b.Height = 1; b.DepthOrArraySize = 1; b.MipLevels = 1;
    b.SampleDesc.Count = 1; b.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_READBACK;
    if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&g_back)))) return fail("no read-back buffer");
    hp.Type = D3D12_HEAP_TYPE_DEFAULT; b.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    if (FAILED(g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&g_all)))) return fail("no buffer on the card");
    g_bytes = bytes;
    return true;
}

void write_out() {
    void* p = nullptr;
    if (FAILED(g_back->Map(0, nullptr, &p)) || p == nullptr) { LOGW("%s eyeburst: the read-back buffer could not be opened", TAG); return; }
    const std::wstring tmp = in_profile(L"sh2vr_eyeburst.tmp"), path = in_profile(L"sh2vr_eyeburst.raw");
    const UINT head[4] = {0x31304245u, g_now.box[2], g_now.box[3], (UINT)g_now.n};
    FILE* f = nullptr; bool ok = false;
    if (_wfopen_s(&f, tmp.c_str(), L"wb") == 0 && f != nullptr) {
        ok = std::fwrite(head, sizeof head, 1, f) == 1 && std::fwrite(p, 1, (size_t)g_bytes, f) == (size_t)g_bytes;
        std::fclose(f);
    }
    const D3D12_RANGE none{0, 0}; g_back->Unmap(0, &none);
    if (!ok) { LOGW("%s eyeburst: the file could not be written", TAG); return; }
    MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);   // whole or not at all
    LOGI("%s eyeburst: saved %d pictures of the left eye, %u x %u from %u %u", TAG, g_now.n, g_now.box[2], g_now.box[3], g_now.box[0], g_now.box[1]);
}
} // namespace

bool tick(float delta) {
    static float acc = 1.0f; static bool exists = false; static ULONGLONG last = 0;
    acc += delta;
    if (acc < 0.25f) return exists;
    acc = 0.0f;
    const std::wstring file = in_profile(L"sh2vr_eyeburst.txt");
    WIN32_FILE_ATTRIBUTE_DATA a{};
    exists = GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &a) != 0;
    if (!exists || g_failed.load() || g_armed.load()) return exists;
    const ULONGLONG w = ((ULONGLONG)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime;
    if (w == last) return true;
    last = w;
    Ask k{}; FILE* f = nullptr; int got = 0;
    if (_wfopen_s(&f, file.c_str(), L"r") == 0 && f != nullptr) { got = fscanf_s(f, "%f %d %u %u %u %u", &k.gain, &k.n, &k.box[0], &k.box[1], &k.box[2], &k.box[3]); std::fclose(f); }
    if (got != 6 || !(k.gain > 0.0f && k.gain < 1000.0f) || k.n < 1 || k.n > MOST || k.box[2] < 4 || k.box[2] % 4 != 0 || k.box[3] < 1 || (UINT64)k.box[2] * k.box[3] * k.n > MOST_BYTES) {
        LOGW("%s eyeburst: the ask was not understood (gain pictures x y width height; at most %d pictures, the width a multiple of 4)", TAG, MOST); return true; }
    g_ask = k; g_armed.store(true);
    return true;
}

void on_evaluated(ID3D12GraphicsCommandList* list, bool left_eye, ID3D12Resource* output) {
    if (!left_eye || g_failed.load(std::memory_order_relaxed)) return;
    if (g_wait >= 0) { if (g_wait-- == 0) { write_out(); g_taken = 0; g_armed.store(false); } return; }   // g_wait is -1 again after the last
    if (!g_armed.load() || list == nullptr || output == nullptr) return;
    if (g_taken == 0) g_now = g_ask;
    const D3D12_RESOURCE_DESC d = output->GetDesc();
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d.SampleDesc.Count != 1) return;
    if (g_now.box[0] + g_now.box[2] > d.Width || g_now.box[1] + g_now.box[3] > d.Height) {
        LOGW("%s eyeburst: the finished picture is %llu x %u: the asked part does not fit", TAG, (unsigned long long)d.Width, d.Height); g_taken = 0; g_armed.store(false); return; }
    const UINT64 one = (UINT64)g_now.box[2] * g_now.box[3];
    if (!make_basics(list) || (g_taken == 0 && !make_buffers(one * g_now.n))) return;

    auto b = change(output, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE); list->ResourceBarrier(1, &b);
    D3D12_SHADER_RESOURCE_VIEW_DESC v{}; v.Format = view_format(d.Format); v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; v.Texture2D.MipLevels = 1;
    D3D12_CPU_DESCRIPTOR_HANDLE cpu = g_heap->GetCPUDescriptorHandleForHeapStart(); D3D12_GPU_DESCRIPTOR_HANDLE gpu = g_heap->GetGPUDescriptorHandleForHeapStart();
    cpu.ptr += (SIZE_T)g_taken * g_step; gpu.ptr += (UINT64)g_taken * g_step;
    g_dev->CreateShaderResourceView(output, &v, cpu);
    Consts k{}; for (int i = 0; i < 4; ++i) k.box[i] = g_now.box[i]; k.first = (UINT)(one * g_taken); k.gain = g_now.gain;
    if (g_taken == 0) { b = change(g_all, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS); list->ResourceBarrier(1, &b); }
    list->SetDescriptorHeaps(1, &g_heap); list->SetComputeRootSignature(g_root); list->SetPipelineState(g_pso);
    list->SetComputeRootDescriptorTable(0, gpu); list->SetComputeRootUnorderedAccessView(1, g_all->GetGPUVirtualAddress()); list->SetComputeRoot32BitConstants(2, sizeof k / 4, &k, 0);
    list->Dispatch((k.box[2] / 4 + 7) / 8, (k.box[3] + 7) / 8, 1);
    b = change(output, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS); list->ResourceBarrier(1, &b);
    if (++g_taken < g_now.n) return;
    b = change(g_all, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE); list->ResourceBarrier(1, &b);
    list->CopyBufferRegion(g_back, 0, g_all, 0, g_bytes);
    b = change(g_all, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COMMON); list->ResourceBarrier(1, &b);
    g_wait = WAIT_CALLS;
}

} // namespace sh2vr::eyeburst
