// ik.h -- the IK arms, ported from jbusfield's ik.lua (2026-10-24): a poseable copy of the player's mesh hung on
// the pawn, the body collapsed to the shoulders, and a two-bone solver per arm that bends elbow and wrist to the
// controllers every frame. This is the pair of arms Tefa plays with (Hands Type = IK Arms).
#pragma once

#include "common.h"
#include "controllers.h"
#include "ue.h"

namespace sh2vr::ik {

void tick(float delta);     // once a frame, before the engine tick: make the rig when missing, else solve
bool exists();
API::UObject* mesh();       // the arms' PoseableMeshComponent, for the modules that hang things on it
bool holds(API::UObject* part);   // this component hangs on the arms now (true too when that cannot be read)
void destroy();
void override_left(bool on, const ue::Vec3& effector_ws, const ue::Rot& rot_ws);   // rack.cpp: the left hand rides a gun part
void override_right_turn(bool on, const ue::Quat& turn_ws);                         // twohand.cpp: the right hand turns with the long gun
void override_right(bool on, const ue::Vec3& effector_ws, const ue::Quat& rot_ws);  // rhbolt.cpp: the right hand on the locked rifle (grip / bolt); wins over the turn
// frontgrip.cpp (2026-11-05): the left HAND BONE itself at this world place and turn (the game's own grip on a long gun),
// no controller offset and no end_bone_rotation; wins over override_left. The elbow still reads the real controller.
void override_left_bone(bool on, const ue::Vec3& bone_ws, const ue::Quat& rot_ws);
// the hand as THIS tick's solve placed it (its target place and turn, world; smoothing and every override in): false
// when the arm was not solved this tick (no arms yet, an animation plays). drawnpose.cpp, 2026-11-18.
bool drawn(controllers::Side side, ue::Vec3& pos_ws, ue::Quat& rot_ws);
bool hand_world(controllers::Side side, ue::Vec3& out);                             // the arm mesh's hand bone, world
// evplink.cpp (2027-01-01, SH2-105): Enhanced VR Presence's shared half places a hand outright: its target place, and its
// turn when has_turn (else the controller's own turn stays). Wins over every override above: the app, or the half's own
// dock, holds the hand on a row of the gun.
void override_evp(controllers::Side side, bool on, const ue::Vec3& effector_ws, bool has_turn, const ue::Quat& rot_ws);
// the same hand SHIFTED and turned from where the controller has it (a hand coming onto a row); not while it is held
void nudge_evp(controllers::Side side, bool on, const ue::Vec3& shift_ws, const ue::Quat& turn_ws);
// evphand.cpp: a shot's kick on the gun hand (so on the gun, which hangs on it), laid on AFTER the hand's smoothing
void kick_evp(bool on, const ue::Vec3& shift_ws, const ue::Quat& turn_ws);
// b265: how far a place is from that arm's shoulder, and the arm's own length (cm): a hold beyond the arm cannot be reached
bool reach_cm(controllers::Side side, const ue::Vec3& target_ws, double& dist, double& arm);
// where the LAST solve would have put the hand from the controller alone (no override, no smoothing): false = not solved
bool natural(controllers::Side side, ue::Vec3& pos_ws, ue::Quat& rot_ws);

} // namespace sh2vr::ik
