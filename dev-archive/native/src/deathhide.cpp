// deathhide.cpp -- see deathhide.h.
// Which step runs last (PROTOCOL 11): the renderer reads the visible switch when it draws, after this tick; the looks are repeated because
// the game, the pack or a module of ours may show something again in between, and each find is named in the log.
#include "deathhide.h"

#include <string>
#include <vector>

#include "controllers.h"
#include "settings_play.h"
#include "ue.h"

namespace sh2vr::deathhide {

namespace {
ue::Held g_pawn;
struct Off { ue::Held o; bool cast; };
std::vector<Off> g_off;        // what we switched off, and whether it threw a shadow: the shadow-only copy throws one while hidden (shadows.cpp)
float g_t = 0.0f;
int g_looks = 0, g_named = 0;
constexpr int LOOKS = sizeof(settings::DEATH_HIDE_AT_S) / sizeof(settings::DEATH_HIDE_AT_S[0]);
constexpr int CHAIN_MAX = 16;  // so many parts up the chain of "hangs on" at most

int32_t attach_offset() {      // SceneComponent::AttachParent, looked up once
    static int32_t at = -1;
    if (at < 0) if (auto* c = ue::find_class(L"Class /Script/Engine.SceneComponent")) if (auto* p = c->find_property(L"AttachParent")) at = p->get_offset();
    return at;
}

void look() {
    API::UObject* pawn = g_pawn.get();
    auto* cls = ue::find_class(L"Class /Script/Engine.MeshComponent");
    const int32_t at = attach_offset();
    if (pawn == nullptr || cls == nullptr || at < 0) return;
    API::UObject* const hands[2] = {controllers::find(controllers::LEFT), controllers::find(controllers::RIGHT)};
    int found = 0, seen = 0;
    std::string names;
    for (auto* o : cls->get_objects_matching<API::UObject>(false)) {
        ++seen;
        bool his = o->get_outer() == pawn;
        API::UObject* up = o;   // up the chain: does it end on him or on a controller
        for (int step = 0; step < CHAIN_MAX && !his; ++step) {
            up = *(API::UObject**)((uint8_t*)up + at);
            if (up == nullptr) break;
            his = up == hands[0] || up == hands[1] || up->get_outer() == pawn;
        }
        if (!his || !ue::alive(o) || !o->get_bool_property(L"bVisible")) continue;
        g_off.push_back(Off{{}, o->get_bool_property(L"CastShadow")});
        g_off.back().o.set(o);
        ue::call(o, L"SetVisibility", {false, false});
        if (g_off.back().cast) ue::call(o, L"SetCastShadow", {false});
        ++found;
        if (g_named++ < settings::DEATH_HIDE_NAMED) names += (names.empty() ? "" : "; ") + ue::name_of(o) + (o->get_bool_property(L"bVisible") ? " (STILL on)" : "");
    }
    LOGI("%s deathhide: %.1f s into the death: %d thing(s) of his still on show, switched off (%d looked at)%s%s", TAG, g_t, found, seen, names.empty() ? "" : ": ", names.c_str());
}
} // namespace

void begin(API::UObject* pawn) {   // the first look at once: this very picture has nothing of him
    end();
    g_pawn.set(pawn); g_t = 0.0f; g_named = 0; g_looks = 1;
    look();
}

void tick(float delta) {
    if (g_pawn.o == nullptr || g_looks >= LOOKS) return;
    if (g_pawn.get() == nullptr) { g_pawn.set(nullptr); g_off.clear(); return; }
    if (g_t >= settings::DEATH_HIDE_AT_S[g_looks]) { ++g_looks; look(); }
    g_t += delta;
}

void end() {
    for (auto& h : g_off) if (API::UObject* o = h.o.get()) { ue::call(o, L"SetVisibility", {true, false}); if (h.cast) ue::call(o, L"SetCastShadow", {true}); }
    g_off.clear();
    g_pawn.set(nullptr);
}

} // namespace sh2vr::deathhide
