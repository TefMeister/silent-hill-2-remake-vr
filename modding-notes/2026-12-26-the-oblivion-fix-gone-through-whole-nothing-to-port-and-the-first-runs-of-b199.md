# 2026-12-26 (/lm, pretend headset, nobody in it): the Oblivion fix gone through whole: nothing to port; and what the first runs of b199 showed

Tefa (2026-12-26): *"can you work on the Oblivion performance mod and see if it can be ported over to Silent Hill 2 remake? would be best if
you can run the game on the pretend headset as many times as you need for this"*. Continues `2026-12-20d` and `2026-12-25b` section 2
[ID SH2-049] [ID SH2-064]. Fifteen starts of the game, all on the OpenXR Simulator with VR Bench. Tools and logs:
`dev-archive/recon/2026-12-26-oblivion-parts/`. The reader's two files: `engine-research/readers/2026-12-26-reader-oblivion-fix-feature-list.md`,
`engine-research/readers/2026-12-26-reader-newgame-crash-b199-suspects.md`.

## 1. What the fix really is (the reader's list, from the project's own docs and source) `[reported]`

LTSharpe/OblivionRemasteredPerformanceFix 2.0.2 is **240 fixes, not about 40** (our 2026-12-20d note said 40). About 165 hang on Oblivion's
own code (its old engine beside Unreal, menus, map, saves, NPC creation, weather) and cannot be carried anywhere. About 75 touch stock
Unreal code. Its one big frame-rate win is the worker way with bundling, which we measured on the real headset on 2026-12-24: no gain here.
The author's own verdict on the graphics card: *"we found nothing to save without changing the look"*. So for our outdoor limit (the card)
the project holds nothing; what is left for us is aimed at stutter while new ground loads.

## 2. The engine switches that need no code, measured

Values read from the running game (b199) `[verified-live 2026-12-26, n=1 read]`: `r.GPUScene.ParallelUpdate` 0, `r.LumenScene.ParallelUpdate` 0,
`s.LevelStreamingComponentsRegistrationGranularity` 8, `s.AsyncLoadingTimeLimit` 2.5, `s.LevelStreamingActorsUpdateTimeLimit` 2.5,
`d3d12.FastAllocator.MinPagesToRetain` 5, `d3d12.AllowPoolAllocateIndirectArgBuffers` **1 already**, `r.Nanite.Streaming.NumInitialRootPages`
2048, `r.pso.PrecompileThreadPoolSize` 0 (20 % of the threads), `r.LumenScene.SurfaceCache.MeshCardsMergeInstances` 1 already.
**Not in this game (UE 5.1):** the `s.AdaptiveAddToWorld.*` group, `r.VT.MaxUploadsPerFrame.Streaming`, `r.GPUSkin.CopyBones.ISPC`,
`r.DistanceFields.UseNewAtlasUploadBufferShrink`, `r.RDG.Events`.

**Standing still, town start** (`measure.py 58`, A/B/A, three readings each) `[measured, n=1 each]`:

| Switch | A | B | A again | saves |
| --- | --- | --- | --- | --- |
| nothing changed (the noise) | 12.37 | 12.10 | 12.03 | +0.10 ms |
| `r.GPUScene.ParallelUpdate 1` | 12.03 | 12.43 | 11.87 | -0.48 |
| `r.LumenScene.ParallelUpdate 1` | 11.87 | 11.90 | 11.87 | -0.03 |
| both | 11.87 | 11.90 | 11.90 | -0.02 |
| Lumen parallel, 128 per task | 11.90 | 11.83 | 11.83 | +0.03 |

Nothing: all inside the noise (the one -0.48 is not repeated by "both").

**Running new ground, the lookout car park at the game's very beginning** (Tefa's pick: *"the very beginning of the game is pretty
demanding and has lot's of space to run back and forth too"*). One FRESH start of the game per test (a first visit exists once per start),
the save `very-beginning-car-park`, the same 159 m path run there (new ground) and back (known ground) by `follow.py`, the stutter recorder
at 14 ms; shares from the recorder's own 30 s summaries (its long-frame LINES stop at 600 a run) `[measured, n=1 each]`:

