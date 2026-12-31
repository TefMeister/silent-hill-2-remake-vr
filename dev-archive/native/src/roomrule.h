// roomrule.h -- the two decisions of roomscale.cpp that need no game (tests/roomrule_test.cpp; SH2-003, 2026-12-31).
#pragma once

#include <string>

namespace sh2vr::roomrule {

// The injector's setting has to be written now. `live` is what it holds, whoever put it there: until b232 we only ever
// put back what we had found, so an "off" of ours that UEVR had saved into config.txt stayed off for good.
inline bool must_write(bool want, const std::string& live) { return (live.rfind("true", 0) == 0) != want; }

// James is the player's again and the head has moved while he was not. The injector moves him under the head in one
// step: right for a lean or a small step, wrong when the player has walked off (headset taken off in a cutscene). Then the
// room's centre point goes to the head instead, and James stays where the game left him.
inline bool centre_first(double across_m, double along_m, double max_cm) {
    const double cm2 = (across_m * across_m + along_m * along_m) * 10000.0;
    return cm2 > max_cm * max_cm;
}

} // namespace sh2vr::roomrule
