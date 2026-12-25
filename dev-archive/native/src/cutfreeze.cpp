// cutfreeze.cpp -- the last gameplay frame frozen into a cutscene's start (b122-b124), the eye held where the player last saw from.
// Split move-only from cutscreen.cpp on 2026-12-20 (tag pre-split-2026-12-20); see cutscreen.h.
#include "cutscreen.h"
#include "cutscreen_internal.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "bridge.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::cutscreen {

// ---- b122 (SH2-081): the last gameplay frame, frozen, a world to look around in --------------------------------------
// At the cutscene's first camera cut (before that frame is drawn) the camera manager still holds the last gameplay
// frame's place and direction [inferred, UE 5.1: the camera cache is written at the end of the world's tick, the cut
// comes in the sequence's evaluation before it]. James's own camera part is cut loose (the vaults' way, traversalview)
// and pinned there, and the view is handed back to James, so this frame and the following ones are drawn from the last
// gameplay spot whatever the cutscene does to him; the head stays free (the injector turns the view by the headset).
API::UObject* g_fz_cam = nullptr;      // James's camera part, cut loose
API::UObject* g_fz_cine = nullptr;     // the cutscene's camera actor, handed the view in the black
ue::Vec3 g_fz_rel{}; ue::Rot g_fz_relrot{};
ue::Vec3 g_fz_pin{};
bool g_fz_world_paused = false;
float g_fz_t = 0.0f;
// b123 (the reader's review of b122, 2026-12-19l): the view is checked every frame of the freeze, not only after the
// camera-cut handler; a proof line says who held the view and how far the drawn view was from the pin; the guard runs
// on the wall clock; an unpause that failed is retried; the camera part's return is read back.
// b124: the eye's base (before the head) kept every view outside a freeze, written back during one (on_pre_view)
std::atomic<bool> g_eye_hold{false};
double g_eye_pos[2][3] = {}, g_eye_rot[2][3] = {};
bool g_eye_have[2] = {false, false};
std::atomic<float> g_eye_moved{-1.0f};   // how far the eye would have gone without the hold (view 0, the first held view)
int g_fz_retakes = 0;
ULONGLONG g_fz_start_ms = 0;
float g_fz_unpause_retry = 0.0f;   // seconds left to retry an unpause that was refused
bool g_fz_proof[2] = {false, false};
bool in_move(API::UObject* pawn) {   // a vault, squeeze or crawl under way (traversalview.cpp's playing())
    auto** t = pawn != nullptr ? ue::prop<API::UObject*>(pawn, L"Traversal") : nullptr;
    if (t == nullptr || !ue::alive(*t)) return false;
    auto** cur = ue::prop<API::UObject*>(*t, L"CurrentlyPlayingTraversal");
    return cur != nullptr && *cur != nullptr && ue::alive(*cur);
}
int g_fz_said = 0;
bool fz_say() { return g_fz_said < 40 && ++g_fz_said > 0; }
int lastframe_wanted() {   // 0 off, 1 frozen world, 2 the world moving on; read at each call (only camera cuts call it)
    int mode = 0;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + settings::CUTSCENE_LASTFRAME_FILE;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") != 0 || f == nullptr) { mode = 0; return mode; }
    int v = 1; if (fscanf_s(f, "%d", &v) != 1) v = 1;
    std::fclose(f);
    mode = v == 2 ? 2 : 1;
    return mode;
}
bool view_to(API::UObject* target) {
    API::UObject* pc = API::get()->get_player_controller(0);
    return pc != nullptr && ue::alive(target) && ue::call(pc, L"SetViewTargetWithBlend", {ue::Arg(target), ue::Arg(0.0f), ue::Arg((int32_t)0), ue::Arg(0.0f), ue::Arg(false)});
}
bool world_pause(bool on) {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* gs = ue::cdo(L"Class /Script/Engine.GameplayStatics");
    bool ok = false;
    if (pawn == nullptr || gs == nullptr || !ue::call_ret(gs, L"SetGamePaused", {ue::Arg(pawn), ue::Arg(on)}, ok)) return false;
    return ok;
}
// in the hook: pin the view; false = nothing done (the caller goes the b120 way: black at once)
bool freeze_begin(API::UObject* cine) {
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    auto** c = pawn != nullptr ? ue::prop<API::UObject*>(pawn, L"Camera") : nullptr;
    ue::Vec3 at{}; ue::Rot rot{}; ue::Vec3 james{};
    if (in_move(pawn)) {   // the move's ride rewrites the camera part every frame, and its arm offset would be wrong after
        if (fz_say()) LOGI("%s cutfreeze: a vault, squeeze or crawl is under way: no freeze, black at once instead", TAG);
        return false;
    }
    if (cm == nullptr || !ue::alive(*cm) || c == nullptr || !ue::alive(*c) ||
        !ue::call_ret(*cm, L"GetCameraLocation", {}, at) || !ue::call_ret(*cm, L"GetCameraRotation", {}, rot)) {
        if (fz_say()) LOGW("%s cutfreeze: the last frame's camera or James's camera part could not be read: black at once instead", TAG);
        return false;
    }
    g_fz_cam = *c;
    if (auto* rel = ue::prop<ue::Vec3>(g_fz_cam, L"RelativeLocation")) g_fz_rel = *rel;
    if (auto* rr = ue::prop<ue::Rot>(g_fz_cam, L"RelativeRotation")) g_fz_relrot = *rr;
    const bool a = ue::call(g_fz_cam, L"SetAbsolute", {true, true, false});
    if (a) ue::call(g_fz_cam, L"K2_SetWorldLocationAndRotation", {at, rot, false});   // at once, in this tick (b074's lesson: never a frame at the origin)
    const bool v = a && view_to(pawn);
    ue::call_ret(pawn, L"K2_GetActorLocation", {}, james);
    const double dx = james.x - at.x, dy = james.y - at.y;
    if (fz_say()) LOGI("%s cutfreeze: the view pinned on the last gameplay frame at %.0f %.0f %.0f (pitch %.1f yaw %.1f; James now %.0f cm away across the ground: more than a step = the cutscene moved him); camera part cut loose %s, view handed back to James %s", TAG,
                       at.x, at.y, at.z, rot.pitch, rot.yaw, std::sqrt(dx * dx + dy * dy), a ? "made" : "REFUSED", v ? "made" : "REFUSED");
    if (!a || !v) { if (a) { if (auto* rel = ue::prop<ue::Vec3>(g_fz_cam, L"RelativeLocation")) *rel = g_fz_rel; ue::call(g_fz_cam, L"SetAbsolute", {false, false, false}); ue::call(g_fz_cam, L"K2_SetRelativeLocationAndRotation", {g_fz_rel, g_fz_relrot, false}); } g_fz_cam = nullptr; return false; }
    g_fz_cine = cine;
    g_fz_pin = at;
    g_eye_moved.store(-1.0f);
    g_eye_hold.store(g_eye_have[0]);   // b124: from the next view on, the eye stays where the player last saw from
    bridge::tell_lua("sh2vr_freeze", "1");   // b124: the pack takes it as a cutscene from this frame: the VR hands go at once
    if (fz_say()) LOGI("%s cutfreeze: the eye held where the player last saw from (%s)", TAG, g_eye_have[0] ? "kept" : "NOTHING KEPT: the eye follows the game");
    g_fz_retakes = 0; g_fz_proof[0] = g_fz_proof[1] = false;
    g_fz_start_ms = GetTickCount64();
    return true;
}
// b123: every frame of the freeze. The view back to James if anything took it (the play handler, a sequence track, a
// later tick), and twice a proof line: who holds the view, and how far the camera manager's view is from the pin.
void freeze_hold() {
    API::UObject* pc = API::get()->get_player_controller(0);
    API::UObject* pawn = API::get()->get_local_pawn(0);
    API::UObject* vt = nullptr;
    if (pc == nullptr || pawn == nullptr || !ue::call_ret(pc, L"GetViewTarget", {}, vt)) return;
    if (vt != pawn) {
        const bool v = view_to(pawn);
        if (++g_fz_retakes <= 3 && fz_say()) LOGI("%s cutfreeze: %.2f s, the view had gone to %s: back to James (%s; re-take %d)", TAG, g_fz_t, ue::name_of(vt).c_str(), v ? "made" : "REFUSED", g_fz_retakes);
    }
    const int k = g_fz_t < 0.1f ? -1 : (g_fz_t < 0.4f ? 0 : 1);
    if (k < 0 || g_fz_proof[k]) return;
    g_fz_proof[k] = true;
    auto** cm = ue::prop<API::UObject*>(pc, L"PlayerCameraManager");
    ue::Vec3 at{};
    if (cm == nullptr || !ue::alive(*cm) || !ue::call_ret(*cm, L"GetCameraLocation", {}, at)) return;
    const double dx = at.x - g_fz_pin.x, dy = at.y - g_fz_pin.y, dz = at.z - g_fz_pin.z;
    const float em = g_eye_moved.load();
    if (fz_say()) LOGI("%s cutfreeze: %.2f s PROOF: the view held by %s, the camera manager's view %.0f cm from the pin (%d re-take(s) so far); the eye held: %s, it would have jumped %.0f cm without the hold", TAG, g_fz_t, ue::name_of(vt == pawn ? pawn : vt).c_str(), std::sqrt(dx * dx + dy * dy + dz * dz), g_fz_retakes, g_eye_hold.load() ? "yes" : "NO", em < 0.0f ? -1.0 : (double)em);
}
// in black (or given up): the world on again, the camera part back on its arm (place first, tie second: b089), the
// view to the cutscene's camera
void freeze_end(bool to_cutscene) {
    if (g_fz_world_paused) {
        const bool ok = world_pause(false); g_fz_world_paused = false;
        if (!ok) g_fz_unpause_retry = settings::CUTSCENE_FREEZE_UNPAUSE_RETRY_S;   // b123: retried every frame (tick)
        if (fz_say()) LOGI("%s cutfreeze: the world on again (%s)", TAG, ok ? "made" : "REFUSED: retried every frame");
    }
    double off = -1.0;
    if (ue::alive(g_fz_cam)) {
        if (auto* rel = ue::prop<ue::Vec3>(g_fz_cam, L"RelativeLocation")) *rel = g_fz_rel;
        if (auto* rr = ue::prop<ue::Rot>(g_fz_cam, L"RelativeRotation")) *rr = g_fz_relrot;
        ue::call(g_fz_cam, L"SetAbsolute", {false, false, false});
        ue::call(g_fz_cam, L"K2_SetRelativeLocationAndRotation", {g_fz_rel, g_fz_relrot, false});
        if (auto* rel = ue::prop<ue::Vec3>(g_fz_cam, L"RelativeLocation")) {   // b123: read back
            const double dx = rel->x - g_fz_rel.x, dy = rel->y - g_fz_rel.y, dz = rel->z - g_fz_rel.z;
            off = std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    }
    if (fz_say()) LOGI("%s cutfreeze: the camera part's arm offset read back %s (%.0f cm from the one it had before the freeze)", TAG, off < 0.0 ? "UNREADABLE" : off < 1.0 ? "right" : "WRONG", off);
    g_fz_cam = nullptr;
    g_eye_hold.store(false);   // b124
    bridge::tell_lua("sh2vr_freeze", "0");
    const bool v = to_cutscene && view_to(g_fz_cine);
    if (fz_say()) LOGI("%s cutfreeze: %.2f s, the freeze ended (%s); the camera part back on its arm%s", TAG, g_fz_t, to_cutscene ? "in black" : "GIVEN UP or the cutscene stopped",
                       to_cutscene ? (v ? ", the view to the cutscene's camera" : ", the view to the cutscene's camera REFUSED (the camera is gone?)") : "");
    g_fz_cine = nullptr;
}

void on_pre_view(int view_index, void* position, void* rotation, bool is_double) {
    fade_at_view();   // b198
    if (!is_double || position == nullptr || rotation == nullptr || view_index < 0 || view_index > 1) return;
    auto* p = static_cast<double*>(position);   // FVector: x, y, z
    auto* r = static_cast<double*>(rotation);   // FRotator: pitch, yaw, roll
    if (!g_eye_hold.load()) {
        for (int k = 0; k < 3; ++k) { g_eye_pos[view_index][k] = p[k]; g_eye_rot[view_index][k] = r[k]; }
        g_eye_have[view_index] = true;
        return;
    }
    if (!g_eye_have[view_index]) return;
    if (view_index == 0 && g_eye_moved.load() < 0.0f) {
        const double dx = p[0] - g_eye_pos[0][0], dy = p[1] - g_eye_pos[0][1], dz = p[2] - g_eye_pos[0][2];
        g_eye_moved.store((float)std::sqrt(dx * dx + dy * dy + dz * dz));
    }
    for (int k = 0; k < 3; ++k) { p[k] = g_eye_pos[view_index][k]; r[k] = g_eye_rot[view_index][k]; }
}

} // namespace sh2vr::cutscreen
