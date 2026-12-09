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
#include "firstperson.h"
#include "settings.h"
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
// riding the head: James's own camera part is cut loose from its arm for the move and put between his eyes each frame
API::UObject* g_cam = nullptr;
bool g_riding = false, g_ride_proof = false;
ue::Vec3 g_cam_rel{}, g_want{};
double g_worst_cm = 0.0;
int g_ride_frames = 0;
// the way back: after the move the view stays at the eyes until the arm's own end is near again, then glides onto it
bool g_returning = false;
float g_return_wait = 0.0f, g_return_t = 0.0f;
double g_return_gap0 = 0.0;
API::UObject* g_arm = nullptr;
bool say() { return g_said < settings::TRAVERSAL_VIEW_LOG_MAX && ++g_said > 0; }

const char* kind_name(int k) { return k == 1 ? "crawl" : k == 2 ? "squeeze" : k == 3 ? "vault" : k == 4 ? "climb" : "a move of an unknown kind"; }

// the move playing now: 0 = none, else its kind (255 = playing, kind unread)
int playing(API::UObject* pawn) {
    auto** t = ue::prop<API::UObject*>(pawn, L"Traversal");
    if (t == nullptr || !ue::alive(*t)) return 0;
    auto** cur = ue::prop<API::UObject*>(*t, L"CurrentlyPlayingTraversal");
    if (cur == nullptr || *cur == nullptr || !ue::alive(*cur)) return 0;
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
        int m = -1, b = -1, a = -1, c = -1;
        const int n = fscanf_s(f, "%d %d %d %d", &m, &b, &a, &c);
        if (n >= 4 && (c == 0 || c == 1)) g_no_anim = c == 1;
        if (n >= 1 && m >= 0 && m <= 2) mode = m;
        if (n >= 2 && (b == 0 || b == 1)) body = b == 1;
        if (n >= 3 && (a == 0 || a == 1)) arms = a == 1;
        std::fclose(f);
    }
    if (!g_file_said || mode != g_mode || body != g_hide_body || arms != g_hide_arms) {
        g_file_said = true; g_mode = mode; g_hide_body = body; g_hide_arms = arms;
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
    if (g_returning) {
        ue::Vec3 end{};
        const bool got = ue::alive(g_arm) && ue::call_ret(g_arm, L"GetSocketLocation", {ue::name(settings::TRAVERSAL_VIEW_ARM_END)}, end);
        const double gap = got ? std::sqrt((end.x - mid.x) * (end.x - mid.x) + (end.y - mid.y) * (end.y - mid.y) + (end.z - mid.z) * (end.z - mid.z)) : 0.0;
        if (g_return_t <= 0.0f) {   // waiting for the arm to come back near
            if (g_return_wait == 0.0f) g_return_gap0 = gap;
            g_return_wait += g_frame;
            if (!got || gap < settings::TRAVERSAL_VIEW_RETURN_NEAR_CM || g_return_wait >= settings::TRAVERSAL_VIEW_RETURN_WAIT_S) g_return_t = 0.0001f;
        } else g_return_t += g_frame / settings::TRAVERSAL_VIEW_RETURN_BLEND_S;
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
        const bool a = ue::call(g_cam, L"SetAbsolute", {false, false, false});
        ue::call(g_cam, L"K2_SetRelativeLocation", {g_cam_rel, false});
        if (say()) LOGI("%s traversalview: the camera part back on its arm (call %s). Proof of the ride: over %d frames the game's own camera was at most %.1f cm from the place between the eyes it was sent to one frame before (%s)", TAG, a ? "made" : "REFUSED", g_ride_frames, g_worst_cm, g_ride_frames == 0 ? "NOT measured" : g_worst_cm < settings::TRAVERSAL_VIEW_RIDE_OK_CM ? "it rode the head" : "it did NOT follow: something else places the camera");
    }
    g_cam = nullptr;
}

void draw_body(bool draw, const char* why) {
    if (!ue::alive(g_body)) return;
    const bool a = ue::call(g_body, L"SetRenderInMainPass", {draw});
    const bool b = ue::call(g_body, L"SetRenderInDepthPass", {draw});
    g_hidden = !draw; g_check = true;
    if (say()) LOGI("%s traversalview: %s: James's body %s (main pass call %s, depth pass call %s)", TAG, why, draw ? "is drawn to the eyes again" : "is taken out of the eyes' picture (it goes on moving him; his shadow stays)", a ? "made" : "REFUSED", b ? "made" : "REFUSED");
}
} // namespace

bool in_traversal() { return g_in; }
bool arms_hidden() { return (g_in || g_returning) && g_hide_arms && g_mode != 0 && firstperson::on(); }

void tick(float delta) {
    read_file(delta);
    g_frame = delta;
    ride_frame();
    g_since += delta;
    if (g_since < settings::TRAVERSAL_VIEW_CHECK_S) return;
    const float dt = g_since;
    g_since = 0.0f;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    if (pawn == nullptr) { g_in = false; g_hidden = false; g_riding = false; g_returning = false; g_cam = nullptr; g_body = nullptr; return; }
    if (g_check && ue::alive(g_body)) {   // proof of effect: the two switches read back one look later
        g_check = false;
        bool mp = true, dp = true;
        const bool got = flag(g_body, L"bRenderInMainPass", mp) & flag(g_body, L"bRenderInDepthPass", dp);
        if (say()) LOGI("%s traversalview: read back: the body in the main pass %d, in the depth pass %d (%s)", TAG, mp ? 1 : 0, dp ? 1 : 0, !got ? "could NOT be read" : (mp == !g_hidden && dp == !g_hidden) ? "as set: it held" : "NOT as set");
    }
    quiet_spot_cameras(pawn, dt);
    const int k = playing(pawn);
    if (k != 0) {
        g_quiet = 0.0f;
        if (!g_in) {
            g_in = true;
            if (say()) LOGI("%s traversalview: James began a %s", TAG, kind_name(k));
            if (g_mode != 0 && firstperson::on()) {
                auto** b = ue::prop<API::UObject*>(pawn, L"Mesh");
                g_body = b != nullptr && ue::alive(*b) ? *b : nullptr;
                if (g_hide_body) draw_body(false, kind_name(k));
                if (g_mode == 2) { if (g_riding) g_returning = false; else ride_begin(pawn); }
            }
        }
        return;
    }
    if (!g_in) return;
    g_quiet += dt;
    if (g_quiet < settings::TRAVERSAL_VIEW_END_S) return;
    g_in = false;
    if (g_riding && settings::TRAVERSAL_VIEW_RETURN_BLEND_S > 0.0f) { g_returning = true; g_return_wait = 0.0f; g_return_t = 0.0f; }
    else ride_end();
    if (g_hidden) draw_body(true, "the move is over");
    else if (say()) LOGI("%s traversalview: the move is over", TAG);
}

} // namespace sh2vr::traversalview
