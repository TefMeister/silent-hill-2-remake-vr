# 2026-12-10c: the armory's frame is limited by ONE processor thread, not the card; two savings of about 1 ms found; edge detail closed (/lm, Fable, the pretend headset)

Tefa, 2026-12-10, on the morning's /pd write-up: "6 lets try it" (the edge-detail byte, SH2-047), "10 is there
anything you can do to set it up already?" (the cheaper bounce light for his judging at home), and on the warp
for the still world only: "if it is doable we need to figure this out, not Puredark".
Build **b078**, unchanged (checked by `builds.py which` before and after). Two starts: the prison armory (save
slot 3), then the town start (slot 0). Pretend headset 2048 x 2240 an eye. Raw output of every batch:
`dev-archive/recon/2026-12-10c-rhi-thread/results-2026-12-10.txt`; the reader's three reports are beside it.
Written into the game this run, all put back: one byte at image + 0x393D01D (75 -> EB -> 75) and console settings.

## 1. Edge detail (SH2-047): it switches on, and it wins nothing. CLOSED `[measured 2026-12-10, simulator]`

- Lock on (as shipped), `vr.VRS.HMDFixedFoveationLevel` 0 / 4 / 0: 14.90 / 14.93 / 14.97 ms: nothing, as on
  2026-11-10 and 11-13.
