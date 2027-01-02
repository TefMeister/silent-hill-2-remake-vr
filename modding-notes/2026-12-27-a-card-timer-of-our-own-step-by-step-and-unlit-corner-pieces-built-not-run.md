# 2026-12-27: a card timer of our own, step by step (gputimer), and unlit corner pieces; built, NOT run [SH2-163, SH2-168, SH2-169]

/pd, Fable, the Build PC, 02:20 to 02:50, while another window had the PC's one game slot. **The game was not launched and nothing
written here has been run.** Tefa: "once the darkness session finishes, please do the bounce light job as much as you can, if there is pd
work to be done while the darkness runs, please start with it now ... keep going".

Where the night stood (note 2026-12-26c): the bounce light is 45 % of the card's frame at the car park, and none of its own switches
reaches that cost; this engine version has no half-size or every-other-frame switch for it. So two things were built for b200:

## 1. `gputimer`: the card's time per drawing step `[compile-verified 2026-12-27; tests/gputimer_test.cpp, 13 checks]`

- The exe has no timer per step (the reader, 2026-12-26). Ours: the stand-ins of `cmdcount.cpp` (the command lists' function table) plus
  Direct3D clock marks (timestamp queries). Every command list is cut into segments, a new one whenever the KIND of work changes: draws
  into one picture shape (D: size, left edge, targets), compute jobs of one program (C: the pipeline object, with the first job's size as
  a hint), indirect work of one program (I). A mark at each start and at the list's close; a segment's time = the next mark of the same
  list minus its own. Once a frame the marks are copied out by a list of our own and read four frames later.
- `sh2vr_gputimer.txt` in the profile = on. Every 2 s: `sh2vr_gputimer.tsv` (kind, key, ms a frame, segments a frame, hint), biggest
  first, and one `gputimer:` log line.
- The steps have no names. `recon/2026-12-26c-breakdown/steps.py` gives them names: the table as it is against the table with one part
  switched off (A/B/A); `name_steps.py` then gives each step the narrowest part that takes it away. `steps.sh <save> [sim]` runs the lot
  (18 switches: the seven big parts, the inner size, ten parts of the bounce light and the scene's light).
- **Not established, the first run answers each:** whether marks on the game's lists are accepted at every place (a wrong place is a
  crash at once: the first minute decides; switch file away = no marks); whether the game's frame ends at the present call for every
  list (a list still open across it gives odd segments: counted and left out); what the timing itself costs (`steps.sh` reads the
  engine's card time before and after it comes on); whether the upscaler's and the injector's own work show as steps (they use the
  same list type, so they should).
- **The diagnostic that shows the DERIVATION is wrong:** the timed total far from the engine's own card time (dossier 45: 14.4 ms at
  the car park on the real headset, 11.3 on the pretend one), or the "bounce light off" table not losing about the 6.5 / 4.6 ms the
  whole-frame timer loses.

## 2. Corner pieces with an UNLIT surface (`cornermask.cpp`) `[compile-verified 2026-12-27]` [SH2-169]

- Found at the desk: the eye-corner trial of 2026-11-10 covered the view with the engine's plain cube, a LIT surface. The base pass was
  skipped behind it, the lighting steps still ran on those pixels: 18 % saved with the WHOLE view covered, 7 to 8 % with the outer
  bands. The night's table says why that was small: lighting is 8 of the card's 14.4 ms.
- `[hypothesis]` An unlit surface is skipped by the bounce light (its tiles are sorted by what is lit), the reflections and the
  shadow projection. So the same pieces with an unlit surface should save far more per covered pixel.
