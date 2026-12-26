// steadylight.h -- THE PICTURE'S BRIGHTNESS HELD STILL (2026-12-26, row SH2-160). BUILT, NEVER RUN: OFF unless asked.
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
// sh2vr_steadylight.txt in the profile, "<mode> [<point>]", read every second, live both ways:
//   no file or 0   nothing (everything of the game's put back)
//   1              log only: the brightness settings of every volume around the camera, when the set changes
//   2 [0..1]       hold (and log); the point defaults to STEADYLIGHT_POINT
// NOT known (the first live run answers it): whether this game's adapting comes from the volumes at all (a camera's
// own settings would not be touched by this), and which point looks like the game at rest.
#pragma once

namespace sh2vr::steadylight {

void tick(float delta);   // game thread

} // namespace sh2vr::steadylight
