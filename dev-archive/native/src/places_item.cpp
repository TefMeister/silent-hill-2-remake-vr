// places_item.cpp -- a placed ITEM, from its line of the list: the game's OWN pickup laid on its place (SH2-149 step 6, SH2-151).
// Every item lying in the game's world is an ItemBase_BP_C that names a row of the items' table (ItemData) and a Quantity
// [verified-live 2026-12-29, a matchbox and a note]. Here one is made at the line's place with the handgun's row `Pistol`: the prompt,
// the pick-up move and the inventory are then the game's own [hypothesis until this file's first run].
//
// GONE is asked of the game, never kept by us: while James owns the item (GetItemCount of its row >= 1) nothing lies there. So it
// follows every save and load by itself. Ours is kept OUT of the save (bSaveGame); one from a save of an older build comes back
// nameless: it is removed and a fresh one laid, never doubled.
//
// b227: `gone=taken` (SH2-198, a drink: he may own others): once he has taken it, the mark of its id goes into the save (places_mark.cpp)
// and it never lies there again in that save. `in=`: it lies in one of the game's drawers (places_drawer.cpp). A gun being taken is
// looked at every picture, so that its model never leaves the hand (heldover.cpp, SH2-206); the collected pickup, which the game itself
// hides, is destroyed only when the game's pick-up is over.
#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "ammo.h"
#include "common.h"
#include "cutscreen.h"
#include "gun.h"
#include "heldover_live.h"
#include "loadscreen.h"
#include "places_internal.h"
#include "quicktake.h"
#include "settings_places.h"
#include "ue.h"

