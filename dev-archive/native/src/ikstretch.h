// ikstretch.h -- the arm lengthens to where the hand really is (2026-12-22; rows SH2-063 and SH2-080 d; Tefa
// 2026-12-11: "James hands must stretch if at all possible"). Split from ik.cpp, which solves; this only moves bones.
// The two-bone solve turns the shoulder and the elbow; when the controller is further out than the two bones reach,
// the arm ends up straight and the hand stops short of the controller (and of the gun the controller carries). Here
// the missing length is shared between the upper arm and the forearm in their own proportion: the elbow bone and the
// hand bone are moved out along the line shoulder -> hand, and the forearm's own bones (the twist bones, the cuff)
// are spread along the longer forearm so the sleeve does not stay behind.
// Which step runs last: apply() is called at the very end of ik.cpp's solve, after every rotation of this tick;
// restore() at the start of the next solve puts the true lengths back, so the solver never sees a stretched arm.
#pragma once

#include <vector>

#include "common.h"
#include "ue.h"

namespace sh2vr::ikstretch {

struct Bone { API::FName name; ue::Vec3 rest_local; double along = 0; bool moves = false; double back = 0; };
struct Arm {
    API::FName joint, end;            // the elbow bone, the hand bone
    std::vector<Bone> forearm;        // the forearm's own bones, in the order they are set
    bool stretched = false;           // the last solve left the arm longer than it is
};

// once, on the rest pose: each forearm bone's place in the elbow bone's frame and how far down the forearm it sits
void learn(API::UObject* mesh, Arm& arm, const std::vector<API::FName>& forearm_bones, const ue::Rot& elbow_rot_cs);
// one forearm bone (by its place in the list) slipped back up the forearm by cm (0 = home): the jacket's cuff, SH2-102
void slip_back(API::UObject* mesh, Arm& arm, size_t index, double cm, const ue::Vec3& lower_dir_cs, const ue::Rot& elbow_rot_cs);
// before a solve: the elbow and hand bones back at their true lengths (no-op unless the last solve stretched)
void restore(API::UObject* mesh, Arm& arm, const ue::Vec3& shoulder_ws, double upper_len, double lower_len, const ue::Rot& elbow_rot_cs);
// after a solve: stretch by up to cap_cm. Returns the centimetres added (0 = none).
double apply(API::UObject* mesh, Arm& arm, const ue::Vec3& shoulder_ws, const ue::Vec3& reach_dir_ws, double reach_len, double upper_len, double lower_len,
             double cap_cm, const ue::Vec3& lower_dir_cs, const ue::Rot& elbow_rot_cs);

} // namespace sh2vr::ikstretch
