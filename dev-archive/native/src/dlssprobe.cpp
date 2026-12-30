// dlssprobe.cpp -- see dlssprobe.h.
#include "dlssprobe.h"
#include "eyeburst.h"
#include "eyeshot.h"

#include <windows.h>
#include <d3d12.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>

#include "common.h"
#include "settings.h"

namespace sh2vr::dlssprobe {

namespace {

// ---- the public NGX interface (NVIDIA DLSS SDK, include/nvsdk_ngx_params.h, nvsdk_ngx_defs.h) ----
typedef int NgxResult;
struct NgxHandle { unsigned int Id; };
struct NgxParameter {
    virtual void Set(const char* n, unsigned long long v) = 0;
    virtual void Set(const char* n, float v) = 0;
    virtual void Set(const char* n, double v) = 0;
    virtual void Set(const char* n, unsigned int v) = 0;
    virtual void Set(const char* n, int v) = 0;
    virtual void Set(const char* n, struct ID3D11Resource* v) = 0;
    virtual void Set(const char* n, ID3D12Resource* v) = 0;
    virtual void Set(const char* n, void* v) = 0;
    virtual NgxResult Get(const char* n, unsigned long long* v) const = 0;
    virtual NgxResult Get(const char* n, float* v) const = 0;
    virtual NgxResult Get(const char* n, double* v) const = 0;
    virtual NgxResult Get(const char* n, unsigned int* v) const = 0;
    virtual NgxResult Get(const char* n, int* v) const = 0;
    virtual NgxResult Get(const char* n, struct ID3D11Resource** v) const = 0;
    virtual NgxResult Get(const char* n, ID3D12Resource** v) const = 0;
    virtual NgxResult Get(const char* n, void** v) const = 0;
    virtual void Reset() = 0;
};
inline bool ngx_ok(NgxResult r) { return ((unsigned)r & 0xFFF00000u) != 0xBAD00000u; }

using CreateFn = NgxResult (*)(ID3D12GraphicsCommandList*, int, NgxParameter*, NgxHandle**);
using EvaluateFn = NgxResult (*)(ID3D12GraphicsCommandList*, const NgxHandle*, NgxParameter*, void*);
using ReleaseFn = NgxResult (*)(NgxHandle*);

constexpr int DEFAULT_DETAIL_CALLS = 16;

std::atomic<CreateFn> g_create{nullptr};
std::atomic<EvaluateFn> g_evaluate{nullptr};
std::atomic<ReleaseFn> g_release{nullptr};
std::atomic<bool> g_on{false};            // the file exists: log
std::atomic<int> g_detail_left{0};        // evaluate calls still to describe in full
std::atomic<long long> g_calls{0};        // every evaluate seen since install
bool g_installed = false, g_gave_up = false;

// per-second summary: up to four handles counted (the render thread writes, the game thread reads and clears)
struct Count { std::atomic<const void*> handle{nullptr}; std::atomic<int> n{0}; };
Count g_counts[4];
std::atomic<int> g_other{0};
void count(const void* h) {
    for (auto& c : g_counts) {
        const void* cur = c.handle.load();
        if (cur == h) { c.n.fetch_add(1); return; }
        if (cur == nullptr) {
            const void* expect = nullptr;
            if (c.handle.compare_exchange_strong(expect, h) || expect == h) { c.n.fetch_add(1); return; }
        }
    }
    g_other.fetch_add(1);
}

double now_ms() {
    static LARGE_INTEGER f{}; if (f.QuadPart == 0) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t; QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)f.QuadPart;
}

std::string res_text(const NgxParameter* p, const char* name) {
    ID3D12Resource* r = nullptr;
    if (!ngx_ok(p->Get(name, &r)) || r == nullptr) return "-";
    const D3D12_RESOURCE_DESC d = r->GetDesc();
    char b[96]; std::snprintf(b, sizeof b, "%p %llux%u f%d", (void*)r, (unsigned long long)d.Width, d.Height, (int)d.Format);
    return b;
}
std::string ui_pair(const NgxParameter* p, const char* x, const char* y) {
    unsigned int a = 0, b = 0;
    const bool ha = ngx_ok(p->Get(x, &a)), hb = ngx_ok(p->Get(y, &b));
    if (!ha && !hb) return "-";
    char s[48]; std::snprintf(s, sizeof s, "%s,%s", ha ? std::to_string(a).c_str() : "?", hb ? std::to_string(b).c_str() : "?");
    return s;
}
std::string f_pair(const NgxParameter* p, const char* x, const char* y) {
    float a = 0, b = 0;
    const bool ha = ngx_ok(p->Get(x, &a)), hb = ngx_ok(p->Get(y, &b));
    if (!ha && !hb) return "-";
    char s[64]; std::snprintf(s, sizeof s, "%.4f,%.4f", a, b);
    return s;
}
std::string i_one(const NgxParameter* p, const char* x) {
    int a = 0; if (ngx_ok(p->Get(x, &a))) return std::to_string(a);
    unsigned int u = 0; if (ngx_ok(p->Get(x, &u))) return std::to_string(u) + "u";
    return "-";
}
std::string f_one(const NgxParameter* p, const char* x) {
    float a = 0; if (!ngx_ok(p->Get(x, &a))) return "-";
    char s[32]; std::snprintf(s, sizeof s, "%.4f", a); return s;
}

NgxResult hooked_create(ID3D12GraphicsCommandList* list, int feature, NgxParameter* p, NgxHandle** out) {
    const NgxResult r = g_create.load()(list, feature, p, out);
    if (g_on.load() && p != nullptr) {
        LOGI("%s dlssprobe: CREATE feature %d -> 0x%x handle %p id %u | in %s out %s | quality %s flags %s output-subrects %s node %s/%s | t %.1f ms",
             TAG, feature, (unsigned)r, out ? (void*)*out : nullptr, (out && *out) ? (*out)->Id : 0u,
             ui_pair(p, "Width", "Height").c_str(), ui_pair(p, "OutWidth", "OutHeight").c_str(),
             i_one(p, "PerfQualityValue").c_str(), i_one(p, "DLSS.Feature.Create.Flags").c_str(),
             i_one(p, "DLSS.Enable.Output.Subrects").c_str(), i_one(p, "CreationNodeMask").c_str(), i_one(p, "VisibilityNodeMask").c_str(), now_ms());
    }
    return r;
}

NgxResult hooked_release(NgxHandle* h) {
    if (g_on.load()) LOGI("%s dlssprobe: RELEASE handle %p id %u | t %.1f ms", TAG, (void*)h, h ? h->Id : 0u, now_ms());
    return g_release.load()(h);
}

NgxResult hooked_evaluate(ID3D12GraphicsCommandList* list, const NgxHandle* h, NgxParameter* p, void* cb) {
    const long long n = g_calls.fetch_add(1) + 1;
    bool left_eye = false; ID3D12Resource* finished = nullptr;
    if (p != nullptr) { ID3D12Resource* color = nullptr; if (ngx_ok(p->Get("Color", &color))) {
        unsigned bx = 0, by = 0, w = 0, h = 0;
        p->Get("DLSS.Input.Color.Subrect.Base.X", &bx); p->Get("DLSS.Input.Color.Subrect.Base.Y", &by);
        p->Get("DLSS.Render.Subrect.Dimensions.Width", &w); p->Get("DLSS.Render.Subrect.Dimensions.Height", &h);
        ID3D12Resource* outp = nullptr; p->Get("Output", &outp);
        left_eye = bx == 0; finished = outp;
        eyeshot::on_evaluate(list, color, bx, by, w, h, outp); } }   // a picture of both eyes on ask (eyeshot.h)
    if (g_on.load()) {
        count(h);
        if (p != nullptr && g_detail_left.load() > 0 && g_detail_left.fetch_sub(1) > 0) {
            LOGI("%s dlssprobe: EVAL #%lld t %.2f ms thr %lu list %p handle %p id %u", TAG, n, now_ms(), GetCurrentThreadId(), (void*)list, (const void*)h, h ? h->Id : 0u);
            LOGI("%s dlssprobe:   colour %s | depth %s | mv %s | out %s", TAG,
                 res_text(p, "Color").c_str(), res_text(p, "Depth").c_str(), res_text(p, "MotionVectors").c_str(), res_text(p, "Output").c_str());
            LOGI("%s dlssprobe:   base colour %s depth %s mv %s transl %s bias %s out %s | render size %s", TAG,
                 ui_pair(p, "DLSS.Input.Color.Subrect.Base.X", "DLSS.Input.Color.Subrect.Base.Y").c_str(),
                 ui_pair(p, "DLSS.Input.Depth.Subrect.Base.X", "DLSS.Input.Depth.Subrect.Base.Y").c_str(),
                 ui_pair(p, "DLSS.Input.MV.Subrect.Base.X", "DLSS.Input.MV.Subrect.Base.Y").c_str(),
                 ui_pair(p, "DLSS.Input.Translucency.Subrect.Base.X", "DLSS.Input.Translucency.Subrect.Base.Y").c_str(),
                 ui_pair(p, "DLSS.Input.Bias.Current.Color.Subrect.Base.X", "DLSS.Input.Bias.Current.Color.Subrect.Base.Y").c_str(),
                 ui_pair(p, "DLSS.Output.Subrect.Base.X", "DLSS.Output.Subrect.Base.Y").c_str(),
                 ui_pair(p, "DLSS.Render.Subrect.Dimensions.Width", "DLSS.Render.Subrect.Dimensions.Height").c_str());
            LOGI("%s dlssprobe:   jitter %s mv-scale %s reset %s pre-exposure %s exposure-scale %s sharpness %s exposure-tex %s bias-mask %s", TAG,
                 f_pair(p, "Jitter.Offset.X", "Jitter.Offset.Y").c_str(), f_pair(p, "MV.Scale.X", "MV.Scale.Y").c_str(),
                 i_one(p, "Reset").c_str(), f_one(p, "DLSS.Pre.Exposure").c_str(), f_one(p, "DLSS.Exposure.Scale").c_str(),
                 f_one(p, "Sharpness").c_str(), res_text(p, "ExposureTexture").c_str(), res_text(p, "DLSS.Input.Bias.Current.Color.Mask").c_str());
        }
    }
    const NgxResult r = g_evaluate.load()(list, h, p, cb);
    if (finished != nullptr) eyeburst::on_evaluated(list, left_eye, finished);   // many finished pictures in a row on ask (eyeburst.h)
    return r;
}

// the three words in the exe's writable sections that hold the core's addresses
void** find_word(void* value) {
    auto* base = (uint8_t*)GetModuleHandleW(nullptr);
    auto* nt = (IMAGE_NT_HEADERS64*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    void** found = nullptr; int hits = 0;
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if ((sec[i].Characteristics & IMAGE_SCN_MEM_WRITE) == 0) continue;
        auto** w = (void**)(base + sec[i].VirtualAddress);
        const size_t words = sec[i].Misc.VirtualSize / sizeof(void*);
        for (size_t k = 0; k < words; ++k) if (w[k] == value) { if (found == nullptr) found = &w[k]; ++hits; }
    }
    if (hits != 1) LOGW("%s dlssprobe: %d words hold %p (one expected)%s", TAG, hits, value, hits > 1 ? ", the first is used" : "");
    return found;
}

bool swap_word(void** slot, void* to) {
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
    *slot = to;
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}

void install() {
    HMODULE core = GetModuleHandleW(L"_nvngx.dll");
    if (core == nullptr) { g_gave_up = true; LOGW("%s dlssprobe: the driver's NGX core (_nvngx.dll) is not loaded: nothing to watch", TAG); return; }
    void* c = (void*)GetProcAddress(core, "NVSDK_NGX_D3D12_CreateFeature");
    void* e = (void*)GetProcAddress(core, "NVSDK_NGX_D3D12_EvaluateFeature");
    void* r = (void*)GetProcAddress(core, "NVSDK_NGX_D3D12_ReleaseFeature");
    void** sc = c ? find_word(c) : nullptr;
    void** se = e ? find_word(e) : nullptr;
    void** sr = r ? find_word(r) : nullptr;
    if (se == nullptr) { g_gave_up = true; LOGW("%s dlssprobe: the game's link to the core's EvaluateFeature (%p) was not found: probe off", TAG, e); return; }
    g_evaluate = (EvaluateFn)e;
    if (!swap_word(se, (void*)&hooked_evaluate)) { g_gave_up = true; LOGW("%s dlssprobe: the evaluate link could not be written", TAG); return; }
    if (sc != nullptr) { g_create = (CreateFn)c; swap_word(sc, (void*)&hooked_create); }
    if (sr != nullptr) { g_release = (ReleaseFn)r; swap_word(sr, (void*)&hooked_release); }
    g_installed = true;
    LOGI("%s dlssprobe: standing in the game's DLSS calls (evaluate %p, create %s, release %s)", TAG, e, sc ? "yes" : "no", sr ? "yes" : "no");
}

std::wstring file_path() { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_dlssprobe.txt"; }

} // namespace

void tick(float delta) {
    static bool g_eyeshot_wanted = false;
    if (eyeshot::tick(delta)) g_eyeshot_wanted = true;
    if (eyeburst::tick(delta)) g_eyeshot_wanted = true;
    static float acc = 0.0f;
    acc += delta;
    if (acc < 1.0f) return;
    acc = 0.0f;

    WIN32_FILE_ATTRIBUTE_DATA a{};
    const bool exists = GetFileAttributesExW(file_path().c_str(), GetFileExInfoStandard, &a) != 0;
    if (g_eyeshot_wanted && !g_installed && !g_gave_up) install();   // the eye picture rides in the same stand-in
    if (!exists) { g_on = false; return; }
    if (!g_installed && !g_gave_up) install();
    if (!g_installed) return;

    static ULONGLONG last_write = 0;
    const ULONGLONG w = ((ULONGLONG)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime;
    if (w != last_write) {
        last_write = w;
        int n = DEFAULT_DETAIL_CALLS;
        FILE* f = nullptr;
        if (_wfopen_s(&f, file_path().c_str(), L"r") == 0 && f != nullptr) { int v = 0; if (fscanf_s(f, "%d", &v) == 1 && v >= 0 && v <= 2000) n = v; fclose(f); }
        g_detail_left = n;
        LOGI("%s dlssprobe: armed, the next %d evaluate calls described in full", TAG, n);
    }
    g_on = true;

    // the summary of the last second
    char line[256]; int len = std::snprintf(line, sizeof line, "%s dlssprobe: last second:", TAG);
    int total = 0;
    for (auto& c : g_counts) {
        const void* h = c.handle.exchange(nullptr);
        const int n = c.n.exchange(0);
        if (h == nullptr) continue;
        total += n;
        len += std::snprintf(line + len, sizeof line - len, " handle %p x%d;", h, n);   // the pointer only: a released handle is not read
        if (len >= (int)sizeof line - 48) break;
    }
    const int other = g_other.exchange(0);
    LOGI("%s total %d evaluates (+%d other handles), %lld since the start of the probe", line, total, other, g_calls.load());
}

} // namespace sh2vr::dlssprobe
