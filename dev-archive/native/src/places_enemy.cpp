// places_enemy.cpp -- a placed ENEMY, from its line of the list: made, put on its place facing its way, and held asleep (SH2-149
// step 3; what wakes it: places_wake.cpp). What this stands on, all read in the running game on 2026-12-29
// (modding-notes/2026-12-29c):
//  - The room of PL-001 has NO mannequin spawner, but the mannequin's figure class, its controller class and the game's general
//    enemy spawner class (Monster_SP_C) are in memory there. A spawner whose two class pointers name the mannequin makes a real
//    one with SpawnSingle(): figure Mannequin_CH_C, controller Mannequin_AI_C, 200 health [verified-live 2026-12-29, n=2, on a
//    borrowed spawner]. Here the spawner is OUR OWN, made at the place itself [hypothesis until this file's first run].
//  - Asleep = its controller's DisableBehaviorTree: it stands dead still in its idle pose [verified-live, n=2, some minutes].
//  - Awake = EnableBehaviorTree: with James near it taunts, screams and attacks at once, by itself; nobody has to hand it a
//    target [verified-live, n=1: it killed James in 18 s]. Without James in reach it walks "Back to SP", back to its spawner:
//    so our spawner stands ON the hiding place.
//  - The game's own hiding (StartAmbushState, GotoAmbush with an ambush point moved there) did not take in two tries: that is
//    Rung B of the design. The pose word `hide` is carried in the list and stands like `stand` until a later step.
// Not stronger, not faster: the game's own mannequin, untouched (SH2-148's rule).
//  - KILLED STAYS KILLED, per save (2026-12-29, notes 2026-12-29d): the game's save keeps our spawner; a sleeping figure is not kept
//    with it, a dead one is. So a spawner of ours that comes back with a dead figure, or with our mark of the kill in it (settings
//    PLACES_KILLED_FIELD, for when the body was cleared away before the save), is left alone: nothing is made for that line.
#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "common.h"
#include "cutscreen.h"
#include "gun.h"
#include "loadscreen.h"
#include "places_internal.h"
#include "settings.h"
#include "settings_places.h"
#include "ue.h"

