// newgun_hold.cpp -- SH2-107 (2026-12-23): a gun of ours held in two hands, and its parts that slide.
// [compile-verified 2026-12-23; the numbers verified by tests/handspot_test.cpp; not run in the game yet]
//
// Why: the left hand went to the HIDDEN game mesh's own spot (Holder_L). On the sawn-off that is 26 cm up the barrel while
// the stand-in's fore-end ends at 25 cm, and the tommy gun's hidden pistol mesh has no such spot at all. Now a gun of ours
// that has a part named `foreend` (a handle along the barrel) or `foregrip` (one hanging down) is held THERE: the game's
// own hold on its pump, moved onto that part (handspot.h), plus six numbers from the parts file, read again by `<gun> look`:
//   set hand_fwd / hand_right / hand_up       cm, along the gun
//   set hand_pitch / hand_yaw / hand_roll     degrees about the gun's own axes, the hand bone staying where it is
#include "newgun.h"

#include <string_view>

#include "handspot.h"
#include "ikmath.h"
#include "newgun_impl.h"

namespace sh2vr::newgun {
using namespace detail;

namespace {
bool barrel_y(const Gun& g) { return std::string_view(g.def->class_word) == "WeaponShotgun"; }   // measured 2026-12-23: the shotgun's mesh +Y, the pistol's +X
gunparts::Part* handle_of(Gun& g) {
    gunparts::Part* p = g.look.find("foreend");
    if (p == nullptr) p = g.look.find("foregrip");
    return p != nullptr && ue::alive(p->comp) ? p : nullptr;
}
} // namespace

bool two_hands() { Gun* g = gun_out(); return g != nullptr && handle_of(*g) != nullptr; }

ue::Vec3 barrel_axis() {
    Gun* g = gun_out();
    return g != nullptr && barrel_y(*g) ? ue::Vec3{0, 1, 0} : ue::Vec3{1, 0, 0};
}

bool front_place(ue::Vec3& place) {
    Gun* g = gun_out();
    gunparts::Part* p = g != nullptr ? handle_of(*g) : nullptr;
    return p != nullptr && ue::call_ret(p->comp, L"K2_GetComponentLocation", {}, place);
}

bool front_spot(const ue::Transform& mesh_world, ue::Vec3& pos, ue::Quat& rot) {
    Gun* g = gun_out();
    gunparts::Part* p = g != nullptr ? handle_of(*g) : nullptr;
    if (p == nullptr) return false;
    const handspot::Adjust a{g->look.get("hand_fwd", 0), g->look.get("hand_right", 0), g->look.get("hand_up", 0),
                             g->look.get("hand_pitch", 0), g->look.get("hand_yaw", 0), g->look.get("hand_roll", 0)};
    const handspot::Spot s = handspot::spot({p->at.x, p->at.y, p->at.z}, barrel_y(*g), a);
    const ue::Vec3 scaled{s.pos.x * mesh_world.scale.x, s.pos.y * mesh_world.scale.y, s.pos.z * mesh_world.scale.z};
    pos = ikmath::add(mesh_world.pos, ikmath::rotate_quat(scaled, mesh_world.rot));
    const handspot::Q4 q = handspot::mul({mesh_world.rot.x, mesh_world.rot.y, mesh_world.rot.z, mesh_world.rot.w}, s.rot);
    rot = {q.x, q.y, q.z, q.w};
    return true;
}

bool slide_part(const char* gun, const char* part, double back_cm) { return shift_part(gun, part, back_cm, 0.0); }
// the parts hang in the gun mesh's own frame: its barrel is barrel_axis(), its up is +Z
bool shift_part(const char* gun, const char* part, double back_cm, double down_cm) {
    Gun* g = gun_out();
    if (g == nullptr || std::string_view(g->def->name) != gun) return false;
    gunparts::Part* p = g->look.find(part);
    if (p == nullptr || !ue::alive(p->comp)) return false;
    ue::Vec3 at = ikmath::sub(p->at, ikmath::mul(barrel_axis(), back_cm));
    at.z -= down_cm;
    return ue::call(p->comp, L"K2_SetRelativeLocationAndRotation", {at, p->rot, false});
}
void swing_part(const char* gun, double swing01) {
    Gun* g = gun_out();
    if (g == nullptr || std::string_view(g->def->name) != gun) return;
    g->swing_held = swing01 < 0.0 ? -1.0 : swing01 > 1.0 ? 1.0 : swing01;
}

} // namespace sh2vr::newgun