- Built: a line `material <the object's full name>` in `sh2vr_mask.txt` gives every piece after it that surface.
- **The test** (pretend headset first, then the real one; `breakdown.py` rows cannot do it, it is a file, not a setting): find an
  unlit surface the game has loaded (the connector: objects of class Material / MaterialInstanceConstant, their shading model);
  one block over the whole view, lit, then unlit: `gputime.py` each. If unlit takes most of the lighting's 8 ms away: the outer
  10 % and 20 % bands, then the real shape of what the lenses hide (the headset's visibility mask), then Tefa wears it.
- **What would show the idea is wrong:** the whole-view unlit block saving no more than the lit one.

## 3. For the live half (when the game slot is free)

`build.sh --deploy` (b200: steadylight, the devcvars fallback, gputimer, the corner surface), then
`bash dev-archive/recon/2026-12-26c-breakdown/steps.sh very-beginning-car-park [sim]`, `name_steps.py`, then section 2's test.

## 4. IT RAN (03:20 to 04:05, /lm, the PRETEND headset, the car park; b200 installed 03:21, rebuilt twice) `[measured 2026-12-27, pretend headset, n=1 start each]`

Installed now: **b200** (register: `SH2-163/v0.1.0-b200`; the last file of 03:56 also holds `farstore`). Tefa's headset had run flat:
everything below is the pretend headset (1440 x 1584 an eye, 47 % of the real one's pixels, no stream; the card's frame 11.3 to 12 ms).

**The step timer works.** The game takes the clock marks (no crash in two starts, about 30 minutes of timing, before the three runs of chain.sh). The first build paired
marks across two frames (240 ms of "work" in an 11 ms frame: the game's helper threads write the next frame's drawing lists while this
one is being finished); since the second build a list's marks stay together until the list is handed to the card: **the steps add up to
11.6 to 11.7 ms where the engine's own card time is 12.0, with 0 odd segments**, and the timing costs 0.06 ms (11.99 -> 12.05).
About 390 kinds of step a frame: 300 compute segments (3.8 ms), 184 draw segments (2.2 ms), 400 indirect segments (5.6 ms).

**The car park's frame, by part** (`steps-very-beginning-car-park-sim/NAMED.txt`; a step is given the narrowest part whose switching-off
takes at least a third of it away):

| part | ms of 11.6 |
| --- | --- |
| the bounce light, all of it (the table with it off) | 5.0 (11.63 -> 6.62) |
| - of that, the far-light store's own steps | 1.5 (the biggest single step of the frame is one of them: 0.91) |
| - of that, about 35 other steps | under 0.4 each |
| all shadows | 1.2 by the table (0.76 in steps that vanish) |
| fog | 0.7 |
| the see-through lighting grid | 0.6 |
| inner size 58 -> 50 | 0.4 |
| bloom 0.2, ambient occlusion 0.06, reflections 0.04, contact shadows / clouds / detailed tracing / screen traces | nothing |
| not named (what is left with everything off) | 6.0 |

