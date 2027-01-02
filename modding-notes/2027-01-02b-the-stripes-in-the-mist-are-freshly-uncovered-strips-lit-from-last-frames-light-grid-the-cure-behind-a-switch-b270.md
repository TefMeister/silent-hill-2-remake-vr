# 2027-01-02b: THE UPRIGHT STRIPES IN THE MIST: each frame of a head turn uncovers a strip of mist that starts at its own brightness; the fog's bounce-light grid is where it comes from; the cure (the grid's jitter off, the fog's memory 0.5) behind a switch, b269 / b270

Row SH2-082, fault F-833. Build PC, Fable, the hand-on window of 03:06. `GATE: PD` for section 1, then the REAL headset lying on the desk
(OFXR-Bridge armed, 35.5 drawn / 72 shown), DLSS on, the game's own fog, ray tracing off, the finer store on. Follows note `2027-01-02`
(section 15 there is where this starts). The alley of Tefa's clip: James at -8984 37502 100, the view's middle along yaw 120.

## 1. The stripe measure (no game): `recon/2027-01-02-edge-line/stripes.py`

- Three tries failed before it worked, do not repeat them: (a) the common part of the column profiles of four height bands after a
  160-point slope removal (the calm frame read 0.30, the striped one 0.43: clouds count); (b) the narrow upright detail's size over the
  mist (0.2 to 0.4 calm, 0.26 to 0.69 shaken: the 8-bit picture's own contour lines are that big); (c) a "locked columns" number
  (stripes at the same columns in frames in a row): reads nought, because the stripes are NOT fixed to the picture (below).
- What works: a stripe is a STEP. The mist is flat for 100 to 170 points and then steps by 0.3 to 3 of 255 (at the burst's gain 2)
  within a few points, at the same column over the whole height. So: mist only (no fine detail, no edge near), four height bands,
  the step at every column (8 points right minus 8 left, a 120-column running median out), and a FULL-HEIGHT STEP = three of the four
  bands agree within 5 columns and in sign. Per burst: "size a frame" = the sum of the steps' sizes, averaged over the frames.
- The entry test `[verified-numerically 2027-01-02]`: `shake-walk-b3-f41.png` 3 full-height steps (columns 281, 442, 557),
  `shake-walk-b2-f31.png` 0 (its steps reach two bands only: the weaker frame), `calm-b1-f24.png` 0. Of 15 calm frames 3 show one
  step (a post seen through the mist): the floor. Real things count the same in every run under the same shake.
- The clip of the recipe (324 frames, 6 bursts of 48; by the measure every frame, by eye a boosted sheet of frames 288 to 299)
  `[measured, n=6 bursts]`: a full-height step in 12, 19, 24, 14, 20, 25 of 48 frames. **A step is BORN one frame's turn in from the
  picture's edge (column 167 +-5 at 150 degrees a second) when the view turns toward that edge, then slides across with the scene,
  one frame's turn a frame (167, 313, 441, 555, 658, 754, 850, 936, 1016), fading by about 0.85 a frame (2.2 -> 0.5 in nine
  frames), a new one behind it nearly every frame, of either sign.** So a stripe is the border between the strip of mist this frame
  uncovered and what the frame before already had: every freshly uncovered strip starts at its own level. The spacing is the
  per-frame turn (about 4 degrees at 36 drawn frames), NOT the fog grid's cell (7 inner points = about 10 finished points).

## 2. Which part of the recipe (real headset; `stripeshake.py`, size a frame, 4 to 6 bursts of 48 a run) `[measured 2027-01-02]`

| run | size a frame | born steps (size, count) |
| --- | --- | --- |
| the shake while walking 150 cm/s (the recipe), 13 runs over the sitting | 0.39 to 0.83, mean 0.64 | 1.2 to 1.6, 15 to 34 |
| the shake, standing (4 runs) | 0.33, 0.34, 0.59, 0.56 | 1.0 to 1.3, 6 to 24 |
| walking, no shake | 0.02 | one |
| the shake while running 450 cm/s (2 runs) | 0.71, about 0.8 | 1.4, 20 to 33 |
| calm (4 degrees a second, standing) | 0.16 | none (its steps are real things: the floor) |
| the fog off (`r.VolumetricFog 0`) | 0.00: no mist is left to measure (63 mist columns) | |

The shake alone makes them, walking alone makes none, both together about twice the shake alone: Tefa's words exactly ("when
standing in one spot, it gets weaker, strongest when moving"). One base run is thrown out: the sway stopped after two bursts
(`base-walk8`, frames identical; not seen again; cause not looked for).

## 3. One setting at a time, held and put back (the recipe, walking; base 0.39 to 0.83)

| setting | size a frame | |
| --- | --- | --- |
| `r.VolumetricFog.HistoryWeight` 0 / 0.5 / 0.7 / 0.98 (the game 0.9) | 0.21, 0.25 / 0.32 / 0.39 / 1.05 | the fog's memory carries a strip's wrong level on; the step is still BORN with none (1.1, n=12 and 21) |
| `r.VolumetricFog.TemporalReprojection 0` | 0.31 | as memory 0 |
| `HistoryMissSupersampleCount` 16 / 1 (the game 6) | 0.48 / 0.65 | nothing |
| `r.VolumetricFog.Jitter 0` | 0.60 | nothing |
| `GridPixelSize` 4 / 16 (7) | 0.99 / 0.31 | coarser hides, finer shows more |
| `GridSizeZ` 64 / 128 (96) | 0.53 / 0.68 | nothing |
| **`r.Lumen.TranslucencyVolume.Enable 0`** | **0.13, 0.12** (born 0.5, n=2 and 1) | **the floor: the stripes come from the fog's bounce-light grid.** But the mist goes 30 % darker and flat (level 87 -> 60): NOT a cure, the game's fog must stay |
| the grid's `TemporalReprojection 0` / `Temporal.HistoryWeight 0` | 0.67 / 0.52 | nothing: not the grid's own memory |
| **the grid's `Temporal.Jitter 0`** | 0.33, 0.42 (born 0.85) | half |
| the grid's `RadianceCache.NumProbesToTraceBudget` 2000 / 20 (200), `RadianceCache 0`, `r.Lumen.RadianceCache.ForceFullUpdate 1` | 0.67 / 0.67, 0.87, 0.70 | nothing: `[disproved]` my guess that new probes wait for a budget |
| the grid's `TracingOctahedronResolution 6` (3), `SpatialFilter.NumPasses 6` (2), `GridPixelSize 16` (32) | 0.71, 0.51, 0.47 | nothing to little |
| the fog's memory 0 + the grid off | 0.08, born none | |
| **the fog's memory 0.5 + the grid's jitter 0** | **0.14, 0.21, 0.17** walking; 0.20 running (base 0.8); 0.34, 0.16, 0.24 standing-shake (base 0.59, 0.56) | **THE LEVER** |
| the fog's memory 0 + the grid's jitter 0 | 0.11; 0.26 standing-shake | no better than 0.5, and memory 0 alone flickers (below) |

## 4. What it is

- `[measured]` the stripes need the fog's bounce-light grid (Lumen's translucency volume), and are born whatever the fog's and the
  grid's own memories are set to; the fog's memory only decides how long a born strip lasts.
