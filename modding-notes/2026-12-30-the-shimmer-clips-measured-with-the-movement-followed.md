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

## 6. b217 run on the real headset: the size stays at 67 `[verified-live 2026-12-30, 3 starts and 4 loads inside a run]`

- Every start the game put 58 back once, in the main menu, and the log says within the same second "the file's value again: it reads 67". Never again in play; every place
  line in play that was not a test of mine reads 67. No line of the file was named "NOT in force any more". The write-back falls in the menu, so no hitch in play.
- Side effect found: two start scripts waited for the text "58" and lost 200 s; both now take either line (`start.py`, `repro045.py`).
- Frame time without OFXR-Bridge at 67, standing: 17.8 ms in the room after the garage, 19 ms in the kitchen, at best 20 ms at the car park (my measuring ran beside it, so
  these are upper bounds). Not compared with 58.

## 7. A tool that sees between frames: b218, `eyeburst` and a steady head turn

- `sh2vr_eyeburst.txt` ("gain pictures x y width height") saves up to 48 finished pictures of the left eye, one frame after the other, lossless (`eyeburst.cpp`, right after the
  DLSS call). `sh2vr_turn.txt` takes two more numbers, how far and how fast the view turns to and fro (`swaypath.h`). Test `eyeburst_test` 34 of 34; all 44 test programs pass.
- `shimburst.py` (sets of settings in turn), `shimscan.py` (where does it change most), `walkburst.py` (James carried along), `shimnow.py` (a person says "now").
  Checked on made pictures: nothing = 0.08, sparkle in 0.4 % of the points = 0.12.
- My first script of the evening (`shimtest.py`) compared unequal parts of the picture: the finished left eye is ALWAYS the first 2112 columns, whatever the inner size.
  Its first table was thrown away. And the headset on the desk trembles by up to a pixel: pictures have to be lined up before they are compared.

## 8. The game's own finished picture does not shimmer in five places `[measured 2026-12-30, real headset on the desk, b217 / b218]`

| place | what was tried | result |
| --- | --- | --- |
| car park, trees and wires, slow head turn | 67, size 100, size 58, light grid 16; 2 rounds | FINE 0.109, 0.101, 0.107, 0.108: all at the tool's floor |
| kitchen window, torn paper against the sky, standing | the same, one picture every half second | 0.30 to 0.34, 0.27, 0.32, 0.31 |
| car park, room after the garage, kitchen, mannequin's room, prison gun room | 0.7 s standing, and turning | soft light 0.03 to 0.2 % of the light there |
| prison gun room | flashlight on and off; James carried at 1 m/s | no difference; 0.12 to 0.14 |
| prison gun room, control | the old DLSS model at 58 against today's | 0.111 against 0.100: ten percent |

- Neither A (too few pixels) nor B (the light grid) makes a shimmer there. So the test of section 4 has no winner: there was nothing to calm.
- What does change: swaying leaves and grass (real), falling leaves and drips (real), the light under the parked car at the car park (51 to 58 in 0.7 s, 14 %: n=2, cause not
  looked for), the coffee pot by the kitchen window (about 4 %).
- What this cannot say: the finest pixel crawl is under the floor (pictures are softened by 0.8 pixel before they are moved); the game's last steps after DLSS (tone, sharpening) are
  not in the picture; walking was carried by jumps, not by his legs; OFXR-Bridge was off.
- `[hypothesis]` what Tefa sees is made AFTER this picture: the game's last steps, the way to the headset, or OFXR-Bridge's in-between pictures. Or it sits in a place not tried.
- **NEXT, and it needs Tefa for five minutes:** he plays as always (his icon), stands before something that shimmers and says "now"; `shimnow.py <name>` takes three bursts. Shimmer in the
  numbers = made in the game, and the place is known. Nothing = made after it: then OFXR-Bridge off, the game's Sharpen lower, Virtual Desktop's sharpening off, one at a time, his eyes.

## 9. The crash in play, SH2-145: the guard met it for the first time, and the game fell one step further on

