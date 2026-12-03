// warpscale.cpp -- see warpscale.h.
#include "warpscale.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "common.h"
#include "drawnpose.h"
#include "deband.h"
#include "handpaste.h"
#include "ownmask.h"
#include "settings.h"
#include "velstats.h"
#include "uevr/API.hpp"

namespace sh2vr::warpscale {

namespace {
// The layout of the call's argument, from the public header of the warp (PureDark's UEVR fork, pd-afwmod/include):
// only the three fields used here. Checked at run time before anything is touched (a newer warp may differ).
constexpr size_t OFF_LIST = 0;           // the command list the warp records into
constexpr size_t OFF_IN = 8;             // FrameBufferDesc*: the drawn eye's colour, depth, motion vectors (3 TextureDesc of 56 bytes)
constexpr size_t OFF_EYE = 64;           // EyeIndex, 0 left / 1 right: the eye that was drawn
constexpr size_t OFF_VELOCITY = 120;     // TextureDesc*: the game's velocity picture, or null
constexpr size_t TEX_SIZE = 56, TEX_RESOURCE = 8, TEX_STATE = 48;   // within a TextureDesc
constexpr size_t OFF_MODE = 60;          // FrameWarpMode, 0..3
constexpr size_t OFF_MV_TYPE = 92;       // MotionVectorsType: 0 normal, 1 from the other eye, 2 object only (the picture's numbers taken raw)
constexpr int32_t MV_OBJECT_ONLY = 2;
constexpr size_t OFF_CAMERA = 72;        // CameraData*: 12 matrices of 16 floats, column-major (glm)
constexpr int MATS = 12, MAT_FLOATS = 16;
constexpr int SETS = 2;                  // dest and src (the third set, the UI camera, is not used by the injector)
// within a set: world-to-view, view-to-world, view-to-clip, clip-to-view
constexpr int M_W2V = 0, M_V2W = 1, M_V2C = 2, M_C2V = 3;

using EvaluateFn = void(__stdcall*)(void*);
EvaluateFn g_real = nullptr;
void** g_slot = nullptr;
std::atomic<float> g_scale{settings::WARP_NEAR_SCALE};
std::atomic<int> g_calls{0}, g_scaled{0}, g_refused{0}, g_combined{0}, g_switches{0};
std::atomic<float> g_turn_deg{settings::WARP_TURN_DEG_PER_FRAME};   // 0 = the mode is never touched
std::atomic<float> g_hand_speed{settings::WARP_HAND_M_PER_S};       // 0 = the hands' speed is not looked at
std::atomic<bool> g_hands_fast{false};                              // set by the game thread, read by the hooked call
// the render thread's own (only the hooked call reads and writes these)
float g_last_rot[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
int g_hold = 0;
bool g_was_combined = false;
constexpr int32_t MODE_PREVIOUS = 2, MODE_COMBINED = 3;

// the angle, in degrees, between two rotations given as the 3x3 corner of a view matrix
float angle_between(const float* a16, const float* b9) {
    float tr = 0.0f;
    for (int c = 0; c < 3; ++c) for (int r = 0; r < 3; ++r) tr += a16[c * 4 + r] * b9[c * 3 + r];
    float cosv = (tr - 1.0f) * 0.5f;
    cosv = cosv > 1.0f ? 1.0f : cosv < -1.0f ? -1.0f : cosv;
    return std::acos(cosv) * 57.29578f;
}

// THE MODE PER FRAME: the previous-frame mode (2) has clean edges but leaves the hands behind when the view turns; the
// combined mode (3) carries them. While the view turns faster than the threshold, a call that asked for 2 is made as 3.
void pick_mode(uint8_t* bytes, const float* cam) {
    const float limit = g_turn_deg.load();
    int32_t* mode = (int32_t*)(bytes + OFF_MODE);
    const float* w2v = cam + (4 + M_W2V) * MAT_FLOATS;   // the drawn eye's view, this frame
    const float turned = angle_between(w2v, g_last_rot);
    for (int c = 0; c < 3; ++c) for (int r = 0; r < 3; ++r) g_last_rot[c * 3 + r] = w2v[c * 4 + r];
    if (limit <= 0.0f || *mode != MODE_PREVIOUS) { g_hold = 0; g_was_combined = false; return; }
    if ((turned > limit && turned < 45.0f) || g_hands_fast.load()) g_hold = settings::WARP_TURN_HOLD_FRAMES; else if (g_hold > 0) --g_hold;
    const bool combined = g_hold > 0;
    if (combined != g_was_combined) { g_was_combined = combined; g_switches.fetch_add(1); }
    if (combined) { *mode = MODE_COMBINED; g_combined.fetch_add(1); }
}
float g_file_timer = 0.0f, g_report_timer = 0.0f;
bool g_gave_up = false, g_first_logged = false;

bool readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (p == nullptr || VirtualQuery(p, &mbi, sizeof(mbi)) == 0) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) return false;
    return (const uint8_t*)p + n <= (const uint8_t*)mbi.BaseAddress + mbi.RegionSize;
}

// an affine world/view matrix as glm stores it: last row 0 0 0 1 (indices 3, 7, 11, 15)
bool affine(const float* m) {
    return std::fabs(m[3]) < 1e-4f && std::fabs(m[7]) < 1e-4f && std::fabs(m[11]) < 1e-4f && std::fabs(m[15] - 1.0f) < 1e-4f;
}
// a perspective matrix: w comes from view z only (indices 3, 7 and 15 zero, 11 not)
bool perspective(const float* m) {
    return std::fabs(m[3]) < 1e-4f && std::fabs(m[7]) < 1e-4f && std::fabs(m[15]) < 1e-4f && std::fabs(m[11]) > 0.5f;
}

void __stdcall hooked(void* params) {
    const float k = g_scale.load();
    g_calls.fetch_add(1);
    if (params == nullptr || !readable(params, OFF_CAMERA + sizeof(void*))) { g_real(params); return; }
    auto* bytes = (uint8_t*)params;
    const int32_t asked = *(int32_t*)(bytes + OFF_MODE);
    float* cam = *(float**)(bytes + OFF_CAMERA);
    bool ok = asked >= 0 && asked <= 3 && readable(cam, MATS * MAT_FLOATS * sizeof(float));
    for (int s = 0; ok && s < SETS; ++s) {
        const float* set = cam + s * 4 * MAT_FLOATS;
        ok = affine(set + M_W2V * MAT_FLOATS) && affine(set + M_V2W * MAT_FLOATS) && perspective(set + M_V2C * MAT_FLOATS);
    }
    if (!ok) { g_refused.fetch_add(1); g_real(params); return; }

    pick_mode(bytes, cam);
    float copy[MATS * MAT_FLOATS];
    if (k != 1.0f) {
        std::memcpy(copy, cam, sizeof(copy));
        for (int s = 0; s < SETS; ++s) {
            float* set = copy + s * 4 * MAT_FLOATS;
            for (int m : {M_W2V, M_V2W}) for (int i = 12; i <= 14; ++i) set[m * MAT_FLOATS + i] *= k;   // positions k times further
            for (int i = 12; i <= 15; ++i) set[M_V2C * MAT_FLOATS + i] *= k;                             // the near plane k times further
            for (int i : {3, 7, 11, 15}) set[M_C2V * MAT_FLOATS + i] /= k;                               // and its inverse
        }
        *(float**)(bytes + OFF_CAMERA) = copy;
        g_scaled.fetch_add(1);
    }
    const int32_t made = *(int32_t*)(bytes + OFF_MODE);
    const bool mode2 = made == MODE_PREVIOUS;
    // 2026-12-03: our own "what moves" picture for the both mode (ownmask.cpp; off unless the 10th number of the file says so)
    bool masked = false; int32_t type_was = 0;
    uint8_t* vel_desc = nullptr; ID3D12Resource* vel_was = nullptr; uint32_t vel_state_was = 0;   // velstats.cpp's candidate fix: the call's velocity picture swapped for one call
    if (made == MODE_COMBINED && readable(params, 160)) {
        auto* in0 = *(uint8_t**)(bytes + OFF_IN);
        auto* vel0 = *(uint8_t**)(bytes + OFF_VELOCITY);
        if (readable(in0, TEX_SIZE * 3)) {
            const ownmask::Tex depth{*(ID3D12Resource**)(in0 + TEX_SIZE + TEX_RESOURCE), *(uint32_t*)(in0 + TEX_SIZE + TEX_STATE)};
            const ownmask::Tex mv{*(ID3D12Resource**)(in0 + 2 * TEX_SIZE + TEX_RESOURCE), *(uint32_t*)(in0 + 2 * TEX_SIZE + TEX_STATE)};
            ownmask::Tex velocity{};
            if (readable(vel0, TEX_SIZE)) velocity = {*(ID3D12Resource**)(vel0 + TEX_RESOURCE), *(uint32_t*)(vel0 + TEX_STATE)};
            velstats::before_warp(*(ID3D12GraphicsCommandList**)(bytes + OFF_LIST), mv, depth, velocity, cam + 6 * MAT_FLOATS, *(int32_t*)(bytes + OFF_EYE), made);   // the probe (off unless asked for): the pictures as the injector handed them over
            if (velocity.r != nullptr) {
                if (ID3D12Resource* fixed = velstats::fixed_velocity(*(ID3D12GraphicsCommandList**)(bytes + OFF_LIST), mv, depth, velocity, cam + 6 * MAT_FLOATS)) {
                    vel_desc = vel0; vel_was = velocity.r; vel_state_was = velocity.state;
                    *(ID3D12Resource**)(vel0 + TEX_RESOURCE) = fixed; *(uint32_t*)(vel0 + TEX_STATE) = (uint32_t)0x80;   // D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE
                }
            }
            masked = ownmask::before_warp(*(ID3D12GraphicsCommandList**)(bytes + OFF_LIST), mv, depth, velocity, cam + 4 * MAT_FLOATS, cam + 6 * MAT_FLOATS, *(int32_t*)(bytes + OFF_EYE));   // the drawn eye's view and view-to-clip
            if (masked) { type_was = *(int32_t*)(bytes + OFF_MV_TYPE); *(int32_t*)(bytes + OFF_MV_TYPE) = MV_OBJECT_ONLY; }
        }
    }
    g_real(params);
    if (masked) *(int32_t*)(bytes + OFF_MV_TYPE) = type_was;
    if (vel_desc != nullptr) { *(ID3D12Resource**)(vel_desc + TEX_RESOURCE) = vel_was; *(uint32_t*)(vel_desc + TEX_STATE) = vel_state_was; }
    *(float**)(bytes + OFF_CAMERA) = cam;
    *(int32_t*)(bytes + OFF_MODE) = asked;

    // the made-up picture is on its way out: the hands' own pass (handpaste.cpp)
    if (readable(params, 160)) {
        auto* in = *(uint8_t**)(bytes + OFF_IN);
        auto* vel = *(uint8_t**)(bytes + OFF_VELOCITY);
        if (readable(in, TEX_SIZE * 3)) {
            handpaste::Call c;
            c.list = *(ID3D12GraphicsCommandList**)(bytes + OFF_LIST);
            c.eye = *(int32_t*)(bytes + OFF_EYE);
            c.camera = cam;
            c.color = *(ID3D12Resource**)(in + TEX_RESOURCE);
            c.color_state = *(uint32_t*)(in + TEX_STATE);
            c.depth = *(ID3D12Resource**)(in + TEX_SIZE + TEX_RESOURCE);
            c.velocity = readable(vel, TEX_SIZE) ? *(ID3D12Resource**)(vel + TEX_RESOURCE) : nullptr;
            c.previous_frame_mode = mode2; c.mode = made;
            static bool said = false;
            if (!said) { said = true; LOGI("%s warpscale: first call seen: eye %d, list %p, colour %p (state 0x%x), depth %p, velocity %p", TAG, c.eye, (void*)c.list, (void*)c.color, c.color_state, (void*)c.depth, (void*)c.velocity); }
            // 2026-11-14: is the game's velocity picture ever handed over? counted, and the call's tail shown once in play
            static int seen = 0, with_velocity = 0;
            ++seen; if (c.velocity != nullptr) ++with_velocity;
            if (seen == 2000 || seen == 6000) {
                const uint64_t* q = (const uint64_t*)bytes;
                LOGI("%s warpscale: %d calls, %d with a velocity picture; the call's words 9..19: %llx %llx %llx %llx %llx %llx %llx %llx %llx %llx %llx", TAG, seen, with_velocity,
                     (unsigned long long)q[9], (unsigned long long)q[10], (unsigned long long)q[11], (unsigned long long)q[12], (unsigned long long)q[13], (unsigned long long)q[14],
                     (unsigned long long)q[15], (unsigned long long)q[16], (unsigned long long)q[17], (unsigned long long)q[18], (unsigned long long)q[19]);
            }
            handpaste::after_warp(c);
            deband::after_warp(c.list, c.eye, c.color, c.color_state);   // last: the fog's contour lines, both eyes
        }
    }
}

// the injector reaches the warp through a delay-load import: find that table's slot for EvaluateFrameWarp
void** find_slot(HMODULE backend) {
    auto* base = (uint8_t*)backend;
    auto* dos = (IMAGE_DOS_HEADER*)base;
    auto* nt = (IMAGE_NT_HEADERS64*)(base + dos->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT];
    if (dir.VirtualAddress == 0) return nullptr;
    for (auto* d = (IMAGE_DELAYLOAD_DESCRIPTOR*)(base + dir.VirtualAddress); d->DllNameRVA != 0; ++d) {
        if (_stricmp((const char*)(base + d->DllNameRVA), "PDAFWPlugin.dll") != 0) continue;
        auto* names = (IMAGE_THUNK_DATA64*)(base + d->ImportNameTableRVA);
        auto* slots = (void**)(base + d->ImportAddressTableRVA);
        for (int i = 0; names[i].u1.AddressOfData != 0; ++i) {
            if (IMAGE_SNAP_BY_ORDINAL64(names[i].u1.Ordinal)) continue;
            auto* by_name = (IMAGE_IMPORT_BY_NAME*)(base + names[i].u1.AddressOfData);
            if (std::strcmp(by_name->Name, "EvaluateFrameWarp") == 0) return &slots[i];
        }
    }
    return nullptr;
}

void install() {
    HMODULE backend = GetModuleHandleW(L"UEVRBackend.dll");
    HMODULE warp = GetModuleHandleW(L"PDAFWPlugin.dll");
    if (backend == nullptr || warp == nullptr) return;   // the warp's file is loaded at the first warped frame: ask again
    auto* real = (EvaluateFn)GetProcAddress(warp, "EvaluateFrameWarp");
    void** slot = find_slot(backend);
    if (real == nullptr || slot == nullptr) { g_gave_up = true; LOGW("%s warpscale: the injector's link to the warp was not found, left alone", TAG); return; }
    if (*slot != (void*)real) return;   // not resolved yet (still the loader's stub): ask again after the first call
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) { g_gave_up = true; LOGW("%s warpscale: the link could not be written, left alone", TAG); return; }
    g_real = real;
    *slot = (void*)&hooked;
    VirtualProtect(slot, sizeof(void*), old, &old);
    g_slot = slot;
    LOGI("%s warpscale: standing in the injector's call to the frame warp; the scene is described %.2f times larger to it", TAG, g_scale.load());
}

