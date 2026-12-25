// devhit.cpp -- see devhit.h
#include "devhit.h"

#include "common.h"
#include "gun.h"
#include "ue.h"

namespace sh2vr::devhit {

void hit(const std::string& kind, float points) {
    const std::wstring k(kind.begin(), kind.end());
    API::UObject* pawn = gun::pawn();
    auto* cls = ue::find_class(L"BlueprintGeneratedClass /Game/Game/AI/DamageTypes/" + k + L"." + k + L"_C");
    API::UObject* gs = ue::cdo(L"Class /Script/Engine.GameplayStatics");
    if (pawn == nullptr || cls == nullptr || gs == nullptr) { LOGW("%s devhit: no pawn / kind '%s' / statics (%p %p %p)", TAG, kind.c_str(), (void*)pawn, (void*)cls, (void*)gs); return; }
    LOGI("%s devhit: %s, %.0f points: now", TAG, kind.c_str(), points);
    float done = -1.0f;
    const bool ok = ue::call_ret(gs, L"ApplyDamage", {pawn, points, (API::UObject*)API::get()->get_player_controller(0), pawn, (API::UObject*)cls}, done);
    LOGI("%s devhit: %s: asked %d, the engine says %.1f points were taken", TAG, kind.c_str(), ok ? 1 : 0, done);
}

} // namespace sh2vr::devhit