namespace sh2vr::places::item {

namespace {
struct Kind { const char* kind; const wchar_t* row; const wchar_t* ammo_row; const char* grip; };   // grip: a gun: the pack's word for the hand round it
constexpr Kind KINDS[] = {{"handgun", L"Pistol", L"HandgunAmmo", "pistol"}, {"drink", L"HealthDrink", nullptr, nullptr}};   // the list's word -> the game's rows [verified-live 2026-12-29: the first two are in Items_DT; HealthDrink: measured 2026-12-31, the game's own pickup in the same house's kitchen drawer names it]
struct RowHandle { API::UObject* table; API::FName row; };           // FDataTableRowHandle
constexpr double SAME_ITEM_CM = 5.0;
constexpr int SPAWN_ALWAYS = 1;   // ESpawnActorCollisionHandlingMethod::AlwaysSpawn

struct Laid {
    std::string id;
    enum State { NONE, LIES, OWNED } state = NONE;
    ue::Held actor;
    int tries = 0;
    double where[3] = {0, 0, 0}, facing = 0.0;
    bool map_said = false;
    bool mark_asked = false, taken_before = false;   // gone=taken: does this James's save say he took it
    bool asked = false;   // this James: does he own it already (then its own rounds are owed to it, should it never have been fired)
};
std::vector<Laid> g_laid;
API::UObject* g_pawn = nullptr;
float g_settle = 0.0f, g_check = 0.0f;
KeptPress g_press;                         // the pad's thread
std::atomic<bool> g_offered{false}, g_take{false};
bool g_near_gun = false;                   // a gun of ours lies within reach: looked at every picture, the press may come at any
std::vector<ue::Held> g_leaving;   // collected pickups, hidden by the game: destroyed when its pick-up is over
bool g_was_taking = false;
bool g_leave_late = false;                 // taken without the game's reach: it lies there until the real gun is in the hand (0.2 s), so it is never nowhere
float g_leave_s = 0.0f;

Laid& slot(const std::string& id) {
    for (auto& m : g_laid) if (m.id == id) return m;
    g_laid.push_back(Laid{});
    g_laid.back().id = id;
    return g_laid.back();
}
const Kind* kind_of(const Place& p) { for (const Kind& k : KINDS) if (p.kind == k.kind) return &k; return nullptr; }

API::UObject* bag(API::UObject* pawn) {
    auto** i = ue::prop<API::UObject*>(pawn, L"Items");
    return i != nullptr && ue::alive(*i) ? *i : nullptr;
}
int count(API::UObject* pawn, const wchar_t* row) {   // -1 = could not be asked
    int32_t n = -1;
    API::UObject* b = bag(pawn);
    return b != nullptr && ue::call_ret(b, L"GetItemCount", {ue::name(row)}, n) ? n : -1;
}

bool taking(API::UObject* pawn) {   // the game's own pick-up runs (its grab or its close look)
    API::UObject* b = bag(pawn);
    auto** x = b != nullptr ? ue::prop<API::UObject*>(b, L"ItemExecutive") : nullptr;
    return x != nullptr && *x != nullptr && ue::alive(*x);
}
bool once(const Place& p) { return p.gone == "taken"; }

// the game offers this pickup now: near, looked at, nothing else being taken and the interact button not blocked
bool offered(API::UObject* pickup, API::UObject* pawn, bool now_taking) {
    auto** icon = ue::prop<API::UObject*>(pickup, L"InteractionIcon");
    const uint8_t* state = icon != nullptr && ue::alive(*icon) ? ue::prop<uint8_t>(*icon, L"State") : nullptr;
    if (now_taking || state == nullptr || *state != settings::PLACES_ICON_LOOKED_AT) return false;
    auto** ray = ue::prop<API::UObject*>(pawn, L"RaycastDetector");
    bool blocked = false;
    if (ray != nullptr && ue::alive(*ray)) ue::call_ret(*ray, L"IsInteractBlocked", {}, blocked);
    return !blocked;
}

void take_away(Laid& m, const char* why) {
    if (API::UObject* o = m.actor.get()) {
        if (ue::valid(o)) ue::destroy_actor(o, "places_item.cpp");
        if (say()) LOGI("%s places: %s: taken away (%s)", TAG, m.id.c_str(), why);
    }
    m.actor.set(nullptr);
    m.state = Laid::NONE;
}

ue::Rot lie(const Place& p) { return p.pose == "lying" ? ue::Rot{0.0, p.facing, 90.0} : ue::Rot{0.0, p.facing, 0.0}; }   // on its side, like our own guns

bool make(Laid& m, const Place& p, const Kind& k, API::UObject* pawn) {
    ++m.tries;
    auto* cls = ue::find_class(std::wstring(L"BlueprintGeneratedClass ") + settings::PLACES_ITEM_ASSET);
    if (cls == nullptr) cls = ue::load_class(settings::PLACES_ITEM_ASSET);
    auto* table = API::get()->find_uobject<API::UObject>(settings::PLACES_ITEM_TABLE);
    auto* gs = ue::cdo(L"Class /Script/Engine.GameplayStatics");
    if (cls == nullptr || table == nullptr || gs == nullptr) { LOGW("%s places: %s: NOT made (try %d of %d): missing: pickup class %p, item table %p, statics %p", TAG, p.id.c_str(), m.tries, settings::PLACES_MAKE_TRIES, (void*)cls, (void*)table, (void*)gs); return false; }
    API::UObject* it = nullptr;
    API::UObject* in = nullptr;
    ue::Vec3 spot{p.where[0], p.where[1], p.where[2]};
    if (p.in_drawer && ((in = drawer::at(p.in)) == nullptr || !drawer::place_now(in, p, spot))) { LOGW("%s places: %s: NOT made (try %d of %d): %s at %.0f %.0f %.0f", TAG, p.id.c_str(), m.tries, settings::PLACES_MAKE_TRIES, in == nullptr ? "no drawer of the game stands" : "the drawer's parts could not be read", p.in[0], p.in[1], p.in[2]); return false; }
    int kept = 0;
    // One the save kept on this place comes back WITHOUT its name (row None) [verified-live 2026-12-29]; its name decides its model
    // when it is made, so it is not refilled: it goes, and a fresh one is laid. One of the game's own with another name is let be
    for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
        ue::Vec3 at{};
        if (!ue::alive(o) || !ue::valid(o) || !ue::call_ret(o, L"K2_GetActorLocation", {}, at) || cm_from(at, p) > SAME_ITEM_CM) continue;
        const auto* had = ue::prop<RowHandle>(o, L"ItemData");
        const std::wstring row = had != nullptr ? ue::str(had->row) : L"";
        if (row != L"None" && row != k.row) continue;
        ++kept;
        ue::destroy_actor(o, "places_item.cpp");
    }
    ue::Transform t{};
    t.pos = spot;
    if ((!ue::call_ret(gs, L"BeginDeferredActorSpawnFromClass", {pawn, (API::UObject*)cls, t, SPAWN_ALWAYS, (API::UObject*)nullptr}, it) || it == nullptr)) { LOGW("%s places: %s: NOT made: the engine made no pickup", TAG, p.id.c_str()); return false; }
    auto* data = ue::prop<RowHandle>(it, L"ItemData");
    auto* quantity = ue::prop<int32_t>(it, L"Quantity");
    if (data != nullptr) { data->table = table; data->row = ue::name(k.row); }
    if (quantity != nullptr) *quantity = 1;
    // never in a save: a kept one comes back nameless, and in Vanilla it could be "taken" for nothing [verified-live 2026-12-29]. The
    // game's own switch for it, set before its birth is finished (on one a save already knew it changed nothing)
    it->set_bool_property(L"bSaveGame", false);
    // b226 [ID SH2-206] (Tefa: "guns need to be just picked up and ready to fire straight away"): the game's own switch for "take it, no
    // close look at it" [inferred-static 2026-12-29, reader-how-a-pickup-is-taken.md section 3]. Only ours: the game's own guns may have a
    // story waiting for the look to end.
    const bool grab_known = k.grip != nullptr && it->get_class()->find_property(L"ForceGrabOnly") != nullptr;
    if (grab_known) it->set_bool_property(L"ForceGrabOnly", true);
    API::UObject* done = nullptr;
    ue::call_ret(gs, L"FinishSpawningActor", {it, t}, done);
    m.actor.set(it);
    if (data == nullptr || quantity == nullptr) { LOGW("%s places: %s: NOT made: the pickup has no ItemData / Quantity (%p %p)", TAG, p.id.c_str(), (void*)data, (void*)quantity); take_away(m, "it is not what was read"); return false; }
    const bool placed = ue::call(it, L"K2_SetActorLocationAndRotation", {t.pos, lie(p), false});
    auto** mesh = ue::prop<API::UObject*>(it, L"Mesh");
    auto** shape = mesh != nullptr && ue::alive(*mesh) ? ue::prop<API::UObject*>(*mesh, L"StaticMesh") : nullptr;
    for (int i = 0; i < 3; ++i) m.where[i] = p.where[i];
    m.facing = p.facing;
    m.state = Laid::LIES;
    if (in != nullptr) LOGI("%s places: %s: in the drawer %s: %s", TAG, p.id.c_str(), ue::name_of(in).c_str(), drawer::hang(in, it).c_str());
    if (k.grip != nullptr) LOGI("%s places: %s: taken without the close look: %s", TAG, p.id.c_str(), !grab_known ? "NOT set, the pickup has no such switch" : it->get_bool_property(L"ForceGrabOnly") ? "the pickup says yes" : "the pickup says NO");
    LOGI("%s places: %s LIES (%s): the game's own pickup %s%s, item %s x%d, %s at %.0f %.0f %.0f facing %.0f, its model: %s", TAG, p.id.c_str(), p.job.c_str(), ue::name_of(it).c_str(), kept > 0 ? " (the nameless one the save kept here is gone)" : "",
         narrow(ue::str(data->row)).c_str(), *quantity, placed ? "put" : "could NOT be put", spot.x, spot.y, spot.z, p.facing, shape != nullptr && *shape != nullptr ? ue::name_of(*shape).c_str() : "NONE");
    return true;
}

// James has it now: the rounds that belong to it, once, if it was ours he took
void taken(Laid& m, const Place& p, const Kind& k, API::UObject* pawn, bool quick = false) {
    const int before = k.ammo_row != nullptr ? count(pawn, k.ammo_row) : 0;
    bool given = false;
    if (p.rounds > 0 && k.ammo_row != nullptr) if (API::UObject* b = bag(pawn)) given = ue::call(b, L"CollectItem", {ue::name(k.ammo_row), (int32_t)p.rounds});
    LOGI("%s places: %s TAKEN: James owns %s; its %d round(s) for the bag: %s (carried %d -> %d); %d in the gun at its first draw", TAG, p.id.c_str(), narrow(k.row).c_str(), p.rounds, p.rounds <= 0 ? "none on its line" : given ? "given" : "could NOT be given", before, k.ammo_row != nullptr ? count(pawn, k.ammo_row) : 0, p.loaded);
    if (p.loaded > 0) ammo::pistol_comes_with(p.loaded);   // the only placed gun so far is the pistol
    if (k.grip != nullptr) heldover::taken(k.grip, quick);
    if (once(p)) { m.taken_before = mark::set(p.id); LOGI("%s places: %s: its mark %s: it never lies there again in a save made from now on", TAG, p.id.c_str(), m.taken_before ? "is set" : "could NOT be set"); m.taken_before = true; }
    g_leaving.push_back(m.actor);
    if (quick) {   // no second press on it meanwhile
        g_leave_late = true; g_leave_s = 0.0f;
        auto** im = ue::prop<API::UObject*>(m.actor.get(), L"InteractionManager");
        if (im != nullptr && ue::alive(*im)) ue::call(*im, L"SetDetectionEnabled", {false, m.actor.get()});
    }
    m.actor.set(nullptr);
    m.state = Laid::OWNED;
}
} // namespace