void read_file() {
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_warpscale.txt";
    float v = settings::WARP_NEAR_SCALE, t = settings::WARP_TURN_DEG_PER_FRAME, h = settings::WARP_HAND_M_PER_S, near_m = settings::HANDPASTE_NEAR_M;
    int paste = settings::HANDPASTE_MODE, carry = settings::HANDPASTE_CARRY;
    static int last_carry = -1;
    int ticks = settings::DRAWNPOSE_HAND_TICKS; static int last_ticks = -99;
    int in3 = settings::HANDPASTE_IN_MODE3 ? 1 : 0; static int last_in3 = -1;
    float against = settings::HANDPASTE_AGAINST_ROOM;
    static float last_against = -1.0f;
    static int last_paste = -1; static float last_near = -1.0f;
    int mask = settings::OWNMASK_MODE, mark = 0; static int last_mask = -1, last_mark = -1;
    int guard = settings::HANDPASTE_NEAR_GUARD ? 1 : 0; static int last_guard = -1;
    float grow = settings::OWNMASK_BAR_GROW_PER_M, cap = settings::OWNMASK_BAR_CAP, mask_near = settings::OWNMASK_NEAR_M, first = settings::OWNMASK_BAR_FIRST;
    static float last_grow = -1.0f, last_cap = -1.0f, last_mask_near = -1.0f, last_bar = -1.0f, last_first = -1.0f;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) {
        float x = 0.0f, y = -1.0f, z = -1.0f, pm = -1.0f, pn = -1.0f, pa = -1.0f, pc = -1.0f, pt = 0.0f, p3 = -1.0f, pk = -1.0f, pmk = -1.0f, pg = -1.0f, pcap = -1.0f, pnl = -1.0f, pf = -1.0f, pg2 = -1.0f;
        const int n = fscanf_s(f, "%f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f", &x, &y, &z, &pm, &pn, &pa, &pc, &pt, &p3, &pk, &pmk, &pg, &pcap, &pnl, &pf, &pg2);
        if (n >= 16 && (pg2 == 0.0f || pg2 == 1.0f || pg2 == 2.0f)) guard = (int)pg2;
        if (n >= 15 && pf >= 1.0f && pf <= 100.0f) first = pf;
        if (n >= 14 && pnl >= 0.1f && pnl <= 10.0f) mask_near = pnl;
        if (n >= 13 && pcap >= 1.0f && pcap <= 100.0f) cap = pcap;
        if (n >= 12 && pg >= 0.0f && pg <= 100.0f) grow = pg;
        if (n >= 11 && (pmk == 0.0f || pmk == 1.0f)) mark = (int)pmk;
        if (n >= 10 && pk >= 0.0f && pk <= 4.0f) mask = (int)pk;
        if (n >= 9 && (p3 == 0.0f || p3 == 1.0f)) in3 = (int)p3;
        if (n >= 8 && pt >= -3.0f && pt <= 3.0f) ticks = (int)pt;
        if (n >= 7 && (pc == 0.0f || pc == 1.0f)) carry = (int)pc;
        if (n >= 6 && pa >= 0.0f && pa <= 1.0f) against = pa;
        if (n >= 4 && pm >= 0.0f && pm <= 4.0f) paste = (int)pm;
        if (n >= 5 && pn >= 0.1f && pn <= 10.0f) near_m = pn;
        if (n >= 3 && z >= 0.0f && z <= 100.0f) h = z;
        if (n >= 1 && x >= settings::WARP_NEAR_SCALE_MIN && x <= settings::WARP_NEAR_SCALE_MAX) v = x;
        if (n >= 2 && y >= 0.0f && y <= 45.0f) t = y;
        std::fclose(f);
    }
    if (t != g_turn_deg.load()) { LOGI("%s warpscale: mode 3 while the view turns more than %.2f degrees a frame (was %.2f; 0 = never)", TAG, t, g_turn_deg.load()); g_turn_deg.store(t); }
    if (against != last_against) { LOGI("%s warpscale: hands = near and moving against the room by more than %.4f", TAG, against); last_against = against; handpaste::set_against_room(against); }
    if (paste != last_paste || near_m != last_near) {
        LOGI("%s warpscale: the hands' own pass %s, near line %.2f m", TAG, paste == 0 ? "off" : paste == 1 ? "on" : paste == 2 ? "on with the tint" : "on without the hands' own shift", near_m);
        last_paste = paste; last_near = near_m; handpaste::set_mode(paste); handpaste::set_near(near_m);
    }
    if (mask != last_mask) { LOGI("%s warpscale: our own what-moves picture for the warp's both mode: %s (10th number)", TAG, mask == 0 ? "off" : mask == 1 ? "TEST, nothing moves" : mask == 2 ? "TEST, everything moves" : mask == 3 ? "near and drawn as a moving object" : "the graded bar"); last_mask = mask; ownmask::set_mode(mask); }
    const float bar = against > 0.0f ? against : settings::OWNMASK_BAR;
    if (bar != last_bar || grow != last_grow || cap != last_cap || mask_near != last_mask_near || first != last_first) {
        LOGI("%s warpscale: the graded bar: near things whole up to %.2f m; beyond, %.4f x %.1f growing %.2f a metre to at most %.1f times (14th, 6th, 15th, 12th, 13th number)", TAG, mask_near, bar, first, grow, cap);
        last_bar = bar; last_grow = grow; last_cap = cap; last_mask_near = mask_near; last_first = first; ownmask::set_bar(bar, first, grow, cap); ownmask::set_near(mask_near);
    }
    if (guard != last_guard) { LOGI("%s warpscale: the patch repaint leaves pixels with a near thing on them now: %s (16th number)", TAG, guard == 1 ? "ON" : guard == 2 ? "TEST, no patch repaint at all" : "off"); last_guard = guard; handpaste::set_near_guard(guard); }
    if (mark != last_mark) { LOGI("%s warpscale: the test mark on made-up pictures: %s (11th number)", TAG, mark == 1 ? "ON" : "off"); last_mark = mark; handpaste::set_mark(mark == 1); }
    if (in3 != last_in3) { LOGI("%s warpscale: the hands' own pass after a mode 3 call: %s", TAG, in3 == 1 ? "on" : "off"); last_in3 = in3; handpaste::set_in_mode3(in3 == 1); }
    if (ticks != last_ticks) { LOGI("%s warpscale: a view is paired with the hands of the record %d tick(s) later", TAG, ticks); last_ticks = ticks; drawnpose::set_hand_ticks(ticks); }
    if (carry != last_carry) { LOGI("%s warpscale: a made-up picture's hands follow %s", TAG, carry == 1 ? "the hand the game drew (drawnpose); a refused carry keeps the last good one" : carry == 2 ? "the hand the game drew (drawnpose); a refused carry falls back to the raw controller (as b032)" : "the raw controller (as b020-b029)"); last_carry = carry; handpaste::set_carry(carry); }
    if (h != g_hand_speed.load()) { LOGI("%s warpscale: mode 3 while a hand moves faster than %.2f m/s in the room (was %.2f; 0 = never)", TAG, h, g_hand_speed.load()); g_hand_speed.store(h); }
    if (v != g_scale.load()) { LOGI("%s warpscale: factor %.2f -> %.2f", TAG, g_scale.load(), v); g_scale.store(v); }
}
} // namespace

