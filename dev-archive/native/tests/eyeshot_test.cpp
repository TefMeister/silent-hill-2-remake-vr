// eyeshot_test.cpp -- our snapshots must not be SEEN, and must show the right eyes (SH2-184 F-762, SH2-106 F-509), without the game running.
// The real eyeshot.cpp on Windows' own software graphics card (WARP), so a running game is not touched. A "game" sets its target, viewport and
// scissor, then comes the DLSS call with our snapshot in it, then the game puts back ONLY what DLSS itself changes (heaps, root signature,
// program) and draws. On 2026-12-29 that draw landed in our picture and the right eye was black for a frame. Run by tests/run.sh.
#include <cstdio>

#include "../src/common.h"
#undef SH2_LOG
#define SH2_LOG(fn, ...) do { std::printf("  log: " __VA_ARGS__); std::printf("\n"); } while (0)   // the plugin's log needs the game; here it is printed
#include "../src/eyeshot.cpp"

#include <d3d12sdklayers.h>
#include <dxgi1_4.h>

#include <cmath>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

static std::wstring g_home;
namespace sh2vr { std::wstring appdata_dir() { return g_home; } }
namespace es = sh2vr::eyeshot;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }

constexpr UINT W = 1600, H = 64, GW = 128, GH = 64;   // both eyes' picture (the tool takes 1500 and wider); the game's finished picture of one eye
static ID3D12Device* dev; static ID3D12CommandQueue* queue; static ID3D12CommandAllocator* alloc; static ID3D12GraphicsCommandList* list;
static ID3D12Fence* fence; static UINT64 g_n = 0; static ID3D12DescriptorHeap* rtvs; static UINT g_rtv_step;

static ID3D12Resource* picture(UINT w, UINT h, DXGI_FORMAT f) {
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC d{}; d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; d.Width = w; d.Height = h; d.DepthOrArraySize = 1; d.MipLevels = 1;
    d.Format = f; d.SampleDesc.Count = 1; d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    ID3D12Resource* r = nullptr; dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&r)); return r;
}
static D3D12_CPU_DESCRIPTOR_HANDLE rtv(int i, ID3D12Resource* r) {
    D3D12_CPU_DESCRIPTOR_HANDLE h = rtvs->GetCPUDescriptorHandleForHeapStart(); h.ptr += (SIZE_T)i * g_rtv_step; dev->CreateRenderTargetView(r, nullptr, h); return h;
}
static void run_list() {
    list->Close(); ID3D12CommandList* l[] = {list}; queue->ExecuteCommandLists(1, l); queue->Signal(fence, ++g_n);
    while (fence->GetCompletedValue() < g_n) Sleep(1);
    alloc->Reset(); list->Reset(alloc, nullptr);
}
static int filled_percent(ID3D12Resource* r) {   // how much of the game's finished picture is white
    const D3D12_RESOURCE_DESC d = r->GetDesc(); D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{}; UINT64 total = 0; dev->GetCopyableFootprints(&d, 0, 1, 0, &fp, nullptr, nullptr, &total);
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_READBACK; D3D12_RESOURCE_DESC b{}; b.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; b.Width = total; b.Height = 1;
    b.DepthOrArraySize = 1; b.MipLevels = 1; b.SampleDesc.Count = 1; b.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* back = nullptr; dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&back));
    D3D12_TEXTURE_COPY_LOCATION to{}, from{}; to.pResource = back; to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; to.PlacedFootprint = fp; from.pResource = r;
    es::transition(list, r, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE); list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr); run_list();
    uint8_t* p = nullptr; back->Map(0, nullptr, (void**)&p); int white = 0;
    for (UINT y = 0; y < d.Height; ++y) for (UINT x = 0; x < d.Width; ++x) white += p[y * fp.Footprint.RowPitch + x * 4] > 200;
    back->Unmap(0, nullptr); back->Release(); return (int)(white * 100 / (d.Width * d.Height));
}

