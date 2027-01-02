# 2027-01-02: THE EDGE LINE MADE ON PURPOSE: the cure holds at two wet spots; fresh ground STARTS DARK for a few frames in the full reflections; the look is the rough shine alone (b268)

Row SH2-082. Build PC, Fable, the hand-on window of 00:15. `GATE: PD` for sections 1, 2 and 7, then the REAL headset lying on the desk
(Tefa connected it about 00:45), DLSS on, the game's own fog, ray tracing off. Follows note `2027-01-01j`.

## 1. The reflections' memory in the exe (no game running)

Read with `recon/2026-12-31-bounce-light/names.py "Lumen.Reflection"` and `fn.py` (lists kept in `recon/2027-01-02-edge-line/`).
`[inferred-static 2027-01-02]`

| picture | made at (call) | the format the game asks |
| --- | --- | --- |
| `Lumen.Reflections.ResolvedSpecularIndirect` | `0x350553A` (main function `exe + 0x3504590`) | **0x0A** four half floats |
| `...ResolveVariance` | `0x35055BD` | 0x15 one half float |
| `...SpecularIndirect` (what the time blend writes, next frame's memory) | `0x3505B03` | **0x0A** (the same description as the resolved picture, `[rbp + 0x190]`) |
| `...AccumulatedResolveVariance` | `0x3505B2B` | 0x15 |
| `...NumHistoryFramesAccumulated` | `0x350C4B0` (the time blend `exe + 0x350C3D0`) | 0x03 one byte |
| `...ReflectionTraceRadiance` (one frame only, no memory) | `0x350528E` | 0x09 the small 11/11/10 floats |
| `...ReflectionTraceHit`, `RayBuffer`, `DownsampledDepth`, `RayTraceDistance` | `0x3505368`, `0x35049FC`, `0x3504A98`, `0x3504B34` | 0x15, 0x0A, 0x0D, - |

- **The reflections' memory is ALREADY kept in half floats.** The only small-format picture is the trace colour, which lives one frame.
  So the reflections have no "coarse store" fault like the bounce light's, and the finer-store stand-in has nothing to do there.
- reflwipe.cpp stands in front of five of these calls (resolved, variance, trace colour, trace hit, the frame count) and two more for
  wirepaint (ray, depth). It does not stand in front of `SpecularIndirect` / `AccumulatedResolveVariance` (the engine wipes those itself).
- How long they remember, read live: `r.Lumen.Reflections.Temporal.MaxFramesAccumulated` = **32** (tuning.cpp does not touch it);
  `r.VolumetricFog.HistoryWeight` = 0.9 (about 10 frames).

## 2. The tools (new)

- `dev-archive/tools/sim/edgeline.py`: the edge line made on purpose. The view is turned in one step by the mod's own dev turn
  (`sh2vr_turn.txt`, devturn.cpp: it DOES turn the real headset's view, KNOWN.md's "nothing worked" of 2026-12-22 is older than it),
  James and the arms hidden, a two-eye picture every quarter second, the turn's size found from the pictures, NEW ground against KEPT
  ground, each against settled. `--finished` reads the picture DLSS hands back instead of the game's own.
- `recon/2027-01-02-edge-line/edgeburst.py`: the same turn, but 48 finished frames in a row of the left eye (eyeburst.cpp), so the
  first half second is seen frame by frame; `--set name=value` holds a setting and puts it back. `reps.sh` runs it several times.
- `recon/2027-01-02-edge-line/levels.py`: the settled ground brightness under each finer-store set in turn, twice round.
- Proved on what is known first: with the cure off edgeline.py reads +2.0 to +2.5 that fades (below).
- Tool lessons: the fresh part of the picture reaches further than the found shift (21 columns against 14.5), so the KEPT part leaves
  half as much again out; the burst takes at most 48 frames; a run cut off by a 10-minute limit leaves `sh2vr_turn.txt` behind and
  every later run refuses to start (it says so): remove the file. Single burst runs swing by about 1 of 255; three runs a set.

## 3. The edge line, cure off against on (real headset, b268, one sitting)

`[measured 2027-01-02, real headset]` Of 255; "cure on" = `sh2vr_finestore.txt` holding `0 16`, off = `0`; first reading 0.25 to 0.75 s
after the turn; left / right eye.

| place | cure off | cure on |
| --- | --- | --- |
| town start, wet pavement with puddles (`town-start-big-map`, `--from 35 --turn -35`) | +2.48 / +2.02, +2.51 / +2.19; under half by 1.5 to 1.8 s (n=2) | -0.11 / -0.48, +0.49 / +0.18 (n=2) |
| **the alley of Tefa's clip** (green station wagon, garages, tyres: James at -6900 31250 95, `--from 215 --turn -35`) | +0.92 / +0.41 (taken too soon after the jump there), +2.01 / +1.20 (n=2) | -1.11 / -0.84, -0.57 / -0.30, gone by 0.8 s (n=2) |
| the alley, the FINISHED picture (left eye) | +2.16 | -0.50 |
| the alley, the band above the ground (walls, fog; rows 0.32 to 0.52) | not taken | +0.75 / +1.51, with one narrow bright column each (a thing that moves, not a strip) |

So **the slow bright line is cured by the finer store at both wet places, in the game's own picture and in the finished one.** What
is left with the cure on, a quarter second after the turn, is under 1 of 255 and of the OTHER sign on the ground (fresh ground darker).
Pictures: `D:/SH2 builds/sh2-082-edgeline/`.

## 4. FRAME BY FRAME: WITH THE CURE ON, FRESH GROUND STARTS DARK AND CLIMBS BACK IN ABOUT HALF A SECOND

`edgeburst.py` in the alley (gain 2, so halve for the numbers above; new ground minus kept ground, each against settled).
`[measured 2027-01-02, real headset]`

| frames after the turn | cure off (n=1) | cure on (base, n=14 over the sitting) |
| --- | --- | --- |
| +0 | +1.68 | about **-1.9** (single runs -0.6 to -3.3) |
| +8 | +2.59 | about -0.8 |
| +30 | +2.74 (then it fades over seconds: the uncover glow) | about -0.2 |

- With the cure off the fresh ground starts a little low too and then RISES above the settled (sunken) level: the dark start was
  always there, hidden under the glow.
- In the pictures (`burst/on-b-*.png`) the dark start is strongest in the puddle corner and the first frame there is PEPPERED with
  black points that fill in over about 8 frames: the same speckle as the edge of the dark hole in Tefa's trailing clip.
- **Where it sits: the full (Lumen) reflections.** With `r.Lumen.Reflections.Allow 0` (the simple reflections) the dark start is
  gone: +0.06, +0.03, -0.03 at frames 0, 2, 8 (n=1).
- **NOT it, each held alone and put back, three runs unless said** (the dark start and its climb stayed the same within the swing):
  the reflections' own time blend off (`Temporal 0`, n=1), their smoothing off (`BilateralFilter 0`, n=1), full-size reflections
  (`DownsampleFactor 1`), more fill-in samples (`ScreenSpaceReconstruction.NumSamples` 5 and 8), both together (the game's own two
  values), the game's `MaxRoughnessToTrace 0.4`, `ScreenTraces 1` (n=1), the sparkle clamp (`MaxRayIntensity` 10 and 3, n=2 each),
  the far-light store (`r.Lumen.Reflections.RadianceCache 0`, `r.Lumen.RadianceCache.ForceFullUpdate 1` n=1,
  `NumFramesToKeepCachedProbes 600`), the scene's light store (`r.Lumen.Reflections.SurfaceCacheFeedback 0`,
  `r.LumenScene.SurfaceCache.Feedback 0`, `CardCapturesPerFrame 3000` with `CardCaptureFactor 4`,
  `r.LumenScene.Lighting.ForceLightingUpdate 1`), the fog's memory (`r.VolumetricFog.HistoryWeight 0`, n=1).