- `[inferred-static 2027-01-02]` the exe's light-grid parameters hold `TranslucencyGIVolumeHistory0/1` beside `TranslucencyGIVolume0/1`
  (`names.py`), and the fog's pass takes `UnjitteredPrevTranslatedWorldToClip`.
- `[hypothesis]` the engine builds the fog BEFORE this frame's light grid, so the fog lights itself from LAST frame's grid, looked up
  where the point stood in last frame's view. The strip a turn uncovers this frame lies OUTSIDE last frame's grid: it takes the
  grid's edge cells, which are freshly made themselves and jittered differently every frame. So each fresh strip gets one level
  for its whole width, a different one each frame; the fog's memory then holds it for about nine frames while it slides across.
  It fits: born one frame's turn in from the edge; either sign; half with the grid's jitter off; gone with the grid off; not
  changed by either memory; more rays or a bigger budget do nothing; worse at 36 drawn frames (a 4 degree strip) than flat play
  would ever show. Not proven: the fog's shader was not read (it is in the pak's shader library, not the exe).
- What would cure it at the root and is NOT built: a light grid wider than the view, or the fog lit from this frame's grid. Neither
  has a setting; both are engine order. The lever of section 3 takes the two things that make a strip visible instead.

## 5. Standing still (`stillmist.py`: 48 frames twice, the view not turned) `[measured 2027-01-02, real headset]`