static LONG WINAPI fell(EXCEPTION_POINTERS* e) { std::printf("FAIL: the test fell over: code %08lx at test + %llx\n", e->ExceptionRecord->ExceptionCode, (unsigned long long)((uint8_t*)e->ExceptionRecord->ExceptionAddress - (uint8_t*)GetModuleHandleW(nullptr))); TerminateProcess(GetCurrentProcess(), 1); return 0; }

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0); SetUnhandledExceptionFilter(fell);
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp); g_home = std::wstring(tmp) + L"sh2vr_eyeshot_test";
    CreateDirectoryW(g_home.c_str(), nullptr);
    std::wstring dir = g_home; for (const wchar_t* s = sh2vr::settings::PROFILE_DIR; ; ++s) if (*s == L'\\' || *s == 0) { CreateDirectoryW((g_home + L"\\" + std::wstring(sh2vr::settings::PROFILE_DIR, s)).c_str(), nullptr); if (*s == 0) break; }
    const std::wstring bmp = es::in_profile(L"sh2vr_eyeshot.bmp"); DeleteFileW(bmp.c_str());

    ID3D12Debug* dbg = nullptr; const bool strict = SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&dbg))); if (strict) dbg->EnableDebugLayer();
    IDXGIFactory4* fac = nullptr; CreateDXGIFactory2(0, IID_PPV_ARGS(&fac)); IDXGIAdapter* warp = nullptr;
    if (fac == nullptr || FAILED(fac->EnumWarpAdapter(IID_PPV_ARGS(&warp))) || FAILED(D3D12CreateDevice(warp, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev)))) { std::printf("FAIL: no software graphics card here\n"); return 1; }
    D3D12_COMMAND_QUEUE_DESC qd{}; dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue)); dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));
    dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&list)); dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; hd.NumDescriptors = 8; dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&rtvs)); g_rtv_step = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    // the game's own program: white, everywhere the viewport and scissor let it
    const char* src = "float4 vs(uint i : SV_VertexID) : SV_Position { float2 u = float2((i << 1) & 2, i & 2); return float4(u * float2(2, -2) + float2(-1, 1), 0, 1); } float4 ps() : SV_Target { return 1; }";
    ID3DBlob *vs = nullptr, *ps = nullptr, *rsb = nullptr; D3DCompile(src, strlen(src), nullptr, nullptr, nullptr, "vs", "vs_5_0", 0, 0, &vs, nullptr); D3DCompile(src, strlen(src), nullptr, nullptr, nullptr, "ps", "ps_5_0", 0, 0, &ps, nullptr);
    D3D12_ROOT_SIGNATURE_DESC rd{}; D3D12SerializeRootSignature(&rd, D3D_ROOT_SIGNATURE_VERSION_1, &rsb, nullptr); ID3D12RootSignature* root = nullptr; dev->CreateRootSignature(0, rsb->GetBufferPointer(), rsb->GetBufferSize(), IID_PPV_ARGS(&root));
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{}; pd.pRootSignature = root; pd.VS = {vs->GetBufferPointer(), vs->GetBufferSize()}; pd.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = 15; pd.SampleMask = ~0u; pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE; pd.NumRenderTargets = 1; pd.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM; pd.SampleDesc.Count = 1; ID3D12PipelineState* pso = nullptr; dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso));

    // two eyes, two double-wide pictures: in each only its own half is drawn, the other half is rubbish (red)
    ID3D12Resource* eye[2] = {picture(W, H, DXGI_FORMAT_R11G11B10_FLOAT), picture(W, H, DXGI_FORMAT_R11G11B10_FLOAT)};
    ID3D12Resource* done[2] = {picture(GW, GH, DXGI_FORMAT_R8G8B8A8_UNORM), picture(GW, GH, DXGI_FORMAT_R8G8B8A8_UNORM)};
    const float red[4] = {9, 0, 0, 1}, green[4] = {0, 1, 0, 1}, blue[4] = {0, 0, 1, 1}, black[4] = {0, 0, 0, 1};
    const D3D12_RECT halves[2] = {{0, 0, W / 2, H}, {W / 2, 0, W, H}};
    for (int e = 0; e < 2; ++e) {
        const auto h = rtv(e, eye[e]); list->ClearRenderTargetView(h, red, 0, nullptr); list->ClearRenderTargetView(h, e == 0 ? green : blue, 1, &halves[e]);
        es::transition(list, eye[e], D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);   // the state DLSS asks for
    }
    es::g_armed.store(true);
    for (int e = 0; e < 2; ++e) {
        const auto h = rtv(2 + e, done[e]); const D3D12_VIEWPORT vp{0, 0, (float)GW, (float)GH, 0, 1}; const D3D12_RECT all{0, 0, (LONG)GW, (LONG)GH};
        list->ClearRenderTargetView(h, black, 0, nullptr); list->OMSetRenderTargets(1, &h, FALSE, nullptr); list->RSSetViewports(1, &vp); list->RSSetScissorRects(1, &all);
        list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        es::on_evaluate(list, eye[e], e * W / 2, 0, W / 2, H, nullptr);
        list->SetGraphicsRootSignature(root); list->SetPipelineState(pso); list->DrawInstanced(3, 1, 0, 0);   // what the game puts back after DLSS, and its next draw
    }
    check(!es::g_failed.load(), "the tool set itself up"); check(!es::g_armed.load(), "both eyes' parts were taken: one snapshot, no more");
    run_list();
    for (int e = 0; e < 2; ++e) { const int f = filled_percent(done[e]); std::printf("  the game's own picture of the %s eye after the snapshot: %d %% drawn\n", e ? "right" : "left", f); check(f == 100, e ? "the right eye is drawn as if no snapshot had been taken" : "the left eye is drawn as if no snapshot had been taken"); }

    for (int k = 0; k < 12; ++k) es::on_evaluate(nullptr, nullptr, 0, 0, 0, 0, nullptr);   // later calls: the picture is written out
    FILE* f = nullptr; std::vector<uint8_t> b; if (_wfopen_s(&f, bmp.c_str(), L"rb") == 0 && f) { b.resize(1 << 20); b.resize(fread(b.data(), 1, b.size(), f)); fclose(f); }
    check(b.size() > 54, "the snapshot was written");
    if (b.size() > 54) {
        const int w = *(int*)&b[18], h = *(int*)&b[22]; const size_t row = ((size_t)w * 3 + 3) & ~(size_t)3; check(w == (int)W / 2 && h == (int)H / 2, "half the size");
        auto at = [&](int x, int y) { return &b[54 + (size_t)(h - 1 - y) * row + (size_t)x * 3]; };   // blue, green, red
        int left = 0, right = 0; for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const uint8_t* c = at(x, y); if (x < w / 2 - 1) left += c[1] > 150 && c[2] < 60 && c[0] < 60; else if (x > w / 2) right += c[0] > 150 && c[1] < 60 && c[2] < 60; }
        std::printf("  the snapshot: left half %d %% the left eye's own colour, right half %d %% the right eye's\n", left * 100 / ((w / 2 - 1) * h), right * 100 / ((w / 2 - 1) * h));
        check(left == (w / 2 - 1) * h, "the snapshot's left half is the LEFT eye's picture, not the rubbish beside the right eye's (F-509)");
        check(right == (w / 2 - 1) * h, "the snapshot's right half is the right eye's picture");
    }
    if (strict) {   // Windows' own checker of graphics calls, where it is installed
        ID3D12InfoQueue* q = nullptr; int bad = 0; if (SUCCEEDED(dev->QueryInterface(IID_PPV_ARGS(&q)))) for (UINT64 i = 0; i < q->GetNumStoredMessages(); ++i) {
            SIZE_T n = 0; q->GetMessage(i, nullptr, &n); std::vector<uint8_t> m(n); auto* msg = (D3D12_MESSAGE*)m.data(); q->GetMessage(i, msg, &n); if (msg->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) { ++bad; if (bad < 4) std::printf("  checker: %s\n", msg->pDescription); } }
        check(bad == 0, "Windows' graphics checker has no complaint");
    } else std::printf("  (Windows' graphics checker is not installed here: left out)\n");
    std::printf("eyeshot_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
