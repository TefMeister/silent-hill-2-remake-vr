// places_move.cpp -- a thing the GAME put somewhere, taken to another place, from its line of the list (SH2-198, 2026-12-29).
// Tefa 2026-12-29: "the medkit has to be moved to the far side of the table closer to the mannequin". The med box is one actor of the
// game's (ItemsContainer_FirstAidKit_BP_C) and what lies in it hangs on it, so it goes whole: lid, prompt, syringe [verified-live
// 2026-12-29]. It is known by its class and by the place the game gave it (`was`); nothing is made and nothing is taken away, so
// Vanilla, where this never runs, has it where the game put it.
#include "places_internal.h"

#include <cmath>
#include <string>
#include <vector>

#include "common.h"
#include "cutscreen.h"
#include "gun.h"
#include "settings_places.h"
#include "ue.h"

namespace sh2vr::places::move {

namespace {
struct Kind { const char* kind; const wchar_t* asset; };
constexpr Kind KINDS[] = {{"medbox", settings::PLACES_MEDBOX_ASSET}};   // the list's word -> the game's class

struct Moved {
    std::string id;
    ue::Held actor;
    int tries = 0;
    double where[3] = {0, 0, 0}, facing = 0.0;
};
std::vector<Moved> g_moved;
API::UObject* g_pawn = nullptr;
float g_check = 0.0f;

Moved& slot(const std::string& id) {
    for (auto& m : g_moved) if (m.id == id) return m;
    g_moved.push_back(Moved{});
    g_moved.back().id = id;
    return g_moved.back();
}

double apart(const ue::Vec3& at, const double to[3]) { return std::sqrt((at.x - to[0]) * (at.x - to[0]) + (at.y - to[1]) * (at.y - to[1]) + (at.z - to[2]) * (at.z - to[2])); }

bool put(API::UObject* o, const double to[3], double facing) { return ue::call(o, L"K2_SetActorLocationAndRotation", {ue::Vec3{to[0], to[1], to[2]}, ue::Rot{0.0, facing, 0.0}, false}); }

// the game's one that stands where the game put it, or already where we want it
void find_and_move(Moved& m, const Place& p) {
    const Kind* k = nullptr;
    for (const Kind& c : KINDS) if (p.kind == c.kind) k = &c;
    auto* cls = k != nullptr ? ue::find_class(std::wstring(L"BlueprintGeneratedClass ") + k->asset) : nullptr;
    ++m.tries;
    API::UObject* found = nullptr;
    ue::Vec3 at{};
    int seen = 0;
    if (cls != nullptr)
        for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
            ue::Vec3 a{};
            if (!ue::alive(o) || !ue::valid(o) || !ue::call_ret(o, L"K2_GetActorLocation", {}, a)) continue;
            ++seen;
            if (apart(a, p.was) <= settings::PLACES_MOVE_SAME_CM || apart(a, p.where) <= settings::PLACES_MOVE_SAME_CM) { found = o; at = a; }
        }
    if (found == nullptr) {
        if (say()) LOGW("%s places: %s: no %s stands at %.0f %.0f %.0f (%d of its kind in the world; try %d of %d)", TAG, p.id.c_str(), p.kind.c_str(), p.was[0], p.was[1], p.was[2], seen, m.tries, settings::PLACES_MAKE_TRIES);
        return;
    }
    const bool there = apart(at, p.where) <= settings::PLACES_MOVE_SAME_CM;
    const bool ok = put(found, p.where, p.facing);
    ue::Vec3 now{};
    ue::call_ret(found, L"K2_GetActorLocation", {}, now);
    m.actor.set(found);
    for (int i = 0; i < 3; ++i) m.where[i] = p.where[i];
    m.facing = p.facing;
    LOGI("%s places: %s MOVED (%s): the game's %s stood at %.0f %.0f %.0f%s, now at %.0f %.0f %.0f facing %.0f (%s)", TAG, p.id.c_str(), p.job.c_str(), ue::name_of(found).c_str(), at.x, at.y, at.z,
         there ? " (already moved: a save kept it)" : "", now.x, now.y, now.z, p.facing, ok && apart(now, p.where) <= settings::PLACES_MOVE_SAME_CM ? "made" : "it did NOT go");
}
} // namespace

void tick(float delta, const List& list) {
    API::UObject* pawn = gun::pawn();
    if (pawn != g_pawn) { g_pawn = pawn; for (auto& m : g_moved) m.tries = 0; }
    if ((g_check += delta) < settings::PLACES_CHECK_S) return;
    g_check = 0.0f;
    if (pawn == nullptr || cutscreen::active()) return;
    ue::Vec3 at{};
    bool at_known = false;
    for (const Place& p : list.places) {
        if (p.what != "move") continue;
        Moved& m = slot(p.id);
        if (API::UObject* o = m.actor.get()) { if (ue::valid(o)) continue; m.actor.set(nullptr); m.tries = 0; }
        if (m.tries >= settings::PLACES_MAKE_TRIES) continue;
        if (!at_known) { if (!ue::call_ret(pawn, L"K2_GetActorLocation", {}, at)) return; at_known = true; }
        if (cm_from(at, p) > settings::PLACES_WITHIN_CM || !level_loaded(p.map)) { m.tries = 0; continue; }
        find_and_move(m, p);
    }
}

void list_changed(const List& list) {
    for (auto& m : g_moved) {
        const Place* p = list.find(m.id);
        m.tries = 0;
        API::UObject* o = m.actor.get();
        if (o == nullptr || !ue::valid(o) || p == nullptr || p->what != "move") continue;   // a line taken out: the thing stays until the next load puts it back
        if (p->where[0] == m.where[0] && p->where[1] == m.where[1] && p->where[2] == m.where[2] && p->facing == m.facing) continue;
        const bool ok = put(o, p->where, p->facing);
        for (int i = 0; i < 3; ++i) m.where[i] = p->where[i];
        m.facing = p->facing;
        if (say()) LOGI("%s places: %s: its line changed: %s to %.0f %.0f %.0f facing %.0f", TAG, m.id.c_str(), ok ? "moved" : "could NOT be moved", m.where[0], m.where[1], m.where[2], m.facing);
    }
}

std::string status(const Place& p) {
    API::UObject* o = slot(p.id).actor.get();
    return o != nullptr && ue::valid(o) ? "MOVED here by us" : "not moved yet";
}

} // namespace sh2vr::places::move