- What it is: NOT FOUND. `[hypothesis]` a picture with no memory yet is grainy (some points black, some bright), and a grainy picture
  comes out darker through the tone curve than the same light smoothed; it then climbs as the reflections' memory and the sharpening
  step's memory fill. Against it: the sparkle clamp at 3 changed nothing. Not tested: the same turn with our reflwipe and wirepaint
  switched off; the game's untuned values (`sh2vr_notune.txt`); the first frame's picture BEFORE the tone curve.
- **Is this what Tefa saw with the cure on ("possibly fainter, but still i could notice them straight away")? Not proven.** It is an
  edge between fresh and kept ground, there at once, with the cure on; but it lasts half a second, not seconds, and is darker, not
  brighter. Only his eyes can say (look 1 on the board row).

## 5. The look: all of the extra brightness is the ROUGH SHINE picture

`levels.py 180 0 0_16_0 0_0_16 0_16_16` in the alley, the ground (each eye's lower half), of 255, two rounds, left / right.
`[measured 2027-01-02, real headset, n=2 rounds, the rounds within 0.1]`

| finer store | ground | against the old look |
| --- | --- | --- |
| off (the old look) | 48.64 / 47.72 | |
| the backface picture alone (`0 16 0`) | 48.64 / 47.76 | **+0.00 / +0.04** |
| the rough shine alone (`0 0 16`) | 50.66 / 49.39 | **+2.02 / +1.66** |
| both (`0 16 16`, b267's cure) | 50.76 / 49.38 | +2.12 / +1.66 |

- So the "flat, and too bright" street is the rough-surface shine back at its full level: about 4 % of the ground's brightness in
  the alley. The backface picture can stay in the fine store for nothing.
- A thing Tefa should know before a trim is built: the cure-on level IS the level the game had in every build up to b218 (memory 10,
  2026-12-30); the darker street has existed only since b219.
- **The trim is NOT built.** No setting was found that scales the rough shine alone (the exe's `Lumen.ScreenProbeGather.*` names were
  listed: `MaxRoughnessToEvaluateRoughSpecular` is a cut-off, not a scale). A scale AFTER the time blend would bring the glow back
  (fresh ground is then brighter than settled again: worked through on paper, it is the coarse store's own mechanism). It has to be
  a scale of the main function's fresh `RoughSpecularIndirect` (made at `exe + 0x35A1BF8`) BEFORE the time blend reads it: a small
  compute step of ours between the two, the way wirepaint.cpp already reaches a picture of the reflections (marker copies added at
  a making call, our compute on the RHI thread). The place to add the markers: the time blend's first making call (`0x35A8F46`),
  when the main function's passes are in and the blend's are not. The size: a factor that makes `0 0 16` settle at the old 48.6.
- Left-eye pictures of the alley for Tefa, same view: `D:/SH2 builds/sh2-082-edgeline/levels/180-0.jpg` (the old look),
  `180-0_0_16.jpg`, `180-0_16_16.jpg` (the cure).

## 6. b268

b267 + the finer store's switch takes a third number: `<main> <backface> <rough shine>`; one number = all three, two = main and both
side pictures as before. No other change. Log proof: "finestore: asked: the main light picture as format 0x00, the backface picture
as 0x0A, the rough-shine picture as 0x0A". Installed; `sh2vr_finestore.txt` holding `0` is in the profile again (the OLD look).

## 7. Tefa's trailing clip, the rest of it by eye (frames 64 to 255 and 320 to 793, every frame, brightened sheets)

Sheets: `D:/SH2 builds/sh2-082-trailing-sheets/`. `[seen in the clip]`
- Frames 64 to 255: the same wave of the hand over the bright floor patch, five times. Every time the hand leaves the patch a soft
  dark blot stays where it was for 4 to 6 recorded frames, and a dark smudge sits on the wall above and left of the patch the whole time.
- **Frames 320 to 793 have NO hand in them**: the view is through the hole in the wall, Tefa's head sways, and the near edges of the
  hole sweep across the lit room behind. Along those edges the same soft dark, hazy band trails (clearest at frames 576 to 600).
  So the trailing is NOT only our arm failing to tell the sharpening step how it moves: plain world geometry uncovered by a head
  movement does it too. It looks like section 4's dark start (ground with no memory yet), seen at a near edge instead of the
  picture's edge. `[inferred from the picture]` Not made on purpose yet.

## 8. What is installed, what is owed

- b268, the switch file holding `0`. Every setting a test held was read back at its old value. The game closed by its own quit, saves back.
- Owed on SH2-082: Tefa's looks (the board row); the trim if he still wants the darker street; the dark start's cause.

## 9. TEFA WORE b268 ON THE STREET (01:39 on, the cure switched on live at 01:39:54, real headset)

Asked four things, answered `[reported, Tefa, 2027-01-02]`: "1 still there 2 i think the one that fades away is actually darker yes 3 more
than a second sometimes 4 looks ok. off".
- The line after a quick head turn is STILL THERE with the cure on, the fresh side is DARKER, and it lasts "more than a second sometimes".
  So what he sees with the cure on is section 4's dark start (F-831), and to his eyes it lasts longer than the half second measured
  after a single step turn in the alley. His word is the observation: measure it longer and on the street he stands on.
- The street's brightness with the cure on "looks ok": THE TRIM IS NOT WANTED NOW (section 5's build job is parked, not dropped by him in
  so many words: ask again only if he brings the brightness up).
- Then "off": the file holds 0 again (the old look) at his word.

## 10. TEFA FLIPPED THE CURE LIVE FIVE TIMES (01:47 to 01:51) AND SEES NO DIFFERENCE

Flips by the log: off 01:47:07, on 01:47:52, off 01:49:55, on 01:50:31, off 01:50:59. `[reported, Tefa, 2027-01-02]`: on a wall "i saw no
change at all in the wall i was looking at"; after the flips on the street: "i can't tell the difference".
- So to his eyes the line after a head turn is the same with the cure on and off, and the street's look is the same too (on 2027-01-01 he
  called the cure-on street "flat, and too bright"; tonight "looks ok" and no difference: the 4 % is at the edge of what he sees).
- My step-turn numbers say the slow bright line goes with the cure on. His eyes say the line he minds does not change. Both stand: THE LINE
  HE MINDS IS NOT THE ONE THE FINER STORE CURES. It is the darker, fading one (section 9), there in both states (section 4: the dark
  start is under the glow with the cure off too).
- Where he stood at the last flip: James at -9077 47935 92; camera at -8971 47892 82, yaw 160 pitch 37. Measure THERE next, with a turn that moves
  (sh2vr_turn.txt's sway) and for several seconds, not one step and half a second.
- The file holds 0 (the old look) as he left it.

## 11. ON THE STREET SPOT TEFA STOOD ON (James at -9077 47935 92, the wide wet street with the big puddles; real headset on the desk, 02:00 to 02:20)

`[measured 2027-01-02, real headset]`
- `edgeline.py 8 --from 200 --turn -20 --finished` (a 35 degree turn is too big for the finished picture: the tool divided by nought, use 20):
  the edge line reads **+0.8 falling to +0.2 with the cure on and +0.4 falling to +0.2 with it off**, from 0.7 s to 9 s. So at this place
  there is NO slow bright line in either state in what the game hands the headset: this street's ground is mirror-wet and fog, with little
  rough shine. That fits Tefa's "i can't tell the difference" exactly.
- `reps.sh street-on 3` (the first 48 frames, the lower left of the eye): +0.1, +0.3, +0.4 at frames 0, 2, 8: no dark start there either.
- The whole eye, 0.7 s after the turn against settled (`D:/SH2 builds/sh2-082-edgeline/street-on-1`, `street-off-1`): the fog band differs
  everywhere (the fog drifts), and the puddle's rim is peppered with black and white points ALL ROUND, on the kept side too: a quick turn
  throws the reflections' memory away at shiny rims everywhere, not only on fresh ground. No straight line found in these pictures.
- **So my tools do not see the line Tefa sees at this place.** They read the picture the game hands over (before and after DLSS). What
  comes after it is not in them: OFXR-Bridge's made-up in-between frames and Virtual Desktop's own handling of the picture's edge
  while the head moves. `[hypothesis]` the line he minds is made there: an in-between frame cannot show ground the frame before it
  never had. NEXT: a clip through the lenses at this spot with the cure on (his eyes' view), read frame by frame; then OFXR off
  against on for the line alone.
- Left for him: the game closed, saves back, `sh2vr_finestore.txt` holding `0 16` (the cure ON) for the clip.

## 12. TEFA'S CLIP WITH THE CURE ON (02:27, 90 s, recorded by Virtual Desktop on the headset): THE LINES ARE IN THE FOG BAND, AND THEY ARE NOT IN THE GAME'S PICTURE

Clip: `~/Videos/Captures/VirtualDesktop.Android-20270102-022726-0.mp4` (5429 frames, 60 a second, one eye; the cure on by the log, 02:26:10).
- By script (every frame): 28 quick turns with a black bar up to 62 % of the picture's width. By eye, every frame of 1494 to 1517 and every
  fourth of 1156 to 1203: **after the bar, straight upright edges and a box shape stand in the FOG BAND (the misty distance above the road)**,
  frames 1502 to 1517 at least (0.25 s, the head still moving); the ground below them shows no line. `[seen in the clip]` The rest of the
  clip is NOT read by eye yet (owed: the other 26 turns).
- So the line Tefa minds is in the fog band. All night the ground was measured (edgeline.py's rows 0.55 to 0.95); the one fog-band reading in
  the alley (section 3) had "one narrow bright column each", which I put down to a thing that moves. My miss.
- **The game's own picture has no such line.** `recon/2027-01-02-edge-line/fogline.py` (two-eye pictures every quarter second, each against
  the one 2 s later, 96 columns, the fog band's rows): biggest step 1.0 to 1.9 of 255, wandering from column to column (n=1, town start).
  `fogburst.py` (the left eye's FINISHED picture, 48 frames in a row across a 25 degree turn, the fog band): the biggest step in the very
  first frame after the turn 1.9, 1.8, 2.2 of 255, under 1 from the fourth frame (n=3, town start). No box, no standing edge.
  `[measured 2027-01-02, real headset on the desk]`
- So the boxes are made AFTER the game hands its picture over: by OFXR-Bridge's in-between frames (36 drawn, 72 shown: a made-up frame
  has nothing to show where the frame before it had no picture, and far things like the fog are moved differently from near ground) or
  by Virtual Desktop. `[inferred: present in the headset's recording, absent in the game's finished picture; which of the two is not known]`
  Not checked: the same on the street spot of section 11 (only the town start was measured for the fog band).
- NEXT: Tefa's look or clip with OFXR-Bridge switched off (then 72 drawn or the headset's own filling-in): boxes gone = OFXR. Then its
  settings for the picture's edge, or a wider drawn picture than the shown one, so a made-up frame has something at the edge.
- Left: the game closed, saves back; `sh2vr_finestore.txt` REMOVED, so b268 runs with the finer store ON (its own default): Tefa sees no
  difference and "looks ok", and it measures right (no glow in the alley and on the pavement).

## 13. OFXR-BRIDGE HAS NOT BEEN RUNNING SINCE 2026-12-28 01:14 (asked by Tefa 02:45: "is ofxr on? ... why is the game not running smootly as it did when it was first tried?")

Read on the PC, nothing changed `[measured 2027-01-02 02:45]`: no OFXR process; its `status.json` in the local app data was last written
2026-12-27 23:14 UTC with `"armed": false`; its `tray-lifecycle.log` ends 2026-12-28 01:14:52 with `disarm-all OK` and `watchdog-cleanup OK`;
its layer is NOT among the registered OpenXR layers (five others are: OBSMirror, xrFPS, Window View, Hand Freeze, The Optimizer's meter).
- So every wearing and every desk test since 2026-12-28 ran WITHOUT frame generation, while the notes and the hand-on prompts said
  "OFXR-Bridge, 36 drawn / 72 shown". The unsmooth look-around, the black sides on quick turns, and the boxes in the fog band of
  section 12 are then what Virtual Desktop does by itself with a game that draws fewer frames than the headset shows. Section 12's
  "OFXR or Virtual Desktop" becomes: NOT OFXR. `[inferred from the files above]`
- No session checked it. Tool idea (do it): before any headset test, read OFXR's status.json and say in the first line whether it is armed.
- NEXT: Tefa starts OFXR's tray app and arms it for the game, then the same street and head turns.
- 02:45, Tefa: "i didn't arm it, you did". Checked: true. On 2026-12-28 a session started `OFXRBridgeTray.exe` from the holding folder
  ("D:/SH2 builds/tools-holding/ofxr/unpacked") for that wearing; putting it into the launcher (row SH2-173) was never built, so nothing has
  started it since. Started again 02:45:05: `arm-hkcu OK`, status.json `"armed": true`, its three layers registered. The dev file still
  asks for the inner picture at 67 (set for OFXR on 2026-12-28), so the five days without it were also drawn heavier than b-before.

## 14. WITH OFXR ON THE BOXES IN THE MIST ARE STILL THERE; THE GAME DOES NOT DRAW THEM AT THAT VERY SPOT EITHER (02:46 to 03:00)

- Tefa's second clip, OFXR running (its own overlay in the picture: 72 shown, 35 drawn; status.json 35.5 / 72.1, delay 66.9 ms):
  `~/Videos/Captures/VirtualDesktop.Android-20270102-024609-0.mp4`, 8675 frames. Tefa: "still there". By eye, every frame of 5556 to 5603
  (a quick turn with a black bar, then the head still): an upright sheet of LIGHTER mist with straight sides stands in the middle of the
  alley's far end from frame 5576 to the last frame looked at (0.5 s and more). `[seen in the clip]` The rest of the clip: not by eye yet.
- Where that was: James at -8984 37502 92 (the log's place line of 02:47:41), the alley with the brick wall on the left.
- **The game's finished picture at that spot, same view, a 30 degree turn each way, 48 frames in a row (`fogburst.py`, n=3): the biggest
  step in the mist band 1.1 to 1.4 of 255 in the first frame (once 3.7 for ONE frame), under 1 by the eighth frame. No sheet, no box.**
  `[measured 2027-01-02, real headset on the desk, OFXR armed]`
- So: not the bounce light (the cure changes nothing for him), not OFXR (there with it off for five days and with it on), not in the
  picture the game hands over (town start n=3, this alley n=3). What is left is what comes between the PC and the eyes: Virtual
  Desktop's video stream. `[hypothesis]` A video stream spends its data on what changed; after a quick turn everything changed, and a
  smooth, low-contrast area (the mist) is what it fills in last and coarsest: flat blocks with straight sides that refine over the
  next second. It fits every observation (only in the mist, straight sides, fades in about a second, in the headset's own recording).
  NOT proven: the recording is itself compressed a second time, and my tools cannot see the stream. Test: the headset's Virtual Desktop
  streaming settings (a 10-bit codec, a higher bitrate), the same head turn.
- Left: the game closed, saves back, the cure on (no switch file), OFXR's tray program running and armed.

## 15. TEFA'S RECIPE MAKES IT IN THE GAME'S OWN PICTURE: SHAKE THE HEAD LEFT AND RIGHT WHILE WALKING (03:00 to 03:25). SECTION 14's "the stream" IS WITHDRAWN

Tefa `[reported, 2027-01-02]`: "if you are trying to trigger it, then moving and shaking head left and right in about a 50 degree gap will
produce it"; "when standing in one spot, it gets weaker, strongest when moving or running to a different location"; "walk forward as well at
the same time".
- `recon/2027-01-02-edge-line/shake.py`: the view sways 25 degrees to each side at 150 degrees a second (sh2vr_turn.txt "0 0 25 150"), James
  is moved forward along the view's middle in small steps with collision (`--walk 150` cm a second), 48 finished frames of the left eye's
  mist band in a row, several bursts. The alley of Tefa's clip (James at -8984 37502 100, the camera's own yaw 120).
- **Seen in the game's finished picture** (`D:/SH2 builds/sh2-082-edgeline/shake/shake-walk-b3-f41.png`, b2-f31 weaker): the mist at the
  alley's far end is cut into UPRIGHT STRIPES with straight sides, lighter and darker, the full height of the band; the calm frame
  (`calm-b1-f24.png`, the same sway at 4 degrees a second, standing) is smooth. `[seen in the game's picture, n=1 clear frame, 1 weaker]`
  So the lines ARE the game's (section 12's and 14's "not in the game's picture" held only for one turn standing still), and section
  14's hypothesis (Virtual Desktop's stream) is `[disproved]` as the cause; OFXR is not it either (section 13, 14).
- A clip for Tefa of that run (6 bursts of 48 frames, the game's picture, and a quarter-speed copy):
  `D:/Claude videos to edit/silent-hill-2-remake-vr/2027-01-02 mist stripes shake while walking (game picture, left eye).mp4`. NOT looked
  through by me yet for which frames show the stripes.
- **The number shake.py prints is NOT good enough to compare settings**: "the strongest upright step in the smooth part" picks wall edges
  when the sway shows a wall (its strongest frames of `shake2/base-*` and `mem0-*` are brick wall). Its readings (calm 3.75; shake while
  walking 7.1, 7.2; the fog's memory off `r.VolumetricFog.HistoryWeight 0` 7.6; `HistoryMissSupersampleCount 16` 7.2; the fog off 0.14)
  therefore decide NOTHING about the fog's memory. Needed: a stripe measure over mist only (frames or parts with no fine detail; the
  spread of the column means after taking the slow slope away), and the frames laid out by eye.
- Live fog values (the game's own, the mod sets none but GridSizeZ 96 in the dev file): HistoryWeight 0.9, HistoryMissSupersampleCount 6,
  Jitter 1, GridPixelSize 7, GridSizeZ 96, TemporalReprojection 1, the two jitter multipliers 0, DepthDistributionScale 32.
- Suspects, none tested properly: the fog's memory laid over the wrong place while the view moves AND turns (upright stripes = the fog
  grid's columns); the fog grid's size against our inner picture size and the two eyes drawn in one buffer; our own dev turn is not in
  question (Tefa sees it with his real head).
- Left: the game closed, saves back, the cure on (no switch file), OFXR's tray program running and armed.
