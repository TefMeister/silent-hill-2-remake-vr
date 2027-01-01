// traversalview.cpp -- see traversalview.h.
// Which step runs last (PROTOCOL 11): whether a mesh is in the main pass is read by the renderer when it builds the
// frame, after the game's tick and ours; nothing of the game's sets these two switches in play, and the read-back at
// the next look says so if something did.
#include "traversalview.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "common.h"
#include "deathhide.h"
#include "deathview.h"
#include "deathwatch.h"
#include "firstperson.h"
#include "settings.h"
#include "settings_play.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::traversalview {

namespace {
float g_since = 0.0f, g_quiet = 0.0f;
bool g_in = false, g_hidden = false, g_check = false;
API::UObject* g_body = nullptr;
int g_said = 0;
// the numbers of sh2vr_traversal.txt: mode (0 the game's own view, 1 glide, 2 ride James's head), body hidden (0/1), VR arms hidden (0/1)
int g_mode = settings::TRAVERSAL_VIEW_MODE;
bool g_hide_body = settings::TRAVERSAL_VIEW_HIDE_BODY, g_hide_arms = settings::TRAVERSAL_VIEW_HIDE_ARMS;
bool g_no_anim = settings::TRAVERSAL_VIEW_NO_CAMERA_ANIM;
float g_file_since = 1.0f;
bool g_file_said = false;
// b131 [ID SH2-088]: this move shows James's own body and arms instead of our VR arms (a vault or a climb)
bool g_own_on = settings::TRAVERSAL_VIEW_OWN_BODY_IN_VAULTS;   // the setting, after the switch file
bool g_own = false;                                           // this move uses it
float g_own_body_wait = 0.0f;                                 // b132: the body stays invisible this much longer at the start
int g_own_reshown = 0;                                        // times something hid his arms again during the move
// riding the head: James's own camera part is cut loose from its arm for the move and put between his eyes each frame
API::UObject* g_cam = nullptr;
bool g_riding = false, g_ride_proof = false;
ue::Vec3 g_cam_rel{}, g_want{};
double g_worst_cm = 0.0;
int g_ride_frames = 0;
// b076, Tefa worn: "when squeezing through, camera goes through the left side of the wall a little". James leans his
// head into the wall as he shuffles; his body's middle line (the actor's place) is what the game keeps clear of the
// walls. In a squeeze the view is drawn sideways from the eyes towards that middle line by this share (height kept).
double g_squeeze_centre = settings::TRAVERSAL_VIEW_SQUEEZE_CENTRE;
int g_kind = 0;
API::UObject* g_ride_pawn = nullptr;
// the way back: after the move the view stays at the eyes until the arm's own end is near again, then glides onto it
bool g_returning = false;
float g_return_wait = 0.0f, g_return_t = 0.0f;
double g_return_gap0 = 0.0;
// b088: the glide back's length and a crawl's eye lift, both from sh2vr_traversal.txt (6th: hundredths of a second, 7th: cm)
float g_blend_s = settings::TRAVERSAL_VIEW_RETURN_BLEND_S;
double g_crawl_lift = settings::TRAVERSAL_VIEW_CRAWL_LIFT_CM;
double g_sq_fwd = settings::TRAVERSAL_VIEW_SQUEEZE_FORWARD_CM, g_sq_lift = settings::TRAVERSAL_VIEW_SQUEEZE_LIFT_CM;   // b135, live: sh2vr_squeeze.txt
double g_move_t = 0.0;            // b135: seconds since this move began
ue::Vec3 g_sq_dir{0.0, 0.0, 0.0};  // b135: James's way through the squeeze (his velocity, flat, the last one that moved)
API::UObject* g_arm = nullptr;
bool say() { return g_said < settings::TRAVERSAL_VIEW_LOG_MAX && ++g_said > 0; }
float g_frame_ms = 0.0f;   // the last tick's length, for the probe lines

constexpr int DEATH = 5;   // b226 [ID SH2-205]: not one of the game's moves: James's health is gone (deathview.cpp)
const char* kind_name(int k) { return k == DEATH ? "death" : k == 1 ? "crawl" : k == 2 ? "squeeze" : k == 3 ? "vault" : k == 4 ? "climb" : "a move of an unknown kind"; }

// b077: a spot just used is closed for a moment. From b073 on (the pack's turn-to-the-view snap off during a move) a
// squeeze took James through and STRAIGHT BACK: 6 of 7 squeezes on b073 to b076 ended on the side they began, the
// second move starting 0.15 s or more after the first ended [measured 2026-12-09/10, the watcher: James's place and
// facing, in at yaw 180, back at yaw 0]. The spot's own switch SetUnavailable closes it; it is opened again
// TRAVERSAL_VIEW_COOLDOWN_S later. Both calls are read back and logged.
API::UObject* g_spot = nullptr;      // the traversal part of the spot being used
API::UObject* g_closed = nullptr;    // the spot closed now
float g_closed_s = 0.0f;
void close_spot(API::UObject* pawn) {
    if (settings::TRAVERSAL_VIEW_COOLDOWN_S <= 0.0f || !ue::alive(g_spot)) return;
    bool un = false;
    const bool a = ue::call(g_spot, L"SetUnavailable", {true, ue::Arg(pawn)});
    ue::call_ret(g_spot, L"IsUnavailable", {}, un);
    g_closed = g_spot; g_closed_s = settings::TRAVERSAL_VIEW_COOLDOWN_S;
    if (say()) LOGI("%s traversalview: the spot just used is closed for %.1f s so the move cannot start again by itself (call %s, the spot says unavailable: %d)", TAG, settings::TRAVERSAL_VIEW_COOLDOWN_S, a ? "made" : "REFUSED", un ? 1 : 0);
}
void reopen_spot(API::UObject* pawn, float dt) {
    if (g_closed == nullptr) return;
    g_closed_s -= dt;
    if (g_closed_s > 0.0f) return;
    if (ue::alive(g_closed)) {
        bool un = true;
        ue::call(g_closed, L"SetUnavailable", {false, ue::Arg(pawn)});
        ue::call_ret(g_closed, L"IsUnavailable", {}, un);
        if (say()) LOGI("%s traversalview: the spot is open again (it says unavailable: %d)", TAG, un ? 1 : 0);
    }
    g_closed = nullptr;
}

// the move playing now: 0 = none, else its kind (255 = playing, kind unread)
int playing(API::UObject* pawn) {
    auto** t = ue::prop<API::UObject*>(pawn, L"Traversal");
    if (t == nullptr || !ue::alive(*t)) return 0;
    auto** cur = ue::prop<API::UObject*>(*t, L"CurrentlyPlayingTraversal");
    if (cur == nullptr || *cur == nullptr || !ue::alive(*cur)) return 0;
    g_spot = *cur;
    auto* kind = ue::prop<uint8_t>(*cur, L"Type");
    return kind != nullptr && *kind != 0 ? *kind : 255;
}

bool flag(API::UObject* o, const wchar_t* name, bool& v) {
    auto* p = o->get_class()->find_property(name);
    if (p == nullptr) return false;
    v = static_cast<API::FBoolProperty*>(p)->get_value_from_object(o);
    return true;
}

void read_file(float delta) {
    g_file_since += delta;
    if (g_file_since < 1.0f) return;
    g_file_since = 0.0f;
    int mode = settings::TRAVERSAL_VIEW_MODE; bool body = settings::TRAVERSAL_VIEW_HIDE_BODY, arms = settings::TRAVERSAL_VIEW_HIDE_ARMS;
    const std::wstring path = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_traversal.txt";
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"r") == 0 && f != nullptr) {
        int m = -1, b = -1, a = -1, c = -1, sq = -1, bl = -1, li = -1;
        const int n = fscanf_s(f, "%d %d %d %d %d %d %d", &m, &b, &a, &c, &sq, &bl, &li);
        g_blend_s = n >= 6 && bl >= 0 && bl <= 500 ? bl / 100.0f : settings::TRAVERSAL_VIEW_RETURN_BLEND_S;
        g_crawl_lift = n >= 7 && li >= -30 && li <= 30 ? (double)li : settings::TRAVERSAL_VIEW_CRAWL_LIFT_CM;
        g_squeeze_centre = n >= 5 && sq >= 0 && sq <= 100 ? sq / 100.0 : settings::TRAVERSAL_VIEW_SQUEEZE_CENTRE;
        if (n >= 4 && (c == 0 || c == 1)) g_no_anim = c == 1;
        if (n >= 1 && m >= 0 && m <= 2) mode = m;
        if (n >= 2 && (b == 0 || b == 1)) body = b == 1;
        if (n >= 3 && (a == 0 || a == 1)) arms = a == 1;
        std::fclose(f);
    }
    {   // b135: the squeeze's glide forward and its height, live
        double fw = settings::TRAVERSAL_VIEW_SQUEEZE_FORWARD_CM, lf = settings::TRAVERSAL_VIEW_SQUEEZE_LIFT_CM;
        FILE* g = nullptr;
        if (_wfopen_s(&g, (appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_squeeze.txt").c_str(), L"r") == 0 && g != nullptr) {
            int a = -999, b = -999;
            const int n = fscanf_s(g, "%d %d", &a, &b);
            if (n >= 1 && a >= -30 && a <= 40) fw = a;
            if (n >= 2 && b >= -30 && b <= 30) lf = b;
            std::fclose(g);
        }
        if (fw != g_sq_fwd || lf != g_sq_lift) LOGI("%s traversalview: a squeeze now glides the view %.0f cm along the way out and back, %.0f cm up (sh2vr_squeeze.txt)", TAG, fw, lf);
        g_sq_fwd = fw; g_sq_lift = lf;
    }
    const bool own = settings::TRAVERSAL_VIEW_OWN_BODY_IN_VAULTS && GetFileAttributesW((appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_vaultbody_off.txt").c_str()) == INVALID_FILE_ATTRIBUTES;
    if (own != g_own_on || !g_file_said) {
        g_own_on = own;
        LOGI("%s traversalview: in a vault or climb %s (sh2vr_vaultbody_off.txt %s)", TAG, own ? "James's own body and arms are shown and the VR arms hidden" : "neither James's body nor the VR arms are shown (the b130 way)", own ? "absent" : "found");
    }
    static float said_blend = -1.0f; static double said_lift = -999.0;
    if (!g_file_said || mode != g_mode || body != g_hide_body || arms != g_hide_arms || said_blend != g_blend_s || said_lift != g_crawl_lift) {
        g_file_said = true; g_mode = mode; g_hide_body = body; g_hide_arms = arms; said_blend = g_blend_s; said_lift = g_crawl_lift;
        LOGI("%s traversalview: the glide back after a move takes %.2f s; a crawl lifts the eye point %.0f cm (sh2vr_traversal.txt 6th: hundredths of a second, 7th: cm)", TAG, g_blend_s, g_crawl_lift);
        LOGI("%s traversalview: in a vault, squeeze, crawl or climb the view %s; James's body %s; the VR arms %s (sh2vr_traversal.txt: mode 0/1/2, body hidden 0/1, arms hidden 0/1)", TAG,
             mode == 2 ? "RIDES JAMES'S HEAD (between his eyes)" : mode == 1 ? "glides where the game's camera part is" : "is left to the game", body ? "hidden" : "drawn", arms ? "hidden" : "drawn");
    }
}

// The flash at the button press (Tefa, worn, b072; his clip: ONE frame from the game's pulled-back camera, blown out
// white): a traversal spot names a camera animation (its class and its asset, two soft references in
// CameraAnimationAbove / CameraAnimationBelow); the game starts it with the move and it takes the view for the frame
// before firstperson.cpp hands it back. Here the two references are emptied on every spot the pawn's traversal part
// manages (the spots near James), so the game has no camera animation to start. Which step runs last: the game reads
// the references when the move starts; they are emptied up to TRAVERSAL_VIEW_SPOTS_S before, and nothing writes them
// in play. The proof is firstperson's own line: "the game's camera animation took the view" must stop appearing.
int g_spots_done = 0;
float g_spots_since = 0.0f;
void quiet_spot_cameras(API::UObject* pawn, float delta) {
    g_spots_since += delta;
    if (g_spots_since < settings::TRAVERSAL_VIEW_SPOTS_S) return;
    g_spots_since = 0.0f;
    if (!g_no_anim || g_mode == 0 || !firstperson::on()) return;
    auto** t = ue::prop<API::UObject*>(pawn, L"Traversal");
    if (t == nullptr || !ue::alive(*t)) return;
    struct Arr { API::UObject** data; int32_t num; int32_t max; };
    auto* list = ue::prop<Arr>(*t, L"ManagedTraversalComponents");
    auto* cls = ue::find_class(L"Class /Script/SHProto.SHTraversalObstacleComponent");
    if (list == nullptr || cls == nullptr || list->data == nullptr) return;
    for (int32_t i = 0; i < list->num && i < 32; ++i) {
        API::UObject* comp = list->data[i];
        if (!ue::alive(comp) || !comp->is_a(cls)) continue;
        int emptied = 0;
        for (const wchar_t* field : {L"CameraAnimationAbove", L"CameraAnimationBelow"}) {
            auto* s = ue::prop<uint8_t>(comp, field);
            if (s == nullptr) continue;
            for (size_t ref : {settings::CAMERA_ANIM_CLASS_OFFSET, settings::CAMERA_ANIM_ASSET_OFFSET}) {
                uint64_t* path = (uint64_t*)(s + ref + settings::SOFT_REF_PATH_OFFSET);   // the reference's two names: package, asset
                if (path[0] != 0 || path[1] != 0) { path[0] = 0; path[1] = 0; ((uint64_t*)(s + ref))[0] = 0; ++emptied; }
            }
        }
        if (emptied > 0) { ++g_spots_done; if (say()) LOGI("%s traversalview: %s: its camera animation taken out (%d reference(s) emptied; %d spot(s) so far)", TAG, ue::name_of(comp).c_str(), emptied, g_spots_done); }
    }
}

bool eyes(API::UObject* body, ue::Vec3& mid) {
    ue::Vec3 l{}, r{};
    if (!ue::call_ret(body, L"GetSocketLocation", {ue::name(settings::TRAVERSAL_VIEW_EYE_L)}, l) || !ue::call_ret(body, L"GetSocketLocation", {ue::name(settings::TRAVERSAL_VIEW_EYE_R)}, r)) return false;
    mid = ue::Vec3{(l.x + r.x) * 0.5, (l.y + r.y) * 0.5, (l.z + r.z) * 0.5};
    return true;
}

void ride_begin(API::UObject* pawn) {
    auto** c = ue::prop<API::UObject*>(pawn, L"Camera");
    g_cam = c != nullptr && ue::alive(*c) ? *c : nullptr;
    ue::Vec3 mid{};
    if (g_cam == nullptr || !ue::alive(g_body) || !eyes(g_body, mid)) { if (say()) LOGW("%s traversalview: cannot ride the head (camera part %d, body %d, eye bones read %d): the view stays the game's", TAG, g_cam != nullptr, ue::alive(g_body), 0); g_cam = nullptr; return; }
    if (auto* rel = ue::prop<ue::Vec3>(g_cam, L"RelativeLocation")) g_cam_rel = *rel;
    const bool a = ue::call(g_cam, L"SetAbsolute", {true, false, false});
    // b074: AT ONCE to the eyes, in this same tick. Cut loose, the part reads its old place on the arm (0, 0, 0) as a
    // place in the WORLD: for the one frame until the next ride_frame the view sat at the map's origin, far outside the
    // town. That was the white frame and the pink light after it (Tefa's clip of b073, worn: one frame all white, then
    // purple lighting for a few frames; mine, not the game's camera).
    if (a) { g_want = mid; ue::call(g_cam, L"K2_SetWorldLocation", {mid, false}); }
    g_riding = a; g_returning = false; g_worst_cm = 0.0; g_ride_frames = 0; g_ride_proof = false;
    auto** arm = ue::prop<API::UObject*>(pawn, L"SpringArm");
    g_arm = arm != nullptr && ue::alive(*arm) ? *arm : nullptr;
    if (say()) LOGI("%s traversalview: the camera part cut loose from its arm for the move (call %s); it rides between James's eyes", TAG, a ? "made" : "REFUSED");
}

// b089 probe ([ID SH2-008]; Tefa worn b088: "for a frame i see the image James body is facing right after the vault
// ends, then back to where i'm looking"; his clip: ONE frame, twice, about where the hand-back is). For a few frames
// after the move ends and around the hand-back, every tick: where the game's own camera was and pointed, where the
// camera part is, the control direction, James's facing, and the injector's own turn offset. Read in our tick, so each
// line is the picture drawn one frame before.
int g_probe_left = 0, g_probe_lines = 0, g_probe_n = 0;
const char* g_probe_why = "";
API::UObject* g_probe_cam = nullptr;
void probe_start(const char* why, int frames) { g_probe_why = why; g_probe_left = frames; g_probe_n = 0; }
// b091: the hand-over of the head's turn comes at no fixed time after a move (0.05 s to over 2 s, b089/b090 logs), so
// the probe also starts by itself in the tick the injector's turn offset jumps, and says what the tick before held.
float g_off_y = 0.0f, g_off_w = 1.0f; double g_cam_yaw_before = 0.0; bool g_off_known = false;
void probe_start(const char* why, int frames);
void offset_watch() {
    UEVR_Quaternionf q{};
    API::get()->param()->vr->get_rotation_offset(&q);
    API::UObject* pc = API::get()->get_player_controller(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    ue::Rot rot{};
    if (cm != nullptr && ue::alive(*cm)) ue::call_ret(*cm, L"GetCameraRotation", {}, rot);
    const float dot = q.y * g_off_y + q.w * g_off_w;   // the two offsets' likeness: 1 = the same turn
    if (g_off_known && (dot < 0.0f ? -dot : dot) < settings::TRAVERSAL_VIEW_PROBE_JUMP_DOT && g_probe_lines < settings::TRAVERSAL_VIEW_PROBE_MAX) {
        LOGI("%s traversalview: probe: the injector's turn offset JUMPED in one tick: it was %.3f / %.3f with the game's camera pointing yaw %.1f; now %.3f / %.3f with the camera (the frame just drawn) at yaw %.1f", TAG, g_off_y, g_off_w, g_cam_yaw_before, q.y, q.w, rot.yaw);
        if (g_probe_left <= 0) probe_start("after the offset jumped", 4);
    }
    g_off_y = q.y; g_off_w = q.w; g_cam_yaw_before = rot.yaw; g_off_known = true;
}
void probe() {
    offset_watch();
    if (g_probe_left <= 0) return;
    --g_probe_left; ++g_probe_n;
    if (g_probe_lines >= settings::TRAVERSAL_VIEW_PROBE_MAX) return;
    API::UObject* pc = API::get()->get_player_controller(0);
    API::UObject* pawn = API::get()->get_local_pawn(0);
    auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
    if (cm == nullptr || !ue::alive(*cm)) return;
    ue::Vec3 at{}, part{}; ue::Rot rot{}, ctl{}, prot{}, jr{};
    ue::call_ret(*cm, L"GetCameraLocation", {}, at); ue::call_ret(*cm, L"GetCameraRotation", {}, rot);
    ue::call_ret(pc, L"GetControlRotation", {}, ctl);
    if (ue::alive(g_probe_cam)) { ue::call_ret(g_probe_cam, L"K2_GetComponentLocation", {}, part); ue::call_ret(g_probe_cam, L"K2_GetComponentRotation", {}, prot); }
    if (pawn != nullptr) ue::call_ret(pawn, L"K2_GetActorRotation", {}, jr);
    UEVR_Quaternionf q{};
    API::get()->param()->vr->get_rotation_offset(&q);
    ++g_probe_lines;
    LOGI("%s traversalview: probe %s #%d (%.1f ms): the game's camera at %.0f %.0f %.0f pointing pitch %.1f yaw %.1f roll %.1f; the camera part at %.0f %.0f %.0f yaw %.1f; control yaw %.1f pitch %.1f; James faces %.1f; the injector's turn offset %.3f %.3f %.3f %.3f",
         TAG, g_probe_why, g_probe_n, g_frame_ms, at.x, at.y, at.z, rot.pitch, rot.yaw, rot.roll, part.x, part.y, part.z, prot.yaw, ctl.yaw, ctl.pitch, jr.yaw, q.x, q.y, q.z, q.w);
}

// every frame of the move: the place between the eyes; and the proof, one frame on: where the game's camera really was
void ride_end();
float g_frame = 0.0f;
double g_riding_done_gap = 0.0;
void ride_frame() {
    if (!g_riding || !ue::alive(g_cam) || !ue::alive(g_body)) return;
    if (g_ride_proof) {
        API::UObject* pc = API::get()->get_player_controller(0);
        auto** cm = pc != nullptr ? ue::prop<API::UObject*>(pc, L"PlayerCameraManager") : nullptr;
        ue::Vec3 at{};
        if (cm != nullptr && ue::alive(*cm) && ue::call_ret(*cm, L"GetCameraLocation", {}, at)) {
            const double dx = at.x - g_want.x, dy = at.y - g_want.y, dz = at.z - g_want.z, d = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (d > g_worst_cm) g_worst_cm = d;
            ++g_ride_frames;
        }
    }
    ue::Vec3 mid{};
    if (!eyes(g_body, mid)) return;
    if (g_kind == 2 && g_squeeze_centre > 0.0 && ue::alive(g_ride_pawn)) {
        ue::Vec3 j{};
        if (ue::call_ret(g_ride_pawn, L"K2_GetActorLocation", {}, j)) { mid.x += (j.x - mid.x) * g_squeeze_centre; mid.y += (j.y - mid.y) * g_squeeze_centre; }
    }
    if (g_in) g_move_t += g_frame;
    if (g_kind == 2 && !g_returning && g_sq_fwd != 0.0 && ue::alive(g_ride_pawn)) {   // b135: forward out and back through a squeeze
        ue::Vec3 v{};
        if (ue::call_ret(g_ride_pawn, L"GetVelocity", {}, v)) {
            const double sp = std::sqrt(v.x * v.x + v.y * v.y);
            if (sp > 5.0) g_sq_dir = ue::Vec3{v.x / sp, v.y / sp, 0.0};
        }
        const double T = settings::TRAVERSAL_VIEW_SQUEEZE_S, t = g_move_t < T ? g_move_t : T;
        const double k = std::sin(3.14159265358979 * t / T);
        if (k > 0.0) { mid.x += g_sq_dir.x * g_sq_fwd * k; mid.y += g_sq_dir.y * g_sq_fwd * k; }
    }
    const double lift = g_kind == 1 ? g_crawl_lift : g_kind == 2 ? g_sq_lift : 0.0;   // b088: a crawl's eye point a little higher (Tefa); b135: a squeeze's too
    if (lift != 0.0 && !g_returning) mid.z += lift;
    if (g_kind == DEATH && !g_returning) {   // his eyes come down to the boards: never under them, wherever the player's own head is
        ue::Vec3 feet{};
        if (ue::call_ret(g_body, L"K2_GetComponentLocation", {}, feet))
            mid.z = eyes_over_floor(mid.z, feet.z, (API::VR::get_pose(API::VR::get_hmd_index()).position.y - API::VR::get_standing_origin().y) * 100.0, settings::DEATH_ABOVE_FLOOR_CM);
    }
    if (g_returning) {
        if (lift != 0.0) mid.z += lift * (1.0 - (double)(g_return_t < 1.0f ? g_return_t : 1.0f));
        ue::Vec3 end{};
        const bool got = ue::alive(g_arm) && ue::call_ret(g_arm, L"GetSocketLocation", {ue::name(settings::TRAVERSAL_VIEW_ARM_END)}, end);
        const double gap = got ? std::sqrt((end.x - mid.x) * (end.x - mid.x) + (end.y - mid.y) * (end.y - mid.y) + (end.z - mid.z) * (end.z - mid.z)) : 0.0;
        if (g_return_t <= 0.0f) {   // waiting for the arm to come back near
            if (g_return_wait == 0.0f) g_return_gap0 = gap;
            g_return_wait += g_frame;
            if (!got || gap < settings::TRAVERSAL_VIEW_RETURN_NEAR_CM || g_return_wait >= settings::TRAVERSAL_VIEW_RETURN_WAIT_S) g_return_t = 0.0001f;
        } else {
            const float before = g_return_t;
            g_return_t += g_frame / (g_blend_s > 0.0f ? g_blend_s : 0.001f);
            if (before < settings::TRAVERSAL_VIEW_PROBE_GLIDE_FROM && g_return_t >= settings::TRAVERSAL_VIEW_PROBE_GLIDE_FROM) { g_probe_cam = g_cam; probe_start("the glide's end", settings::TRAVERSAL_VIEW_PROBE_FRAMES); }
        }
        if (g_return_t >= 1.0f || !got) {
            g_returning = false;
            const double gap0 = g_return_gap0, waited = g_return_wait;
            g_riding_done_gap = gap;
            ride_end();
            if (say()) LOGI("%s traversalview: the way back: the arm's end was %.0f cm from the eyes when the move ended, %.0f cm when the glide began after %.1f s", TAG, gap0, gap, waited);
            return;
        }
        if (g_return_t > 0.0f) {
            const double t = g_return_t * g_return_t * (3.0 - 2.0 * g_return_t);
            mid = ue::Vec3{mid.x + (end.x - mid.x) * t, mid.y + (end.y - mid.y) * t, mid.z + (end.z - mid.z) * t};
        }
        g_ride_proof = false;   // the proof counts the ride itself, not the glide back
    } else g_ride_proof = true;
    g_want = mid;
    ue::call(g_cam, L"K2_SetWorldLocation", {mid, false});
}

void ride_end() {
    if (!g_riding) return;
    g_riding = false;
    if (ue::alive(g_cam)) {
        // b089: which step runs last. Tied to the arm again, the part reads its place field as a place ON THE ARM; the
        // field still held a place in the WORLD (the glide's last point), so for the length of the SetAbsolute call
        // the part sat far outside the town (the same fault as b074's at the start, at the end). The field is now put
        // back first, the tie made second, the engine's own setter third. sh2vr_oldhandback.txt in the profile = the
        // b088 order (A/B).
        const bool old_order = GetFileAttributesW((appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_oldhandback.txt").c_str()) != INVALID_FILE_ATTRIBUTES;
        if (!old_order) if (auto* rel = ue::prop<ue::Vec3>(g_cam, L"RelativeLocation")) *rel = g_cam_rel;
        const bool a = ue::call(g_cam, L"SetAbsolute", {false, false, false});
        ue::call(g_cam, L"K2_SetRelativeLocation", {g_cam_rel, false});
        if (say()) LOGI("%s traversalview: the hand-back's order: %s", TAG, old_order ? "the b088 one (sh2vr_oldhandback.txt found): tie first, place second" : "place first, tie second (b089)");
        g_probe_cam = g_cam; probe_start("after the hand-back", settings::TRAVERSAL_VIEW_PROBE_FRAMES);
        ue::Vec3 now{};   // b088, proof of effect: the jump left at the hand-back (the last glide point against the part's place on its arm)
        if (ue::call_ret(g_cam, L"K2_GetComponentLocation", {}, now) && say()) {
            const double jx = now.x - g_want.x, jy = now.y - g_want.y, jz = now.z - g_want.z;
            LOGI("%s traversalview: the hand-back: the view moved %.1f cm in the last step (the glide's last point to the part's place on its arm)", TAG, std::sqrt(jx * jx + jy * jy + jz * jz));
        }
        if (say()) LOGI("%s traversalview: the camera part back on its arm (call %s). Proof of the ride: over %d frames the game's own camera was at most %.1f cm from the place between the eyes it was sent to one frame before (%s)", TAG, a ? "made" : "REFUSED", g_ride_frames, g_worst_cm, g_ride_frames == 0 ? "NOT measured" : g_worst_cm < settings::TRAVERSAL_VIEW_RIDE_OK_CM ? "it rode the head" : "it did NOT follow: something else places the camera");
    }
    g_cam = nullptr;
}

// b079 (Tefa worn, 2026-12-10: "can James body be removed from the squeeze and just arms left for the duration of any
// vault?"): the body is made invisible outright, not only taken out of two passes (that way left "James see through
// outline", b070). So that it goes on moving him and its eye bones go on being placed while unseen, its animation
// is told to tick and refresh its bones always for the move (VisibilityBasedAnimTickOption 0); the old value goes
// back with the body.
uint8_t g_tick_was = 255;
void draw_body(bool draw, const char* why) {
    if (!ue::alive(g_body)) return;
    auto* opt = ue::prop<uint8_t>(g_body, L"VisibilityBasedAnimTickOption");
    if (!draw && opt != nullptr) { if (g_tick_was == 255) g_tick_was = *opt; *opt = 0; }   // b227: hidden twice (he dies in the middle of a move) keeps the first value
    const bool a = ue::call(g_body, L"SetVisibility", {draw, false});
    if (draw && opt != nullptr && g_tick_was != 255) { *opt = g_tick_was; g_tick_was = 255; }
    g_hidden = !draw; g_check = true;
    if (say()) LOGI("%s traversalview: %s: James's body %s (call %s; its animation %s)", TAG, why, draw ? "is drawn again" : "is made invisible for the move (it goes on moving him; the VR arms stay)", a ? "made" : "REFUSED", opt == nullptr ? "setting could NOT be read" : draw ? "setting put back" : "set to tick always");
}
// b131 [ID SH2-088]: James's own arms. In play the pack hides them by their upper-arm bones (its 100 ms check, only when
// its own wish changes); in a vault or climb it shows them again up to 0.3 s late (its 200 ms traversal timer counts the
// move as a cutscene) and hides them as soon as the move ends, while our view still glides back. So here they are shown
// at the move's first look, shown again whenever something hid them during it, and hidden when our VR arms come back.
// Which step runs last: the renderer reads the bones' hidden flags when it draws; the pack's writes come on its own
// timers, ours on every 20 ms look, so a hide of the pack's lasts at most one look (counted, logged at the end).
int james_arms(bool show, bool only_if_needed) {
    int changed = 0;
    if (!ue::alive(g_body)) return 0;
    for (const wchar_t* b : settings::TRAVERSAL_VIEW_JAMES_ARM_BONES) {
        bool hidden = false;
        const bool got = ue::call_ret(g_body, L"IsBoneHiddenByName", {ue::name(b)}, hidden);
        if (only_if_needed && got && hidden != show) continue;   // already as wanted
        if (show) ue::call(g_body, L"UnHideBoneByName", {ue::name(b)});
        else ue::call(g_body, L"HideBoneByName", {ue::name(b), (int32_t)0});   // EPhysBodyOp::PBO_None
        ++changed;
    }
    return changed;
}
void own_begin(const char* kind) {
    g_own = true; g_own_reshown = 0;
    if (settings::TRAVERSAL_VIEW_OWN_BODY_DELAY_S > 0.0f) { g_own_body_wait = settings::TRAVERSAL_VIEW_OWN_BODY_DELAY_S; draw_body(false, "vault start (b132: hidden for the first tenth of a second, the coat flash)"); }
    james_arms(true, false);
    bool l = true, r = true;
    ue::call_ret(g_body, L"IsBoneHiddenByName", {ue::name(settings::TRAVERSAL_VIEW_JAMES_ARM_BONES[0])}, l);
    ue::call_ret(g_body, L"IsBoneHiddenByName", {ue::name(settings::TRAVERSAL_VIEW_JAMES_ARM_BONES[1])}, r);
    if (say()) LOGI("%s traversalview: %s: James's own body stays drawn and his own arms are shown (read back hidden: left %d, right %d); the VR arms are hidden", TAG, kind, l ? 1 : 0, r ? 1 : 0);
}
void own_tick(float dt) {
    if (!g_own) return;
    if (g_own_body_wait > 0.0f && g_in) { g_own_body_wait -= dt; if (g_own_body_wait <= 0.0f && g_hidden) draw_body(true, "b132: the first tenth of a second is over"); }
    if (g_in) { if (james_arms(true, true) > 0) ++g_own_reshown; return; }   // b132: not through the glide back any more
    g_own_body_wait = 0.0f;
    g_own = false;
    james_arms(false, false);
    if (say()) LOGI("%s traversalview: the VR arms are back: James's own arms hidden again (something hid them %d time(s) during the move and they were shown again)", TAG, g_own_reshown);
}
} // namespace

// b226: the James this move belongs to is gone (a death's end, a load in the middle of a move): nothing of his is touched again, the
// next move starts clean. Without it g_riding stayed on over a death and the next vault would not have been ridden.
ue::Held g_whose;
void forget(const char* why) {
    if (g_kind != DEATH && g_whose.get() != nullptr) { ride_end(); if (g_hidden) draw_body(true, why); }   // he is still there, only not the player: his camera goes back on its arm
    if (say()) LOGI("%s traversalview: forgotten: %s (a %s was %s)", TAG, why, kind_name(g_kind), g_riding ? "ridden" : "playing");
    g_in = g_hidden = g_riding = g_returning = g_own = g_check = g_ride_proof = false;
    g_cam = g_body = g_arm = g_ride_pawn = g_spot = g_closed = g_probe_cam = nullptr;
    deathhide::end();
    g_probe_left = 0; g_quiet = 0.0f; g_kind = 0; g_own_body_wait = 0.0f; g_tick_was = 255;
}

bool in_traversal() { return g_in; }
float g_after = 99.0f;   // seconds since the last move ended (SH2-231: viewease.cpp watches the view this long after it)
bool near_move() { return g_kind != DEATH && !deathview::dying() && g_mode != 0 && (g_in || g_after < settings::VIEWEASE_AFTER_S); }
bool riding_death() { return g_riding && g_kind == DEATH; }
bool own_body() { return g_in && g_own && g_mode != 0 && firstperson::on(); }
bool body_drawn() { return !g_hidden; }
bool arms_hidden() { return ((g_in && (g_own || g_kind == DEATH)) || ((g_in || g_returning) && g_hide_arms)) && g_mode != 0 && firstperson::on(); }   // b132: own-body moves give the VR arms back when the move is over

// b099 (2026-12-18, row SH2-071, Tefa on b097: "i'm going through the left side of the wall again"): where the head stands
// against the room's centre point when a move begins. In a move the view is the place between James's eyes PLUS this:
// a head 25 cm off the centre point puts the view 25 cm to that side, into the wall of a tight gap. Measured only.
void say_head_offset(const char* kind) {
    const auto o = API::VR::get_standing_origin();
    const auto h = API::VR::get_pose(API::VR::get_hmd_index()).position;
    const double dx = (h.x - o.x) * 100.0, dy = (h.y - o.y) * 100.0, dz = (h.z - o.z) * 100.0;
    LOGI("%s traversalview: %s begins with the head %.0f cm from the room's centre point on the level (%.0f across, %.0f along, the room's own axes; %.0f up): the view sits that far from the place between James's eyes",
         TAG, kind, std::sqrt(dx * dx + dz * dz), dx, dz, dy);
}

void tick(float delta) {
    read_file(delta);
    g_frame = delta; g_frame_ms = delta * 1000.0f;
    if (!g_in && g_after < 99.0f) g_after += delta;
    if ((g_in || g_riding || g_returning) && g_whose.o != nullptr && (g_whose.get() == nullptr || g_whose.o != API::get()->get_local_pawn(0))) forget("another James, or none");
    ride_frame();
    deathhide::tick(delta);
    probe();
    g_since += delta;
    if (g_since < settings::TRAVERSAL_VIEW_CHECK_S && !(deathview::dying() && !(g_in && g_kind == DEATH))) return;   // a death is taken up in the first tick
    const float dt = g_since;
    g_since = 0.0f;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) { g_in = false; g_hidden = false; g_riding = false; g_returning = false; g_cam = nullptr; g_body = nullptr; g_own = false; return; }
    if (g_check && ue::alive(g_body)) {   // proof of effect: the two switches read back one look later
        g_check = false;
        bool vis = true;
        const bool got = ue::call_ret(g_body, L"IsVisible", {}, vis);
        if (say()) LOGI("%s traversalview: read back: the body says visible %d (%s)", TAG, vis ? 1 : 0, !got ? "could NOT be read" : vis == !g_hidden ? "as set: it held" : "NOT as set");
    }
    quiet_spot_cameras(pawn, dt);
    const int k = deathview::dying() ? DEATH : playing(pawn);
    reopen_spot(pawn, dt);
    own_tick(dt);
    if (k == 0 && g_in && g_quiet == 0.0f && g_kind != DEATH) close_spot(pawn);   // the first look without the move
    if (k != 0) {
        g_quiet = 0.0f;
        if (!g_in || (k == DEATH && g_kind != DEATH)) {   // he may die in the middle of a move: the ride goes on as his death
            g_in = true; g_whose.set(pawn); if (k == DEATH) g_kind = k; g_move_t = 0.0; g_sq_dir = ue::Vec3{0.0, 0.0, 0.0};
            if (say()) LOGI("%s traversalview: James began a %s", TAG, kind_name(k));
            say_head_offset(kind_name(k));
            if (g_mode != 0 && firstperson::on()) {
                auto** b = ue::prop<API::UObject*>(pawn, L"Mesh");
                g_body = b != nullptr && ue::alive(*b) ? *b : nullptr;
                if (g_own && (k == DEATH || !(g_own_on && k >= 1 && k < DEATH))) { g_own = false; g_own_body_wait = 0.0f; james_arms(false, false); }   // a squeeze right after a vault's glide back
                if (k == DEATH) { draw_body(false, kind_name(k)); deathhide::begin(pawn); }   // b227 [ID SH2-205] Tefa: no body, no arms, no hands, to the end
                else if (g_own_on && k >= 1 && k < DEATH) own_begin(kind_name(k));   // b131 [ID SH2-088] vaults and climbs, b133 [ID SH2-093] squeezes and crawls too (Tefa: "can you do the same for squeeze and crawl as well?"): in James's own body
                else if (g_hide_body) draw_body(false, kind_name(k));
                g_kind = k; g_ride_pawn = pawn;
                if (g_mode == 2) { if (g_riding) g_returning = false; else ride_begin(pawn); }
            }
        }
        return;
    }
    if (!g_in) return;
    g_quiet += dt;
    if (g_quiet < settings::TRAVERSAL_VIEW_END_S) return;
    g_in = false; g_after = 0.0f;
    g_probe_cam = g_cam; probe_start("after the move ended", settings::TRAVERSAL_VIEW_PROBE_FRAMES);
    if (g_riding && g_blend_s > 0.0f) { g_returning = true; g_return_wait = 0.0f; g_return_t = 0.0f; }
    else ride_end();
    deathhide::end();
    if (g_hidden) draw_body(true, "the move is over");
    else if (say()) LOGI("%s traversalview: the move is over", TAG);
}

} // namespace sh2vr::traversalview
