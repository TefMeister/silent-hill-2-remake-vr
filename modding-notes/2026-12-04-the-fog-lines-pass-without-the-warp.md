# 2026-12-04 morning: the fog's lines are back because the pass stopped with the warp; b053 runs it without the warp

Session: an ordinary window on the Build PC (claimed as /lm), Opus then Fable, the pretend headset (OpenXR Simulator),
Tefa at work. Build **b053**, installed, unworn.

## What Tefa said (his words)

- 09:2x, worn on b052 before work: "the game ran fine and smooth, but it is noticable the sharpness loss. for now this
  is fine though, what we need to tackle next is the lines in the fog, they need to go somehow"; "fog looked fine too!
  except for the lines in it, is there anything you can do on your own?"
- "is there a way to make the fog thinner, to gain fps and apply the lines fix? and how much does the thickness of
  fog affect things anyway?"
- The film grain idea: "let's try it tonight when i'm back! you can already test it and see if there is any change".
- The buttons: "the button layout kept changing from pressing X to go back or skip cutscenes to right thumb click,
  also run button changed from left thumb click to LG and back" (FAULTS.md, not looked into here).
- The red damage edge (SH2-036): he turned two options off in the game's menu ("it was those ones, i turned them
  off"); the names are still to come.

## The cause `[verified-live 2026-12-04, n=1 real headset log, n=4 simulator starts]`