| setting | flicker | pumping | grain | level |
| --- | --- | --- | --- | --- |
| base (twice) | 0.255, 0.257 | 0.042, 0.043 | 0.118, 0.127 | 87.5, 86.3 |
| the fog's memory 0.5 alone | 0.422 | 0.102 | 0.131 | 87.2 |
| the grid's jitter 0 alone | 0.194 | 0.044 | 0.114 | 87.0 |
| **memory 0.5 + jitter 0 (the lever)** | **0.245** | **0.040** | 0.130 | 86.1 |
| memory 0 + jitter 0 | 0.301 | 0.033 | 0.134 | 86.2 |
| memory 0 alone | 0.528 | 0.180 | 0.138 | 88.4 |
| the grid off | 0.180 | 0.035 | 0.098 | **60.3** |

The lever is as calm as the game's own and as bright; the shorter memory alone would flicker (0.42), the jitter off pays for it.
"bands" (level lines between rows) read 0.7 to 1.5 in base and lever alike: no verdict from that number.

## 6. b269 and b270: `native/src/miststripes.cpp`

- OFF BY DEFAULT. `sh2vr_miststripes.txt` in the profile = on, looked at twice a second, live; it may hold `<fog memory> <jitter>`
  (default `0.5 0`, named in settings.h). On: `r.VolumetricFog.HistoryWeight` and `r.Lumen.TranslucencyVolume.Temporal.Jitter` are
  put and looked at again at every check (the game writes its own back at loads); the file away = the game's own two values back
  (only those we changed). No code of the game is changed, so no bytes to check. b270 = b269 with the file's entry asked for
  instead of the file opened twice a second (the cost line named miststripes with 1.5 ms as a longest single job; after b270 it
  still shows at 1.3 to 1.5 ms in the seconds a switch is flipped, and not among the two longest otherwise: not settled, small).
- Proof `[verified-live 2027-01-02, n=2 flips each way on b269, n=1 on b270]`: the log's "miststripes: the fog's memory
  (r.VolumetricFog.HistoryWeight) 0.9 -> 0.5" and "... jitter ... 1 -> 0", and back; under the recipe, walking: **off 0.60, 0.73,
  0.76; on 0.17, 0.19, 0.18**. Standing still: on flicker 0.216, pumping 0.025, level 87.0; off 0.243, 0.033, 86.8.
- The shimmer (`shimplace.py <out> 2 base: cure:...`, SETTLE=12, two rounds): QUICK 0.120, 0.127 base against 0.124, 0.118; SLOW
  0.187, 0.155 against 0.165, 0.143; JUMP 0 both. As calm as before `[measured, n=2 rounds]`.
- Cost (`gputime.py 12`, the alley, standing, off / on / off / on): the card 15.81 / 15.71 / 15.02 / 15.08 ms. Nothing `[measured, n=2]`.
- A pause and unpause with it on: clean (pause045.py), both values still ours. A fresh start with the file in the profile: the cure
  comes up by itself at the load (log 04:08:16), values 0.5 and 0.
