# 2026-12-03b: the measure made steady, the hands under our picture, the graded bar (b049), the dark hand seen

/lm on the Build PC, Fable, 17:05 to 18:25, pretend headset (OpenXR Simulator, 1280 x 1400 an eye, about 90 a
second), nobody at the PC. Row `[ID SH2-001]`. Follows `2026-12-03-enemy-in-fog-rig-and-the-moving-bar.md` and dossier
section 24. PureDark's warp and his file are as shipped; nothing of his is in git; findings in words.
Work files (all clips, sheets, both runs' logs): logs folder `2026-12-03b-lm-graded-bar/`. Scripts and the result
tables: `dev-archive/recon/2026-12-03b-graded-bar/`. No reader was started: every open question here needed the screen.

Settings compared, the 10th number of `sh2vr_warpscale.txt`: **0** = the warp's own rule; **3** = ours, the hard line
(nearer than 1.5 m and drawn by the game as a moving object = moving, everything beyond still); **4** = ours, the graded
bar (below).

## 1. The measure is steady now `[measured 2026-12-03, n = about 190 checked clips]`

What made the first session's numbers jump was not the setting but the enemy: it walks a different line and at a
different pace every clip, and "odd" rises with how much it moves. Three changes:

1. **A fixed stage.** James is put on one spot (3067, 47232; the simulator's head turned 90 degrees left, looking down
   the foggy road). A reload leaves him 1.8 m off, where a wind-blown bush sits inside the measured strip and the
   enemy's start lands on a bench: that run's clips were thrown away. `series2.py` now puts him back by itself.
2. **The enemy placed per clip** on a line across the view at the row's distance, the clip taken 0.45 s later. It then
   drifts about 0.4 to 0.8 m in a clip, towards James or away. Its two ends are logged and each clip is sorted by
   where it really was (`table.py`: under 1.5 m, 1.5 to 3, 3 to 5.5, 5.5 to 9).
3. **Odd pixels per unit of real motion.** A clip in which the enemy hardly moves (real motion under 2) is left out,
   and the rest are compared as odd / motion x 1000. Proof that this is steady: the warp's own rule at 1.5 to 3 m
   read 12.8 (11.8 .. 14.3, n=3) in the first run and 11.8 (9.0 .. 14.8, n=4) in the second, after a restart.

A second number was added, because "odd" alone is blind on one side: **carried** = of the pixels the enemy really
changed between the two real pictures, how far the made-up picture has gone from the first to the second (0 = it shows
the old picture again, the enemy stands still for a tick; about 0.5 = the moment in between).

Clips are voided when the game was paused, the keyboard or mouse was touched during them (the idle clock), or no real /
made-up / real run was found. Settings are taken turn about within a row.

## 2. The enemy: 0 against 3 against 4 `[measured, simulator; both runs together for 0 and 3]`

| where the enemy really was | 0, the warp's own | 3, ours, hard line | 4, ours, graded (b049) |
| --- | --- | --- | --- |
| in James's face, under 1.5 m | 8.9 (2.0 .. 13.8), n=3, carried 0.32 | 10.2 (6.7 .. 19.3), n=8, carried 0.35 | (the same rule as 3 there) |
| 1.5 to 3 m | **12.2** (9.0 .. 14.8), n=7, carried 0.40 | **4.2** (1.1 .. 11.0), n=5, carried 0.13 | **5.6** (2.0 .. 7.8), n=5, carried 0.12 |
| 3 to 5.5 m | **7.8** (3.7 .. 19.8), n=7, carried 0.19 | **2.4** (0.6 .. 7.6), n=8, carried 0.07 | 4.2 (2.6 .. 5.7), n=2, carried 0.04 |
| 5.5 to 9 m | no clip with real motion | 1.5, n=1 | (first version: 2.7, n=2) |

- **Between 1.5 and 5.5 m both of ours leave about a third to a half of the warp's own odd pixels.** At 1.5 to 3 m the
  ranges of 0 and 4 do not overlap; 3 has one clip at 11.0, the one that ended 1.3 m from James, inside the near line.
- **In the face nothing separates** (8.9 against 10.2, the ranges inside each other): the near enemy is not worse with
  ours than with 0, which was the condition. It is not better either.
- **The price, and it is the open question for the eyes:** carried falls from 0.40 to about 0.12. With ours the walking
  enemy stands still on every made-up picture and steps at half the rate. Under the warp's own rule only its fast
  parts are carried, which is exactly what leaves the cut-outs. Which of the two looks better at 72 a second in fog
  is not something this measure can say.
- At 7 m and beyond the enemy hardly moved in any clip: nothing to compare. Tefa's own case (the outline seen before
  the enemy, far off) is still not reproduced here.

