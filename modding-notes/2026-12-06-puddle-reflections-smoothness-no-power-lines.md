# 2026-12-06: the puddles' dull reflection: shapes can be sharpened, the power lines cannot be added

Tefa: *"the puddles we have settled on to have the low quality dark shapes, can you fine tune these shapes to still
reflect the buildings own colour and make it so power lines show up in them?"*. Build PC, Opus, b062 installed, the
pretend headset (OpenXR Simulator), the town start save, James moved by the connector. Nothing changed in the build.
Scripts and pictures: `dev-archive/recon/2026-12-06-puddles/` (`ab.py`: one setting at a time, a picture with it, put
back; `sheet2.jpg` the road puddle by the hydrant, SmoothBias 0 / 0.25 / 0.5 / 0.75 / 1; `sheet3.jpg` the road under
the power lines).

The game's values there: `r.Lumen.Reflections.ScreenTraces 0` (ours, the dull same-in-both-eyes reflection),
`r.Lumen.TraceMeshSDFs 1`, `DownsampleFactor 2`, `RadianceCache 1`, `SmoothBias 0`, `MaxRoughnessToTrace 0.4`,
surface cache `AtlasSize 2048`, `CardMaxResolution 512`. `r.LumenScene.SurfaceCache.CardTexelDensityScale` does not
exist in this engine version.

## What each did to the puddle (left eye, the same view, `[measured 2026-12-06, simulator, n=1 each]`)

- **`r.Lumen.Reflections.SmoothBias`** (treats shiny surfaces as smoother): the one that matters. 0.25 a little
  clearer; **0.5: the trees and the pole across the road stand in the puddle as clear shapes**, the same in both eyes;
  0.75 and 1 turn the whole road into a mirror. Side effect from 0.5 up: the damp asphalt and the wet pavement
  patches between the puddles get a lighter sheen too (the whole road looks wetter).
- `DownsampleFactor 1` (reflections at full size): slightly crisper edges on top of SmoothBias 0.5, small.
- `RadianceCache 0`, surface cache `CardMaxResolution 1024` + `AtlasSize 4096`: no visible change.
- `ScreenTraces 1` (the per-eye kind, as a reference): no power lines in the puddle either in these views.

## The power lines: no `[measured 2026-12-06, simulator, n=2 spots]`

Wires hang right over the wet road at the start (seen in the sky in every picture). None of the settings, the
per-eye screen reflections included, put them in a puddle. The dull reflection is traced against a coarse block copy
of the world, in which a wire is too thin to exist; the screen kind can only show a wire that is on screen at the
same moment. Only ray-traced reflections would (+2.05 ms, off by Tefa's rule of 2026-11-22).

## The buildings' colour: not judged

No building stands near a puddle at the start; the reflected trees came out the dark grey-green the trees themselves
are in the fog. A street with buildings near a puddle is needed, and Tefa's eyes.

## Cost: not known

The simulator sat at its own 90 Hz ceiling (11.2 ms) with every setting, so it says nothing. SmoothBias makes more
of the road get a traced reflection, so some cost is expected; to be read in the headset (the plugin's `alive:` line).

## Next

A live A/B in the headset: `r.Lumen.Reflections.SmoothBias 0.5` (then 0.35 if the road looks too wet), with and
without `r.Lumen.Reflections.DownsampleFactor 1`, by a puddle in a street with buildings, Tefa judging the look and
the frame time. If he keeps it: a row in `tuning.cpp`.

## The armory with the bounce light ON (Tefa's ask, 19:10)

b062 as installed, this PC's dev values (fog slices 96, DLSS Balanced 58 %), the pretend headset at 2048 x 2240 an
eye (`OpenXR_ResolutionScale` 1.6 for the run; Medium is 2112 x 2304), the prison armory (save slot 3 through
`saveswap.py`), `sh2vr_bounce.txt` 0 so `r.Lumen.DiffuseIndirect.Allow` read 1. Head still, 20 s a direction
`[measured 2026-12-06, simulator, n=1]`:

| | yaw 0 | 90 | 180 | -90 | all |
| --- | --- | --- | --- | --- | --- |
| bounce ON | 13.7 ms | 13.6 | 14.3 | 14.8 | **14.1 ms, 71 fps** |
| bounce OFF (the plugin's own choice here) | 11.2 (the simulator's 90 Hz ceiling) | | | 12.2 | |

The simulator read about 10 % kinder than the real headset on 2026-12-03, so the headset is probably about 15.5 ms,
around 64 fps, with the bounce light on in the armory. The bounce light costs about 2.5 to 3 ms there. Everything put
back after the run (config size 1.0, `sh2vr_bounce.txt` 1, the saves by hash).

## The bounce light cheaper, kept on everywhere? No quality setting pays (Tefa's ask, 19:40)

Tefa: *"i want the bounce light on everywhere, for the game to look the same across the board... is there a way to
reduce the quality of the bounce light?"*. The armory, bounce forced on, the same setup as above, A/B/A 16 s each at
yaw -90 (and 180 for the first three) `[measured 2026-12-06, simulator, n=1 each]` (`aba.py`). Saved, in ms:
ScreenProbeGather.ScreenTraces 0: -0.08 / +0.07 (the 1.8 ms of 2026-12-03 does not hold); TracingOctahedronResolution 6:
0.05; both: 0.10 / 0.17; DownsampleFactor 64 (on top of our 32): -0.08; ScreenProbeGather.TraceMeshSDFs 0: 0.00;
Lumen.TraceMeshSDFs 0: -0.02; SpatialFilterNumPasses 1: 0.01; LumenScene.Radiosity 0: 0.10; Radiosity.ProbeSpacing 16:
0.02; ScreenProbeGather.RadianceCache 0: 0.17; GlobalSDF.Resolution 128: 0.05; TranslucencyVolume.Enable 0 (lights the
fog: not offered): 0.32; SurfaceCache.AtlasSize 1024: -1.03 (worse). **DiffuseIndirect.Allow 0: 2.57.**
The card was 91 % busy with it on, 88 % off; r.ScreenPercentage 58 -> 40 saved only 0.72. So the bounce light's cost is
a fixed block that does not shrink with its quality or the picture's size, done once per eye (each eye keeps its own
Lumen stores, 2026-12-05). `[hypothesis]` One store shared by both eyes (SH2-035's cure) might halve that block too.
