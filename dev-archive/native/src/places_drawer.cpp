// places_drawer.cpp -- A THING OF OURS IN ONE OF THE GAME'S OWN DRAWERS (SH2-198, b227, 2026-12-31).
// Tefa, b226: "remove the medkit alltogether and replace it with a healt drink in the desk drawer in the same room".
// Every drawer of the game is an InteractiveDrawer_Base_ABP_C: its `Mesh` part slides between the places of `ClosedPivot` and
// `OpenedPivot`, and its own SetupAttachedItems hangs every pickup attached to it on that part and keeps the pickup's prompt off until
// the drawer is open; when it has opened, RefreshAttachedItems puts the prompt on [read from the drawer's own script, step by step,
// 2026-12-31, modding-notes/2026-12-31c section 16]. So ours is attached the same way and the drawer's own step does the rest.
#include <string>

#include "common.h"
#include "places_internal.h"
#include "settings_places.h"
#include "ue.h"

namespace sh2vr::places::drawer {

namespace {
constexpr int KEEP_WORLD = 1;   // EAttachmentRule
API::UObject* part(API::UObject* o, const wchar_t* name) {
    auto** p = ue::alive(o) ? ue::prop<API::UObject*>(o, name) : nullptr;
    return p != nullptr && ue::alive(*p) ? *p : nullptr;
}
} // namespace

API::UObject* at(const double where[3]) {
    auto* cls = ue::find_class(std::wstring(L"BlueprintGeneratedClass ") + settings::PLACES_DRAWER_ASSET);
    if (cls == nullptr) return nullptr;
    for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
        ue::Vec3 a{};
        if (!ue::alive(o) || !ue::valid(o) || !ue::call_ret(o, L"K2_GetActorLocation", {}, a)) continue;
        const double dx = a.x - where[0], dy = a.y - where[1], dz = a.z - where[2];
        if (dx * dx + dy * dy + dz * dz <= settings::PLACES_MOVE_SAME_CM * settings::PLACES_MOVE_SAME_CM) return o;
    }
    return nullptr;
}

bool place_now(API::UObject* drawer, const Place& p, ue::Vec3& out) {
    ue::Vec3 now{}, open{};
    if (!ue::call_ret(part(drawer, L"Mesh"), L"K2_GetComponentLocation", {}, now) || !ue::call_ret(part(drawer, L"OpenedPivot"), L"K2_GetComponentLocation", {}, open)) return false;
    out = ue::Vec3{p.where[0] + now.x - open.x, p.where[1] + now.y - open.y, p.where[2] + now.z - open.z};
    return true;
}

std::string hang(API::UObject* drawer, API::UObject* item) {
    API::UObject* mesh = part(drawer, L"Mesh");
    if (mesh == nullptr) return "NOT hung: the drawer has no moving part";
    ue::call(item, L"K2_AttachToComponent", {mesh, ue::name(L"None"), (int32_t)KEEP_WORLD, (int32_t)KEEP_WORLD, (int32_t)KEEP_WORLD, false});
    const bool asked = ue::call(drawer, L"SetupAttachedItems", {});
    API::UObject *root = nullptr, *parent = nullptr;
    ue::call_ret(item, L"K2_GetRootComponent", {}, root);
    if (auto** a = root != nullptr ? ue::prop<API::UObject*>(root, L"AttachParent") : nullptr) parent = *a;
    const bool open = drawer->get_bool_property(L"WasOpened");
    return std::string(parent == mesh ? "hangs on the drawer's moving part" : "does NOT hang on the drawer") + (asked ? "" : ", the drawer's own step was REFUSED") + (open ? "; the drawer stands open" : "; the drawer is closed: no prompt until it is open");
}

} // namespace sh2vr::places::drawer
