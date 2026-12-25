// devhit.h -- dev only (2026-12-25, SH2-127): James is hurt the way an enemy's blow does it, the engine's ApplyDamage with a KIND of
// damage. The connector cannot hand over a class, so the dev command `hit <kind> <points>` of sh2vr_newgun.txt asks here.
#pragma once
#include <string>

namespace sh2vr::devhit {
void hit(const std::string& kind, float points);   // kind = a class of /Game/Game/AI/DamageTypes, without its _C: FrontHitDamage
}
