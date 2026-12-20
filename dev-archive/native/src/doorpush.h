// doorpush.h -- push a door open with your hand [ID SH2-085] (b127, 2026-12-20; Tefa: "yes please", "i do want us to
// build as much as possible ourselves as natively as possible, but like you say one thing at a time").
//
// The idea is the pack's (main.lua's dead section, row 4 of note 2026-12-18c: a hand hitting a door adds a swing force
// through the door's own USHDoorMovementComponent::AddPhysicForce(MoveForce), the hand's speed along the swing times 0.1).
// That code has never run here (F-479), and it had two weak spots: it needed the pack's hand colliders, and on a double
// door it pushed the FIRST movement it found on the actor (DoorMovement, else LeftDoorMovement, else RightDoorMovement),
// whichever leaf the hand touched.
//
// Ours, no traces and no colliders: twice a second the door movement parts near James are listed, each with the leaf it
// drives (its own ManagedDoorMesh; else the actor's DoorMesh / LeftDoorMesh / RightDoorMesh paired by name with
// DoorMovement / LeftDoorMovement / RightDoorMovement). Every tick, VR only: each controller's point, put into each
// near leaf's own space and tested against the leaf's box (+ a margin). Inside and moving -> that leaf's movement gets
// AddPhysicForce(at least the door's floor of ~6, a little more for a faster hand, capped; b128: the pack's hand speed
// x 0.1 never reached the floor), the swing direction = the leaf's up axis x (hand - the leaf's
// origin), the pack's own maths (the leaf's origin taken as its hinge, as the pack did [hypothesis]).
// Names read in the game's program file 2026-12-20 [read: strings]: USHDoorMovementComponent, USHDoorMovementBaseComponent,
// AddPhysicForce / MoveForce, ManagedDoorMesh, GetCurrentDoorAngle, IsDoorFrozen. Which class owns ManagedDoorMesh, and
// what unit MoveForce is in, NOT known: the first run's log says (a "doorpush: leaves" line, a contact line with the angle
// before and after).
//
// Which step runs last: we add the force in the pre-engine tick; the door's movement part ticks later in the same frame
// and turns it into swing [hypothesis: its HasPhysicForce / WasPhysicMovingLastTick suggest a per-tick force]. Proof: each
// contact logs the door's angle when the hand came in and when it left, so a run tells "no swing" from "wrong way".
// Off: sh2vr_doorpush_off.txt in the profile folder.
#pragma once

namespace sh2vr::doorpush {

void tick(float delta);   // pre-engine tick, after the hands are placed (uses the controllers' world points)

} // namespace sh2vr::doorpush
