# 2026-12-30: the shimmer (SH2-082), Tefa's six clips and the main road clip measured with the movement followed; no game run

Tefa, 2026-12-30: "can we look into the shimmering lighting in sh2 today? what can be causing it, because it is everywhere, and again only in
set places not all the time". This lifts the hold of 2026-12-20. Tefa also asked not to start the game yet: clips, logs and source only.

Tools and pictures: `dev-archive/recon/2026-12-30-shimmer/` (`flicker_moving.py` follows each point from frame to frame and keeps what neither
the frame before nor the one after shows; FINE = detail of a few pixels, PATCH = soft areas, which is where changing light would sit).

## 1. What flickers `[measured 2026-12-30, 6 worn clips of b123 + 1 clip of b199 on the pretend headset]`

| clip | FINE mean / 99th | PATCH, share of the light there |
| --- | --- | --- |
| 1 dark room, window mesh | 0.23 / 3.46 | 0.19 % |
| 2, 3 graffiti walls | 0.26, 0.27 / 0.57, 0.56 | 0.17, 0.13 % |
| 4 brick alley, bush | 0.36 / 1.17 | 0.09 % |
| 5 diner | 0.18 / 0.80 | 0.18 % |
| 7 garage, 2 pieces | 0.22, 0.17 / 1.25, 1.23 | 0.24, 0.22 % |
| main road, standing | 0.09 / 0.58 | 0.03 % |
| main road, walking, 5 pieces | 0.23 to 0.33 / 0.76 to 1.51 | 0.09 to 0.10 % |

- The flicker sits on thin things against something bright: the window mesh, the bush, the lines of the boards, tree edges and wires on the sky, the
  slit of light in the garage. Soft areas hold still. That fits "everywhere, but only in set places".
- Limits: a video softens a faint grain, so "the light is steady" holds for what a recording can carry, not for the lens. Walking pieces also hold
  the follower's own error, so standing against walking is not a clean factor.
- Looked at and NOT a fault: soft patches moving on the concrete wall of the main road, standing still, are the shadows of swaying trees.

## 2. In play the picture is drawn at 58, not at the 67 that was chosen (F-760, SH2-182) `[measured, last run's log 2026-12-29 19:03 and six kept logs]`

Place lines of the last run: 119 at 58, 48 at 67; the kept logs of that evening the same way. 67 gives a third more pixels to draw thin things with.

## 3. Candidates, none proven

- A `[hypothesis]`: too few pixels for thin things (58 % a side), so a wire is hit in one frame and missed in the next.
- B `[hypothesis]`: the bounce light's grid. Ours is 32, the game's 16 (`r.Lumen.ScreenProbeGather.DownsampleFactor`, tuning.cpp), so a thin thing takes its light
  from a point that belongs to the wall behind. Cannot be the whole story: Tefa saw the shimmer before our mod. The flat game's flickering grass
  is blamed on this lighting too `[reported]` (external-research, 2026-12-23).
- Both would look alike in a clip. NOT the far-light store alone: its refresh is off since b210; the six clips are older than that.

## 4. The test that separates them (live, no build, one place: clip 1's room with the window mesh)

As it is; then `r.ScreenPercentage 100` alone; back; then `...DownsampleFactor 16` alone; back; then `r.Lumen.DiffuseIndirect.Allow 0` as the control.
100 calms it = A, then find the smallest size that does. 16 or the control calms it = B. None = neither, and the flat game is looked at next.
Caution: tuning.cpp looks at its rows again and would put 32 back; `sh2vr_notune.txt` stops that. Read each value back before the look.

## 5. The picture size stays at 67: b217 (SH2-182, F-760), written with no game running `[compile-verified, 43 test programs pass, never run]`

- Cause `[measured]`: `devcvars.cpp` put the file's values only when the FILE changed. The game writes its DLSS mode's size (58) back once or twice a run, some
  15 s before the load screen goes up (last run: 19:04:26, load screen 19:04:42); in all 41 logs looked at the size changed that seldom (37 runs one
  change, 4 runs two). Nobody looked again.
- Cure: `cvarhold.h`, one look a second; not the file's value = put again, so it falls behind the loading. Five answers within 60 s = something fights us: left
  alone, said in the log. `tests/cvarhold_test.cpp` plays the log's own case.
- Only this one line is kept. The other lines of the file, if the game takes any back, are now NAMED in the log once ("NOT in force any more"), nothing changed: play was
  judged with them as they are. Read those lines in the next run's log.
- What the first run has to show: "the game put r.ScreenPercentage back to 58; the file's value again: it reads 67" before the load screen; every place line in play
  reads 67; no hitch in play from it.
- Two things to know: a test that changes the size must write it in the FILE (set another way it is put back within a second), section 4 included. And 67 costs the card
  about a tenth more than 58 (63 -> 72 % busy at the car park with OFXR-Bridge, 2026-12-28): the frame rate WITHOUT OFXR-Bridge at 67 in play has not been measured.
- The 67 lives in this PC's settings file only; a player's install has no such line and runs at the game's own size.