| Start | frames of 14 ms or more: first 20 s (new) | next 30 s (new, then the turn) | last 30 s (known) | worst | average frame out / back |
| --- | --- | --- | --- | --- | --- |
| the game as it is | 8.6 % | 7.9 % | 7.1 % | 29 ms | 11.8 / 12.0 ms |
| both parallel switches on | 7.0 % | 7.9 % | 6.8 % | 28 ms | 11.8 / 12.1 |
| `MinPagesToRetain 24` (graphics memory kept) | 7.8 % | 8.0 % | 6.7 % | 24 ms | 11.8 / 12.0 |
| the three streaming limits down (1 / 1.5 / 1.5) | **41.7 %** | **42.2 %** | 17.3 % | 27 ms | **13.8** / 12.8 |

- The parallel switches and the memory switch: no difference beyond one start's noise.
- **The streaming limits make it clearly WORSE here**: two ms more a frame on new ground, five times the frames over 14 ms. (Their own docs
  hold the same contradiction: "no gain" in one table, a gain on other roads.) Not to be used.
- **New ground against known ground is 8 % against 7 %** on the pretend headset at this place: the first-visit stutter Tefa feels in the
  headset is nearly invisible here. Frames of 20 ms or more: 2 to 9 a leg, the same on new and known ground.
- Earlier the same night, recorder at 16 ms, the first crossing after putting James back into the restroom: 44 long frames, ALL in the first
  7 s (leaving the restroom), one of 50.9 ms with 64 pictures or buffers made in 50.8 ms and one new block of card memory; the 37 s across
  the open car park after that: none. Town start, the first 40 m: 13 of 2,907. **0 graphics programs made** in any of these runs:
  shader programs are NOT what a long frame is made of here `[measured, n=3 runs]`. "Parts of the world come or gone": 0 as well.

## 3. The parts that would need code: verdict

| Their part | Verdict | Why |
| --- | --- | --- |
| LumenScanCull, LumenCardsNarrow | not ported | their cost comes from about 2 million object groups in an open world; switching Lumen's scene update to all threads changes nothing here standing or running `[measured above]`, so there is no such cost to remove `[inferred: the direct count of groups was not read]` |
| ParallelFileReads | not ported, kept in mind | the one fix whose symptom is "slow the first time a place is seen"; but on the pretend headset there is next to no first-visit cost to measure it against |
| the graphics-memory keep family (UploadMemoryKeep, GpuPoolKeepMB, GpuPoolSpareAhead) | not ported | the free version of it (`MinPagesToRetain 24`) shows nothing; one 50 ms frame with a new block of card memory was seen once, right after a teleport |
| StreamRegisterGranularity, StreamInBudget | not used | measured: worse |
| GcPassAfterBusy and the other garbage-collection parts | not judged | the recorder cannot see a collection pass; no long frame of the 7-17 ms kind stood out |
| StreamBehindLoadingScreen, DrawBehindLoadingScreen | idea only | hang on Oblivion's own fade; our load screen work (SH2-073) is our own |
| PsoCompileThreadPool, PsoPrecompileFast | not needed | no programs are made in play (0 counted) |
| HitchLedger | already taken as an idea | our `hitchlog.cpp`; theirs also cuts the frame into loading / actors / the rest / waiting for the render thread: worth adding if the stutter is chased again |

**So: nothing of the Oblivion fix is ported, and nothing of it is in our mod.** What it gave us: the explanation of the worker way's loss
(2026-12-24), the idea of the stutter ledger, and tonight a list of switches that is now measured rather than guessed.
**What this does not settle:** the stutter Tefa feels when running new streets in the real headset. There the frame has no room (14.3 ms of
13.9); here it has (11.8 of 14). The same path with the recorder on the REAL headset on the desk is the test that can still show it
(`visits.sh` without `sim`; not done: Tefa asked for the pretend headset).

## 4. The first runs of b199, by the way (rows SH2-092, SH2-079, SH2-073 are still to be run properly)

