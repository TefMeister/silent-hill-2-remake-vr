// steadylight.h -- THE PICTURE'S BRIGHTNESS HELD STILL (2026-12-26, row SH2-160). Mode 3 (by place) is the build's own since 2027-01-01; NOT worn yet.
//
// Tefa, 2026-12-26, b199, real headset: "adaptive brightness is clearly on where i am ... this is happening all over the
// game"; asked slowed or still: "8 hold fully still".
//
// What the game does: Unreal measures how bright the picture is and slides the exposure towards it, between a lowest
// and a highest value that each post-process volume of the level sets for its area (AutoExposureMinBrightness /
// AutoExposureMaxBrightness). On a flat screen the camera turns slowly; in a headset every look at a window or into a
// dark corner changes what is measured, so the picture breathes with the head.
//
// The hold: every volume that sets both ends gets both ends set to ONE value between its own two (the switch file's
// point, 0 = its lowest, 1 = its highest). The brightness then depends on WHERE James is (the volumes still blend at
// their borders, as the level's makers laid them out), no longer on where he looks. The volume's own numbers are kept
// and put back when the switch goes off. Cutscene volumes (/Cinematics/) are left alone: their track writes them.
//
// Which step runs last: the game fills a volume's settings when its level loads; whether anything else writes them in
// play is NOT read (a cutscene's track does, hence the exception). Ours looks every STEADYLIGHT_EVERY_S, so a newly
// loaded volume adapts for at most that long, and a value the game wrote over ours is taken as its new own value. It proves its own effect: each line says how many volumes it holds and their values
// read back.
//
// BY PLACE (mode 3, 2027-01-01; Tefa: "adaptive lighting really has to go", and asked whether the brightness may change
// only while James walks into another place: "yes, for the light to stay dark inside and the brightness outside to not
// change"). One value per volume was the wrong tool: at the mannequin house ONE volume (steps 3 to 7.6) covers the street
// and the rooms, the street rests at its highest and the room at its lowest (drawn 24 times brighter) [measured, n=1 place].
// So the point depends on whether a roof is over the view (steadyroof.h): under the sky the area's highest (where the
// street rests by itself, so outside does not change), under a roof a darker point than the game's own (STEADYLIGHT_INSIDE,
// a first guess). The point slides between the two (STEADYLIGHT_SLIDE_S) and the game's own adapting speed carries the
// picture there. Turning the head changes nothing: the lines go upwards from where the view STANDS.
// Which step runs last: as above; between two looks only the volumes already held are written.
// Proof of effect: the log says the place with its line count at every change, and, once the point has stood for
// STEADYLIGHT_PROOF_AFTER_S, whether the picture's exposure (the eye record's) stands where the held value puts it.
// NOT known: whether the sky's point fits areas other than the east city street (a dark place without a roof would be
// held dark), and whether a cutscene filmed outdoors while James stands indoors looks right (the view decides, so it should).
//
// sh2vr_steadylight.txt in the profile, "<mode> [<point>] [<point under a roof>]", read every second, live both ways:
//   no file        the build's own: STEADYLIGHT_MODE (3 since 2027-01-01)
//   empty or 0     nothing (everything of the game's put back)
//   1              log only: the brightness settings of every volume around the camera, when the set changes
//   2 [0..1]       hold at one point (and log); the point defaults to STEADYLIGHT_POINT
//   3 [0..1] [0..1]  by place: the point under the sky (STEADYLIGHT_OUTSIDE) and under a roof (STEADYLIGHT_INSIDE)
#pragma once

namespace sh2vr::steadylight {

void tick(float delta);   // game thread

} // namespace sh2vr::steadylight