void tick(float delta, const List& list) {
    API::UObject* pawn = gun::pawn();
    if (pawn != g_pawn) {
        if (g_pawn != nullptr) for (auto& m : g_laid) { take_away(m, "another James: a death or a load"); m.tries = 0; m.asked = m.mark_asked = m.taken_before = false; }
        heldover::drop("another James: a death or a load");
        g_pawn = pawn; g_settle = 0.0f;
    } else if (pawn != nullptr) g_settle += delta;
    heldover::tick(delta);
    const bool take = g_take.exchange(false);
    bool any_offered = false;
    if (take || g_near_gun) g_check = settings::PLACES_CHECK_S;
    const bool now_taking = pawn != nullptr && taking(pawn);
    if (now_taking || g_was_taking) g_check = settings::PLACES_CHECK_S;   // every picture while the game picks something up, and once after
    g_was_taking = now_taking;
    if (g_leave_late && (heldover::real_gun() || (g_leave_s += delta) >= settings::PLACES_LEAVE_MAX_S)) g_leave_late = false;
    if (!now_taking && !g_leave_late && !g_leaving.empty()) {
        for (auto& h : g_leaving) if (API::UObject* o = h.get()) if (ue::valid(o)) ue::destroy_actor(o, "places_item.cpp");
        if (say()) LOGI("%s places: %d collected pickup(s) cleared away, the game's pick-up is over", TAG, (int)g_leaving.size());
        g_leaving.clear();
    }
    if ((g_check += delta) < settings::PLACES_CHECK_S) return;
    g_check = 0.0f;
    g_near_gun = false;
    if (pawn == nullptr) { g_offered.store(false); return; }
    struct Say { bool& any; ~Say() { g_offered.store(any); } } say_offered{any_offered};   // whichever way this look ends
    ue::Vec3 at{};
    bool at_known = false;
    for (const Place& p : list.places) {
        const Kind* k = p.what == "item" ? kind_of(p) : nullptr;
        if (k == nullptr) continue;
        Laid& m = slot(p.id);
        if (!at_known) { if (!ue::call_ret(pawn, L"K2_GetActorLocation", {}, at)) return; at_known = true; }
        if (!m.asked && p.loaded > 0 && g_settle >= settings::PLACES_SETTLE_S) {   // wherever he stands: a save before the first shot forgets the rounds
            const int own = count(pawn, k->row);
            if (own >= 0) m.asked = true;
            if (own >= 1) ammo::pistol_comes_with(p.loaded);
        }
        if (cm_from(at, p) > settings::PLACES_WITHIN_CM) continue;
        if (once(p) && !m.mark_asked) {   // the save's own word, once for each James, when his world stands
            if (g_settle < settings::PLACES_SETTLE_S) continue;
            m.mark_asked = true; m.taken_before = mark::there(p.id);
        }
        bool collected = false;
        if (once(p) && m.state == Laid::LIES) if (API::UObject* o = m.actor.get()) if (ue::valid(o)) ue::call_ret(o, L"WasCollected", {}, collected);
        const int have = once(p) ? (m.taken_before || collected ? 1 : 0) : p.gone.empty() ? 0 : count(pawn, k->row);
        if (have < 0) continue;   // not to be asked right now
        if (have >= 1) {
            if (m.state == Laid::LIES) taken(m, p, *k, pawn);
            else if (m.state == Laid::NONE) { m.state = Laid::OWNED; LOGI("%s places: %s does not lie there: %s %s", TAG, p.id.c_str(), once(p) ? "in this save he has taken the" : "James owns", narrow(k->row).c_str()); }
            continue;
        }
        if (m.state == Laid::OWNED) m.state = Laid::NONE;   // a load gave back a James without it
        if (m.state == Laid::LIES) {
            API::UObject* o = m.actor.get();
            API::UObject* on = nullptr;
            if (o != nullptr && ue::valid(o) && p.in_drawer && !now_taking && ue::call_ret(o, L"GetAttachParentActor", {}, on) && on == nullptr) { take_away(m, "its drawer went with its part of the world: laid anew"); continue; }
            if (o != nullptr && ue::valid(o)) {
                if (k->grip == nullptr) continue;
                g_near_gun = g_near_gun || cm_from(at, p) <= settings::PLACES_GUN_NEAR_CM;
                heldover::watch(o, m.where, now_taking);
                if (!offered(o, pawn, now_taking)) continue;
                any_offered = true;
                if (!take) continue;
                API::UObject* b = bag(pawn);
                if (b != nullptr) ue::call(b, L"CollectItem", {ue::name(k->row), (int32_t)1, true});
                const bool his = count(pawn, k->row) >= 1;
                LOGI("%s places: %s: A at it: into the bag without the game's reach: %s", TAG, p.id.c_str(), his ? "he owns it" : "the bag did NOT take it");
                if (his) { any_offered = g_near_gun = false; taken(m, p, *k, pawn, true); }
                continue;
            }
            if (say()) LOGW("%s places: %s: its pickup is gone and James does not own it: laid again", TAG, p.id.c_str());
            m.actor.set(nullptr); m.state = Laid::NONE;
        }
        if (m.tries >= settings::PLACES_MAKE_TRIES) continue;
        if (cutscreen::active() || loadscreen::up() == 1) { g_settle = 0.0f; return; }
        if (g_settle < settings::PLACES_SETTLE_S) return;
        if (!level_loaded(p.map)) { if (!m.map_said && say()) { m.map_said = true; LOGI("%s places: %s waits: its part of the world (%s) is not loaded", TAG, p.id.c_str(), p.map.c_str()); } continue; }
        make(m, p, *k, pawn);
    }
}

