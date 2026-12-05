# 2026-12-05, night: "the right eye brighter, its fog further" is two stale light stores; b059 refreshes them (/lm, Fable, the pretend headset)

Board row SH2-035. Build **b059** = b058 + `lightfresh.cpp`. Installed, unworn. Tefa connected the headset (Virtual
Desktop, Godlike) in case it was needed; it was not used: the pretend headset (OpenXR Simulator) shows the fault.
Scripts, tables and how to repeat every number: `dev-archive/recon/2026-12-05-right-eye/`.

## What Tefa said (his words, 2026-12-04, worn on b057)

"left eye is how the game should look, right eye is brighter and the fog is off as well in the right eye - not off as
in gone, but way further and looks different"; at the town start's bench and map "the bin, the trees behind it, map is
the same in both eyes"; "some puddles are different - the reflection in them, but some fog is fine, some is off".

## 1. It shows on the pretend headset `[verified-live 2026-12-05, simulator, n=3 fresh starts]`

Town start save, both eyes side by side (the simulator's own capture):
- At the map board right after the load: the map, the hands and the bench about half as bright in the right eye
  (27 against 62 of 255), the fog beside it brighter in the right eye.
- 18 m down the road (a tree, a fence, bushes; `spot2.py`): the same fence 48 in the left eye and 88 to 91 in the
  right, the same hand 48 against 101; the fog over the road lighter in the right eye, more puddle shine.
- The prison gun room: both eyes the same within 2 % (the bounce light is off there: `bounce.cpp`).
- The injector drawing each eye in its own frame (`VR_RenderingMethod` 1, one view a frame) gives the LEFT eye's look
  (the fence 52): the left eye is the true one, as Tefa said `[verified-live, n=1]`.

## 2. The pass where the eyes part: the bounce light's two per-eye stores `[verified-live, n=8 cures of 8; the engine's reason inferred]`

With both eyes drawn in one frame (the injector's native stereo, on or off its "stereo fix": the same), each eye has
its own scene record, and with it its OWN copy of two things Lumen's bounce light reads:
1. **the coarse map of what blocks the light** (the global distance field);
2. **the store of far-away light** (Lumen's radiance cache).

After a load or a big jump of the player, one eye's copy is left as it was:
- an eye with a stale blocking map is lit as if nothing stood around it: open-sky light everywhere, brighter, its fog
  brighter (so it reads as further away), puddles showing sky. That was the right eye after every load seen tonight;
- an eye with a stale far-light store is too dark near the ground. That was the left eye after a 240 m jump and back
  (18 against 68), and the right eye's map board right after the load.
- Which eye, and which way, differs from jump to jump (after a 240 m jump along +X and back: the LEFT eye brighter,
  44 to 47 against 39, 3 of 3). Neither heals by itself (watched 14 s; Tefa wore it for a whole session).
- Places with little around to block the light (the board under open sky) differ least: his "the bin, the trees,
  the map the same".

The proof, by refreshing one thing at a time after the 240 m jump (`eyematch.py`'s number: right eye over left eye,
the part both see; 1.0 = agree):

| | right / left | left | right |
| --- | --- | --- | --- |
| after the jump, 14 s waited | 7.65 | 17.8 | 68.5 |
| the far-light store refreshed (`r.Lumen.RadianceCache.ForceFullUpdate 1` for a second) | 1.78 | 41.6 | 70.6 |
| the blocking map rebuilt (`r.AOGlobalDistanceFieldForceFullUpdate 1` for a second) | 1.23 | 40.6 | 52.5 |
| the far-light store once more (it is traced against the map) | **0.98** | 38.4 | 39.0 |

After that the eyes stay level standing still and walking (8 m steps to 40 m: 0.97 to 1.01). What is left between
the eyes at the fence (1.17, 1.32, 0.77 for fence, hand, trunk) is the same as with the bounce light off
(1.11, 1.22, 0.80): each eye's own darker corners and parallax, not the fault.

Why the engine does it `[inferred-static, not read in source]`: the things that changed in the world (new parts
loaded, their distance fields arriving) are handed to the per-eye updates once; one eye's update takes them, the
other's never hears of them. With one view a frame there is one record and nothing to miss.

**Ruled out, each by a live switch with both eyes measured** (`eyes.py`, `spot2.py`; no change in the right/left
number): exposure (both eyes hold the same exposure, read from the two records: `viewstate.py`; each eye does adapt by
itself under the "basic" method, which the game does not use); DLSS on or off, the anti-aliasing method; the fog
(volumetric fog off: the gap stays), its history, its jitter; screen traces, mesh traces, the probes' history, their
filters, importance sampling, the short-range shadowing, the irradiance format, the reflections, radiosity; the sky
light's live capture; the game's own picture materials; the injector's stereo fix and its "same pass" option.
`r.EyeAdaptation.PreExposureOverride` makes the eyes agree but changes the whole picture (the bounce light's
brightness cap bites): not a cure.

**One frame in a capture tool: not got.** PIX refuses a game it did not start; Nsight's capture start left the game
hung with no window (820 MB, twice: once behind its "Steam is running" prompt, once with the prompt off). The live
switches and the two records answered the question instead. FAULTS.md has the line.

## 3. The cure: b059, `lightfresh.cpp` `[verified-live 2026-12-05, simulator: 2 loads of 2, 4 jumps of 4]`

No engine setting stops the stores going stale (six tried from the stale state, `stalecheck.py`). So the plugin
refreshes them itself, both eyes at once: the blocking map rebuilt whole for 2 frames, half a second later the
far-light store for 2 frames. When:
- 2 s and 10 s after the player is there again (a load);
- 1 s and 7 s after the player moved more than 30 m in one frame (a cut, a door to another place, a respawn). The
  first alone was too early: the new place had not finished arriving (0.79 to 0.81, 3 of 3); with the second: 0.97 to
  1.00, 4 of 4;
- 1 s after the bounce light is switched on by place (`bounce.cpp`): its stores start from nothing;
- 1.5 s after a part of the world loads or unloads, at most once in 20 s.
Not while the bounce light is off (indoors): nothing reads the stores there.

Cost `[measured, simulator, 4096 x 2240]`: held on, the map's rebuild costs 10.15 ms a frame and the store's 1.18 ms
(`refresh_cost.tsv`), so one refresh is two frames of about 23 ms instead of 13, then two of about 14. No frame
over 100 ms at any of the 16 refreshes of the last run (the log's `stall:` lines); the steady frame time is as
before (13.3 ms against 13.1 to 13.2). Between refreshes: nothing.
`sh2vr_lightfresh.txt` in the profile, one number, read every second: 0 never, 1 loads and jumps only, 2 also parts
of the world loading (the default). Every refresh is a `lightfresh:` line in the log with its reason.

## NOT established

- **The real headset.** Nothing of b059 is worn. The simulator's eyes are 2048 x 2240 each; the fault and the cure
  are about the world's stores, not the picture's size, so they should carry over `[hypothesis]`.
- **Walking alone.** Whether an eye falls behind while walking through the town with no load, no cut and no part
  loading. 8 m steps did not; a long walk was not made.
- **Whether the two-frame hitch is felt** at a part of the world loading (once in 20 s at most). Mode 1 takes that
  trigger out.
- **The puddles** (the sharp reflection each eye takes from its own picture, row SH2-035's older PD row): not looked
  at. A stale blocking map does change reflections; whether Tefa's puddles are that or the screen part is open.
- The engine's reason (section 2's last paragraph) is inferred from behaviour, not read.

## Seen on the way (board rows or FAULTS lines made)

- **Each eye's picture has darker corners** (a patch near an eye's edge is 10 to 30 % darker than the same thing in
  the other eye's middle, with the bounce light off too). Looks like the game's vignette, per eye. Not checked what it
  is; the screen-effects rule says a vignette is off in VR. `[measured, n=1 place]`
- **`saveswap.py` put the town save over the newest slot and the game still loaded the prison** (twice): Continue
  follows the slot the game last used, not the newest file. Worked only with the town save over every slot.
- **The launcher's `attach` installs first** unless `--no-install` is given (it said "some files were not placed";
  the installed plugin was untouched, checked by hash).
- The left eye's record carries scale 1 for its last picture, the right eye's the true exposure (0.0013)
  (`viewstate.py`, offset 0xD60). Not followed up: DLSS on or off made no difference to the brightness. It may
  belong to the double picture (SH2-017).
- `r.Lumen.ScreenProbeGather.GatherOctahedronResolutionScale 2` makes the whole scene 3.4 times brighter in both
  eyes: never set it.

## Tools left for the next one

`eyematch.py` (one number for "do the eyes agree", anywhere; `walk N METRES`), `stalecheck.py` (the 240 m jump under
a setting), `spot2.py`, `eyes.py`, `series.py` (both eyes over time), `viewstate.py` / `vsrange.py` / `counters.py`
(the two eyes' scene records read raw: found through the local player's ViewStates array at +0xD0).

## Worn the same night (Tefa, b059, the real headset, 2026-12-05 about 02:20 to 02:50) `[reported, n=1 session]`

His answers to the five checks, word for word:
- the same brightness and fog after the load, one eye then the other: "yes";
- after a walk: "played for some time, still good!";
- after a cutscene: "still ok after a cutscene";
- a stutter while walking: "framerate is under 72 so hard to say about stutters";
- the puddles the same in both eyes: "yes - but you said you can make the reflections all the same dark one that
  doesn't have all the detail on them, i would like that please".
And: "magnificent work on the eye fix and the fog looks really good, there are still faint lines to be seen but that
is ok as it is".

So the cure holds in the real headset: after a load, through play, after a cutscene. Still not known: the cost of a
refresh as felt (the frame rate was under 72 on his preset anyway), a place where an eye falls behind.
Done on his word: `r.Lumen.Reflections.ScreenTraces 0` switched on in this PC's `sh2vr_devcvars.txt` (the duller
reflection, the same in both eyes); not yet in the plugin, not yet seen by him.
New asks the same message (board rows): enemy grabs off completely; the game must never take the camera in VR;
vaulting, squeezing through gaps and crawling through openings in first person.

