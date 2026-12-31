// deathview.cpp -- see deathview.h.
#include "deathview.h"

#include <windows.h>

#include <cstring>
#include <string>

#include "common.h"
#include "cutscreen.h"
#include "deathwatch.h"
#include "firstperson.h"
#include "loadscreen.h"
#include "settings.h"
#include "settings_play.h"
#include "traversalview.h"
#include "ue.h"

namespace sh2vr::deathview {

namespace {
DeathWatch g_watch;
ue::Held g_pawn, g_health;
float g_look = 0.0f;               // until the health part is looked for again
bool g_off = false;
int g_said = 0;
bool say() { return g_said < settings::DEATH_LOG_MAX && ++g_said > 0; }

// our black after the world of the dead James is gone
bool g_black = false;
float g_alive_s = 0.0f, g_up_since = 0.0f;

// the last place and direction the living James was seen from, as the game handed them to the view
struct Eye { double p[3], r[3]; bool have = false; };
Eye g_eyes[2];   // by view
int g_held = 0;                    // pictures drawn from it since he died

bool file_there(const wchar_t* name) {
    return GetFileAttributesW((appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name).c_str()) != INVALID_FILE_ATTRIBUTES;
}

const float* health_of(API::UObject* pawn, float delta) {
    API::UObject* h = g_health.get();
    if (h == nullptr) {
        if ((g_look -= delta) > 0.0f) return nullptr;
        g_look = settings::DEATH_LOOK_S;
        auto* cls = ue::find_class(L"Class /Script/SHProto.SHCharacterPlayHealthComponent");
        if (cls == nullptr) return nullptr;
        for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
            API::UObject* owner = nullptr;
            if (ue::alive(o) && ue::call_ret(o, L"GetOwner", {}, owner) && owner == pawn) { h = o; break; }
        }
        if (h == nullptr) return nullptr;
        g_health.set(h);
        g_off = file_there(settings::DEATH_OFF_FILE);
        if (say()) LOGI("%s deathview: this James's health is read (%s)%s", TAG, ue::name_of(h).c_str(), g_off ? "; OFF (sh2vr_nodeathview.txt)" : "");
    }
    return ue::prop<float>(h, L"HealthValue");
}

// The world he died in is gone: who takes our black? The load screen's own black, else a living James without one.
void let_go(float delta, bool living) {
    if (!g_black) return;
    if ((g_up_since += delta) < settings::DEATH_LET_GO_LOOK_S) return;
    const float dt = g_up_since;
    g_up_since = 0.0f;
    const int up = loadscreen::up();
    const char* why = nullptr;
    if (up == 1 && !file_there(settings::LOADBLACK_OFF_FILE)) {
        g_black = false;
        if (say()) LOGI("%s deathview: the load screen is up: its black goes on from ours", TAG);
        return;
    }
    if (up == 1) why = "the load screen is up and its black is switched off";
    g_alive_s = living && up != 1 ? g_alive_s + dt : 0.0f;
    if (g_alive_s >= settings::DEATH_ALIVE_S) why = "a living James is there";
    if (why == nullptr) return;
    g_black = false;
    if (cutscreen::holds_black()) { if (say()) LOGI("%s deathview: a cutscene holds the black now", TAG); return; }
    const bool ok = cutscreen::fade(1.0f, 0.0f, settings::DEATH_FADE_IN_S, false);
    if (say()) LOGI("%s deathview: %s: the world fades in%s", TAG, why, ok ? "" : " (REFUSED)");
}
} // namespace

API::UObject* health_part() { return g_health.get(); }
bool dying() { return g_watch.dying && !g_off && firstperson::on(); }

void tick(float delta) {
    if (!settings::DEATH_IN_FIRST_PERSON) return;
    API::UObject* pawn = API::get()->get_local_pawn(0);
    const bool same = pawn != nullptr && g_pawn.get() == pawn;
    if (!same) { g_pawn.set(pawn); g_health.set(nullptr); g_look = 0.0f; g_eyes[0].have = g_eyes[1].have = false; }
    const float* hv = pawn != nullptr ? health_of(pawn, delta) : nullptr;
    const float hp = hv != nullptr ? *hv : 0.0f;
    const float t = g_watch.t;
    const auto what = g_watch.tick(hv != nullptr, same, hp, delta, settings::DEATH_BLACK_AT_S);
    const bool on = !g_off && firstperson::on();
    if (what == DeathWatch::DIED && say()) LOGI("%s deathview: James's health is gone: %s", TAG, on ? "the view rides his head, nothing of him is drawn" : "left to the game (switched off)");
    if (what == DeathWatch::BLACK_NOW && on) {
        g_black = cutscreen::fade(0.0f, 1.0f, settings::DEATH_BLACK_S, true);
        g_alive_s = g_up_since = 0.0f;
        if (say()) LOGI("%s deathview: %.1f s after: our black over the whole view, %.1f s long (%s); %d picture(s) of the tick he died in drawn from his last own place", TAG, g_watch.t, settings::DEATH_BLACK_S, g_black ? "set" : "REFUSED", g_held);
    }
    if (what == DeathWatch::OVER && say()) LOGI("%s deathview: that James is gone %.1f s after his health (%d picture(s) held)", TAG, t, g_held);
    if (!g_watch.dying) { g_held = 0; let_go(delta, hv != nullptr && hp > 0.0f); }
}

void on_pre_view(int view_index, void* position, void* rotation, bool is_double) {
    if (!settings::DEATH_IN_FIRST_PERSON || !is_double || position == nullptr || rotation == nullptr || g_off || !firstperson::on()) return;
    API::UObject* h = g_health.get();
    const float* hv = h != nullptr ? ue::prop<float>(h, L"HealthValue") : nullptr;
    if (hv == nullptr) return;
    Eye& eye = g_eyes[view_index == 1 ? 1 : 0];
    if (*hv > 0.0f) {   // he lives: this is where he sees from (a cutscene's camera or a move's is not kept)
        if (cutscreen::active() || !firstperson::view_is_player()) { eye.have = false; return; }
        std::memcpy(eye.p, position, sizeof eye.p);
        std::memcpy(eye.r, rotation, sizeof eye.r);
        eye.have = true;
        return;
    }
    // dead, and the ride has not begun: drawn from there, for a few pictures at most
    if (!eye.have || traversalview::riding_death() || g_held >= settings::DEATH_HOLD_VIEWS) return;
    ++g_held;
    std::memcpy(position, eye.p, sizeof eye.p);
    std::memcpy(rotation, eye.r, sizeof eye.r);
}

} // namespace sh2vr::deathview
