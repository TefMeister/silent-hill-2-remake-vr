// eyeburst_test.cpp -- many finished pictures in a row (eyeburst.cpp, SH2-082) and the steady head turn (swaypath.h), without the game.
// The real eyeburst.cpp on Windows' own software graphics card (WARP). A "game" draws a new brightness into its finished picture every frame;
// the file must hold exactly those, in order, only the asked part, and the game's own next compute step must still work. Run by tests/run.sh.
#include <cstdio>

#include "../src/common.h"
#undef SH2_LOG
#define SH2_LOG(fn, ...) do { std::printf("  log: " __VA_ARGS__); std::printf("\n"); } while (0)
#include "../src/eyeburst.cpp"
#include "../src/swaypath.h"

#include <d3d12sdklayers.h>
#include <dxgi1_4.h>

#include <cmath>
#include <vector>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

static std::wstring g_home;
namespace sh2vr { std::wstring appdata_dir() { return g_home; } }
namespace eb = sh2vr::eyeburst;
static int g_fail = 0, g_pass = 0;
static void check(bool ok, const char* what) { if (ok) ++g_pass; else { ++g_fail; std::printf("FAIL: %s\n", what); } }
static int tone(float c) { c = std::pow(c / (1 + c), 1 / 2.2f); return (int)(c * 255 + 0.5f); }
static void ask(const char* text) {   // the ask file, with a new time each go
    static ULONGLONG t = 0; FILE* f = nullptr; const std::wstring p = eb::in_profile(L"sh2vr_eyeburst.txt");
    _wfopen_s(&f, p.c_str(), L"w"); fputs(text, f); fclose(f);
    HANDLE h = CreateFileW(p.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); FILETIME ft; GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER u{{ft.dwLowDateTime, ft.dwHighDateTime}}; u.QuadPart += (++t) * 10000000ull; ft = {u.LowPart, u.HighPart}; SetFileTime(h, nullptr, nullptr, &ft); CloseHandle(h);
    eb::tick(1.0f);
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    using sh2vr::swaypath::at;
    check(at(0, 3, 2) == 0 && std::fabs(at(1.5, 3, 2) - 3) < 1e-9 && std::fabs(at(3, 3, 2)) < 1e-9 && std::fabs(at(4.5, 3, 2) + 3) < 1e-9 && std::fabs(at(6, 3, 2)) < 1e-9, "the turn goes 0, +3, 0, -3, 0 in six seconds");
    bool steady = true; for (double t = 0; t < 20; t += 0.013) steady &= std::fabs(std::fabs(at(t + 0.001, 3, 2) - at(t, 3, 2)) - 0.002) < 2.1e-3 && std::fabs(at(t, 3, 2)) <= 3.0 + 1e-9;
    check(steady, "always the same speed, never further than asked, no jump"); check(at(5, 0, 2) == 0 && at(5, 3, 0) == 0 && at(-1, 3, 2) == 0, "nothing asked = no turn");

    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp); g_home = std::wstring(tmp) + L"sh2vr_eyeburst_test"; CreateDirectoryW(g_home.c_str(), nullptr);
    for (const wchar_t* s = sh2vr::settings::PROFILE_DIR; ; ++s) if (*s == L'\\' || *s == 0) { CreateDirectoryW((g_home + L"\\" + std::wstring(sh2vr::settings::PROFILE_DIR, s)).c_str(), nullptr); if (*s == 0) break; }
    const std::wstring raw = eb::in_profile(L"sh2vr_eyeburst.raw"); DeleteFileW(raw.c_str());

    ID3D12Debug* dbg = nullptr; const bool strict = SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&dbg))); if (strict) dbg->EnableDebugLayer();
    ID3D12Device* dev = nullptr; ID3D12CommandQueue* queue = nullptr; ID3D12CommandAllocator* alloc = nullptr; ID3D12GraphicsCommandList* list = nullptr; ID3D12Fence* fence = nullptr; UINT64 n = 0;
    IDXGIFactory4* fac = nullptr; CreateDXGIFactory2(0, IID_PPV_ARGS(&fac)); IDXGIAdapter* warp = nullptr;
    if (fac == nullptr || FAILED(fac->EnumWarpAdapter(IID_PPV_ARGS(&warp))) || FAILED(D3D12CreateDevice(warp, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev)))) { std::printf("FAIL: no software graphics card here\n"); return 1; }
    D3D12_COMMAND_QUEUE_DESC qd{}; dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue)); dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));
    dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&list)); dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
    auto run = [&] { list->Close(); ID3D12CommandList* l[] = {list}; queue->ExecuteCommandLists(1, l); queue->Signal(fence, ++n); while (fence->GetCompletedValue() < n) Sleep(1); alloc->Reset(); list->Reset(alloc, nullptr); };

    constexpr UINT W = 200, H = 70;   // the finished picture; its left half gets the frame's brightness, the right half stays black
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_DEFAULT; D3D12_RESOURCE_DESC d{}; d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; d.Width = W; d.Height = H; d.DepthOrArraySize = 1; d.MipLevels = 1;
    d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT; d.SampleDesc.Count = 1; d.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS | D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    ID3D12Resource* pic = nullptr; dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&pic));
    ID3D12DescriptorHeap* rtvs = nullptr; D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; hd.NumDescriptors = 1; dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&rtvs));
    const auto rtv = rtvs->GetCPUDescriptorHandleForHeapStart(); dev->CreateRenderTargetView(pic, nullptr, rtv);
    auto frame = [&](float c, bool left) {
        auto b = eb::change(pic, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_RENDER_TARGET); list->ResourceBarrier(1, &b);
        const float col[4] = {c, c, c, 1}, black[4] = {0, 0, 0, 1}; const D3D12_RECT half{0, 0, W / 2, H}; list->ClearRenderTargetView(rtv, black, 0, nullptr); list->ClearRenderTargetView(rtv, col, 1, &half);
        b = eb::change(pic, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_UNORDERED_ACCESS); list->ResourceBarrier(1, &b);
        eb::on_evaluated(list, left, pic); run();
    };
    auto read = [&] { std::vector<uint8_t> v; FILE* f = nullptr; if (_wfopen_s(&f, raw.c_str(), L"rb") == 0 && f) { v.resize(1 << 20); v.resize(fread(v.data(), 1, v.size(), f)); fclose(f); } return v; };

    frame(1, true); check(!eb::g_armed.load() && eb::g_dev == nullptr, "nobody asked: nothing is made, nothing is done");
    for (int go = 0; go < 2; ++go) {   // twice: the second go has to start clean
        ask("1.0 5 60 8 80 50"); check(eb::g_armed.load(), "the ask is understood");
        for (int k = 0; k < 5; ++k) { frame(0.1f * (k + 1 + go), true); frame(9, false); }   // the right eye's call in between must not be taken
        for (int k = 0; k < 9; ++k) { check(go == 1 || read().empty(), "not written before the card is done"); frame(0, true); }
        const auto v = read(); const UINT* head = (const UINT*)v.data();
        check(v.size() == 16 + 80 * 50 * 5 && head[0] == 0x31304245 && head[1] == 80 && head[2] == 50 && head[3] == 5, "the file has five pictures of 80 x 50");
        if (v.size() == 16 + 80 * 50 * 5) { int bad = 0; for (int k = 0; k < 5; ++k) for (int y = 0; y < 50; ++y) for (int x = 0; x < 80; ++x) bad += std::abs(v[16 + (k * 50 + y) * 80 + x] - (60 + x < 100 ? tone(0.1f * (k + 1 + go)) : 0)) > 1;
            std::printf("  go %d: %d points of %d wrong\n", go + 1, bad, 5 * 80 * 50); check(bad == 0, "every point of every picture is that frame's own, in order, from the asked place"); }
        check(!eb::g_armed.load(), "one ask, one file");
    }
    ask("1.0 5 160 8 80 50"); frame(1, true); check(!eb::g_armed.load() && eb::g_taken == 0, "a part that does not fit is refused");
    ask("1.0 500 0 0 80 50"); check(!eb::g_armed.load(), "too many pictures: refused"); ask("1.0 5 0 0 81 50"); check(!eb::g_armed.load(), "a width that is no multiple of 4: refused"); ask("hello"); check(!eb::g_armed.load(), "rubbish: refused");
    if (strict) { ID3D12InfoQueue* q = nullptr; int bad = 0; if (SUCCEEDED(dev->QueryInterface(IID_PPV_ARGS(&q)))) for (UINT64 i = 0; i < q->GetNumStoredMessages(); ++i) {
            SIZE_T len = 0; q->GetMessage(i, nullptr, &len); std::vector<uint8_t> m(len); auto* msg = (D3D12_MESSAGE*)m.data(); q->GetMessage(i, msg, &len); if (msg->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) { ++bad; if (bad < 4) std::printf("  checker: %s\n", msg->pDescription); } }
        check(bad == 0, "Windows' graphics checker has no complaint");
    } else std::printf("  (Windows' graphics checker is not installed here: left out)\n");
    std::printf("eyeburst_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