void list_changed(const List& list) {
    for (auto& m : g_laid) {
        const Place* p = list.find(m.id);
        m.tries = 0;
        if (p == nullptr || p->what != "item") { take_away(m, "its line left the list"); continue; }
        if (m.state != Laid::LIES) continue;
        if (p->in_drawer) { take_away(m, "read again: laid anew in its drawer"); continue; }
        if (p->where[0] == m.where[0] && p->where[1] == m.where[1] && p->where[2] == m.where[2] && p->facing == m.facing) continue;
        const bool ok = m.actor.get() != nullptr && ue::call(m.actor.get(), L"K2_SetActorLocationAndRotation", {ue::Vec3{p->where[0], p->where[1], p->where[2]}, lie(*p), false});
        for (int i = 0; i < 3; ++i) m.where[i] = p->where[i];
        m.facing = p->facing;
        if (say()) LOGI("%s places: %s: its line changed: %s to %.0f %.0f %.0f facing %.0f", TAG, m.id.c_str(), ok ? "moved" : "could NOT be moved", m.where[0], m.where[1], m.where[2], m.facing);
    }
}

void reset() { for (auto& m : g_laid) { take_away(m, "reset"); m.tries = 0; m.map_said = false; } }

std::string status(const Place& p) {
    Laid& m = slot(p.id);
    API::UObject* o = m.actor.get();
    const Kind* k = kind_of(p);
    char b[200];
    std::snprintf(b, sizeof b, "%s, its pickup %s; James owns %d", m.state == Laid::LIES ? "LIES there" : m.state == Laid::OWNED ? "James owns it" : "not laid", o != nullptr && ue::valid(o) ? "there" : "not there", k != nullptr && gun::pawn() != nullptr ? count(gun::pawn(), k->row) : -1);
    return b;
}

} // namespace sh2vr::places::item

namespace sh2vr::places {
bool keep_a_press(bool a_down) {
    bool fresh = false;
    const bool ours = item::g_press.poll(a_down, item::g_offered.load(), fresh);
    if (fresh) item::g_take.store(true);
    return ours;
}
} // namespace sh2vr::places
