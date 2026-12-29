// places_wake.cpp -- WHAT WAKES A PLACED ENEMY, live (SH2-149 steps 4 and 5; the rule and its words: wakerule.h).
// It only READS the game: the eye, the two hands, the sleeping figure's place and health, one line through the world while the view
// is on it; and then it calls enemy::wake once. Runs last of the placing (places.cpp).
//
// The eye is the one the picture is drawn from (the end of on_post_calculate_stereo_view_offset), NOT the game's camera manager: that
// one stands about a metre behind James and does not turn with the head [measured 2026-12-29: James at -9965 30240, the camera at
// -10062 30249, its yaw 0 while James faced 100].
// Nothing counts while a load screen or a cutscene is on, or the game is paused.
#include "places_wake.h"

#include <cmath>
#include <cstring>
#include <map>
#include <string>

#include "common.h"
#include "cutscreen.h"
#include "decalhide.h"
#include "gun.h"
#include "loadscreen.h"
#include "places_internal.h"
#include "settings_places.h"
#include "ue.h"
#include "wakerule.h"

namespace sh2vr::places::wake {

namespace {
constexpr double DEG = 3.14159265358979323846 / 180.0;
constexpr double LONGEST_STEP_S = 0.25;   // a long frame does not count as a long look
struct Watch { API::UObject* figure = nullptr; Count count; float said_in = 0.0f; double said_s = 0.0; std::string between; };
std::map<std::string, Watch> g_watch;   // per list line
double g_eye[3] = {0, 0, 0}, g_fwd[3] = {1, 0, 0};
bool g_eye_known = false;
float g_since = 0.0f;

bool paused(API::UObject* pawn) {
    bool p = false;
    return ue::call_ret(ue::cdo(L"Class /Script/Engine.GameplayStatics"), L"IsGamePaused", {pawn}, p) && p;
}

// nothing between the eye and its chest, but the figure itself; `between` = what is in the way, for the log
bool clear_to(API::UObject* pawn, API::UObject* figure, const Seen& s, std::string& between) {
    double chest[3];
    chest_of(s, chest);
    API::UObject* hit = nullptr;
    const int r = decalhide::first_hit(pawn, s.head, chest, hit);
    between.clear();
    if (r == 0) return true;
    if (r < 0) { between = "the line cannot be asked"; return false; }
    API::UObject* owner = nullptr;
    if (hit != nullptr) ue::call_ret(hit, L"GetOwner", {}, owner);
    if (owner == figure || owner == pawn) return true;   // it stands in its own line; James's own hands and gun hide nothing
    between = hit != nullptr ? ue::name_of(hit) : "something that is gone";
    return false;
}
} // namespace

void on_view(const void* position, const void* rotation, bool is_double) {
    if (position == nullptr || rotation == nullptr || !is_double) return;
    std::memcpy(g_eye, position, sizeof g_eye);
    const double* r = (const double*)rotation;   // pitch, yaw, roll in degrees
    const double cp = std::cos(r[0] * DEG);
    g_fwd[0] = cp * std::cos(r[1] * DEG); g_fwd[1] = cp * std::sin(r[1] * DEG); g_fwd[2] = std::sin(r[0] * DEG);
    g_eye_known = true;
}

void tick(float delta, const List& list) {
    if ((g_since += delta) < settings::PLACES_WAKE_CHECK_S) return;
    const double dt = g_since < LONGEST_STEP_S ? g_since : LONGEST_STEP_S;
    const float real_dt = g_since;
    g_since = 0.0f;
    API::UObject* pawn = gun::pawn();
    if (pawn == nullptr || !g_eye_known) return;
    Seen hands{};
    bool asked = false;
    for (const Place& p : list.places) {
        if (p.what != "enemy" || p.wakes.empty()) continue;
        enemy::Sleeper z{};
        Watch& w = g_watch[p.id];
        if (!enemy::asleep(p, z)) { w = Watch{}; continue; }
        if (w.figure != z.figure) { w = Watch{}; w.figure = z.figure; }   // another figure: its counts start afresh
        if (z.asleep_s < settings::PLACES_WAKE_AFTER_S) continue;
        if (!asked) {   // once a look, and only while somebody sleeps
            asked = true;
            if (cutscreen::active() || loadscreen::up() == 1 || paused(pawn)) return;
            for (int i = 0; i < 2; ++i) {
                ue::Vec3 at{}; ue::Rot r{};
                hands.hand_ok[i] = gun::controller(i == 0 ? controllers::LEFT : controllers::RIGHT, at, r);
                hands.hand[i][0] = at.x; hands.hand[i][1] = at.y; hands.hand[i][2] = at.z;
            }
        }
        Seen s = hands;
        std::memcpy(s.head, g_eye, sizeof s.head);
        std::memcpy(s.fwd, g_fwd, sizeof s.fwd);
        s.me[0] = z.at.x; s.me[1] = z.at.y; s.me[2] = z.at.z;
        s.health = z.health;
        const bool wanted = wants_line(p, s);
        if (wanted) s.clear = clear_to(pawn, z.figure, s, w.between);
        const std::string why = check(p, list, s, dt, w.count);
        w.said_in -= real_dt;
        if (wanted && w.said_in <= 0.0f && (w.count.look_s != w.said_s || !w.between.empty()) && say()) {
            w.said_in = settings::PLACES_WAKE_SAY_S; w.said_s = w.count.look_s;
            LOGI("%s places: %s is looked at: %.1f degrees off its chest, %.0f cm away, %.1f s so far%s%s", TAG, p.id.c_str(), look_deg(s), air_cm(s.head, s.me), w.count.look_s, w.between.empty() ? "" : "; not counted, in between: ", w.between.c_str());
        }
        if (!why.empty()) enemy::wake(p, why.c_str());
    }
}

} // namespace sh2vr::places::wake