namespace sh2vr::places::enemy {

namespace {
struct Made {
    std::string id;
    enum State { NONE, ASLEEP, AWAKE, KILLED } state = NONE;   // KILLED: in this life or in the save it came from
    ue::Held spawner, figure, controller;
    int tries = 0;
    double where[3] = {0, 0, 0}, facing = 0.0;
    double stand_z = 0.0;          // where it settled (the list's z is only where it is dropped)
    float asleep_s = 0.0f;
    double worst_cm = 0.0;         // the furthest it was found from its place while asleep
    int put_back = 0, slept_again = 0;
    bool far_said = false, map_said = false;
};
constexpr double SAME_SPAWNER_CM = 5.0;   // a spawner of the general class this near a line's place is that line's own, kept by a save
constexpr int SPAWN_ALWAYS = 1;   // ESpawnActorCollisionHandlingMethod::AlwaysSpawn
std::vector<Made> g_made;
API::UObject* g_pawn = nullptr;
float g_settle = 0.0f, g_check = 0.0f;

Made& slot(const std::string& id) {
    for (auto& m : g_made) if (m.id == id) return m;
    g_made.push_back(Made{});
    g_made.back().id = id;
    return g_made.back();
}

API::UClass* game_class(const wchar_t* asset) {
    auto* c = ue::find_class(std::wstring(L"BlueprintGeneratedClass ") + asset);
    return c != nullptr ? c : ue::load_class(asset);
}

// the controller's DisableBehaviorTree / EnableBehaviorTree take a reason; its kind is tried: a name, then a text
bool mind(API::UObject* ctl, bool on) {
    const wchar_t* fn = on ? L"EnableBehaviorTree" : L"DisableBehaviorTree";
    static const std::wstring reason = settings::PLACES_SLEEP_REASON;
    if (!ue::call(ctl, fn, {ue::name(reason)}) && !ue::call(ctl, fn, {ue::Text{&reason}})) return false;
    bool running = !on;
    return ue::call_ret(ctl, L"IsBehaviorTreeRunning", {}, running) && running == on;
}

bool dead(API::UObject* fig) { bool d = false; return fig != nullptr && ue::call_ret(fig, L"IsDead", {}, d) && d; }
float health(API::UObject* fig) {
    auto** h = ue::prop<API::UObject*>(fig, L"MaiHealth");
    auto* v = h != nullptr && ue::alive(*h) ? ue::prop<float>(*h, L"_Health") : nullptr;
    return v != nullptr ? *v : -1.0f;
}
// the kill's mark in the spawner itself, which the game's save keeps
uint8_t* killed_field(API::UObject* sp) {
    auto** r = ue::prop<API::UObject*>(sp, L"MaiReincarnation");
    return r != nullptr && ue::alive(*r) ? ue::prop<uint8_t>(*r, settings::PLACES_KILLED_FIELD) : nullptr;
}
// a dead one's spawner is switched off, and the save keeps that: left on, the game filled it with an empty body at every fresh start
// from a save made after the kill [verified-live 2026-12-29, 2 of 2 starts], and in Vanilla nobody would clear that away
void switch_off(API::UObject* sp) { if (sp != nullptr && ue::valid(sp)) sp->set_bool_property(L"_Enabled", false); }
void killed(Made& m, const char* how) {
    m.state = Made::KILLED;
    auto* f = killed_field(m.spawner.get());
    if (f != nullptr) *f = settings::PLACES_KILLED_MARK;
    switch_off(m.spawner.get());
    LOGI("%s places: %s KILLED (%s): its mark is %s; every save made from now on knows it", TAG, m.id.c_str(), how, f != nullptr && *f == settings::PLACES_KILLED_MARK ? "in its spawner" : "NOT in its spawner (the field is not there): only the body tells");
}

// An EMPTY body on our spawner: the game's general figure (Monster_CH_C: no model, no mind, but a body in the way). Seen 2026-12-29
// after one start from a save, not after others: the game had filled the spawner itself before the save's words reached it, and by
// then its figure class is the general default (a save does not keep the class). Never ours to keep
bool empty_body(API::UObject* fig) {
    return fig != nullptr && ue::alive(fig) && ue::valid(fig) && ue::name_of((API::UObject*)fig->get_class()).find("Mannequin_CH_C") == std::string::npos;
}
bool clear_empty(API::UObject* sp, const std::string& id) {
    API::UObject* fig = nullptr;
    if (sp == nullptr || !ue::call_ret(sp, L"GetSpawnedActor", {}, fig) || !empty_body(fig)) return false;
    API::UObject* ctl = nullptr;
    ue::call_ret(fig, L"GetController", {}, ctl);
    const std::string what = ue::name_of(fig);
    if (ctl != nullptr && ue::valid(ctl)) ue::call(ctl, L"K2_DestroyActor", {});
    ue::call(fig, L"K2_DestroyActor", {});
    if (say()) LOGW("%s places: %s: the game had put an EMPTY body on its spawner (%s): taken away", TAG, id.c_str(), what.c_str());
    return true;
}

bool put(API::UObject* fig, const double where[3], double facing) {
    return ue::call(fig, L"Teleport Monster", {ue::Vec3{where[0], where[1], where[2]}, ue::Rot{0.0, facing, 0.0}});
}

void destroy(Made& m, const char* why) {
    API::UObject* fig = m.figure.get();
    if (fig != nullptr || m.spawner.get() != nullptr) { if (say()) LOGI("%s places: %s: taken away (%s)", TAG, m.id.c_str(), why); }
    for (ue::Held* h : {&m.controller, &m.figure, &m.spawner})
        if (API::UObject* o = h->get()) { if (ue::valid(o)) ue::call(o, L"K2_DestroyActor", {}); h->set(nullptr); }
    m.state = Made::NONE; m.asleep_s = 0.0f; m.worst_cm = 0.0;
}

bool make(Made& m, const Place& p, API::UObject* pawn) {
    ++m.tries;
    auto* sp_cls = game_class(settings::PLACES_SPAWNER_ASSET);
    auto* ch_cls = game_class(settings::PLACES_MANNEQUIN_ASSET);
    auto* ai_cls = game_class(settings::PLACES_MANNEQUIN_AI_ASSET);
    auto* gs = ue::cdo(L"Class /Script/Engine.GameplayStatics");
    if (sp_cls == nullptr || ch_cls == nullptr || ai_cls == nullptr || gs == nullptr) {
        LOGW("%s places: %s: NOT made (try %d of %d): a class is missing: spawner %p, figure %p, controller %p, statics %p", TAG, p.id.c_str(), m.tries, settings::PLACES_MAKE_TRIES, (void*)sp_cls, (void*)ch_cls, (void*)ai_cls, (void*)gs);
        return false;
    }
    ue::Transform t{};
    t.pos = {p.where[0], p.where[1], p.where[2]};
    const double half = p.facing * 3.14159265358979323846 / 360.0;
    t.rot = {0.0, 0.0, std::sin(half), std::cos(half)};
    // 2026-12-29, third build of the day (b213 of the build history): the game SAVES a spawner we made (read 2026-12-29: a save taken with PL-001 asleep came back with our spawner on the
    // place, switched as we left it, its figure class back at the game's default and no figure). So one that already stands on
    // the place is taken over, and only a place that has none gets a new one: never a second spawner for one line, save after save.
    API::UObject* sp = nullptr;
    int same_place = 0;
    for (auto* o : sp_cls->get_objects_matching<API::UObject>(false)) {
        ue::Vec3 at{};
        if (!ue::alive(o) || !ue::valid(o) || !ue::call_ret(o, L"K2_GetActorLocation", {}, at)) continue;
        if (std::abs(at.x - p.where[0]) > SAME_SPAWNER_CM || std::abs(at.y - p.where[1]) > SAME_SPAWNER_CM || std::abs(at.z - p.where[2]) > SAME_SPAWNER_CM) continue;
        if (++same_place == 1) sp = o; else ue::call(o, L"K2_DestroyActor", {});   // more than one from an older build: the extra ones go
    }
    bool taken_over = sp != nullptr;
    if (taken_over && clear_empty(sp, p.id)) {   // such a spawner still points at the body it had: a new one, with the mark carried over
        const auto* f = killed_field(sp);
        const bool marked = f != nullptr && *f == settings::PLACES_KILLED_MARK;
        ue::call(sp, L"K2_DestroyActor", {});
        sp = nullptr; taken_over = false;
        if (marked) {
            API::UObject* done = nullptr;
            if (ue::call_ret(gs, L"BeginDeferredActorSpawnFromClass", {pawn, (API::UObject*)sp_cls, t, SPAWN_ALWAYS, (API::UObject*)nullptr}, sp) && sp != nullptr) {
                sp->set_bool_property(L"_AutoSpawn", false);
                sp->set_bool_property(L"AutoRespawn", false);
                ue::call_ret(gs, L"FinishSpawningActor", {sp, t}, done);
            }
            m.spawner.set(sp); m.figure.set(nullptr); m.controller.set(nullptr);
            killed(m, "in this save, its spawner made anew without the empty body");
            return true;
        }
    }
    if (taken_over) {   // killed in the save this life came from?
        API::UObject* body = nullptr;
        ue::call_ret(sp, L"GetSpawnedActor", {}, body);
        const auto* f = killed_field(sp);
        const bool marked = f != nullptr && *f == settings::PLACES_KILLED_MARK, corpse = dead(body);
        if (marked || corpse) {
            m.spawner.set(sp); m.figure.set(body); m.controller.set(nullptr);
            m.state = Made::KILLED;
            switch_off(sp);
            LOGI("%s places: %s was KILLED in this save (%s%s%s): nothing is made", TAG, p.id.c_str(), corpse ? "its body lies here" : "", corpse && marked ? ", " : "", marked ? "the mark is in its spawner" : "");
            return true;
        }
    }
    if (!taken_over && (!ue::call_ret(gs, L"BeginDeferredActorSpawnFromClass", {pawn, (API::UObject*)sp_cls, t, SPAWN_ALWAYS, (API::UObject*)nullptr}, sp) || sp == nullptr)) { LOGW("%s places: %s: NOT made: the engine made no spawner", TAG, p.id.c_str()); return false; }
    auto** to_spawn = ue::prop<API::UClass*>(sp, L"_ActorToSpawn");
    auto** ai = ue::prop<API::UClass*>(sp, L"_AIControllerClass");
    struct Arr { void* data; int32_t num, max; };
    auto* variants = ue::prop<Arr>(sp, L"_SpawnVariants");
    if (to_spawn != nullptr) *to_spawn = ch_cls;
    if (ai != nullptr) *ai = ai_cls;
    const int had_variants = variants != nullptr ? variants->num : -1;
    if (variants != nullptr && variants->num > 0) variants->num = 0;   // a list of other figures to draw from: ours is the one above
    sp->set_bool_property(L"_AutoSpawn", false);    // it makes its figure when WE ask
    sp->set_bool_property(L"AutoRespawn", false);   // a killed one is not made again by the game (the save step decides that)
    API::UObject* done = nullptr;
    if (!taken_over) ue::call_ret(gs, L"FinishSpawningActor", {sp, t}, done);
    m.spawner.set(sp);
    if (to_spawn == nullptr || ai == nullptr) { LOGW("%s places: %s: NOT made: the spawner has no _ActorToSpawn / _AIControllerClass (%p %p)", TAG, p.id.c_str(), (void*)to_spawn, (void*)ai); destroy(m, "the spawner is not what was read"); return false; }
    ue::call(sp, L"SetActive", {true});
    API::UObject* fig = nullptr;
    ue::call_ret(sp, L"GetSpawnedActor", {}, fig);
    const bool by_itself = fig != nullptr;
    if (fig == nullptr) ue::call_ret(sp, L"SpawnSingle", {}, fig);
    if (fig == nullptr) ue::call_ret(sp, L"GetSpawnedActor", {}, fig);
    if (fig == nullptr) { LOGW("%s places: %s: NOT made (try %d of %d): the spawner gave no figure (it had %d variant(s))", TAG, p.id.c_str(), m.tries, settings::PLACES_MAKE_TRIES, had_variants); destroy(m, "no figure"); return false; }
    API::UObject* ctl = nullptr;
    ue::call_ret(fig, L"GetController", {}, ctl);
    m.figure.set(fig); m.controller.set(ctl);
    const bool asleep = ctl != nullptr && mind(ctl, false);
    const bool placed = put(fig, p.where, p.facing);
    for (int i = 0; i < 3; ++i) m.where[i] = p.where[i];
    m.facing = p.facing; m.stand_z = p.where[2];
    m.state = Made::ASLEEP; m.asleep_s = 0.0f; m.worst_cm = 0.0; m.put_back = 0; m.slept_again = 0;
    LOGI("%s places: %s MADE (%s): %s, controller %s, by our own spawner %s%s; %s; %s at %.0f %.0f %.0f facing %.0f; pose '%s' (stands as the game's idle for now)", TAG, p.id.c_str(), p.job.c_str(),
         ue::name_of(fig).c_str(), ue::name_of(ctl).c_str(), ue::name_of(sp).c_str(), taken_over ? (same_place > 1 ? " (the one the save kept on this place, taken over; extra ones removed)" : " (the one the save kept on this place, taken over)") : by_itself ? " (it made the figure when switched on)" : "",
         asleep ? "its mind is OFF: it sleeps" : "its mind could NOT be switched off", placed ? "put" : "could NOT be put", p.where[0], p.where[1], p.where[2], p.facing, p.pose.c_str());
    if (!asleep) LOGW("%s places: %s: it is AWAKE against the list: nothing holds it", TAG, p.id.c_str());
    return true;
}

// a sleeping one: still there, still asleep, still on its place
void hold(Made& m, const Place& p) {
    API::UObject* fig = m.figure.get();
    if (fig == nullptr || !ue::valid(fig)) {
        if (say()) LOGW("%s places: %s: its figure is gone while it slept (after %.0f s): it will be made again", TAG, m.id.c_str(), m.asleep_s);
        destroy(m, "the figure was gone");
        return;
    }
    if (API::UObject* ctl = m.controller.get()) {
        bool running = false;
        if (ue::call_ret(ctl, L"IsBehaviorTreeRunning", {}, running) && running) {
            ++m.slept_again;
            const bool ok = mind(ctl, false);
            if (say()) LOGW("%s places: %s: its mind was ON while it should sleep (time %d, after %.0f s): %s", TAG, m.id.c_str(), m.slept_again, m.asleep_s, ok ? "off again" : "could NOT be switched off");
        }
    }
    ue::Vec3 at{};
    if (!ue::call_ret(fig, L"K2_GetActorLocation", {}, at)) return;
    if (m.asleep_s < 2.0f) m.stand_z = at.z;   // where it came to stand
    const double cm = std::sqrt((at.x - m.where[0]) * (at.x - m.where[0]) + (at.y - m.where[1]) * (at.y - m.where[1]) + (at.z - m.stand_z) * (at.z - m.stand_z));
    if (cm > m.worst_cm) m.worst_cm = cm;
    if (cm > settings::PLACES_DRIFT_SAY_CM) {
        ++m.put_back;
        const double back[3] = {m.where[0], m.where[1], m.stand_z};
        const bool ok = put(fig, back, m.facing);
        if (say()) LOGW("%s places: %s: found %.0f cm from its place while asleep (at %.0f %.0f %.0f, time %d): %s", TAG, m.id.c_str(), cm, at.x, at.y, at.z, m.put_back, ok ? "put back" : "could NOT be put back");
    }
    (void)p;
}
} // namespace

void tick(float delta, const List& list) {
    API::UObject* pawn = gun::pawn();
    if (pawn != g_pawn) {   // another James: a death, a load, the main menu. What we made went with the level, or goes now
        if (g_pawn != nullptr) for (auto& m : g_made) {
            if (m.state == Made::KILLED) { m.spawner.set(nullptr); m.figure.set(nullptr); m.controller.set(nullptr); m.state = Made::NONE; }   // the save tells whether it is still dead
            else destroy(m, "another James: a death or a load");
            m.tries = 0; m.far_said = false;
        }
        g_pawn = pawn; g_settle = 0.0f;
    } else if (pawn != nullptr) g_settle += delta;
    for (auto& m : g_made) if (m.state == Made::ASLEEP) m.asleep_s += delta;
    if ((g_check += delta) < settings::PLACES_CHECK_S) return;
    g_check = 0.0f;
    if (pawn == nullptr) return;
    bool due = false;
    for (const auto& p : list.places) {
        if (p.what != "enemy") continue;
        Made& m = slot(p.id);
        if ((m.state == Made::ASLEEP || m.state == Made::AWAKE) && dead(m.figure.get())) killed(m, m.state == Made::ASLEEP ? "in its sleep" : "after it woke");
        else if (m.state == Made::ASLEEP) hold(m, p);
        else if (m.state == Made::KILLED) clear_empty(m.spawner.get(), m.id);   // it can come after we looked
        else if (m.state == Made::NONE && m.tries < settings::PLACES_MAKE_TRIES) due = true;
    }
    if (!due) return;
    ue::Vec3 at{};
    if (!ue::call_ret(pawn, L"K2_GetActorLocation", {}, at)) return;
    // 2026-12-29, second build of the day: the load screen and the cutscene are asked at EVERY look while something near is due, so the settle time really starts
    // when they are over (the first build asked only once the time was up: PL-001 was made 1.1 s after the load screen went)
    bool near_due = false;
    for (const auto& p : list.places) {
        if (p.what != "enemy") continue;
        const Made& m = slot(p.id);
        if (m.state != Made::NONE || m.tries >= settings::PLACES_MAKE_TRIES) continue;
        const double cm = std::sqrt((at.x - p.where[0]) * (at.x - p.where[0]) + (at.y - p.where[1]) * (at.y - p.where[1]) + (at.z - p.where[2]) * (at.z - p.where[2]));
        if (cm <= settings::PLACES_WITHIN_CM) near_due = true;
        else if (!slot(p.id).far_said && say()) { slot(p.id).far_said = true; LOGI("%s places: %s waits: James is %.0f m from its place (it is made within %.0f m)", TAG, p.id.c_str(), cm / 100.0, settings::PLACES_WITHIN_CM / 100.0); }
    }
    if (!near_due) return;
    if (cutscreen::active() || loadscreen::up() == 1) { g_settle = 0.0f; return; }   // a whole settle time after either is over
    if (g_settle < settings::PLACES_SETTLE_S) return;
    for (const auto& p : list.places) {
        if (p.what != "enemy") continue;
        Made& m = slot(p.id);
        if (m.state != Made::NONE || m.tries >= settings::PLACES_MAKE_TRIES) continue;
        const double cm = std::sqrt((at.x - p.where[0]) * (at.x - p.where[0]) + (at.y - p.where[1]) * (at.y - p.where[1]) + (at.z - p.where[2]) * (at.z - p.where[2]));
        if (cm > settings::PLACES_WITHIN_CM) continue;
        if (!level_loaded(p.map)) {   // its part of the world must be loaded
            if (!m.map_said && say()) { m.map_said = true; LOGI("%s places: %s waits: its part of the world (%s) is not loaded", TAG, p.id.c_str(), p.map.c_str()); }
            continue;
        }
        if (!make(m, p, pawn) && m.tries >= settings::PLACES_MAKE_TRIES) LOGW("%s places: %s: given up for this run after %d tries", TAG, p.id.c_str(), m.tries);
    }
}

void list_changed(const List& list) {
    for (auto& m : g_made) {
        const Place* p = list.find(m.id);
        if (p == nullptr || p->what != "enemy") { destroy(m, "its line left the list"); m.tries = 0; continue; }
        m.tries = 0;   // a changed line is tried afresh
        if (m.state != Made::ASLEEP) continue;
        if (p->where[0] == m.where[0] && p->where[1] == m.where[1] && p->where[2] == m.where[2] && p->facing == m.facing) continue;
        API::UObject* fig = m.figure.get();
        const bool ok = fig != nullptr && put(fig, p->where, p->facing);
        for (int i = 0; i < 3; ++i) m.where[i] = p->where[i];
        m.facing = p->facing; m.stand_z = p->where[2]; m.asleep_s = 0.0f; m.worst_cm = 0.0;
        if (say()) LOGI("%s places: %s: its line changed: %s to %.0f %.0f %.0f facing %.0f (its spawner stays where it was made until a reset)", TAG, m.id.c_str(), ok ? "moved" : "could NOT be moved", m.where[0], m.where[1], m.where[2], m.facing);
    }
}

void reset() {
    for (auto& m : g_made) { destroy(m, "reset"); m.tries = 0; m.far_said = false; m.map_said = false; }
}

bool wake(const Place& p, const char* why) {
    Made& m = slot(p.id);
    API::UObject* ctl = m.controller.get();
    if (m.state != Made::ASLEEP || ctl == nullptr) { LOGW("%s places: wake: %s is not asleep on its place (%s)", TAG, p.id.c_str(), status(p).c_str()); return false; }
    const bool ok = mind(ctl, true);
    // It must know its enemy, or it wakes beside a James it has not noticed and walks "back to its spawner" [verified-live 2026-12-29,
    // n=3 wakes; SetArchEnemy and SetForcedEnemy did not change it]. The game's ForceChase does: taunt, scream, attack at 4 s; the
    // word is let go by the game itself once it has perceived him (clearWhenPerceived)
    const bool chase = ue::call(ctl, L"ForceChase", {gun::pawn(), true});
    m.state = Made::AWAKE;   // from here on it is the game's: nothing of ours writes to it any more
    LOGI("%s places: %s WOKEN by %s after %.0f s asleep: its mind is %s, %s", TAG, p.id.c_str(), why, m.asleep_s, ok ? "ON" : "NOT on (the call was refused)", chase ? "it goes for James" : "it could NOT be sent at James");
    return ok;
}

bool asleep(const Place& p, Sleeper& out) {
    Made& m = slot(p.id);
    if (m.state != Made::ASLEEP) return false;
    out.figure = m.figure.get();
    if (out.figure == nullptr || !ue::call_ret(out.figure, L"K2_GetActorLocation", {}, out.at)) return false;
    out.health = health(out.figure);
    out.asleep_s = m.asleep_s;
    return true;
}

void hit(const Place& p, float points) {
    API::UObject* fig = slot(p.id).figure.get();
    API::UObject* pawn = gun::pawn();
    auto** h = ue::prop<API::UObject*>(fig, L"MaiHealth");
    if (fig == nullptr || pawn == nullptr || h == nullptr || !ue::alive(*h)) { LOGW("%s places: hit: %s or James is not there (%p %p)", TAG, p.id.c_str(), (void*)fig, (void*)pawn); return; }
    const float before = health(fig);
    const bool ok = ue::call(*h, L"ReceiveDamage", {points, pawn});   // TakePointDamage on the figure took nothing [verified-live 2026-12-29]; no hit reaction this way
    LOGI("%s places: hit: %s for %.0f points: %s; its health %.0f -> %.0f, dead %s", TAG, p.id.c_str(), points, ok ? "called" : "REFUSED", before, health(fig), dead(fig) ? "yes" : "no");
}

std::string status(const Place& p) {
    Made& m = slot(p.id);
    char b[320];
    if (m.state == Made::NONE) std::snprintf(b, sizeof b, "not made (tries %d of %d this life)", m.tries, settings::PLACES_MAKE_TRIES);
    else {
        ue::Vec3 at{};
        API::UObject* fig = m.figure.get();
        if (fig != nullptr) ue::call_ret(fig, L"K2_GetActorLocation", {}, at);
        const float hp = health(fig);
        std::snprintf(b, sizeof b, "%s for %.0f s, figure %s at %.0f %.0f %.0f, health %.0f, furthest from its place %.1f cm, put back %d time(s), mind switched off again %d time(s)",
                      m.state == Made::ASLEEP ? "ASLEEP" : m.state == Made::KILLED ? "KILLED" : "AWAKE (the game's now)", m.asleep_s, fig != nullptr ? "there" : "GONE", at.x, at.y, at.z, hp, m.worst_cm, m.put_back, m.slept_again);
    }
    return b;
}

} // namespace sh2vr::places::enemy
