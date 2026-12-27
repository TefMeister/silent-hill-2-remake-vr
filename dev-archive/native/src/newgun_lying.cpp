// newgun_lying.cpp -- the new guns lying in the world: a gun's parts at its pickup file's place and its ammo boxes,
// until the right hand takes them (see newgun.h). Split out of newgun.cpp on 2026-12-23, move-only.
#include "newgun.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "controllers.h"
#include "gameprofile.h"
#include "gun.h"
#include "gunparts.h"
#include "input.h"
#include "newgun_impl.h"
#include "settings.h"
#include "ue.h"
#include "uevr/API.hpp"

namespace sh2vr::newgun {

namespace detail {
float g_pickup_since = PICKUP_CHECK_S;
bool g_rg_was = false;

// ---- the pickups: a gun's parts lying in the world at the file's place, and the ammo boxes, until the right hand takes them ----
API::UObject* scene_root(API::UObject* pawn, ue::Vec3 at, ue::Rot r) {
    auto* scene = ue::find_class(L"Class /Script/Engine.SceneComponent");
    ue::Transform t;
    API::UObject* root = nullptr;
    if (scene == nullptr || !ue::call_ret(pawn, L"AddComponentByClass", {(API::UObject*)scene, true, t, false}, root) || root == nullptr) return nullptr;
    ue::call(root, L"K2_SetWorldLocationAndRotation", {at, r, false});
    return root;
}
void drop_root(API::UObject*& root, gunparts::Built& look) {
    gunparts::destroy(look);
    if (ue::alive(root)) ue::call(root, L"K2_DestroyComponent", {root});
    root = nullptr;
}
void drop_pickup(Gun& g) { drop_root(g.pickup_root, g.pickup_look); }
void make_pickup(Gun& g, API::UObject* pawn) {
    drop_pickup(g);
    std::ifstream pf(file(g, PICKUP_END));
    double yaw = 0.0;
    if (!pf || !(pf >> g.pickup_at.x >> g.pickup_at.y >> g.pickup_at.z)) return;
    pf >> yaw;
    g.pickup_root = scene_root(pawn, g.pickup_at, ue::Rot{0.0, yaw, 90.0});   // rolled 90: it lies on its side
    if (g.pickup_root == nullptr) { LOGW("%s newgun: pickup: no root component", TAG); return; }
    gunparts::build(pawn, g.pickup_root, text_of(file(g, PARTS_END)), folder(), g.pickup_look);
    g.pickup_owner = pawn;
    LOGI("%s newgun: PICKUP: %s lies at %.0f %.0f %.0f (yaw %.0f), %d part(s)", TAG, g.def->label, g.pickup_at.x, g.pickup_at.y, g.pickup_at.z, yaw, (int)g.pickup_look.parts.size());
}
void drop_boxes(Gun& g) {
    for (auto& b : g.boxes) drop_root(b.root, b.look);
    g.boxes.clear();
}
void make_boxes(Gun& g, API::UObject* pawn) {
    drop_boxes(g);
    g.boxes_owner = pawn;
    std::istringstream all(text_of(file(g, AMMO_END)));
    std::string own_look = text_of(file(g, AMMO_PARTS_END));
    if (own_look.empty()) own_look = g.def->box_look;
    std::string line;
    int index = 0;
    while (std::getline(all, line) && index < MAX_BOXES) {
        std::istringstream in(line);
        Box b;
        if (line.empty() || line[0] == '#' || !(in >> b.at.x >> b.at.y >> b.at.z)) continue;
        in >> b.yaw >> b.count;
        if (b.count <= 0) b.count = g.def->box_rounds;
        b.index = index++;
        if ((g.boxes_taken >> b.index) & 1u) continue;
        b.root = scene_root(pawn, b.at, ue::Rot{0.0, b.yaw, 0.0});
        if (b.root == nullptr) continue;
        gunparts::build(pawn, b.root, own_look, folder(), b.look);
        g.boxes.push_back(std::move(b));
    }
    if (index > 0) LOGI("%s newgun: AMMO of %s: %d box(es) in the file, %d lying in the world (the rest were taken)", TAG, g.def->label, index, (int)g.boxes.size());
}
double reach_to(const ue::Vec3& hand, const ue::Vec3& at) { return std::sqrt((hand.x - at.x) * (hand.x - at.x) + (hand.y - at.y) * (hand.y - at.y) + (hand.z - at.z) * (hand.z - at.z)); }
void pickup_tick(float delta) {
    API::UObject* pawn = gun::pawn();
    const bool rg = input::grip(true);
    const bool pressed = rg && !g_rg_was;
    g_rg_was = rg;
    if (pawn == nullptr) {
        for (auto& g : g_guns) { if (g.pickup_root != nullptr) drop_pickup(g); if (!g.boxes.empty()) drop_boxes(g); g.boxes_owner = nullptr; }
        return;
    }
    g_pickup_since += delta;
    const bool check = g_pickup_since >= PICKUP_CHECK_S;
    if (check) g_pickup_since = 0.0f;
    for (auto& g : g_guns) {
        if (g.owned && g.pickup_root != nullptr) drop_pickup(g);
        if (!check) continue;
        if (!g.owned && (!ue::alive(g.pickup_root) || g.pickup_owner != pawn)) { g.pickup_root = nullptr; g.pickup_look = gunparts::Built{}; make_pickup(g, pawn); }
        bool boxes_gone = g.boxes_owner != pawn;
        for (auto& b : g.boxes) if (!ue::alive(b.root)) boxes_gone = true;
        if (boxes_gone) { for (auto& b : g.boxes) { b.root = nullptr; b.look = gunparts::Built{}; } make_boxes(g, pawn); }   // a new pawn after a load: the old components died with the old one
    }
    if (!pressed) return;
    ue::Vec3 hand{}; ue::Rot hr{};
    if (!gun::controller(controllers::RIGHT, hand, hr)) return;
    // one press takes one thing: an ammo box of any gun first, then a lying gun
    for (auto& g : g_guns) {
        for (size_t i = 0; i < g.boxes.size(); ++i) {
            const double d = reach_to(hand, g.boxes[i].at);
            if (!ue::alive(g.boxes[i].root) || d > PICKUP_REACH_CM) continue;
            const int before = g.carried;
            g.carried = std::min(CARRIED_MAX, g.carried + g.boxes[i].count);
            g.boxes_taken |= 1u << g.boxes[i].index;
            save_state();
            LOGI("%s newgun: AMMO BOX TAKEN at %.0f cm: %s's own ammo carried %d -> %d", TAG, d, g.def->label, before, g.carried);
            drop_root(g.boxes[i].root, g.boxes[i].look);
            g.boxes.erase(g.boxes.begin() + (std::ptrdiff_t)i);
            gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
            return;
        }
    }
    for (auto& g : g_guns) {
        if (g.owned || !ue::alive(g.pickup_root)) continue;
        const double d = reach_to(hand, g.pickup_at);
        if (d > PICKUP_REACH_CM) { LOGI("%s newgun: right grip %.0f cm from %s's pickup (needs %.0f): not taken", TAG, d, g.def->label, PICKUP_REACH_CM); continue; }
        g.owned = true;
        save_state();
        drop_pickup(g);
        gun::buzz(controllers::RIGHT, settings::BUZZ_DONE_AMP, settings::BUZZ_S);
        LOGI("%s newgun: PICKED UP at %.0f cm: %s is owned now and goes into the hand", TAG, d, g.def->label);
        draw(g);
        return;
    }
}

} // namespace detail
using namespace detail;

bool pickup_in_reach() {
    if (gameprofile::vanilla()) return false;   // SH2-146
    ready_guns();
    ue::Vec3 hand{}; ue::Rot hr{};
    if (!gun::controller(controllers::RIGHT, hand, hr)) return false;
    for (const auto& g : g_guns) {
        for (const auto& b : g.boxes) if (ue::alive(b.root) && reach_to(hand, b.at) <= PICKUP_REACH_CM) return true;
        if (!g.owned && ue::alive(g.pickup_root) && reach_to(hand, g.pickup_at) <= PICKUP_REACH_CM) return true;
    }
    return false;
}

} // namespace sh2vr::newgun