`deband.cpp` (the fog's contour lines pass, worn 2026-11-22: "lines are gone nearly") was called from one place only:
`warpscale.cpp`'s stand-in for the frame warp's `EvaluateFrameWarp`. b052 parked the warp (`VR_RenderingMethod 0`),
so that call never comes. The 09:22 real-headset log: `deband: ... pass on` at the start and no `pictures smoothed`
line in the whole run. The lines Tefa saw on b052 are the old 8-bit steps with their cure switched off by accident.
**My mistake of 2026-12-03:** the warp was parked without asking what else hung on its call.

## The fix (b053, deband.cpp)

Without the warp the injector hands the picture over like this `[measured, the probe lines, simulator]`:
**one `CopyResource` a frame, on the presenting thread, the whole scene render target (both eyes side by side,
format 90, 2560 x 1400 on the simulator at scale 1.0, 4096 x 2240 at 1.6) into one of three headset pictures in
turn.** It is NOT a `CopyTextureRegion` with a box (that is rendering method 3's way, dossier 23): the first build
stood in `CopyTextureRegion` only and saw nothing but 1720 x 720 menu pictures.

- `deband::on_present()` (new, from the plugin's `on_present`): notes the presenting thread and the scene render
  target's address every frame; once, makes a command list of its own to find the lists' function table and stands
  in slots 16 (`CopyTextureRegion`) and 17 (`CopyResource`).
- A copy whose SOURCE is the scene render target, on that thread: the pass draws the scene into our own picture
  (`scene_pass`), and the real copy is made from OUR picture. The scene render target is never written, so which
  step runs last does not matter: each copy carries its own pass.
- The warp's path (`after_warp`) still works: while it was called within the last 2 s the copy path stands back
  (no double pass in rendering method 3).
- The file `sh2vr_deband.txt` is unchanged (`1 16 1.5 2 0 1` in the profile: Tefa's worn values). `DEBAND_ON` is
  still false in settings.h: the file switches it on. `DEBAND_COPY_PROBE` (settings.h, false) logs the first big
  8-bit copies when a future injector changes the route.

Checked on the simulator `[verified-live 2026-12-04, simulator]`:
- The log: `standing in the command lists' CopyTextureRegion`, then `without the warp: 830 copies from the scene
  smoothed in the last 10 s` (one a frame), n=3 starts, no crash, the game closed by its own quit each time.
- **It reaches the headset's picture:** the test view (5th number 1) shows the contour rings in the fog at the top of
  the simulator's own eye capture; the pass's output view (2) shows them gone. (n=1 pair, one place.)
- **Cost:** 15.94 ms off, 16.06 ms on: **+0.12 ms** at 4096 x 2240 (three rounds off/on, `debandcost.py`). The real
  headset on Ultra has 1.7 times those pixels: about 0.2 ms `[inferred]`.
- NOT checked: the real headset (the three headset pictures there, the look). Tefa's eyes tonight.

## The fog and the frame rate `[measured 2026-12-04, simulator 4096 x 2240, r.ScreenPercentage 75, a street save, n=1 A/B/A each]`

Tables: `dev-archive/recon/2026-12-04-fog-lines/sweep_street.tsv`, `fogthick.tsv`. Base 15.7 to 15.95 ms.

| change | frame time | picture against noise |
| --- | --- | --- |
| the volumetric fog off (`r.VolumetricFog 0`) | **-3.43 ms** | 5.3 x |
| all fog off (`r.Fog 0`) | -3.50 ms | 6.4 x |
| slices in depth 148 -> 96 (`r.VolumetricFog.GridSizeZ`) | **-1.36 ms** | 1.1 x |
| slices 148 -> 64 (the engine's own default) | **-1.98 ms** | 1.3 x |
| cells across the view 8 -> 10 px (`GridPixelSize`; 12 swam for Tefa) | -0.94 ms | 1.2 x |
| `r.Lumen.TranslucencyVolume.Enable 0` (the bounce light on the fog) | -0.46 ms | 6.0 x (changes the fog's light: not offered) |
| `HistoryMissSupersampleCount 1`, `InjectShadowedLightsSeparately 0`, `LightFunction 0`, `TemporalReprojection 0` | 0 | - |
| `r.Tonemapper.GrainQuantization 0`, `r.FilmGrain 1` | 0 | within noise |

- **The fog costs about 3.4 ms of a 16 ms frame in the street, and what costs is how finely it is computed (the
  grid), not how thick it is.** The yard on 2026-12-04 night gave 1.0 ms for 148 -> 96; this street 1.36.
- **Thickness, NOT measured** `[void]`: `SetVolumetricFogExtinctionScale` and `SetFogDensity` on the level's
  `ExponentialHeightFogComponent` (extinction 2.3176, density 0.015, volumetric distance 7000) return without error
  and the value reads 2.318 again 0.7 s later; the picture did not change. Something of the game's holds it
  (the component belongs to `AtmospheresCtrl_C_1`). So the three "thickness" rows of `fogthick.tsv` (-0.02 ms) are
  void, and so is its "distance 45 m" row (the saving in it is the slices alone). By the engine's design a thinner
  fog is the same work per cell `[inferred-static]`: thinning it would cost the look and buy nothing.
- **The film grain** (`r.FilmGrain 1` alone): no change in the picture and no cost; the grain's amount sits on the
  camera's post-process settings, not tried. With the pass running again at 0.12 ms it is not needed; it stays a
  screen effect by name and is Tefa's call.

## For Tefa's eyes (tonight)

1. The fog's lines on b053, the street and the yard: gone as on 2026-11-22? The file's 6th number (smoothing) and
   4th (grain) fine-tune live.
2. Slices 96, then 64, live (`r.VolumetricFog.GridSizeZ`): lines, swim with the head moving, the fog's far end.
3. Cells across the view 10 (between his 8 and the 12 that swam).
4. Virtual Desktop's 10-bit colour option (no cost to the game).

## Mistakes

- The first b053 stood in `CopyTextureRegion` only, on the dossier's reading of rendering method 3; method 0 uses
  `CopyResource`. One extra start to find out.
- The frame-time A/B at the simulator's scale 1.0 said "no cost" (11.2 ms both ways): the simulator was at its own
  cap there. Costs are only read at scale 1.6 with the screen percentage at 75 (16 ms).
- `OpenXR_ResolutionScale` set live through the connector does nothing until the next start; config.txt was edited
  for the 1.6 runs and put back to 1.0 (backup `config.txt.bak-2026-12-04-before-sim-1.6`, compared equal).
- The launcher from its build folder needs `--uevr <the AFW beta 6 folder>` (FAULTS.md); `recon/2026-12-04-fog-lines/
  simstart.ps1` carries it.
