// dangerdraw.cpp -- see dangerdraw.h.
// The cause of "the gun comes back by itself" (F-560) and of "a weapon in the hand after a load" (F-561): with an enemy seen
// or heard the game puts James "in danger" (combat pose 5) for 12.5 s and draws his last used weapon, and again a second after
// every put-back, as long as that lasts [verified-live 2026-12-25, robot, real headset: danger on, the gun put away: drawn
// again 4 times in 5 s; recon/2026-12-25-pictures-and-empty-hand/danger.py, realenemy.py]. The game has its own switch over
// that state, made for its scenes: SHEnemiesManageCmbSubcomp.EnableInDangerModeOverride(Override, Value). While the hand is
// meant to be empty it says "not in danger"; the moment the player takes a weapon the game decides again.
// (b182 set the five numbers of EnemiesManagementSettings_DA instead: a danger already running went on for its 12.5 s.)
#include "dangerdraw.h"

#include "common.h"
#include "gun.h"
#include "settings.h"
#include "ue.h"

namespace sh2vr::dangerdraw {

namespace {
bool g_ours = false;                // the switch was thrown by us: only then it is given back
API::UObject* g_of = nullptr;       // on this component (a load makes a new one, its switch untouched)
int g_said = 0;

API::UObject* enemies_part() {
    auto** combat = ue::prop<API::UObject*>(gun::pawn(), L"Combat");
    auto* cls = ue::find_class(settings::ENEMIES_PART_CLASS);
    API::UObject* sub = nullptr;
    if (combat == nullptr || !ue::alive(*combat) || cls == nullptr || !ue::call_ret(*combat, L"FindSubcomponentByClass", {(API::UObject*)cls}, sub)) return nullptr;
    return ue::alive(sub) ? sub : nullptr;
}
} // namespace

void tick(float delta, bool meant_empty) {
    static float since = 0.0f;
    if (!settings::DANGER_DRAWS_NOTHING) return;
    since += delta;
    if (meant_empty == g_ours && since < settings::DANGER_LOOK_S) return;
    since = 0.0f;
    if (!meant_empty && !g_ours) return;
    API::UObject* part = enemies_part();
    if (part == nullptr) return;
    if (part != g_of) { g_of = part; g_ours = false; }
    if (!meant_empty && !g_ours) return;
    bool danger = false;
    ue::call_ret(part, L"IsInDanger", {}, danger);
    if (meant_empty == g_ours && !danger) return;                       // still as we left it
    if (!ue::call(part, L"EnableInDangerModeOverride", {meant_empty, false})) return;
    if (g_said++ < 40) LOGI("%s dangerdraw: %s (James was %s)", TAG, meant_empty ? "the hand is meant to be empty: not in danger, so the game draws nothing by itself" : "a weapon was taken: the game decides about danger again", danger ? "IN DANGER" : "not in danger");
    g_ours = meant_empty;
}

void before_away() { tick(settings::DANGER_LOOK_S, true); }

} // namespace sh2vr::dangerdraw