## 3. The hands under our picture `[measured, simulator, n=8 clips a setting for 0 and 3]`

The right hand swung left and right across plain fog (`swing4.py`, the simulator's hand moves in about 37 jumps a
second: a harsh case), odd pixels in the band around the hand / in the rest of the strip:

| swing | 0, the warp's own | 3, ours | 4, graded (b049, n=4) |
| --- | --- | --- | --- |
| once a second | 0.21 / 0.106 | 0.14 / 0.058 | 0.18 / 0.081 |
| twice a second | 0.26 / 0.140 | 0.15 / 0.108 | 0.16 / 0.096 |

**The hand is cleaner with ours, about 40% fewer odd pixels, and the rest of the strip is not worse.** The first
session's "the rest reads higher with 3" is `[disproved]` for a hand in front of fog: that strip had held James's
resting hands beside a near enemy.

## 4. The graded bar: the first version was wrong, the second is b049

**Which step runs last** (unchanged from b048): DLSS has read the game's own motion vectors earlier in the frame; our
picture is written on the injector's open list immediately before the warp records its passes on that list.

- **First version (the job as written): near = the hand test of handpaste.cpp per pixel, far = the same test against a
  bar growing with distance.** `[disproved 2026-12-03, n=8 hand clips, 7 enemy clips]`. The hand: 0.26 and 0.21 in the
  band, 0.15 in the rest of the strip, as bad as the warp's own and worse than it beside the hand. A per-pixel bar
  cuts one arm into moving and still parts (the slow upper arm, the hand at the swing's turning points), and every
  such border is a cut-out. The enemy at 1.5 to 3 m: 7.4, between 0 and 3. **A thing taken whole beats a thing cut up
  by a finer rule.**
- **b049, setting 4:** nearer than the near line (1.5 m, 14th number) a thing the game drew as a moving object is
  moving as a whole, as in setting 3. Beyond it, a thing is still unless its own motion in the picture, the camera's
  taken out, beats a bar of 3 times the hand test's 0.004 right beyond the line, growing by 0.5 of it a metre, to at
  most 6 times (15th, 12th, 13th number; the 6th number is the unit). So a walker stands still, and only a thing
  crossing the picture really fast (a lunge at 2 m) is carried. A call without that eye's earlier view uses 3's rule;
  that never happened in 20 minutes (the log's count is 0).
- The camera's own motion is taken out with the eye's view of two calls back, kept in `ownmask.cpp` itself, the same
  arithmetic as the hand test. Checked by turning the head in 3-degree jumps with no enemy: setting 4's worst made-up
  pictures at the jumps read 0.02, setting 3's 0.03 to 0.04 `[measured, n=1 clip each; weak: it only bites if something
  far in the strip is drawn with motion]`. One made-up picture in the setting 4 clip was shifted whole by about 3
  degrees: two head jumps inside one tick, the simulator's doing, not the picture's.
- Setting 4 against 3 at the enemy is NOT settled: 5.6 against 4.2 at 1.5 to 3 m with the ranges inside each other,
  and no clip caught a really fast enemy, which is the only case where 4 differs from 3 on purpose.
- The default stays 0: nothing of this has been worn.

## 5. The dark hand: seen on the simulator, cause not established

Tefa, b045: "sometimes the hand also flickers like gets dark but without the black dots all over".
`handbright.py` over the hand clips: the hand's brightness on made-up pictures is the same as on the real ones around
it (median 0.99 to 1.02, no picture darker than both neighbours by 6%). But **on about 2 made-up pictures in 100 most
of the hand is gone, and what covers it is the dark sleeve** (`sheet_hand_covered_by_sleeve.jpg`: real, made-up, real):
the cloth sits where the hand's back should be, clean-edged, no dots, for one picture, at the large jumps of a quick
swing `[measured 2026-12-03: 5 of 322 runs with the warp's own rule, 8 of 346 with setting 3, 6 of 321 with 4; not
separable]`. That fits his words, and it fits the reader's reading (dossier 24: the colour look-up landing 100 to
200 px away along the motion: beside a hand moving sideways lies its own sleeve) `[hypothesis for the mechanism]`.
- It is in the warp's own rule too: our picture neither makes nor cures it.
- `VR_AFW_FixMovingObjectBrightnessFlickering false` (the reader's test 3) is `[disproved]` as a cure on the simulator:
  49 of 256 runs with the hand mostly gone, odd 0.50 in the band and 0.47 beside it (n=10 clips). Put back to true.
- Not done: the diagnostic view on those pictures (is the velocity several times too long over the whole hand), and a
  velocity picture we vouch for handed over in the same pre-call pass.

## 6. Tools

- `dev-archive/native/tools/hlslcheck.py`: compiles every built-in shader program of a source file with the compiler
  the plugin uses at run time. A typo is found before a launch, not after one.
- `toplay.py`: from the launcher's start into play by the connector and posted Enter keys. Its first version read the
  wrong field of the connector's answer and waited six minutes beside a game that was already in play.
- `series2.py`, `handseries.py`, `table.py`, `score2.py`, `handbright.py`, `turnclip.py`, `swing4.py`, `handat.py`.
- The simulator takes hand places in its own room; with the head turned 90 degrees left, `x` is still left / right in
  the view and `z = -0.42` is in front (`handat.py` put a hand at four places to find out). The fist at the bottom of
  the view is the parked left hand.
- The "controller disconnected" box came up three times (after hand moves and head turns); `unpause.py` cleared it
  every time.

## Not established

- Whether a walking enemy that steps at half the rate looks better or worse than one with a shimmering outline: eyes.
- Setting 4 against 3 for a fast enemy. The far case (7 m and more) with a moving enemy.
- What sets off the sleeve-over-hand picture; whether it is the fault Tefa saw.
- Everything at 72 a second and 2688 wide: these are simulator numbers at 90 and 1280.

## Later the same evening, 18:40 to 19:00: the sleeve gives way to the hand (b050, `[ID SH2-034]`, OFF by default)

Tefa: "we need a way to make James's sleeves react to his hand, so when i tilt and rotate my controller, his hand does
not come through the sleeve, but rather it either stretches or his whole wrist turns with hand after a certain point".

- **What was there** `[inferred-static, ik.cpp and ik_parameters.json]`: the forearm's twist bones each follow a fixed
  share of the hand's turn against the forearm: the cuff (`r_sleeve_master`) 0.485 of the twist, 0.257 of the bend on
  one of its axes and none on the other; `r_wrist_Offset` 0.485 / 0.4 / 0.4; a forearm twist bone half the twist. The
  twist is held at 100 degrees. Past that, and for a bend the cuff does not follow, the hand leaves the cuff behind.
- **b050** (`sleeve.cpp`, hooked into `twist_forearm`): for the bones that already follow the bend (the cuff and the
  wrist offset) the share grows with the angle: unchanged up to a first angle, rising smoothly to a set share by a
  second one, for bend and for twist separately; the cuff's twist is no longer held at the forearm's 100 degrees.
  The IK, the elbow and the hand's own place and turn are untouched, so aiming cannot change.
  File `sh2vr_sleeve.txt` in the profile, read once a second: `on bend_from bend_to bend_share twist_from twist_to
  twist_share log`, built-in `0 30 70 0.85 50 110 0.9 0`. The 8th number 1 logs the hand's bend and twist against
  the forearm every 5 s.
- **Simulator, eight hand turns, off against on** (`sheet_poses_off.jpg`, `sheet_poses_on.jpg`) `[measured, n=1 each]`:
  the simulator can turn a hand left / right and up / down but cannot ROLL it, and the fault Tefa describes needs the
  roll. In the turns it can do, the old rule showed no hand through the cloth, and the new rule with these numbers
  turned the cuff so far that the eye looks into the sleeve's opening (a dark hole at the wrist in three of eight).
  So the numbers are too strong, or the bend is the wrong thing to follow, and it stays OFF until it is tuned on his
  real hand.
- The log's angles are not zero for a hand held straight: the right hand read a bend of about 30 degrees at rest
  (the hand bone's own frame against the forearm's) `[measured, n=1, not tied to a pose with certainty]`. The
  "from" angles must sit above that rest value; it has to be read per hand with his controller held naturally.
- Not established: whether following the twist alone (bend share left as it was) already cures his case; the left hand.

## Night, 19:00 to 19:45: the dark hand job (b051; three suspects out, the mechanism seen, no cure yet)

Same rig, quick hand swings (2 a second) in front of fog. "Bad picture" = a made-up picture whose hand (skin-coloured
area) is under 60% of the mean of the two real pictures around it (`covered.py`). All `[measured 2026-12-03, simulator]`.

**What was built:** `velstats.cpp`, a probe (file `sh2vr_velstats.txt` holding 1; table `sh2vr_velstats.tsv`, one line a
warp call, read back from the graphics card): for the pixels nearer than 1.5 m, how many are drawn as moving, their
summed velocity and motion-vector length, and how many single pixels carry a velocity far longer or far shorter than
their motion vector. File value 2 also hands the warp a corrected copy of the velocity picture for that call.

1. **The velocity picture is not stale and not wrong as a whole** `[measured, about 20 000 calls]`: when the hand moves,
   velocity and motion vectors agree (the ratio's median 1.04 to 1.06; 10% of calls over 1.13, 1% over 1.34), and no
   call has velocity moving while the motion vectors are quiet (0 and 1 call in two series). In about a third of the
   moving calls the motion vectors are far longer than the velocity: that is the warp's own rewrite of them to two
   ticks, by design. Single pixels with a far longer velocity: 1% of the near moving pixels in a typical moving call,
   10% in 1 call of 100, never over 19%. So the reader's "re-packed over the whole hand" (dossier 24, way 1) is
   `[disproved]` at whole-hand scale; a hand-sized share cannot be excluded in under 1 call of 100.
2. **The warp accepts a velocity picture of ours** `[verified-live, n=3 series, no crash, no hang]`: the call's velocity
   picture swapped for our copy for one call (about 2 600 calls). The copy with far-longer velocities cut back to the
   motion vector's length: 3 bad of 195 against 5 of 208 without `[not separable]`.
3. **Our own patch repaint (handpaste, mode 3, since b045) is NOT the cause** `[disproved, n=10 clips a setting]`. The
   tint view shows it repainting a large area from the eye's old picture, an outline of the arm shifted sideways with
   parts of this eye's own hand inside it, which looked like the culprit. Tested three ways, taken turn about (16th
   number of `sh2vr_warpscale.txt`): repaint as it was 5 bad of 133 (3.8 in 100); with a guard that leaves pixels where
   the other eye's fresh depth shows a near thing on the line of sight 16 of 151 (10.6); **no repaint at all 15 of
   165 (9.1)**. The repaint hides more than half of the fault. The guard is off by default and kept as a switch.
4. **What a bad picture is** (`sheet_raw_bad.jpg`, the warp's own output with our repaint off: real, made-up, real):
   the arm jumped a long way in one tick. The made-up picture holds the arm TWICE: the old one where it was (the warp
   had not called it moving the tick before, so it is thrown as a still thing) and the new one laid over it. The new
   sleeve lies where the old hand was. In every bad picture listed the hand's skin sits exactly where it was in the
   real picture before (505, 505, then 383; 428, 428, 317; 526, 526, 362 across the strip).
5. **So on the simulator this is a big one-tick jump of the arm**, and the simulator makes those by itself: it takes
   about 37 hand places a second against 90 pictures, so the hand stands for a tick or two and then jumps 100 px and
   more (velocity per moving pixel 0.1 to 0.18 of the picture a tick in the probe). Its 2 to 9 bad pictures in 100 are
   the simulator's own rate, not the headset's.
6. Both of the velocity pictures of the two eyes are ONE picture (the call hands over the same resource for either
   eye; the depth pictures are two) `[measured from the pointers]`. Our hand test in handpaste reads "the made-up eye's
   last velocity" through a kept pointer: by then it holds the drawn eye's velocity of this tick. Not looked at
   further; it matters for the hand test's `hand()` in mode 2, less in mode 3.

**What this means for Tefa's fault** `[hypothesis]`: a hand "going dark" for a moment in the headset would be the same
picture: the game's hand jumping in one frame, the sleeve landing on the hand for one made-up picture. A real hand does
not jump 100 px a tick; a tracking glitch does, and so would a one-frame jump of our own hand code. Ghost Hand BeG0nE
counts exactly those ("the game's hand jumped N times while the controller was calm"). Next: in the headset, do his
dark-hand moments fall on Ghost Hand's jump times; then smooth or refuse one-frame jumps of the drawn hand at the
source (drawnpose / the IK's target), which is ours to change, instead of repairing the warp's picture afterwards.

**Mistakes of mine tonight, so they are not repeated:** the probe's first table was empty (a read-back range one row
too long was refused); two patches pasted through the shell lost their backslashes and the game was started on the old
build twice; a build failed on the compiler's 16 000 character limit for one text (the hand pass's shader is now two
pieces) and the start command ran anyway. `build.sh`'s result is now checked before any launch, and `hlslcheck.py`
joins split shader texts.
