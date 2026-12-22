// arms.h -- looser arms, step by step, every step behind its own key and OFF with no file (2026-12-22, rows SH2-080 /
// SH2-063; Tefa 2026-12-19: "just hands are stiff", "it stops short, way too short").
// The switch file `sh2vr_arms.txt` in the profile, read every second, one "key value" a line:
//   probe <seconds>     the measuring lines at that pace (0 = off), and the whole bone list once, to sh2vr_bones.txt
//   stretch <cm>        the arm lengthens by up to this many cm when the controller is further out than the two
//                       bones reach, so the hand stays ON the controller (and on what it holds) (0 = off)
//   shoulder <x> <y> <z>   added to the arm copy's place on James (the profile's mesh_location_offset), cm, live
//   jacket <bend> <roll> <back cm>   the jacket's cuff (the bone <side>_jacket_sleeve, which nothing drove: it stayed
//                       stiff on the forearm and the hand came out through its side, SH2-102): the share of the hand's
//                       bend and of its roll the cuff takes (0..1), and how far it slips back up the forearm as the
//                       wrist bends (cm); all 0 = as before
//   headanchor <down> <back> <follow>   the shoulders hang under the headset (armanchor.h)
//   wristzero 1         the wrist's bend and twist are counted from the arm's own rest pose (found 2026-12-22: they
//                       were counted between two bone frames that are not lined up, so a straight wrist read as a
//                       large bend and twist, the forearm sat at its twist limit and the cuff took a share of a
//                       bend that was not there); 0 or absent = as before
//   elbow <0..1>        how much the controller's own turn steers the elbow (the profile's wrist_twist_influence);
//                       -1 or absent = the profile's own number
// Which step runs last: the stretch moves the elbow and hand bones AFTER this tick's two-bone solve and every twist
// bone, inside ik.cpp's solve; the next tick puts them back to their true lengths before it solves again (so the
// solver never measures a stretched arm). Nothing here runs after the arm solve of its own.
// It proves itself: the probe's line gives, per hand, how far the hand bone sits from where the controller wants it,
// with the stretch off and on.
#pragma once

#include "common.h"
#include "ue.h"

namespace sh2vr::arms {

void tick(float delta);            // game thread, before ik::tick: the file, the probe's pace
double stretch_cm();               // 0 = off
ue::Vec3 shoulder_offset();        // zero = the profile's own place
double elbow_influence();          // < 0 = the profile's own number
bool probing();
bool wrist_zero();
bool head_anchor(double& down_cm, double& back_cm, double& follow);   // armanchor.cpp; false = the copy stays on James's capsule
double jacket_bend();              // 0 = the cuff stays as it was
double jacket_roll();
double jacket_back_cm();
// ik.cpp, once per solve: what it found (world, cm). side 0 left, 1 right.
void note(int side, const ue::Vec3& shoulder_ws, const ue::Vec3& target_ws, const ue::Vec3& hand_bone_ws, double arm_len, double stretched_cm);
void dump_bones(API::UObject* mesh);   // ik.cpp hands the arm copy over when the probe asks (once per file change)

} // namespace sh2vr::arms
