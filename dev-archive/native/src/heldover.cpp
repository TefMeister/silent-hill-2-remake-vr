// heldover.cpp -- see heldover.h (SH2-206, b227).
// Which step runs last (PROTOCOL 11): the copy hangs on a bone of our VR arms, and the renderer places it after ik.cpp has set the bones
// (also while a move of James's drives them). The pickup's own model is switched off in the same tick, so there are never two.
#include <cmath>
#include <string>

#include "common.h"
#include "heldover_live.h"
#include "animation.h"
#include "fingers.h"
#include "gun.h"
#include "ik.h"
#include "settings_play.h"
#include "ue.h"

namespace sh2vr::heldover {

namespace {
HeldOver g_rule{settings::HELDOVER_MOVED_CM, settings::HELDOVER_HAND_CM, settings::HELDOVER_STEADY_CM, settings::HELDOVER_MAX_S};
ue::Held g_copy, g_model, g_asset;   // our copy; the pickup's own model part; its shape
ue::Transform g_rel;                 // the pickup seen from the hand's bone, at the last look
const void* g_before = nullptr;      // what the hand held when the gun went into the bag: only compared, never read
int g_hand = 1;                      // 0 left, 1 right
const wchar_t* const BONES[2] = {settings::HELDOVER_BONE_L, settings::HELDOVER_BONE_R};

API::UObject* part(API::UObject* o, const wchar_t* name) {
    auto** p = ue::alive(o) ? ue::prop<API::UObject*>(o, name) : nullptr;
    return p != nullptr && ue::alive(*p) ? *p : nullptr;
}

bool swap() {
    API::UObject* pawn = gun::pawn();
    API::UObject* arms = ik::mesh();
    API::UObject* asset = g_asset.get();
    auto* cls = ue::find_class(L"Class /Script/Engine.StaticMeshComponent");
    API::UObject* c = nullptr;
    ue::Transform t;
    if (pawn == nullptr || !ue::alive(arms) || asset == nullptr || cls == nullptr || !ue::call_ret(pawn, L"AddComponentByClass", {(API::UObject*)cls, true, t, false}, c) || c == nullptr) {
        LOGW("%s heldover: no copy of the gun could be made (arms %d, its shape %d)", TAG, ue::alive(arms) ? 1 : 0, asset != nullptr ? 1 : 0);
        return false;
    }
    ue::call(c, L"SetStaticMesh", {asset});
    ue::call(c, L"SetCollisionEnabled", {(int32_t)0});
    bool attached = false;
    ue::call_ret(c, L"K2_AttachTo", {arms, ue::name(BONES[g_hand]), (int32_t)0, false}, attached);
    ue::call(c, L"K2_SetRelativeLocationAndRotation", {g_rel.pos, gun::rot_of(g_rel), false});
    ue::call(c, L"SetVisibility", {true, false});
    ue::call(c, L"SetHiddenInGame", {false, false});
    g_copy.set(c);
    if (API::UObject* m = g_model.get()) ue::call(m, L"SetVisibility", {false, false});
    LOGI("%s heldover: the picked-up gun sits in the %s hand (%.0f cm from its bone): a copy of its model holds its place there (%s)", TAG, g_hand == 1 ? "right" : "left", g_rule.near_cm, attached ? "hung on the VR arm" : "NOT hung");
    return true;
}
void copy_away() {
    if (API::UObject* c = g_copy.get()) ue::call(c, L"K2_DestroyComponent", {c});
    g_copy.set(nullptr);
}
} // namespace

bool real_gun() {   // the game's NEW gun hangs on the VR arms and is on show (b229, live: the plank still in the other hand was taken for it)
    if (gun::equipped() == nullptr || gun::held() == g_before) return false;
    API::UObject* m = gun::mesh(gun::held());
    return m != nullptr && ue::alive(m) && ik::holds(m) && m->get_bool_property(L"bVisible");
}

bool on() { return g_rule.on; }

void watch(API::UObject* pickup, const double lay[3], bool taking) {
    if (g_rule.owned || (!taking && !g_rule.on && !g_rule.known)) return;   // the usual tick: nothing to read
    double from_hand = 1e9, moved = 0.0, at[3] = {0, 0, 0};
    if (taking && !g_rule.on) {
        API::UObject* model = part(pickup, L"Mesh");
        API::UObject* body = part(gun::pawn(), L"Mesh");
        ue::Transform m{};
        if (model == nullptr || body == nullptr || !ue::call_ret(model, L"K2_GetComponentToWorld", {}, m)) { static int said = 0; if (said++ < 5) LOGW("%s heldover: the pickup cannot be followed: model %d, James's body %d", TAG, model != nullptr ? 1 : 0, body != nullptr ? 1 : 0); return; }
        for (int h = 0; h < 2; ++h) {
            ue::Transform b{};
            if (!gun::socket_xform(body, BONES[h], b)) continue;
            const double dx = m.pos.x - b.pos.x, dy = m.pos.y - b.pos.y, dz = m.pos.z - b.pos.z, d = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (d >= from_hand) continue;
            from_hand = d; g_hand = h;
            g_rel = anim::compose(m, anim::invert(b));
        }
        moved = std::sqrt((m.pos.x - lay[0]) * (m.pos.x - lay[0]) + (m.pos.y - lay[1]) * (m.pos.y - lay[1]) + (m.pos.z - lay[2]) * (m.pos.z - lay[2]));
        at[0] = g_rel.pos.x; at[1] = g_rel.pos.y; at[2] = g_rel.pos.z;
        g_model.set(model);
        g_asset.set(part(model, L"StaticMesh"));
    }
    if (taking && !g_rule.on) {   // the whole take, look by look: what the game does with the pickup before it is in the bag
        static int said = 0;
        if (said++ < settings::HELDOVER_LOOKS_LOGGED) LOGI("%s heldover: look: %.1f cm from its place, %.1f cm from the %s hand's bone, model %s, shown %d", TAG, moved, from_hand, g_hand == 1 ? "right" : "left", g_asset.get() != nullptr ? "known" : "NONE", g_model.get() != nullptr && g_model.get()->get_bool_property(L"bVisible") ? 1 : 0);
    }
    switch (g_rule.look(taking, moved, from_hand, at)) {
    case HeldOver::Do::SWAP: if (!swap()) g_rule.reset(); return;
    case HeldOver::Do::GIVE_BACK:
        copy_away();
        if (API::UObject* m = g_model.get()) ue::call(m, L"SetVisibility", {true, false});
        LOGI("%s heldover: the pick-up was broken off: the pickup shows itself again", TAG);
        return;
    default: return;
    }
}

void taken(const char* grip, bool quick) {
    if (quick) { drop("taken without the game's reach"); g_before = gun::held(); fingers::lend_grip(fingers::RIGHT, grip, settings::HELDOVER_MAX_S); return; }   // the real gun is drawn at the next picture
    g_before = gun::held();
    const bool late = g_rule.taken() == HeldOver::Do::SWAP;
    if (late && !swap()) g_rule.reset();
    fingers::lend_grip(fingers::RIGHT, grip, settings::HELDOVER_MAX_S);
    LOGI("%s heldover: the gun is in the bag: %s; the right hand closes round it", TAG, !g_rule.on ? "NO copy was at a hand" : late ? "its copy came only now" : "its copy goes on in the hand until the real one is there");
}

void tick(float delta) {
    if (!g_rule.on || !g_rule.owned) return;
    const bool real = real_gun();
    if (g_rule.after(real, delta) != HeldOver::Do::DROP) return;
    copy_away();
    LOGI("%s heldover: %s %.2f s after it went into the bag: the copy is gone", TAG, real ? "the real gun is in the hand" : "the real gun did NOT come", g_rule.t);
}

void drop(const char* why) {
    if (g_rule.on) { copy_away(); LOGI("%s heldover: the copy is gone: %s", TAG, why); }
    g_rule.reset();
}

} // namespace sh2vr::heldover