- 22:35:13, b217, 39 s after James came into play: "modeguard: nobody to ask: SHFXRaingWettingSubcomp (James's rain part) ... World Main, that world's game mode: none", twice, and at
  once a read of 0x3B0 at exe + 2A7EF85 <- 2A7FCEB <- 2AB09F8 <- B8D03D <- B8D785 <- B8CF3B <- B8F85F <- B8F6FE <- 2AB6412 <- 494608B `[measured, n=1]`. So a third user
  of the missing game mode; guarding user by user does not end.
- The clock again: 308.2 s after the injector's log began. The nine before: 124.2 to 125.2. **Both are whole turns of about 61.6 s (5 and 2), the engine's clean-up of unused objects,
  and both are the FIRST such turn after James came into play** (269 s this time, because the start script sat in the menu; 68 to 89 before) `[inferred]`.
- The next start's game mode was watched four times a second (`gmwatch.py`): there, alive, not being destroyed, through the same turn, and no crash. So it is not always lost.
- Next, no game needed: what a clean-up can take the game mode away with (only a thing marked for removal is taken out of the world's field), and a guard one level higher: no game mode =
  James's parts are not ticked that frame. Kept outside the repo: `D:/SH2 builds/sh2-145-crash-2026-12-30`.

## 10. FOUND IN THE GAME'S OWN PICTURE: the light round small bright gaps fades and jumps back `[measured 2026-12-30 23:11, n=3 places, Tefa in the headset]`

Tefa played from his own icon (b218, OFXR-Bridge as always) and stood still at what shimmered; `shimwatch.py` took 3 x 36 finished left-eye pictures each time. His words: "the
first low and 2 high beeps don't count, then the next 3 pairs are 3 different places, then the one after that don't count either". So 2, 3, 4 shimmer; 1 and 5 do not (5 = the control).

| set | where | patches whose light wanders by more than 1 % | worst 1 % of the patches |
| --- | --- | --- | --- |
| 2 | garage, daylight through the gap over and under the door | 3.7 to 3.9 % | 2.4 % |
| 3 | boarded window with blinds, near | 0.6 to 1.2 % | 0.8 to 1.1 % |
| 4 | boarded window with mesh, across a dark room | 0.1 to 1.0 % | 0.5 to 1.0 % |
| 5 | control | 0.0 % | 0.1 % |

- **Corrects section 8's guess: it is NOT made after the game.** Section 8 looked in the wrong places (turned away from the openings, or averaged them away over the whole picture).
- All three are the same thing: a dark room with a small, very bright opening. The spots lie ROUND the opening: the shelf beside the garage gap, the floor under it, the wall and frame round the window.
- The course in time, one patch by the garage window (every other frame): 83 82 80 77 74 71 69 67 65 64 62 61 | 82 80 78 75 73 71. It fades for about 24 frames and is back in one.
  By place 4's window: 43 42 41 | 45 45 44 43 ... 36. That is a light that is hit now and then and forgotten in between, not a swaying shadow `[inferred]`.
- With his head's movement followed by optical flow (`shimread.py`; checked on a made wall: a 10 % flicker reads 7.8, a 10 % drift 2.6, a still wall 0.01).
- `[hypothesis]` Lumen's bounce light (screen probe gather): each probe shoots few rays, a small bright gap is hit by luck. The light under the parked car (section 8) fits as well.
- Suspects, none tried at these places yet: the ceiling on one ray's brightness (`MaxRayIntensity`, a lower one costs nothing); our light grid 32 against the game's 16; our `NumProbesToTraceBudget` 0
  against 300 (**worn by Tefa and it cured the pulsing cupboard glass, SH2-159: not to be put back without looking at that glass**; the shimmer is older than it, b123); a longer memory
  (`Temporal.MaxFramesAccumulated`); the probes' jitter (`FixedJitterIndex`, to prove the cause only).
- **NEXT: `shimplace.py <out> 2`, then 3 and 4** (own start through saveswap, headset on the desk): James at the same places, six sets, two rounds, about a minute a place. Pictures: `D:/SH2 builds/sh2-082-now`.

## 11. The settings at Tefa's places: a longer memory of the bounce light calms it `[measured 2026-12-30 23:30, own run, headset on the desk, 2 rounds]`

Patches whose light wanders by more than 1 % (James hidden, view swaying by half a degree, `shimplace.py`; the settings checked against a fresh start before each place):

| set | garage gap | boarded window with blinds | window across the room |
| --- | --- | --- | --- |
| as it is (memory 10 frames, grid 32) | 5.1 / 5.3 % | 2.5 / 1.3 % | 0.1 / 0.0 % |
| `r.Lumen.ScreenProbeGather.Temporal.MaxFramesAccumulated` 32 | 2.0 / 2.2 % | 0.3 / 0.5 % | 0.0 % |
| the same, 64 | **0.7 / 0.9 %** | **0.2 / 0.1 %** | 0.0 % |
| light grid 16 (the game's own) | 3.7 / 3.3 % | 0.3 / 0.6 % | 0.0 % |

- The third place did not show its fault in my run (0.1 %), so it says nothing.
- Ray ceiling 10 and the budget 300: no help at the garage gap (n=2). Jitter off: WORSE (9 to 11 %). Without the traces on the screen: no better. More rays (`TracingOctahedronResolution` 16): better
  together with memory 32 (1.6 -> 0.5 to 1.0 %), four times the rays, cost not measured.
- Tables of 23:27 and 23:29 are NOT to be used against "base": a line taken out of the settings file leaves its last value in the game, so their "base" stood at memory 32, then at 16 rays. `shimplace.py`
  now puts the old values back itself and refuses to start when anything is off.
- James's sleeve covered the spot that shimmers most in my first table (Tefa saw it): hidden since. The memory costs no card time by its nature `[inferred]`, not measured.
- **Open: what a long memory does to light that really changes** (flashlight on and off, a door opening, James's hand near a wall): the bounced part may lag by up to 64 frames. To look at before it goes in.
- Tefa at the monitor: "some settings are clearly better than others from looking at the monitor". 23:34 `shimshow.py`, blind, by beeps: 1 = grid 16, 2 = as it is, 3 = memory 64, 4 = memory 32. His pick, not told which was which: **"3 was best in the 1st sopt"** = memory 64.

## 12. b219: the bounce light remembers 64 frames `[verified-live 2026-12-30 23:43, real headset on the desk; n=2 starts of the setting, by file and by the mod]`

- One row in `tuning.cpp` (`r.Lumen.ScreenProbeGather.Temporal.MaxFramesAccumulated` 10 -> 64). The log: "tuning: ... 10 -> 64" at 23:43:38, and put back by itself after a test had left 10.
- Garage gap, the mod's own value against the old: 0.3 / 0.6 % of the patches wander by more than 1 %, old 5.1 / 5.3 %. Jumps 0 against 1.5 to 3.9.
- **Light that really changes does not trail:** the flashlight in the prison gun room, on and off, 4 switches a set (`shimlag.py`): after 16 pictures 7 % of the way missing, as before 6 %; up: 4 % both.
- **No frame time:** 24.7 21.4 24.2 23.2 ms with 64, 28.2 24.4 26.1 26.6 with 10, in turn, same view.
- James carried along at 0.6 m/s by the window: no difference to the old value (fine 0.10, soft 0.010, both). Carried by jumps, not walked.
- SH2-183 looked at in the same go (real headset, left eye, whole picture): 3 switches, no picture brighter than the settled one. The right eye and a wall close by: not looked at.
- Left: the grid 16 on top would calm a little more and costs card time; not needed for now. Tefa wears b219. The third place never showed its fault in my runs: ask him there.

## 13. Tefa wore b219 (2026-12-30 23:53 to 2026-12-31 00:02): much less shimmer, but light gets stuck on walls `[reported]`

- "8 shimmering is much less, but it's only trailing in that area, when i moved further away the trailing stops 10 that shimmer that is just floating around these araes has lessend and stopped, but in
  other areas it's like light and shadows possibly too get stuck on walls and then gradually dissapear. 11 flick is gone thanks!, much better this way". SH2-183 closed on these words.
- `[inferred]` the stuck light is the price of the memory of 64 frames (about 1.8 s at 36 drawn frames a second). My flashlight test of section 12 was the wrong test for it: there the direct light is
  most of the change, and the average over the picture hides a slow wall.
- The game's own help texts (read in the program): `Temporal.DistanceThreshold`: "Lower values reduce ghosting from characters when near a wall but increase flickering"; `Temporal.MaxFastUpdateModeAmount`:
  "fast-responding temporal filter to use when traces hit a moving object. Values closer to 1 cause more noise, but also faster reaction"; `Temporal.RejectBasedOnNormal`: "can reduce streaking".
- NEXT: `shimlive.py` in his own game, blind, by beeps: 1 = memory 32, 2 = 64 with the quick mode sooner and fully (fraction 0.02, amount 1), 3 = the old 10, 4 = 64 as b219. Or alone: the view turned
  fast and stopped, James led past a window, and how long a wall takes to settle.

## 14. What sticks: soft boxy patches of light high on the corridor wall, for a second or two after the door `[reported + 5 of Tefa's headset pictures, 2026-12-31 00:09 to 00:12]`

- The blind comparison in the headset is no use for it ("these tests i cant do like that as these 'stuck' lights dissapear in a second or 2"; "ignore the beeps", and then: "no no i meant for this test ignore the beeps": his
  pictures are not tied to any beep number. Beeps as such are fine).
- His pictures 00:11:36, 00:11:46, 00:12:06 (own marks): a patch with soft, straight edges at the top of the wall, above the torn wallpaper, seen right after running through the door with the clock.
  By the log he ran x -8120 y 29890 to x -8658 y 29998 and back. The settings then: b219 (memory 64); the comparison had ended at 00:10:59.
- `shimrun.py` leads James the same way, stops, and holds every patch of the next 48 pictures against its own settled light (checked on made pictures). To run: base, the old 10, 32, 64 with the quick
  mode, a smaller distance threshold, the budget 300. First question: is it there with the old 10 as well?

## 15. b220: the stuck patches are the first wrong light of wall that comes into view, held by the long memory `[measured 2026-12-31 00:22 to 00:38, own runs, real headset on the desk]`

James led the way Tefa ran (`shimrun.py`), then every patch held against its own settled light. Patches still too bright (more than 6 %) 24 pictures after the stop, all rounds:

| memory / distance threshold | wall after the door | garage gap (wander by more than 1 %) |
| --- | --- | --- |
| 10 / 0.005 (the game's own) | 0.0 to 0.3 % | 5.1 to 5.3 % |
| 64 / 0.005 (b219) | 6 to 28 %, mostly over 10 | 0.3 to 0.9 % |
| 32 / 0.005 | 12.5, 15.7 % | 2.0, 2.2 % |
| 64 / 0.002 | 0.2 to 6.2 % | 0.5, 0.6 % |
| **64 / 0.0015 (b220)** | **0.1 to 4.0 %; from the mod itself 2.4 %** | **0.7 %; from the mod itself 1.0, 1.6 %** |
| 64 / 0.001 | 0.0 to 2.6 % | 3.4, 3.9 %: the shimmer is back |

- The maps show Tefa's boxes: straight-edged, at the top of the wall over the torn paper and beside the door, up to 40 % too bright at first. They are the parts the door frame hid a moment before `[inferred]`.
- No help: the quick mode (fraction 0.02, amount 1), the budget 300, the far-light store off, the traces on the screen off. `RejectBasedOnNormal` stands at 1 already.
- The rounds differ much (one b219 round gave 6 %, one b220 round 0.0 % from the first picture on: that one is not counted). At least three rounds a set, sets in turn.
- `tuning.cpp`: the second row, and values are now compared to within a tenth of what is wanted (0.002 would have passed for 0.0015). 44 test programs pass.
- 0.0015 lies near the edge (0.001 brings the shimmer back) and the threshold goes with the distance: other places can differ `[hypothesis]`. **If patches are still seen: memory 10 while James moves and 64 when he stands**
  (the old 10 clears the wall in under 24 pictures), by the mod, each frame.

## 16. b220 worn: the squares are gone, but the eyes differ in shade, and the garage lights still shift, now with white spots `[reported, Tefa, 2026-12-31 about 01:04, real headset]`

- The corridor (test 8): "not those squares but like that eye difference in shade does appear just ever so slightly, but clearly there".
- The garage (test 9): "the lights in the garage are still shifting, maybe not as bad as they were, but not good either and now they have like white spots in them as well, not just shimmering -
  also they have that eye difference going on - so this is most likely something to do with the uevr side of things, i'm not sure of course, but this has been giong on for years without anyone
  figuring out what to do about it".
- **All shimmer numbers in sections 8 to 15 are of the LEFT eye alone** (`eyeburst`), so none of them could show this. First job: the same pictures of both eyes at the same moment.
- Suspects, not checked here yet: (a) our own budget 0 (SH2-159): the far-light store is not traced again, and each eye keeps its own last value, measured on glass (note 2026-12-28c section 8);
  (b) each eye has its own bounce-light history and its own random rays, so with a long memory each settles on its own answer; (c) the stricter threshold of b220 drops old light more often: white spots.

### The eye difference measured, in Tefa's own game where he had left it `[measured 2026-12-31 01:06, 14 pictures of both eyes, one place, pictures only: nothing moved, nothing set]`

- James at (-8077 30845 102), camera (-8151 30801 72) yaw 34. `eyediff.py` finds the same spot in both eyes and compares the soft light (checked on made pictures with known differences).
- **37 % of the shared picture is lit differently by more than 5 %, 26 % by more than 10 %, 18 % by more than 20 %; the worst 1 % by 59 %.** It stands still: each eye's own light hardly moves over the 14 pictures.
- **Where: towards the edge of each eye's own picture.** The left eye is darker at its right edge, the right eye darker at its left edge, exactly where the other eye still sees further. That is what light
  worked out from the picture itself does (the screen traces of the bounce light, or its close-range shadowing): at the edge there is nothing more to look up `[hypothesis]`. The picture is taken before
  the post effects, so it is not the vignette.
- The white spots are in his pictures too: small bright dots for a moment on beams, the shelf and the edges of the gap (12 finished pictures of one eye).
- The web (two searches): several reports of Lumen differing between the eyes, no cure; Epic calls Lumen in stereo experimental.
- NEXT, own run (`shimeyes.py`, garage and corridor): base, `ScreenTraces 0`, `ScreenSpaceBentNormal 0`, `RadianceCache.NumProbesToTraceBudget 300`, `RadianceCache 0`, memory 10, threshold 0.005, grid 16, and
  `r.Lumen.DiffuseIndirect.Allow 0` as the control (no bounce light at all: is the difference gone?).

## 17. b221: the eye difference is the bounce light's look into the eye's own picture `[measured 2026-12-31 01:14 to 01:52, own runs, real headset on the desk, three starts]`

Both eyes at the same moment (`shimeyes.py`), the camera put where Tefa's headset was. Share of the shared picture lit differently by more than 10 % (worst 1 % in brackets):

| set | wall by the garage hole | garage | corridor | town start |
| --- | --- | --- | --- | --- |
| b220 | 8.9 to 9.2 % (57 to 59 %), 5 rounds | 1.0 to 4.0 % | 0.0 % | 0.0 % |
| `ScreenTraces 0` alone | 0.4 % (6, 8 %) | 3.0 % | | |
| `ScreenTraces 0` + `TraceMeshSDFs.Allow 1` | 0.0 % (4 %) | 0.3 to 2.6 % | 0.0 % | |
| **the same, reflections left on the coarse trace (b221)** | **0.1 % (4 %); from the mod itself 0.0 % (3 %)** | | | **0.0 % (1 %)** |

- No bounce light at all: 0.0 %. No help at the wall: `ScreenSpaceBentNormal 0`, budget 300, `RadianceCache 0`, memory 10, 12 or 24 steps of the screen trace instead of 50; 6 steps = as good as off.
- Why `[inferred from the maps]`: the light is first looked for in the eye's own picture; at the picture's edge there is nothing more to look up and the darker store of the room answers. The other eye still sees that part.
- `ScreenTraces 0` alone makes the room by the wall darker (44 against 63, tone-curved levels) and leaves light after the door (2.6 % after 24 pictures). With the objects' fine shapes traced as well: garage 46 against 43,
  corridor 49 against 47, town 153 against 152, **but the wall by the hole stays darker, 46 to 49 against 63**: that glow came from the picture trace.
- Shimmer at the garage gap (8 s to settle): b220 0.9, 1.8 %; b221 1.3, 0.8 %. Window 0.1, 0.0 %. Door, still too bright after 24 pictures: 0.1, 0.1 % (b220 1.4 % the same night).
- White spots (`dots`, soft blobs a picture; Tefa's own game on b220: 2.2 over 6 s): b220 0.2 to 0.4, b221 0.0 to 0.2 in 1 s. **Small numbers: fewer, not proven gone.** Threshold 0.005 gives 0.7: b220's stricter
  threshold is not what makes them. Not from the reflections' grid, the ray ceiling or the light grid either.
- Card time (`shimcost.py`, two rounds each, the readings wander by about 1 ms): garage room 16.6 -> 15.4 ms; town start 17.8 -> 19.2 ms.
- `r.Lumen.Reflections.TraceMeshSDFs 0` keeps the puddles and wires as approved: without it the second setting would have switched the reflections to the fine trace too.
- A trap: a set that changes how bright the room is needs 8 s before measuring with 64 frames of memory (after 2.5 s it read as 8 to 12 % shimmer). `SETTLE=8`.
- SH2-060 (the shadow on the gun on another side for each eye) had these picture traces among its suspects: may be better in b221 `[hypothesis, not looked at]`.

## 18. b221 worn: calm when he stands, not while he walks; and the link to the old colour mess `[reported, Tefa, 2026-12-31 01:54 to 01:56 worn, said about 02:00, real headset]`

- "the lights settle down after i don't move, but walking to the garage gap in the wall, during the walk these lights are all over the garage floor and walls."
- "when i burst through a door, the double eye little strip ont he wall still appears, then fades away over a few seconds."
- On the mess of 2026-12-18/19 (SH2-045): "this must be related to that other thing where the picture was a green and purple mess right?" and: "the same fade away was seen in there when the green or purple colours appeared
  and when they dissapeared, they dissapeared gradually, fading out, and that is the similar part. also the garage spot itself, the violent colourful mess was happening also there".
- NOT answered yet: 10 (the wall right of the hole, same shade in both eyes, standing), the white dots, 12 (is that wall too dark), 13 (SH2-060, the gun's shadow): "12 and 13 i still have to test".

**What my tests missed:** every one stands still, or starts after the stop. Nothing measured the light WHILE James walks, and nothing compared both eyes in the first seconds after a door.

**His ways, from the log (kept: local work folder, `sh2-082-now/logs/2026-12-31-0153-tefa-b221.txt`):** walk to the gap 01:54:54 to 01:54:58: x -8555 -> -8071, y 30835 -> 30835, camera yaw 0 to 12, some 120 a second. Door:
01:55:09 to 01:55:15: (-8248 30730), (-8227 30551), (-8250 30269), (-8259 30174), (-8367 29967), (-8602 29969), (-8653 29986); some 235 a second.

**Two suspects for the walk `[hypothesis]`:**
1. b220's strict rule for old light (`Temporal.DistanceThreshold` 0.0015). It was tuned standing still. On a floor seen at a flat angle, while walking, it may throw away good old light all the time, so the floor always starts
   anew: lights all over floor and walls. With the picture traces off (b221) the door may no longer need it. First sets: threshold 0.0015, 0.003, 0.005.
2. The memory of 64 itself: the strip by the door is wall that one eye saw earlier than the other; each eye then settles on its own, over 64 frames. Set: memory 10 while moving, 64 standing.

**The colour mess and this:** on 2026-12-18 he said it "comes instantly but ... fades out ... with a dimmer not a switch", and note 2026-12-18f read that as one bad frame written into something that blends with its own past. The mess itself was
the reflections' pictures that the engine never wipes; `reflwipe` wipes them and was on in this run (32192 pictures). So it is not the same picture `[measured: the wipe ran]`, but it may be the same MEMORY OF OLD LIGHT that kept the colours,
and **the bounce light may have pictures of its own that are never wiped, only filled in part: wall just come into view would then start from leftovers `[hypothesis]`.** That would fit the wrong first light, the white dots and the
garage spot at once. PD work: go through the bounce light's functions as notes 2026-12-19g and 19h did for the reflections (every picture made, wiped or not, filled whole or by tiles), then a wipe at the making as a switch file.
