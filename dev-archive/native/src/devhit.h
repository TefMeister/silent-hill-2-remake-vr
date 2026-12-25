// devhit.h -- dev only (2026-12-25, SH2-127): James is hurt the way the game's own enemies do it, his combat part's
// ReceiveDamage(points, who, from where, KIND of damage). The connector cannot hand over a class, so the dev command
// `hit <kind> <points>` of sh2vr_newgun.txt asks here. (The engine's own ApplyDamage, tried first in b188, says "taken" and never
// reaches his health: the game does not listen to it [verified-live 2026-12-25, b190].)
#pragma once
#include <string>

namespace sh2vr::devhit {
void hit(const std::string& kind, float points);   // kind = a class of /Game/Game/AI/DamageTypes, without its _C: FrontHitDamage
}