- The byte written (the connector's pattern write, one match; the game ran on): level 4: 14.93 / 15.07 / 14.93 and
  14.93 / 15.10; level 2: 15.23 between 15.83 and 14.90 (the 15.83 is a stray). So **on it is 0.13 to 0.17 ms
  SLOWER** (n=2), not faster: making the edge picture costs more than it saves.
- It did switch on: the left edge of the eye picture lost sharpness (mean step between neighbouring pixels 0.87 ->
  0.78, twice) and the centre did not (1.57 -> 1.52 / 1.56); with the lock on the edge stayed 0.87.
- So the /pd reading was right on both counts: the gate is that one jump, and the feature reaches too little of
  the frame. Byte put back, level 0. Nothing to build.

## 2. The bounce light: no cheaper version exists `[measured 2026-12-10, simulator, armory, r.ScreenPercentage 75, n=1 each]`

Whole bounce light off: 13.8 -> 11.8 ms (-2.0; the picture 27 x noise: not a proposal). Probes at 32 are already
in the build. Everything else, 20 switches in three batches (list and numbers in the results file): **within 0.3 ms,
most within 0.2**, which is the drift of the base itself (13.6 to 13.9): screen traces off (+0.6, slower), rays
6x6, probes 64, no extra probes at edges, importance sampling off, the surface-cache and lighting feedback off,
lights per tile 4, card captures 16, rough specular 0.4 (picture 5.6 x noise), the fog's bounce at 4 rays and one
filter pass (-0.3), stochastic interpolation, the temporal filter off, and the bounce light and reflections on the
card's second work queue (`...AsyncCompute` 1: 0.0, no crash). This repeats 2026-12-06 ("a fixed block").
**There is no flip list to hand Tefa for the bounce light: nothing found saves time.** Section 3 says why.

## 3. THE FIND: at the armory the frame is limited by the RHI thread `[measured 2026-12-10, simulator, n=1 run]`

- **The picture's inner size does not matter there:** `r.ScreenPercentage` 30 / 40 / 58 / 66 / 75 / 87 = 13.40 /
  13.40 / 13.5-13.7 / 13.57 / 13.7-13.8 / 13.95 ms; only 100 moves it (14.9). A quarter of the pixels, the same frame.
- **The card is not full:** 125 to 136 W, 79 to 92 % (its "per cent" misleads; the watts do not).
- **One thread is:** `threads2.ps1` (8 s): thread A 95.5 % busy = 12.2 ms of processor time in a 13.7 ms frame;
  thread B 71.5 % (9.2 ms); thread C 54 % (6.9 ms). `waitstacks.py` names them by their waiting share: GameThread
  waits 41 %, RenderThread 0 waits 33 %, **RHIThread waits 5 %**: A is the RHI thread, the one that turns the
  frame's drawing commands into calls to the card's driver. Its time is spread thin over the game's own command
  code, D3D12Core and the NVIDIA driver (no single hot spot over 2 %); 4.6 % is the simulator's preview window
  (StretchDIBits), which a real headset does not have.
- **More things drawn = a longer frame, whatever the card thinks of them:** `r.AllowOcclusionQueries` 0 (hidden
  objects drawn too): +2.5 ms. `r.HZBOcclusion` 1: +4.4 ms. `r.LightMaxDrawDistanceScale` 3 -> 0.7 (fewer lamps
  lit): -1.0 ms. All shadows off: -1.8 ms. Every pass switched off gave 0.2 to 0.6 ms however light it is for the
  card (bloom 0.4, tonemapper 0.3).
- What it explains in our own history: "about 12 to 13 ms does not shrink with the size at all" (2026-11-10, read
  then as card work), "the inner size buys little now" (11-13), "Ultra -> High buys about 0.5 ms" (12-05), the
  bounce light as "a fixed block" (12-06), and why DLSS Performance never reached 72 here. The 2026-10-23 `stat
  unit` reading (RHI thread 17-19 ms at 30 % size) said it first; the connector's 7 ms wait (11-05) hid it.
- **Weaker than it reads:** one spot (the armory is the heaviest known), the pretend headset, one run. The town
  start is NOT like this (section 5). On the real headset at 2688 x 2880 or more the card carries more, so there
  the two limits may sit close together; a thread sample during a worn run would say. A count of draw commands
  was never taken (no stat groups in this build).

## 4. Two savings that are real, both about 1 ms at the armory `[measured 2026-12-10, simulator]`

| Switch | Frame | What it is | For Tefa's eyes |
| --- | --- | --- | --- |
| `r.Shadow.CachedShadowsCastFromMovablePrimitives` 0 (is 1) | **-1.1, -1.03, -0.90 ms** (n=3, A/B/A) | fixed lamps keep a stored shadow picture of the still world; with 1 every lamp ALSO redraws, each frame, the shadows of things that move. 0 drops that second pass | things that move (James's hands and gun, enemies, swinging doors) cast no shadow from FIXED lamps; the flashlight's own shadows are off already, the still world's shadows stay. In a still picture of the armory nothing in the room changed (`armoryMov_compare.jpg`) |
| the same + `r.Shadow.RadiusThreshold` 0.1 + `r.Shadow.PerObject` 0 + `r.Nanite.MaterialVisibility` 1 | **-1.25, -1.25 ms** (n=2): 13.5 -> 12.3 ms, 74 -> 81 a second | small things cast no shadow at twice the size as now; no per-object shadow pass; off-screen materials skipped | small props without shadows; James's shadow from some lamps; a surface black for a frame on a fast turn |
| `r.LightMaxDrawDistanceScale` 3 -> 0.7 | -1.0 ms (n=1; +0.47 for 1 -> 3 on 2026-12-04) | OUR OWN setting: the lamp-pop cure lights lamps three times as far as the game would | not a proposal as 0.7 (lamps popping is what Tefa hates); a value between (1.5, 2) was not measured |

Alone and within the drift (not worth a line each): shadow radius 0.06 (-0.2) and 0.1 (-0.3), per-object off (-0.2),
Nanite material visibility (-0.2), the shadow store at 1024 MB (+0.1), one cached-shadow rebuild a frame (+0.2),
fade / minimum resolution doubled (+0.3), view distance 0.6 (0.0), decals fading sooner (0.0), the parallel
command-list settings (16 draws a list +0.2, width 16 -0.1, non-whole-scene shadows in parallel +0.3, RDG parallel
execute off -0.2), round-robin occlusion (+0.2).

**The flip list for Tefa at home** (worn, the armory, a spot with an enemy; each line goes into the game's console
through the connector while he looks; nothing is in the build):
1. `r.Shadow.CachedShadowsCastFromMovablePrimitives 0` / `1`
2. then, kept at 0: `r.Shadow.RadiusThreshold 0.1` / `0.04`, `r.Shadow.PerObject 0` / `1`,
   `r.Nanite.MaterialVisibility 1` / `0`
3. `r.LightMaxDrawDistanceScale 2`, then `1.5`, against `3`: at which value lamps start to pop for him.

## 5. The town start: nothing usable, and James died `[measured 2026-12-10, simulator]`

- Before anything went wrong: 11.1 ms (the simulator's 90 Hz cap) at 40, 58 and 75 %, 12.5 ms at 100 %; game thread
  4.7 ms and the next thread 2.5 ms a frame. So the town start is light on the processor and limited by the card,
  the opposite of the armory. (The street further on, where Tefa had 60 to 71, was not reached.)
- During the batch at 110 % the mod's log shows `watch: health 100 -> 82 -> 64 -> 46 -> 28 -> 10 -> 0` from 11:13:30
  to 11:13:53, 18 at a time every 4 to 6 s. **James was killed while standing still at the town start.** Every number
  of that batch is thrown away (the brightness column jumps between 5 and 30: the death screen). What hit him is NOT
  known: no object named LyingFigure, Mannequin or EnemyCharacter was found a minute later; KNOWN.md says the town
  start has no enemies. Not caused by a setting, as far as I can tell: the first four switches of the batch were
  already back at their values.
- Tefa asked during the run: "did state o matic show that player died?" It did not: asked ten seconds after the
  death it said "menu or loading screen ... a little of the picture moves". It has no "died" verdict; the plugin's
  own `watch: health` line is what knew. (FAULTS.md; KNOWN.md tool idea.) And I had not asked it at all before that:
  the batches ran on the heartbeat alone.

## 6. The run itself

- Both closes: the window's own close (`closegame.ps1`), "game closed by its own quit", the process gone within
  seconds; the live checker booked both as "crashed" (the first with 0xC0000005 after 2457 s). The saves were put
  back the same by hash both times. The known crash at exit in VR; no crash reporter box was left.
- The live checker's first line said the Collector had no card after 30 s, then "working now" 16 s later.
- The reader (one background helper, three jobs): the still-world warp study, the untested bounce-light switches,
  the RHI-thread reading of our notes and the exe. Its lists gave section 2's second batch and section 4's finds.

## 7. The still world warped, moving things fresh (SH2-001): Tefa's word and the reader's study

Tefa: "if it is doable we need to figure this out, not Puredark". The reader's report
(`dev-archive/recon/2026-12-10c-rhi-thread/reader-still-world-warp-feasibility.md`), from our notes only (no local
copy of the warp's source exists; nothing run): **doable with named risks, without changing PureDark's file**
`[hypothesis built on measured pieces]`: we can already tell the warp what counts as moving (b048) and repaint
pixels after it in both eyes (b042 / b044). Design: tell the warp NOTHING moves, then put the movers on top
ourselves, either carried from the drawn eye (cheap, but a pasted mover felt "framey" to Tefa in b044 and the cause
was never found) or really drawn a second time by an engine capture (true, cost unknown, fog is the hard part).
Its smallest first experiments are in the report (the cost of a movers-only capture; the "nothing moves" floor
with the scoring rig of 2026-12-03). And the cheapest of all was never done: **b049 worn once** (its what-moves
picture has only ever been scored on the pretend headset).

One thing today adds: under the warp only ONE eye is drawn a frame, so the RHI thread's work per frame roughly
halves too. At a spot like the armory, where the processor is the limit, the warp is the only lever found that
attacks that limit at its root `[inferred]`.

## 8. NOT established

- That the real headset is limited by the same thread at the armory, and where else in the game that holds.
- What the movable-things shadows look like when they are gone, with an enemy in a lit room (Tefa's eyes).
- How many of the armory's 59 lamps cast shadows, and how many drawing commands a frame is.
- What killed James at the town start.
- Anything about the street's frame rate.
