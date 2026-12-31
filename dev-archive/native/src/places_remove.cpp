// places_remove.cpp -- A THING THE GAME PUT SOMEWHERE, TAKEN OUT OF SIGHT AND REACH, with what lies in it (SH2-198, b227, 2026-12-31).
// Tefa, b226: "we need to remove the medkit alltogether". The med box is one actor of the game's, the syringe in it a pickup attached to
// it. Neither is destroyed: both keep their rows in the game's save, so nothing of the game's goes missing there. They are hidden, take
// no part in touch, and their prompts are off, each with itself as the one who asked. Vanilla never runs this and has both.
#include <string>
#include <vector>

#include "common.h"
#include "cutscreen.h"
#include "gun.h"
#include "places_internal.h"
#include "settings_places.h"
#include "ue.h"

namespace sh2vr::places::remove {

namespace {
struct Kind { const char* kind; const wchar_t* asset; };
constexpr Kind KINDS[] = {{"medbox", settings::PLACES_MEDBOX_ASSET}};   // the list's word -> the game's class

struct Gone {
    std::string id;
    ue::Held actor;
    std::vector<ue::Held> in_it;
    int tries = 0, back = 0;   // back: times the game showed it again
};
std::vector<Gone> g_gone;
API::UObject* g_pawn = nullptr;
float g_check = 0.0f;

Gone& slot(const std::string& id) {
    for (auto& m : g_gone) if (m.id == id) return m;
    g_gone.push_back(Gone{});
    g_gone.back().id = id;
    return g_gone.back();
}

bool hidden(API::UObject* o) { return o->get_bool_property(L"bHidden"); }

void put_away(API::UObject* o, bool away) {
    ue::call(o, L"SetActorHiddenInGame", {away});
    ue::call(o, L"SetActorEnableCollision", {!away});
    auto** m = ue::prop<API::UObject*>(o, L"InteractionManager");
    if (m != nullptr && ue::alive(*m)) ue::call(*m, L"SetDetectionEnabled", {!away, o});
}

void find_and_remove(Gone& g, const Place& p) {
    const Kind* k = nullptr;
    for (const Kind& c : KINDS) if (p.kind == c.kind) k = &c;
    auto* cls = k != nullptr ? ue::find_class(std::wstring(L"BlueprintGeneratedClass ") + k->asset) : nullptr;
    ++g.tries;
    API::UObject* found = nullptr;
    int seen = 0;
    double best = settings::PLACES_REMOVE_NEAR_CM;
    if (cls != nullptr)
        for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
            ue::Vec3 a{};
            if (!ue::alive(o) || !ue::valid(o) || !ue::call_ret(o, L"K2_GetActorLocation", {}, a)) continue;
            ++seen;
            if (cm_from(a, p) <= best) { best = cm_from(a, p); found = o; }
        }
    if (found == nullptr) {
        if (say()) LOGW("%s places: %s: no %s stands near %.0f %.0f %.0f (%d of its kind in the world; try %d of %d)", TAG, p.id.c_str(), p.kind.c_str(), p.was[0], p.was[1], p.was[2], seen, g.tries, settings::PLACES_MAKE_TRIES);
        return;
    }
    g.actor.set(found);
    g.in_it.clear();
    if (auto* items = ue::find_class(std::wstring(L"BlueprintGeneratedClass ") + settings::PLACES_ITEM_ASSET))
        for (auto* o : items->get_objects_matching<API::UObject>(false)) {
            API::UObject* on = nullptr;
            if (!ue::alive(o) || !ue::valid(o) || !ue::call_ret(o, L"GetAttachParentActor", {}, on) || on != found) continue;
            g.in_it.push_back(ue::Held{});
            g.in_it.back().set(o);
        }
    put_away(found, true);
    int away = hidden(found) ? 1 : 0;
    for (auto& h : g.in_it) if (API::UObject* o = h.get()) { put_away(o, true); away += hidden(o) ? 1 : 0; }
    LOGI("%s places: %s REMOVED (%s): the game's %s, %.0f cm from where the game put it, and the %d thing(s) in it: %d of %d hidden, their prompts off", TAG, p.id.c_str(), p.job.c_str(), ue::name_of(found).c_str(), best,
         (int)g.in_it.size(), away, 1 + (int)g.in_it.size());
}
} // namespace

void tick(float delta, const List& list) {
    API::UObject* pawn = gun::pawn();
    if (pawn != g_pawn) { g_pawn = pawn; for (auto& g : g_gone) g.tries = 0; }
    if ((g_check += delta) < settings::PLACES_CHECK_S) return;
    g_check = 0.0f;
    if (pawn == nullptr) return;
    ue::Vec3 at{};
    bool at_known = false;
    for (const Place& p : list.places) {
        if (p.what != "remove") continue;
        Gone& g = slot(p.id);
        if (API::UObject* o = g.actor.get(); o != nullptr && ue::valid(o)) {
            bool again = !hidden(o);
            for (auto& h : g.in_it) if (API::UObject* i = h.get()) again = again || !hidden(i);
            if (!again) continue;
            put_away(o, true);
            for (auto& h : g.in_it) if (API::UObject* i = h.get()) put_away(i, true);
            if (++g.back <= 5 && say()) LOGI("%s places: %s: the game had shown it again: put away again (%d time(s))", TAG, p.id.c_str(), g.back);
            continue;
        }
        if (g.actor.o != nullptr) { g.actor.set(nullptr); g.in_it.clear(); g.tries = 0; }
        if (g.tries >= settings::PLACES_MAKE_TRIES || cutscreen::active()) continue;
        if (!at_known) { if (!ue::call_ret(pawn, L"K2_GetActorLocation", {}, at)) return; at_known = true; }
        if (cm_from(at, p) > settings::PLACES_WITHIN_CM || !level_loaded(p.map)) { g.tries = 0; continue; }
        find_and_remove(g, p);
    }
}

void list_changed(const List& list) {
    for (auto& g : g_gone) {
        const Place* p = list.find(g.id);
        g.tries = 0;
        if (p != nullptr && p->what == "remove") continue;
        API::UObject* o = g.actor.get();
        if (o == nullptr) continue;
        put_away(o, false);
        for (auto& h : g.in_it) if (API::UObject* i = h.get()) put_away(i, false);
        g.actor.set(nullptr); g.in_it.clear();
        LOGI("%s places: %s: its line left the list: the game's thing is back", TAG, g.id.c_str());
    }
}

std::string status(const Place& p) {
    API::UObject* o = slot(p.id).actor.get();
    return o != nullptr && ue::valid(o) ? (hidden(o) ? "taken out of sight by us" : "found, but it SHOWS") : "not found yet";
}

} // namespace sh2vr::places::remove