- NOT done: the wet street; indoors (thin fog); a cutscene; Tefa's eyes. What is left with the cure on: the born step itself
  (0.8 of 255 at gain 2 for one drawn frame at the picture's edge, about half as often).

## 7. Tool lessons

- `stripeshake.py` (the recipe with the measure; `--place`, `--look`, `--set`), `stillmist.py` (the calm side), `stripes.py` (pictures,
  folders, clips). One run in thirteen the sway stopped mid-run: look at each burst's "frame-to-frame change" before trusting a low run.
- Single 4-burst runs of the same setting swing by a third (base 0.39 to 0.83): six bursts, and base before and after.
- A heredoc-written patch script kept its backslashes this time only because the patch was written through a quoted heredoc and read
  back (`grep appdata_dir`): check the path line after every such write.

## 8. TEFA WORE b270 (04:10 to 04:26, real headset, his own walk): "they still show up". Two other light faults shown

- The switch was OFF from 04:09, ON from 04:23:06 (the log's miststripes lines) until he quit at 04:26 by the game's own menu.
  `[reported, Tefa, 2027-01-02 04:3x]` with the cure on: **"they still show up"**. So to his eyes the cure of section 6 is NOT enough.
  His word is the observation. What my numbers leave open and he may be seeing: the born step itself (still 0.8 at gain 2, in half
  the frames), the wet street (never measured), his real head's speed (faster than 150 degrees a second = wider strips), and the
  two seconds of each strip that are left at memory 0.5. F-833 stays "fix written", NOT fixed; the row stays open.
- His four clips (60 a second, one eye, 2880 x 1440, OFXR's overlay in the picture: 72 shown, 36 drawn), every frame on sheets in
  `D:/SH2 builds/sh2-082-clips-2027-01-02-0423/` (c1..c4-NN.jpg, 96 frames a sheet; c1b: clip 1 with more contrast):
  - `...042334` (28 s, the cure ON, the walk out of the alley and the run along the street): 2 of its 7 contrast sheets opened (c1b-02, c1b-04),
    and the tiles are TOO SMALL to judge faint stripes in mist. Seen at that size: the black sides of quick
    turns (up to 40 % of the width). OWED: the mist parts at full size, frame by frame.
  - `...042453`, `...042512` (13 s each; the little roof over the doorway after the fence, James at -8980 31482 107, camera yaw 131
    to 161; then the window from the side, James -9146 31637): `[seen in the clip]` close-ups of frames 96 to 143 of the first
    (`c2-door-096-143.jpg`): **in the dark doorway under the roof a pale patch changes shape from frame to frame** (boiling), the
    rest of the wall steady. Recorded WITH the cure on (the fog's memory 0.5): `[hypothesis]` the shorter memory lets the fog's own
    noise through where lit and shadowed mist meet under an overhang; stillmist.py was only run in the open alley. FIRST TEST: that
    spot with the switch off against on. Fault F-835, row SH2-248. Of the first clip sheets 1, 3 and 5 of 9 were
    opened. The second clip (the window from the side) has NOT been looked at by eye: a flicker map only, and that one is
    swamped by the view's own movement. Owed at full size, both.
  - `...042530` (13 s; the wooden house's window, James at -9810 31290 -> -9738 31402 102, camera yaw -93): `[seen in the clip,
    all 9 sheets, every frame]` **white upright bars stand on the inner walls of the dark room behind the window** (one
    from the start of the run-up, three by the time he is at the window), fixed to the room, bright while he runs up, and **fading
    out over about 2.5 s once he stands still** (frames about 300 to 560). Tefa: "they appeared without the window as well".
    `[hypothesis]` light that is fresh every frame while the view moves and settles darker when it stops (the same family as the
    uncover glow and section 4 of note 2027-01-02), at thin upright parts of the wall; or gaps between boards lit from outside that
    the far-light store corrects late. Not made on purpose yet. Fault F-834, row SH2-247.
- Left: the game closed by Tefa's own quit (a crash report on the way out, as at every quit), the saves put back by hash, the
  switch file REMOVED (b270 runs as the game's own: off is the default), OFXR's tray program running and armed.

## 9. Tefa's clips gone through again, no game (2027-01-02 midday, /pd, Fable): the clips do not show me what he still sees

The game was not launched; nothing here was run in it. Tools, all in `recon/2027-01-02-edge-line/`: `clipstrips.py` (every frame of a clip as
one thin line: the mist rows folded into three bands, so a stripe that slides is a slanted track; plus `stripes.py`'s measure per frame),
`clipturn.py` (how far the picture slides sideways per frame, and the width of a black side), `clipframes.py` (chosen frames at full
size, the slow brightness out, gain 5 to 8), `clipflicker.py` (NOT working: its drift removal locks wrongly, do not trust its map).
Pictures and number files: `D:/SH2 builds/sh2-082-clips-2027-01-02-0423/full/` (c1 = ...042334, c2 = ...042453, c3 = ...042512,
b1 = the clip of 02:27 made before the cure existed, the same streets).

What was looked at, exactly: every frame of c1, c2, c3 and 4,410 of b1's 5,429 by the measure; every frame of c1 by the turn measure;
BY EYE at full size 26 frames of c1 (152-155, 590-593, 836-841, 599-601, 665-667, the fastest clean turns and the measure's hits),
4 of b1, 24 of c3's window, 16 more of c2's doorway, and one of the twelve strip sheets. NOT every frame by eye at full size.

- `[measured]` Tefa's head is fast: in c1 the picture slides up to 240 points a frame (of 2,880, at the clip's 60 a second), typically 70
  to 130 in a turn. **In 17 % of c1's frames one side of the picture is black for more than 300 points, at worst 1,842 (64 % of the
  width)**; b1: 7 %, at worst 1,680. That is the headset showing a turn the game has not drawn yet. My recipe's shake (150 degrees a
  second, even) is slower and evener than his.
- `[seen in the clip]` c1, cure ON, full size, the fastest clean turns: **no upright stripe in the mist that I can tell from a real thing.**
  The measure's hits that were checked by eye are real things seen through the mist (the fence bars of frames 152 to 157, a post in 599
  to 601). At gain 5 to 8 the clip's own contour rings and the encoder's blocks are as big as a 1-of-255 step, so a faint stripe
  would drown: **the clip cannot show a stripe of the size the recipe measures.** The same for b1 (no cure): none clear by eye either.
- `[measured, not decisive]` the measure over his own walks: frames just after a fast turn, b1 (no cure) a step in 23 %, size 0.38;
  c1 (cure) 7 %, size 0.14. But b1's long calm stretches read 30 % / 0.43 too: its street has more posts in the mist. So this
  comparison proves nothing about the cure. Do not quote it as a result.
- So: what Tefa still sees with the cure on is NOT found in his clip. `[hypothesis]`, in the order to test on the headset:
  (a) the born step itself at his speed (a strip is 130 to 240 points wide for him, not 146) and uneven speed; (b) the black sides,
  which are upright, straight-edged and come exactly "when shaking the head" (ask him to look at one frame of it: `c1-f836-839.png`
  has none, frame 666 has 946 points); (c) OFXR's made-up frames at the leading edge. Ask Tefa which of these it looks like only
  after (a) is measured: one short question with a picture, never "pick one".
- c2 (the doorway under the little roof), frames 400 to 415 by eye: the pale patch changes shape in every frame there as well, so through
  the clip, not a moment. c3 (the window seen from the side), frames 300 to 323 by eye: **the same fault: a pale cloud inside the dark
  window changes shape from frame to frame**, the boards round it steady. `[seen in the clip]` One fault, two places: mist in front
  of or inside a dark opening. Neither earlier clip (02:27, 02:46) passes that house, so whether the cure makes it is still the
  first test on the headset (F-835).
- An untried way for the root, found while reading: since a strip is born at the picture's edge, a view drawn a little WIDER than
  what is shown (a hidden margin of one frame's turn) would put every born strip outside the shown picture. It costs drawing time in
  proportion to the margin; not built, not costed. Last step in the chain would be the crop, which is ours.

## 10. The wide road and the doorway, real headset on the desk (2027-01-02 13:48 to 14:21, /lm, Fable, b270, OFXR armed: 35.9 drawn / 71.9 shown)

Tefa's words first: "you also have to go to the main street with the wide road, the narrow side street was not the best place for it, and you
were very close to a wall as well". Both videos of the run are kept on his ask: `D:/Claude videos to edit/silent-hill-2-remake-vr/2027-01-02 13-48 ...`.
The run's log: the profile's `logs-kept/log-2027-01-02-1348-main-street-and-doorway.txt`. Frames: `D:/SH2 builds/sh2-082-edgeline/main`, `.../door`, `.../door2`.

### 10.1 The place for the recipe from now on

`stripeshake.py <label> --place -10500 40420 92 --look 200 --walk 150 --bursts 6 --speed 300`: the middle of the wide road, looking straight
along it, the shake at 300 degrees a second (nearer Tefa's head than 150). My first spot (-11500 40290, look 180) stood at the shop
fronts and read 0.84 to 1.78 for the same setting: thrown out. At the good spot three base runs read 1.13, 1.15, 0.98, 1.12: repeatable.
James walks 40 m in a run, past a crossing (poles, traffic lights, three Lying Figures and a Creeper): real things, the same in every run.

### 10.2 The cure is NOT enough on the wide road `[measured 2027-01-02, real headset, six bursts of 48 a run]`

| run (size a frame, of 255 at gain 2) | |
| --- | --- |
| base, four runs | 1.13, 1.15, 0.98, 1.12 |
| the floors: the fog's light grid off / walking with no shake | 0.25 / 0.18 |
| **the cure of b270 (the fog's memory 0.5 + the grid's jitter 0), two runs** | **0.76, 0.68** |
| the jitter 0 alone / the memory 0.5 alone | 0.81 / 0.73 |
| the cure + HistoryMissSupersampleCount 16 | 0.62 |
| the cure + the fog's own jitter 0 | 0.90 |
| the cure + the grid's SpatialFilter.NumPasses 6 | 0.81 |
| the cure + the grid's GridPixelSize 64 / 16 (the game 32) | 0.57 / 0.64 |
| the cure + the fog's GridPixelSize 12 (the game 7) | 0.62 |
| the memory 0.3 + the jitter 0 | 0.86 |

Above the floor the stripes are about 0.9 without the cure and about 0.5 with it: **the cure takes off less than half here** (in the alley
it took them to the floor). No setting or pair of settings comes nearer than 0.57, and those differences are inside the run-to-run
spread (about 0.1). **Tefa's "they still show up" is confirmed by measurement; settings are exhausted for this fault.** `[disproved]` that
the alley's result carries over to open mist. By eye (`road-base-vs-cure-boost.png`): upright bands in the mist without the cure,
weaker with it.

What is left is a BUILD, one of (say which step runs last before building):
- the born strip filled from its inner neighbour: our own step on the fog's light picture after the game lights it and before it is kept as
  the fog's memory; for the columns a turn uncovered (known from the two frames' views) take the value of the first column that was in
  last frame's view. No step is born; the strip then drifts to its true level through the fog's own memory. Ours runs last before the
  memory is kept, which is the point.
- the hidden margin on all four sides (Tefa: also up and down, "even just a little will help, especially with ofxr"): costs drawing time.

### 10.3 The doorway under the little roof (F-835, SH2-248): NOT made by the cure alone `[measured 2027-01-02, n=2 bursts a test]`

`doorway.py <out> 840 645 220 110 172 <tests>` (new): James at -8980 31482 107, the view held along yaw 172, the box on the dark opening,
"shape" = how much a point changes from frame to frame with the box's own mean taken out.

| test | shape |
| --- | --- |
| base (five times over the sitting) | 0.78, 0.96, 1.10, 0.81, 0.78 |
| the cure (memory 0.5 + jitter 0) | **1.28** |
| the memory 0.5 alone / the jitter 0 alone / the memory 0.97 | 0.90 / 1.13 / 0.99 |
| the brightness hold off (`sh2vr_steadylight.txt` "0"; the log: put back in 11 of 11 volumes) | 1.00 |
| the finer store off (`sh2vr_finestore.txt` "0"; the log: OFF, 0 of 30 calls stood in) | 0.90 |
| `sh2vr_bounce.txt` / `sh2vr_lumenrefl.txt` / `sh2vr_deband.txt` taken away | 1.11 / 0.95 / 0.96 (the level rose 35 -> 44 from the first of them on: the three are not clean singles) |
| the fog off (`r.VolumetricFog 0`) | **0.43** |
| the fog's light grid off | 0.80 |

- The patch boils WITHOUT the cure (about 0.9, four times the open mist's 0.25); the cure adds about a third. Half of it is the fog, half is
  something else in the dark opening (0.43 with no fog at all).
- None of our switchable changes of 1 and 2 January is the origin: not the cure alone, not the finer store, not the brightness hold.
- Tefa: "this was not there before the cure yesterday, so something produced it that we did on the 1st or early morning 2nd of January".
  `[hypothesis]` What else changed in exactly that window: **OFXR-Bridge was off from 28 December until 2 January 02:45 (F-832) and is on
  again.** Its made-up frames are drawn between two real ones; a patch that differs in every real frame would be morphed 36 times a
  second, where before each real frame was simply shown twice. My measure reads the game's own picture, before OFXR, so it cannot see this.
  NOT tested. The test: the same doorway with OFXR paused against running, through the headset-view recording (or Tefa's eyes).
- The cure's own third: if the cure stays, memory 0.7 with the jitter off is the thing to try there.

### 10.4 Kept for the next run

- The main street kills an unattended James: 100 -> 13 in 22 minutes with the enemies slowed to 0.03 and one call of the god-mode toggle.
  Enemies frozen (CustomTimeDilation 0) and HealthValue written to 100 at 14:15; no hit in the six minutes after (one observation). KNOWN.md.
- `--look` is the world yaw of the view's middle; the road's axis at that spot is 200, not 180.
- `doorway.py`: `file:<name>:<text>` puts a switch file for one test, `file:-<name>` takes one away; it removes its turn file at the end.
- Left as found: no switch file added, every setting read back at the game's own value, the game closed by its own quit, saves back by hash.