// a hand moving through the room is left a frame behind by mode 2 just like a turn leaves it: measured here, on the game thread
void watch_hands(float delta) {
    static UEVR_Vector3f last[2]{};
    static bool have = false;
    const float limit = g_hand_speed.load();
    if (limit <= 0.0f || delta <= 0.0f) { g_hands_fast.store(false); have = false; return; }
    const UEVR_TrackedDeviceIndex idx[2] = {API::VR::get_left_controller_index(), API::VR::get_right_controller_index()};
    bool fast = false;
    for (int i = 0; i < 2; ++i) {
        const auto p = API::VR::get_pose(idx[i]).position;
        if (have) {
            const float dx = p.x - last[i].x, dy = p.y - last[i].y, dz = p.z - last[i].z;
            const float speed = std::sqrt(dx * dx + dy * dy + dz * dz) / delta;
            if (speed > limit && speed < settings::WARP_HAND_SPEED_GLITCH) fast = true;   // faster than a hand can move = a tracking jump
        }
        last[i] = p;
    }
    have = true;
    g_hands_fast.store(fast);
}

void tick(float delta) {
    if (!settings::WARP_NEAR_SCALE_ON || g_gave_up) return;
    watch_hands(delta);
    velstats::tick(delta);
    g_file_timer += delta;
    if (g_file_timer >= 1.0f) {
        g_file_timer = 0.0f;
        read_file();
        if (g_slot == nullptr) install();
    }
    if (g_slot == nullptr) return;
    g_report_timer += delta;
    if (g_report_timer >= settings::WARP_REPORT_S) {
        g_report_timer = 0.0f;
        handpaste::report();
        ownmask::report();
        drawnpose::report();
        const int calls = g_calls.exchange(0), comb = g_combined.exchange(0), sw = g_switches.exchange(0);
        if (!g_first_logged || comb > 0 || g_refused.load() > 0) {
            g_first_logged = true;
            LOGI("%s warpscale: %d warp calls, %d made in mode 3 for a turn (%d switches), %d scaled, %d left alone (unexpected camera data)", TAG,
                 calls, comb, sw, g_scaled.exchange(0), g_refused.exchange(0));
        }
    }
}

} // namespace sh2vr::warpscale