- **New Game crashes at the first frame of the opening cutscene: 2 of 2 on b199** (F-665; reading 0xffffffff0000000b and 0x80000000f;
  exe + 4C60C37 <- + 49DABDD <- + 4AD784A, the November place). b195 went through once. The reader's reading of our source
  (`engine-research/readers/2026-12-26-reader-newgame-crash-b199-suspects.md`): three things differ between the runs, not one. Since b198 the "2" in
  `sh2vr_cutlastframe.txt` means black at once, and the view is no longer handed back to James in the tick of the first camera cut: that is the
  state of November, when this place crashed about every other start; the freeze of b122 may have been hiding a crash that was never cured
  `[hypothesis]`. Also: in both crash runs the key came 8.5 s after the load screen (our three hidden guns were already made), in the clean
  run 2 s after. Tested the same night, section 6: it is NOT that; the crash follows how late the key comes.
- **A crash in play, standing at the car park, two minutes after a start** (F-668; reading 0xD0; exe + B8574F <- + 2AD52B3 <- + 2AD2B10 <-
  + 2AFCF52): a new place, once in ten starts, in the same streaming-volume code as the guard of SH2-079. Not read further.
- The guard's start line is there in every start ("volumeguard: standing at exe + 0x2AD1F1D"); "the manager was missing" never came.
- The load screen's black: "loadblack: the load screen is up ...: the world goes black" and "black set" came at every load.
- The save `very-beginning-car-park` (made by the game's own `MakeFullSave` on b195, James at 55927 48400 3210) loads on b199.

## 5. Tefa's two sightings, while watching these runs (not chased: clips first, on his word)

- F-666: *"there is all sorts of flickering happening on flora, the road, distance and so on, that shimmering and like a dark shimmering going
  on in the trees when you walk up and down that main road"*. Clips: `D:\Claude videos to edit\silent-hill-2-remake-vr\shimmer-main-road-b199*`
  (the second take is full size at 40 Mbit, 20 s standing, then the road walked up and down; game window and the headset's eye).
- F-667: *"this is how james hands look every now and then while walking"*: both jacket sleeves in coarse square blocks for moments; his
  screenshot is beside the clips.

## 6. The New Game crash follows the TIMING of the key, not the cutscene-start setting `[measured, n=7 New Games]`

| Build, setting | the cutscene's first cut came | our three hidden guns | result |
| --- | --- | --- | --- |
| b199, "2" (black at once, as installed) | 8.5 s after the load screen | already made | crashed |
| b199, "2" | 8.5 s after | already made | crashed |
| b195 ("2" = the old freeze) | 2.0 s after | made after the cut | clean, the whole cutscene |
| b199, "1" (the freeze) | 1.6 s after | made 2.3 s after the cut | clean (45 s in) |
| b199, "1" | 1.7 s after | made after the cut | clean |
| b199, "2" | 1.8 s after | made after the cut | clean |
| b199, "2" | 1.6 s after | made after the cut | clean |

- So the reader's first suspect (the view no longer handed back at the cut) is **not** it: "2" is clean twice with a quick key.
- What the two crashes share and the five clean runs lack: the button at PRESS ANY BUTTON TO PLAY came late, so the cutscene began
  with the load screen still up for 8 s and **with our three pre-made guns already in the level** (`newgun.cpp`, made 4 s after the pawn).
  The guns are the first suspect `[hypothesis: n=2 against 5, the timing was not set on purpose]`; the second is anything else of those
  seconds (the once-a-second volume look of `placelog`, new in b196).
- **A player presses that button whenever he likes, so with b199 a New Game is likely to crash.** A save loaded by Continue does not pass
  this cutscene and started cleanly 9 times this night.
- Next: `newgame.py` with a set wait before its key (2 s / 9 s), b199: late with the guns' pre-making held back until no cutscene and no
  load screen is up; late on b195 (if that crashes too, nothing of b196 to b199 is needed to explain it). `newgame_tries.sh` runs the tries.
- Tool fault of the night, cured: `newgame.py` went on pressing Enter for 8 minutes after a crash, into the next start of the game
  (one run chose Continue because of it and was thrown away). It now stops when the game is gone.

## 7. Gold Digger over the night's logs

- `cutfade: the start: black in 386 view(s); in 71 of them the game had changed it and it was put back before the view was drawn`: b198's
  hold at the view works and is needed (the first live sight of it).
- `cost: ours 1299 ms/frame: screenfx 1297` once after each load: a load's own stall lands inside our screen-effects timer, it is not our
  cost; the cost line should leave out a frame that long.
- The stutter recorder writes 600 long-frame lines a run at most, and a load uses them all when the file is there from the start:
  switch it on once in play, or read its 30 s summaries (they have no limit).

## 8. The same test on the REAL headset (noon, Quest 3 on the desk, awake, Virtual Desktop; b199) `[measured, n=1 start each]`

Tefa: "please run the Oblivion performance fix port for sh2 on the real headset as well". `visits_real.sh` (recon `2026-12-26-oblivion-parts`):
one fresh start per test, the save `very-beginning-car-park`, the same 159 m car-park path there (new ground) and back (known ground). James is
steered by `follow_real.py`: VR Bench's robot stick, the direction chosen by the stick's angle (the view cannot be turned on a desk-bound headset;
the connector's pad did nothing with the game's window behind: one whole run stood still). 0 waypoints skipped in every run that counts.

**The first finding is not about the switches: at this place the game does not reach the headset's pace at all.** A frame takes 15.9 to 17.7 ms
standing AND running, on new AND on known ground; the Quest at 72 pictures a second needs 13.9. With the recorder at 14 ms, 84 to 94 % of all frames
were "long" in every half minute (run `base-a14`). So the recorder was set to 22 ms for the comparison (a frame that misses by a whole lot):

| Start | average frame out / back | frames of 22 ms or more: out (new) | back (known) | worst | 30 ms or more |
| --- | --- | --- | --- | --- | --- |
| the game as it is (12:41; the PC was about 1.5 ms slower before 12:46, standing 17.5 against 16.0 later) | 16.5 / 15.9 ms | 1.76 % (85) | 0.52 % (22) | 38 ms | 3 |
| both parallel switches on | 15.9 / 15.9 | 0.96 % (48) | 0.54 % (20) | 29 ms | 0 |
| `MinPagesToRetain 24` | 15.9 / 15.9 | 0.42 % (21) | 0.62 % (25) | 30 ms | 1 |
| the three streaming limits down | 16.0 / 15.9 | 0.59 % (30) | 0.34 % (13) | 28 ms | 0 |
| the game as it is, again (13:01; Tefa recentred the picture during it: kept out of the verdict on his word) | 16.0 / 15.6 | 1.06 % (39) | 0.44 % (23) | 38 ms | 2 |

- **The average frame is the same with every switch (15.9 to 16.0 ms): none of them makes the game faster.** `[measured]`
- **Known ground is the same everywhere (0.3 to 0.6 %).** New ground costs a little more: 20 to 85 frames of 22 ms or more in an 80 s run.
- The first "as it is" start has the most such frames (85, three of them over 30 ms), the three switched starts 21 to 48. That reads like a gain,
  but all three switches (which do three unrelated things) "help" alike, the first start ran while the whole PC was slower (17.5 ms standing
  against 16.0 for every later start: with a slower base more frames cross 22 ms), and the first run of the day at 14 ms had no frame over 30 ms
  in its first half minute either. `[inferred]` One start each: not enough to call a gain of 40 frames in 5,000. Not established either way.
- The streaming limits are NOT worse here (they were five times worse on the pretend headset). Still no gain.
- Every long frame had pictures or buffers made in it (as on the pretend headset), 0 graphics programs, 0 parts of the world.

**Verdict:** nothing to port, as before; no switch goes into the build. **What the player feels at the car park is the base pace (16 ms where 13.9
is needed, so roughly every seventh picture is late all the time), far more than first-visit spikes (under 2 % of frames).** That is a job for the
ordinary frame-time work (what is drawn, the upscaler's level, Virtual Desktop's step), not for the Oblivion fix's parts.
Not looked at: the garbage-collection parts (the recorder cannot see a collection pass), a town street (the first 40 m there showed nothing on the
pretend headset), and whether the 1.5 ms the PC lost before 12:46 was another program.

## 9. The car park's missing 2 ms, chased `[ID SH2-155]` (2026-12-26 14:37 to 15:50, /lm, Fable, real headset on the desk, b199)

Tefa: "ok, can you chase that 2ms, if you actually find the cause for that, will that make a difference for the whole game or
just the starting area". Five starts, each closed by the game's own quit; saves put back (14 files the same by hash); the settings
file byte for byte as before. Tools: `tools/optimiser/threads_real.py` (new: ms of work per thread per frame, frames counted from
the plugin's heartbeat, plus the card's load), `tools/optimiser/cvar_ab.py` (A/B/A standing still), `recon/2026-12-26-oblivion-parts/places.sh` (new).

**Who holds the frame** `[measured 2026-12-26, real headset, n=1 reading of 20 s a place]`:

| place (named save) | frame | card load | RHI thread | verdict |
| --- | --- | --- | --- | --- |
| lookout car park (`very-beginning-car-park`) | 15.2 to 16.0 ms | 97 % | 9.5 ms, 60 % busy | the CARD is the limit |
| town start (`town-start-big-map`) | 14.3 | 97 % | 10.5 ms, 73 % | the card, by 0.4 ms |
| Martin street (`martins-street-savepoint`) | 14.2 | 96 % | 10.8 ms, 76 % | the card, by 0.3 ms |
| room after the garage (`room-after-garage`) | 13.9 (the headset's own pace) | 94 % | 10.3 ms, 74 % | full speed |

No processor thread is the limit anywhere on the real headset (the armory's RHI-thread limit of 2026-12-10 was the pretend headset
at 90 a second). Each eye is drawn at 2112 x 2304, inner size 58 % (DLSS Balanced).

**What the picture's parts cost, standing still** `[measured, A/B/A, n=1 each; a B of 13.90 is the headset's pace, so the real saving may be larger]`:

| change | car park | town start | Martin street |
| --- | --- | --- | --- |
| fog off (diagnosis) | -0.92 | -0.40 (to 13.9) | -0.25 (to 13.9) |
| bounce light off (diagnosis) | -1.32 (to 13.9) | -0.40 (to 13.9) | to 13.9 |
| shadows off (diagnosis) | -1.10 | 0 | -0.17 |
| inner size 58 -> 50 (diagnosis; below Tefa's floor) | -0.68 | -0.38 (to 13.9) | spoiled reading |
| **fog cells 10 + depth 64** | **-0.20** (singly -0.20 and -0.27) | **-0.37 (to 13.9)** | **-0.48 (to 13.9 from 14.6)** |
| view distance 2 -> 1 (Tefa asked for 2) | -0.22 | -0.25 | -0.10 |
| AO off (diagnosis; Tefa: stays on) | -0.20 | -0.13 | -0.43 |

Nothing at the car park (under 0.1 ms, `n=1`): grass and foliage off, clouds off, reflections off, see-through surfaces at half size,
Nanite coarser, contact shadows, bloom -0.15; and every FINE setting of the two big parts: shadow quality 2, shadow size 512,
shadow distance 0.85, the virtual-shadow ray and sample counts (virtual shadows are off in this game anyway), bounce rays 6,
probes 64, far-probe budget 100, reach half, the scene light's update pace, bounce screen traces -0.12.
Do not use: `r.LumenScene.Radiosity 0` (+1.1 ms SLOWER), `r.Lumen.ScreenProbeGather.IntegrationTileClassification 0` (19.7 ms on the way back).

**Reading it.** There is no single cause and no waste found: at the car park the card is 1.3 to 2 ms short because the bounce
light, the shadows and the fog all cost more in that wide open view than in the streets, and their fine settings give nothing.
The town is only 0.3 to 0.4 ms short, and the coarser fog grid alone (cells 8 -> 10, depth 96 -> 64) takes both town spots to the
headset's pace; indoors is at pace already. So: a whole-game gain is on the table (the fog pair, NOT worn: Tefa found cells 8 fine
and 12 swimming, 10 never worn; depth 64 never worn), and the car park stays about 1 ms short even with it. What is left for the car
park is pixels: the headset picture size (Virtual Desktop's step, or the injector's size), not tried here.
⚠️ The base moved inside the session (car park 15.2 for half an hour, then 15.9 to 16.0 after the last two toggles): comparisons
inside one A/B/A only.

**NOT established:** the fog pair's look when worn; any of this while moving; whether a smaller headset picture is visible to Tefa;
the woods path and the long road after the car park (probably like the car park: `[hypothesis]`).