- **Withdrawn:** note 2026-12-26c section 7's reading "the bounce light's cost sits in the per-pixel step no switch reaches". The timer
  shows no such step: the per-pixel-sized bounce steps (compute jobs of 105 x 115 groups = one eye's inner picture) are about 0.5 ms
  together. The bounce light is MANY steps, and the largest group is the far-light store.
- **The far-light store is refreshed every frame, and the refresh is the cost:** `r.Lumen.RadianceCache.Update 0` (the store frozen)
  takes 1.38 ms away (11.59 -> 10.21); the store switched OFF only 0.43 (a fallback takes over); its own size settings 0.2 at most
  (probes kept 8 frames 0.20, probe size 8: 0.20, grid 32: 0.14, coarser far probes 0.13; fewer rings, no finer near probes, sorted
  tracing, smoothing off: nothing).

## 5. `farstore`: the far store refreshed in one frame of N `[verified-live 2026-12-27, pretend headset, n=1 start; the picture standing only]` [SH2-168]

Tefa's "every other frame", by the one route this engine has: the plugin flips `r.Lumen.RadianceCache.Update` itself, on for one frame
in N (`sh2vr_farstore.txt`: N; no file = 1 = the game's own). While lightfresh's full refresh is asked for, the update stays on.

| N | frame (the heartbeat) | |
| --- | --- | --- |
| 1 (the game's own) | 12.5 ms (five readings: 12.4 to 12.5) | |
| 2 | 12.0 to 12.1 | -0.4 |
| 4 | 11.9 | -0.6 |
| 8 | 11.6 | -0.9 |

- Standing still the picture is the same: eye pictures at N = 1, 4 and 8 differ by 1.6 to 2.0 of 255, the same as two pictures at N = 1
  (1.4 to 1.65: the fog moves).
- **NOT established (Tefa's eyes, and the real headset):** far light that follows late when the flashlight comes on, a door opens or
  James runs; whether frames of two lengths in turn are felt; the gain on the real headset (the far store's share should be larger
  there, more pixels do not make it dearer: `[hypothesis]`).
- Off in the build (`FARSTORE_EVERY 1`).

## 6. The lens corners covered: NOTHING to gain `[measured 2026-12-27, pretend headset, n=2 for the 20 % bands]` [SH2-169]

- The whole view behind one block: the card's 11.3 ms falls to 6.8 (lit block) and 6.7 (the unlit sprite surface): **an unlit surface
  adds nothing**; section 2's idea is `[disproved]`. (The engine's emissive mesh surface drew nothing at all: no cover.)
- The outer 10 %, 20 % and 30 % of each eye behind bands (a picture of both eyes shows them covering about a quarter of each eye at
  "30 %"): 11.21, 11.44 / 11.33, 11.01 ms against 11.40 / 11.36 / 11.02 as it is: **inside the scatter**.
- So the saving of the full block is not "pixels covered" but "the whole world hidden" (nothing left to draw or light), and a part of
  the view covered saves next to nothing: **the cost follows what is in the scene, not how many pixels show it.** The eye-corner job
  (2026-11-10: 7 to 8 % at full inner size) is closed as not worth pieces on the head. Dead end.

## 7. Not established

- Everything on the real headset. Every row is one reading.
- The step tables at the town start, Martin street and the room after the garage were running when this was written
  (`chain.sh`; their folders are beside the car park's).
- What the 6.0 ms "not named" is, step by step (its biggest: a compute job of 180 x 198 groups = one eye's full picture, 0.60 ms;
  draws into a 1492 x 695 picture, 0.26 ms: the monitor window's size, so probably the mirror copy).

## 8. The same tables at three more places (04:02 to 04:50, `chain.sh sim`, one start each, b201) `[measured 2026-12-27, pretend headset, n=1 each]`

The installed file is registered as **b201** (= b200 + `farstore` + the timer put right).

| place (named save) | card, timed | bounce light | fog | see-through grid | shadows | reflections | steps no switch touched |
| --- | --- | --- | --- | --- | --- | --- | --- |
| lookout car park | 11.6 ms | 5.0 | 0.7 | 0.6 | 1.2 | 0.04 | 7.0 |
| town start (the big map) | 10.7 | 4.9 | **2.2** | 0.4 | 0.1 | 0.1 | 5.9 |
| Martin street | 8.6 | 2.75 | 0.9 | 0.5 | 0.1 | 0.03 | 5.7 |
| room after the garage (indoors) | 8.25 | 2.65 | 1.05 | 0.4 | 0.1 | 0.04 | 5.5 |

- **A floor of roughly the same size everywhere**: 5.5 to 7.0 ms sit in steps that none of the 18 switches touched (the world drawn
  for two eyes, the upscaler, the picture effects). The columns do not add up to the total: switching a part off also shortens steps
  it shares with others (the car park: 5.0 + 0.7 + 0.6 + 1.2 + 7.0 = 14.5 against 11.6). The one direct "all of them off" reading is
  the real headset's of 2026-12-27 00:19 (6.25 of 14.4). What changes from place to place is the bounce light (2.7 to 5.0) and the
  fog (0.7 to 2.2).
- Shadows cost only at the car park (the sun over open ground); reflections cost nothing anywhere at our settings.
- The far-light store's steps: 1.5 (car park), 0.9, 0.75, 0.6 ms. Refreshed in one frame of 4 / 8 the card's time fell 0.6 / 1.1 at
  the town start, 0.3 to 0.5 at the street and indoors (readings of 6 s each: rough). The frame's own length did not move at the
  street and indoors: there the frame (12.1, 11.3 ms) is about 3.5 ms longer than the card's work, so on the pretend headset something
  else holds it (the RHI thread shows 11.4 to 12.3 ms of work a frame). On the real headset the card is the limit (2026-12-26).
- One odd reading at the town start (a frame time of 22.2 ms for one 14 s window, then 14.1, 13.7, 13.0 against 12.0 before): not
  explained; no crash, no hurt line. Kept out of the table.
- The timer ran through four starts and about 55 minutes in all with 0 odd segments.


## 9. Tefa's answers, 2026-12-27 09:10 (after the night's run)

- **The game's own graphics menu, by his two screenshots** `[reported 2026-12-27]`: Advanced Quality Preset
  Custom; Anti-Aliasing TXAA; Resolution Scalability 100 %; Shadows Quality **Medium**; Textures Quality **Medium**;
  Shaders Quality **Medium**; Effects Quality **Medium**; Separate Translucency Off; Lens Flares **High**; Scene
  Occlusion "Occlusion Queries"; Global Motion Blur Off; SSAO Off; SSR Off; SSS Quality Low; Image Sharpening
  "Sharpen High". DLSS set to Balanced. So what we call "the mod as it is" (the Beefy preset) is the game's
  MEDIUM, not its maximum: Max has real room above it and Low is one step below, not two.
  Lens Flares High breaks the "every screen effect off in VR" rule: to be switched off by the VR build.
- **The coarser fog grid** `[reported 2026-12-27]`: "looks ok but it shift around weirdly, is there anything to
  mend this". Not tested yet; the candidates, none run: fewer depth slices in place of bigger cells
  (r.VolumetricFog.GridSizeZ, cells stay small on screen), more weight on the fog's history
  (r.VolumetricFog.HistoryWeight; steadier, may trail), the fog's jitter off (steady, may band).
- **Asked**: DLSS Performance with the flaws made up for (dotted shadows, softer picture). He is asking; the
  standing decision "never below Balanced" is his to lift, and he has not lifted it. Measured on the real headset
  at the car park: inner 58 % -> 50 % = 0.83 ms. Candidates to make up for it, none run: an inner size between the
  two (54 %), the newer DLSS model if the game's DLSS file can take it (not checked which version ships),
  texture sharpness bias for the smaller inner picture, the sharpening step.
- **His goal, in his words**: "i am thinking of anything to get the game running 72fps in the car park".
- The real-headset run (question 10): "will do it later today".


## 10. The levers for 72 a second, first run (2026-12-27 09:26 to 09:40, pretend headset, b201) [ID SH2-170]

Tefa, 09:15: "the dotted shadows are the fault is what i meant ... shadows just break down weirdly on performance.
Cant use the headset right now, please do these on the pretend one and just raise the resolution in the pretend
headset"; "and yes include the performance setting"; "if you can find something in between, something that the game
doesn't offer, then this is something i did not even think about and worth a try!"; "i think we already have dlss
swapper don't we? please use it as you see fit and if not installed please get it"; "and yes in advance to using dlss
swapper".

**The picture was NOT raised in this run** `[measured 2026-12-27, n=1]`: the pretend headset's log says the eyes' picture
was made 2880 x 1584 (its own size), although `levers.sh` wrote OpenXR_ResolutionScale 1.42 into the injector's
config.txt. After the game closed, config.txt was byte for byte the copy taken before the edit, so something puts that
file back at a start (not found which; startsafe.cpp only touches two other settings). The way to try next: a line
`uevr OpenXR_ResolutionScale 1.42` in sh2vr_devcvars.txt (devcvars.cpp sets the injector's own settings through its
interface while the game runs), then read the pretend headset's log for the size of the eyes' picture.
1.46 (the real headset's pixel count) is refused: the first start asked for 4204 x 2312 for both eyes side by side, the
pretend headset allows 4096 across, the injector logged "Failed to create swapchain" and the game ran flat
(card 5.5 ms; `breakdown.py` stopped with THE HEADSET IS ASLEEP, as it should). 1.42 gives 2044 x 2249 an eye, 94 % of
the real headset's 2112 x 2304.

So these are the car park at the pretend headset's own 1440 x 1584 an eye (card 11.6 ms, the same as last night)
`[measured 2026-12-27, n=1 each, A/B/A]`; card ms = frame x card load, engine timer = the game's own counter:

| lever | card ms saved | engine timer saved |
| --- | --- | --- |
| inner size 58 -> 54 | -0.11 | -0.77 (noise: the base moved) |
| inner size 58 -> 50 (DLSS Performance) | +0.61 | +1.22 |
| fog depth layers 96 -> 64 | +0.27 | +0.07 |
| fog depth layers 96 -> 48 | +0.37 | +0.72 |
| fog cells 8 -> 12 pixels | +0.35 | +0.49 |
| fog cells 8 -> 16 pixels | +0.44 | +0.53 |
| fog extra samples after a miss 4 -> 1 | -0.10 | +0.11 |
| fog wobble (jitter) off | -0.02 | -0.31 |
| contact shadows off | -0.16 | +0.14 |
| bounce light off (yardstick) | +3.51 | +4.88 |
| inner 54 + fog layers 64 | +0.67 | +0.63 (base moved 0.40) |
| inner 50 + fog layers 64 | +0.37 | +0.78 |

Far store in one frame of N (engine timer, frame): 1 = 11.09 / 12.1; 2 = 9.99 / 11.7; 4 = 10.21 / 11.5; 8 = 9.87 / 11.3
(the 1s between: 11.34, 11.04, 10.98). About 1.0 ms of card time by the game's counter, 0.4 to 0.8 ms of frame.

What it says, and what it does not:
- The two timers disagree by up to 0.7 ms on single lines and the engine timer's base wanders 10.5 to 11.4: one A/B/A
  each is too few for anything under about 0.4 ms. 54 % cannot be told from 58 % here; repeat it three times.
- Fog: fewer depth layers (48) buys about what bigger cells (12) buy. The layers leave the cells small on screen, so
  that is the one to show Tefa against his "shifts around weirdly" (look NOT judged yet, no pictures taken).
- The fog's wobble and its extra samples cost nothing: they may be switched for the look alone.
- Contact shadows cost nothing here.
- Not done: the look of the shadows at 50 against 58 (his "dotted shadows"); the newer DLSS file; the menu rows
  Medium -> Low; the same list on the bigger picture.

**A 22 ms frame that was ours** `[measured 2026-12-27, n=1; inferred cause]`: 09:40:49 to 09:41:04 the frame read 22 to 25 ms,
then fell back over a minute (16.9, 15.9 ... 14.4). At 09:40 this session opened a new terminal window (a hand-on).
Last night's unexplained 22 ms window at the town start has the same shape. A window opening or working beside the game
spoils readings: no hand-on, no second window started while a timing run is on.

**The game's DLSS file** `[measured 2026-12-27]`: nvngx_dlss.dll 3.7.0.0 (r.NGX.DLSS.Preset 5). The newer model needs
310.x. DLSS Swapper 1.2.7.0 is installed on this PC. Its newest listed file, 310.7.0.0, was fetched from its own download
place into the holding folder "D:/SH2 builds/dlss-holding": NVIDIA's signature valid, MD5
0269146BE732E711B85BBD2D9D45B1ED as DLSS Swapper's list says, Windows' scanner found nothing; the download door says
YELLOW (not on our list; `safe_get.py allow "sha256:8555587f313f263b9a536679487eda00ed0cb830950db8309b862bc3e7be33d0"`
needs Tefa's words). NOT put into the game yet. Shadows here are the old kind (virtual shadow maps off, 1024 maps, 2
cascades): their size does not follow the inner size, so the dotting is more likely a screen-space step the upscaler
then fails to smooth (contact shadows, the bounce light's noise, distance-field shadows): to be found with pictures.

## 11. The levers on the BIGGER picture, the dotted shadows looked for, the fog's shifting (2026-12-27 09:47 to 10:35, pretend headset, b201 then b202) [ID SH2-170]

**The bigger picture works, by the injector's config.txt** `[measured 2026-12-27, n=3 starts]`: `OpenXR_ResolutionScale=1.420000`
written with the game closed; the pretend headset's log then says "xrCreateSwapchain called ... size=4088x2249" (2044 x 2249
an eye, 94 % of the real 2112 x 2304) and the car park reads 14.0 to 15.2 ms a frame (the real headset: 15.2 to 16).
**This withdraws section 10's "the config.txt edit does not take"**: it took at every start today and the file kept the
value; why it failed in the morning is not known (most likely that run's own 1.46 start, which the injector refused,
left the file in another state). `uevr OpenXR_ResolutionScale 1.42` in sh2vr_devcvars.txt does NOT work: the log says
"devcvars: uevr OpenXR_ResolutionScale  -> " (empty both ways): that setting is not among the ones the injector's
plugin interface reaches. `startsim.sh` = one start on the pretend headset, nothing else.

**The base wanders between two levels** `[measured, n=1 run]`: 15.1 ms at the start, 14.0 to 14.1 for the first nine tests,
15.0 to 15.2 after the bounce light had been off and on again, 14.2 to 14.4 in the next start. Not explained. Every
figure below is an A/B/A inside one level.

The car park at 2044 x 2249 an eye (`levers-very-beginning-car-park-sim-2044.tsv`) `[measured 2026-12-27, A/B/A each]`:

| lever | card ms saved (frame x load) | by the game's own counter |
| --- | --- | --- |
| inner size 58 -> 54, three times | +0.13, +0.20, +0.22 | -0.07, -0.23, -0.37 (noise) |
| inner size 58 -> 50, three times | +0.65, +0.61, +0.36 | +0.66, +0.70, +0.26 |
| fog depth layers 96 -> 64 | +0.19 | +0.50 |
| fog depth layers 96 -> 48 | +0.26 | +0.43 |
| fog cells 8 -> 12 | +0.18 | -0.24 |
| contact shadows off | +0.03 | -0.18 |
| bounce light off (yardstick) | +4.43 | +5.50 |
| far store one frame of 2 / 4 / 8 | frame 15.1 -> 14.6 / 14.5 / 14.2 | 13.7 -> 13.4 / 13.7 / 12.6 |
| bounce rays per probe 8 -> 6 | -0.07 | +0.02 |
| far store probes traced a frame 300 -> 150 | +0.03 | +0.25 |
| bounce smoothing passes 3 -> 1 | +0.12 | +0.12 |
| scene lighting refreshed half as often | +0.05 | -0.47 |
| see-through lighting grid off (`r.Lumen.TranslucencyVolume.Enable 0`; look NOT judged) | +0.30 | +0.44 |
| sun shadow maps 2048 -> 1024 | +0.19 | +0.05 |
| short-range shading in the bounce light off | -0.01 | -0.16 |
| inner 50 + fog layers 48 + rays 6 + probes 150 together | +0.27 | +0.38 |
| inner 54 + fog layers 64 / inner 50 + fog layers 64 | -0.39 / +0.16 (the base had just moved) | -0.09 / +0.33 |

What it says:
- **A smaller inner picture buys little even at the real headset's pixel count**: 54 % about 0.2 ms, 50 % 0.4 to 0.65 ms. Most
  of the frame does not follow the inner size.
- **The small levers do not add up**: four of them together read 0.27 to 0.38, no more than the inner size alone.
- The far store in one frame of N is still the largest invisible-looking one: 0.5 to 0.9 ms of frame.
- **The sum that can be stood behind: about 1.0 to 1.5 ms** (inner 50 + far store 4 or 8 + fog layers 48), against the 1.3 to
  2.1 ms the real headset is over its pace at the car park. 72 a second there is NOT reached by these with certainty; what is
  left is the bounce light itself (4.4 to 5.5 ms) or the menu rows (not measured: no setter is reflected, the levels live in
  PlayerProfile.sav's GFXSettings: a restart per row, or Tefa flips them in the menu while wearing, which also judges the look).

**b202: the picture tool saves the FINISHED picture at full size** `[verified-live 2026-12-27, pretend headset, 3 starts]`:
a second word "out" in sh2vr_eyeshot.txt ("1.0 out") = what DLSS hands back (its Output: 2376 x 2252, the left eye in the
first 2044 x 2249, 16-bit float, before the tone curve), saved whole. Why: the pretend headset's own capture only photographs
its preview window, and since Windows' display scaling it shrinks that window to 1769 x 728 and sets zoom_scale back to 1.0
at every start (settings.json edits with the game closed and while running: both undone): single dots cannot be seen there.
`outshot.py` (pictures, settings switched through the connector and put back, `--pitch`, `--move` = the head swinging, the
picture taken as it passes the middle), `side.py` (the same crop side by side, enlarged dot for dot, a "grain" figure),
`fogshift.py`. Pictures: "D:/SH2 builds/sh2-170-pictures" (not on GitHub).

**The dotted shadows were NOT found** `[measured 2026-12-27, n=2 places, pictures]`: car park (car, bench, hands, ground; the
head level, looking 30 degrees down, still and swinging 12 degrees a second) and the room after the garage (hands in the red
light, floor, fan) at inner 58, 54 and 50: 50 is a little softer, no dots, the grain figure the same within 0.2 points
(3.8 / 3.6 / 3.7 % at the car; 2.0 / 2.2 at the hand). So nothing could be switched off "until the dotting goes". Open: WHERE
Tefa saw them and by which route (the game's own menu at Performance may set more than the inner size; a sunlit or
torch-lit place; hair or foliage). Asked.

**The fog's shifting** `[measured 2026-12-27, n=6 pictures each, head still]`: blocks of 16 x 16 dots in two foggy areas change
2.0 to 3.6 % between pictures with EVERY setting (stock three times 2.0 to 3.2; cells 12, cells 16, layers 48, layers 64,
cells 12 without wobble, cells 12 with history weight 0.97: all inside that): swaying trees are most of it. With the head
still the coarser grid does not shift more. `[inferred]` His "shifts around weirdly" is the grid moving WITH the head (the fog's
cells are fixed to the view, bigger cells on screen = bigger steps when turning); fewer depth layers leaves the cells' size on
screen as it is. So the one to wear is layers 48 or 64 at the stock cell size, not bigger cells. NOT measured with a moving head.

**The DLSS file 310.7 is NOT in**: the download door refused to note Tefa's "yes in advance to using dlss swapper" ("those
words were not typed in this window"); not worked around. The DLL itself (not the zip) is
sha256 1cdfdc957cb7fc9805500ca6793f607ef2d4dbd7c967feac70aca9caf382d0c0: YELLOW, scanner clean, NVIDIA-signed.

## 12. After Tefa's answers (2026-12-27 10:48 to 11:20, pretend headset at 2044 x 2249, b202): the grid, the DLSS file 310.7, the menu rows [ID SH2-170]

Tefa, 10:47: "on walls and just generally in the game world there is like a visible grid or like a screen door effect"
(his answer to where the "dotted shadows" were); the DLSS file: "yes please", then the ticked "Yes, put it in"; the menu
rows: "you please"; the wearing list: "that is tonight".

**The grid: most likely the game's own sharpening on top of DLSS's fine speckle** `[hypothesis]` (worked out 2026-12-27 from pictures and a
calculation; NOT seen in the final picture). Facts: (1) the picture DLSS hands back has NO grid on the walls of the room after
the garage at inner 58 or 50 `[measured, pictures rwall.png]`; (2) `r.Tonemapper.Sharpen` reads **2** in the running game now
and read 0.25 in the dump of 2026-12-26: Tefa's menu "Sharpen High" of this morning `[measured]`; (3) Unreal's sharpening adds
(a dot minus the mean of its four neighbours) x that number: applied by calculation to the same wall pictures it turns the
plain wall and the wallpaper into a regular fine stipple, clearly at 50, fainter at 58 (`rwall-sharp.png`, top row as DLSS
hands it back, bottom row sharpened; left 58, right 50). The sharpening runs after the point our picture tool reads, so the
real final picture was not photographed. It costs nothing (2 -> 0.5 and 2 -> 0: inside the noise). **To wear:**
`r.Tonemapper.Sharpen 2`, `0.5`, `0` live at a wall, at inner 58 and 50.

**The DLSS file 310.7.0.0 was in for one start and is OUT again** `[measured 2026-12-27, n=1 start, A/B/A each]`: the game
starts, the process holds nvngx_dlss.dll 310,7,0,0. Car park frame 15.5 to 16.1 ms where the old file gave 14.0 to 15.2
(n=1 start each, the base wanders: about +1 ms, not exact). With it: inner 58 -> 50 saves 0.64 to 0.78 card ms, 58 -> 54
0.38. `r.NGX.DLSS.Preset` 5 -> 11 (K), 10 (J), 3 or 0 each cost a FURTHER 1.0 to 1.15 ms (and one 34 ms reading at the switch
to 11); 11 at inner 50 is still 1.0 ms dearer than 5 at 58. Pictures (car, bench; n58p5, n50p5, n58p11, n50p11 against the
old file's a58, a50): the grain figure the same within 0.5 points, nothing told apart by eye at this spot. **Plainly: inner
50 with the newer model does NOT beat inner 58 with the old file; it is slower.** The game's own 3.7.0.0 is back (same hash
as the copy in "D:/SH2 builds/dlss-original-3.7.0.0-2026-12-27"); the newer file stays in the holding folder.
The door: `safe_get.py allow` refused "yes please" typed in the window twice (said.py did not find it as typed: fault filed),
took the ticked answer.

**The game's menu rows live in PlayerProfile.sav as name + whole number** (`dev-archive/tools/profile_set.py`: show / set /
restore, the game closed; saveswap swaps the profile too, so set AFTER `saveswap start`: `PROFILE_SET="..." startsim.sh`).
Adv_ShadowQuality / TextureQuality / EffectsQuality / ShadersQuality 1 = Medium; Adv_LensFlares 2, Adv_ImageSharpening 2,
Adv_DLSSQuality 2 (58 %), Adv_Supersampling 4 (DLSS), Adv_SSAO 0, Adv_SSR 0, Adv_SSSQuality 0.
**All four rows on Low (0) + lens flares off: nothing to gain** `[measured 2026-12-27, n=1 start each, DISTURBED]`: the game's own
card counter 12.5 to 12.9 ms on Medium, 12.0 to 12.4 on Low (0.4 at most); frame x load 15.8 to 16.1 against 16.0 to 16.1.
Both starts ran at 19 to 21 ms a frame with the card only 78 % busy (something else on the PC held the frame; not found),
so this is a weak reading: a saving over 1 ms would still have shown. What Low changed in the engine (against the dump of
12-26; SSAO / SSR / sharpen lines are Tefa's own menu changes): material quality 1 -> 2, detail mode 2 -> 1, particles
(Niagara 3 -> 2, spawn rate 0.5), anisotropy 8 -> 4, the see-through lighting grid 64 -> 48, sky samples halved, scene
colour format 4 -> 3. The single rows were not run: the four together gave nothing.

> **Correction 2026-12-27 12:20:** section 12's "all four rows on Low: nothing to gain" is WITHDRAWN: those runs were plain Medium (the game reads its menu levels from GameUserSettings.ini, not the profile). The real figures: note `2026-12-27b`, sections 1 and 2 (Low about 1.6 ms under Medium, High about 1.3 over).
