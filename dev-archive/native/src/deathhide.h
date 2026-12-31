// deathhide.h -- NOTHING OF JAMES IS SEEN WHILE HE DIES (SH2-205, b227, 2026-12-31).
// Tefa on b226: "when he dies, the body must dissapear completely with hands too". traversalview.cpp makes his body invisible and ik.cpp the
// VR arms; this looks for whatever else hangs on him or on the controllers and is still on show (a weapon that was put into his own
// hand, the lamp's case, the shadow-only copy, a drink in the hand) and switches it off. Lights are left as they are.
#pragma once

#include "common.h"

namespace sh2vr::deathhide {

void begin(API::UObject* pawn);
void tick(float delta);   // looks again a few times: the game may hand things over during the fall
void end();               // the death is over: what still exists is shown again (normally that James is gone)

} // namespace sh2vr::deathhide
