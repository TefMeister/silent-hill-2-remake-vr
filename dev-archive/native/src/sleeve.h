// sleeve.h -- THE SLEEVE GIVES WAY TO THE HAND (2026-12-03, Tefa: "we need a way to make James's sleeves react to his
// hand, so when i tilt and rotate my controller, his hand does not come through the sleeve, but rather it either
// stretches or his whole wrist turns with hand after a certain point").
//
// What was there: the forearm's twist bones (ik_parameters.json: the sleeve's cuff `*_sleeve_master`, `*_wrist_Offset`,
// a forearm twist bone) each follow a FIXED share of the hand's turn against the forearm: about half of its twist, a
// quarter of its bend one way and none the other, and the twist stops at 100 degrees. A controller turns and tilts
// further than a wrist can, so past a point the hand leaves the cuff behind and comes through the cloth.
//
// What this adds: the cuff's share GROWS with how far the hand is turned or bent. Up to a first angle nothing changes
// (the arm looks as it did). From there to a second angle the cuff's share rises to nearly all of it: the cuff, and
// with it the wrist end of the sleeve, turns with the hand ("his whole wrist turns with hand after a certain point").
// Only the bones that already follow the hand's bend (the cuff and the wrist offset) are touched; the IK itself, the
// elbow and the hand's own place and turn are not, so nothing about aiming changes.
//
// Numbers: sh2vr_sleeve.txt in the profile, read once a second:
//   on(0/1)  bend_from  bend_to  bend_share  twist_from  twist_to  twist_share  log(0/1)
//   then, for THE ELBOW VERSION (2026-12-09, sleeve_math.h; the other half of Tefa's words: "or his whole wrist turns
//   with hand after a certain point"): past a bend of the wrist the elbow swings about the line shoulder -> hand to the
//   side that straightens the wrist, so the forearm, and the sleeve on it, turns with the hand:
//   elbow(0/1)  elbow_from  elbow_to  elbow_share  elbow_max
// The two rules are switched apart (1st and 9th number), so either or both can be worn.
#pragma once

namespace sh2vr::sleeve {

struct Params { bool on; double bend_from, bend_to, bend_share, twist_from, twist_to, twist_share; bool log;
                bool elbow; double elbow_from, elbow_to, elbow_share, elbow_max; };
Params params();
void tick(float delta);                       // reads the file once a second (the game thread)
// a bone's own share, risen towards `share` as `amount_deg` goes from `from` to `to` (smoothly; never below its own)
double grown(double own, double amount_deg, double from, double to, double share);
void note(int side, double bend_deg, double twist_deg);
// the elbow version's own numbers for the log line: the bend forecast without the swing, the swing made, the forecast with it
void note_elbow(int side, double bend_before_deg, double swivel_deg, double bend_after_deg);   // for the log line (the largest seen since the last one)

} // namespace sh2vr::sleeve
