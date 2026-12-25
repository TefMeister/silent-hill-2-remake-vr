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
    auto** combat = ue::prop<API::UObject*>(pawn, L"Combat");
    if (pawn == nullptr || cls == nullptr || combat == nullptr || *combat == nullptr) { LOGW("%s devhit: no pawn / kind '%s' / combat part (%p %p %p)", TAG, kind.c_str(), (void*)pawn, (void*)cls, (void*)combat); return; }
    LOGI("%s devhit: %s, %.0f points: now", TAG, kind.c_str(), points);
    float done = -1.0f;
    const bool ok = ue::call_ret(*combat, L"ReceiveDamage", {points, pawn, ue::Vec3{1.0, 0.0, 0.0}, (API::UObject*)cls}, done);
    LOGI("%s devhit: %s: asked %d, the game says %.1f points were taken", TAG, kind.c_str(), ok ? 1 : 0, done);
}

} // namespace sh2vr::devhit
