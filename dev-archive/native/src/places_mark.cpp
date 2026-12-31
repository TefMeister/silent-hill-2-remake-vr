// places_mark.cpp -- KILLED STAYS KILLED, PER SAVE (SH2-149; Tefa 2026-12-29: "it has to be per save").
// The mark of a kill is a thing of the game's own that its save keeps by itself with its exact place: an empty pickup, 500 m under the
// world, on the spot of the enemy's id (placemark.h). It is in every save made after the kill and in none made before it; nobody can
// come near it, and in Vanilla it is nothing.
// Before it (2026-12-29, notes 2026-12-29d) the mark sat in our spawner, which then had to be in the save too: and at a fresh start of
// the game from such a save the game filled that spawner with an empty body [verified-live, 5 of 5 starts after a real fight].
#include "common.h"
#include "gun.h"
#include "placemark.h"
#include "places_internal.h"
#include "settings_places.h"
#include "ue.h"

namespace sh2vr::places::mark {

namespace {
API::UClass* pickup_class() {
    auto* cls = ue::find_class(std::wstring(L"BlueprintGeneratedClass ") + settings::PLACES_ITEM_ASSET);
    return cls != nullptr ? cls : ue::load_class(settings::PLACES_ITEM_ASSET);
}
API::UObject* find(const std::string& id) {
    double where[3];
    auto* cls = pickup_class();
    if (cls == nullptr || !mark_place(id, where)) return nullptr;
    for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
        ue::Vec3 at{};
        if (!ue::alive(o) || !ue::valid(o) || !ue::call_ret(o, L"K2_GetActorLocation", {}, at)) continue;
        const double a[3] = {at.x, at.y, at.z};
        if (mark_is_at(a, where)) return o;
    }
    return nullptr;
}
} // namespace

bool there(const std::string& id) { return find(id) != nullptr; }

bool set(const std::string& id) {
    if (there(id)) return true;
    constexpr int SPAWN_ALWAYS = 1;   // ESpawnActorCollisionHandlingMethod::AlwaysSpawn
    double where[3];
    auto* cls = pickup_class();
    auto* gs = ue::cdo(L"Class /Script/Engine.GameplayStatics");
    API::UObject* pawn = gun::pawn();
    if (cls == nullptr || gs == nullptr || pawn == nullptr || !mark_place(id, where)) return false;
    ue::Transform t{};
    t.pos = {where[0], where[1], where[2]};
    API::UObject *it = nullptr, *done = nullptr;
    if (!ue::call_ret(gs, L"BeginDeferredActorSpawnFromClass", {pawn, (API::UObject*)cls, t, SPAWN_ALWAYS, (API::UObject*)nullptr}, it) || it == nullptr) return false;
    ue::call_ret(gs, L"FinishSpawningActor", {it, t}, done);
    return there(id);
}

void clear(const std::string& id) {
    if (API::UObject* o = find(id)) ue::destroy_actor(o, "places_mark.cpp");
}

} // namespace sh2vr::places::mark
