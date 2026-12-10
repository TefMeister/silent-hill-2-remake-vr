# Bounce-light (Lumen diffuse) cost switches that are in the game's program file and NOT yet measured by us

From: the background reader of the 2026-12-10 live session. Nothing launched; the program file was read from disk
with `dev-archive/recon/2026-12-10b-edge-detail/strs.py` (the coordinator's four patterns, plus `AsyncCompute`,
`^r\.LumenScene\.` and `^r\.Lumen\.TranslucencyVolume` of my own, because the scene-side names do not start with
`r.Lumen.`).

- **Every name below is in the program file** `[measured 2026-12-10, strings of the exe on disk]`.
- **Defaults, what each does, and the expected saving are from my memory of Unreal 5.1, not read in this exe**
  `[reported]` / `[hypothesis]`. Read the live value before each test; if it already holds the "try" value, skip it.
- Subtracted: everything in the two sweep folders' tables, the notes 2026-11-10, 11-13c, 12-03c, 12-04, 12-05, 12-05c,
  12-06, and the coordinator's list of today.
- Keep in mind `[measured 2026-12-06, simulator, armory]`: no quality knob of the gather paid, and the picture's size
  hardly mattered (inner size 58 -> 40 saved 0.72 ms of a 2.57 ms block). So the list starts with the switches that
  attack a FIXED block (work moved off the main queue, the light scene's own upkeep), and the per-pixel ones come last.
- A/B/A each, as usual. Two settings are known to crash and are not here: `r.Lumen.ScreenProbeGather 0`,
  `r.Lumen.IrradianceFieldGather 1`.

## The candidates, most promising first

| # | setting | try | default (memory) | what it does, plainly | what to look for |
| --- | --- | --- | --- | --- | --- |
| 1 | `r.Lumen.DiffuseIndirect.AsyncCompute` | 1 | 0 | runs the bounce light's gathering on the card's second work queue, alongside other drawing, instead of in line. Same picture, less waiting. Needs `r.RDG.AsyncCompute` 1 and `r.D3D12.AllowAsyncCompute` 1 (read both first) | nothing should change in the picture. ⚠️ A hang, a black eye or a crash under the injector is possible: first test alone, game state disposable |
| 2 | `r.LumenScene.Lighting.AsyncCompute` (and `r.Lumen.Reflections.AsyncCompute`) | 1 | 1 / 0 | the same for the light scene's own lighting update and for reflections. If the first reads 0 here, that is a find | as 1 |
| 3 | `r.LumenScene.SurfaceCache.Feedback` | 0 | 1 | stops the per-frame "which surfaces were looked at" read-back that decides how sharp each stored surface is kept | stored surfaces stop sharpening as James walks up to them: the bounce light and the dull puddle reflections of near walls a little blurrier; watch after walking 20 m to a new place |
| 4 | `r.LumenScene.Lighting.Feedback` | 0 | 1 | stops the read-back that decides which stored surfaces get their light refreshed first | a lamp switching, the flashlight sweeping: the bounce may catch up later |
| 5 | `r.LumenScene.DirectLighting.OffscreenShadowing.TraceMeshSDFs` | 0 | 1 | shadows for the stored surfaces are traced against the coarse block copy of the world only, not each object's fine one | light leaking through thin walls and doors into the bounce (a glow in a dark room next to a lit one) |
| 6 | `r.LumenScene.DirectLighting.MaxLightsPerTile` | 4 | 8 | at most 4 lamps light each patch of the stored surfaces. The prison has 59 lights within 40 m `[measured 2026-12-04]`, so this may bite there | patches of bounce light missing or flickering in rooms with many lamps; square tiles in the bounce |
| 7 | `r.LumenScene.SurfaceCache.CardCaptureFactor` (or `...CardCapturesPerFrame`) | 16 (or 100) | 64 (300) | fewer surfaces re-photographed into the store each frame. Costs only while moving or when things come into range | measure while WALKING, not standing: bounce light arriving late or popping when entering a new area |
| 8 | `r.Lumen.ScreenProbeGather.ImportanceSample` | 0 | 1 | skips the three steps that aim each probe's rays where the light is; rays go out evenly instead | more grain / slow boiling in the bounce light in dark corners with one small bright source (a lamp, a window) |
| 9 | `r.Lumen.ScreenProbeGather.StochasticInterpolation` | 1 (read first) | 0 or 1, not sure | each pixel reads one nearby probe picked at random instead of blending four; cheaper per pixel, per eye | fine grain in the bounce on flat walls; DLSS may hide it or may smear it |
| 10 | `r.Lumen.ScreenProbeGather.MaxRoughnessToEvaluateRoughSpecular` | 0.4 | 0.8 | matt surfaces rougher than this get no soft shine from the probes (reflections already stop at 0.4 here). Per pixel, per eye | half-matt things (damp plaster, painted metal, leather) a little flatter and darker at grazing angles |
| 11 | `r.Lumen.ScreenProbeGather.AdaptiveProbeAllocationFraction` (or `...AdaptiveProbeMinDownsampleFactor`) | 0 (or 16) | 0.5 (4) | no extra probes are placed at edges and thin things between the regular ones (we already run the regular grid at 32) | light bleeding around thin things: fences, railings, James's hands and gun against a far wall; blotches at edges |
| 12 | `r.Lumen.TranslucencyVolume.TracingOctahedronResolution` | 2 | 3 | the bounce light that LIGHTS THE FOG sends 4 rays a cell instead of 9. The fog keeps its light (unlike `Enable 0`, which is not offered) | the fog is Tefa's: look for patchy or slowly pulsing fog brightness, especially around street lamps and the flashlight's beam. Also try `r.Lumen.TranslucencyVolume.SpatialFilter.NumPasses` 1 the same way |

## Read once, not candidates (each should read 0; a 1 would be a free win)

`r.LumenScene.UploadEveryFrame`, `r.LumenScene.SurfaceCache.RecaptureEveryFrame`,
`r.Lumen.RadianceCache.ForceFullUpdate`, `r.LumenScene.Lighting.ForceLightingUpdate`,
`r.Lumen.ScreenProbeGather.ReferenceMode`, `r.Lumen.ScreenProbeGather.Temporal.ClearHistoryEveryFrame`.
And `r.LumenScene.DirectLighting.ReuseShadowMaps` should read 1.

## Looked at and left out, with why

- `r.Lumen.ScreenProbeGather.Temporal 0` (the per-pixel smoothing over time off): would save a full-size pass per
  eye, but the bounce light then boils visibly. Only if Tefa wants to see it once.
- The radiance-cache family (`...RadianceCache.NumClipmaps`, `GridResolution`, `r.Lumen.RadianceCache.*Distance*`):
  the whole cache off saved 0.17 ms `[measured 2026-12-06]`, so nothing inside it can save more.
- The mesh-distance-field family (`r.Lumen.DiffuseIndirect.MeshSDF.*`, `CullGrid*`, `r.Lumen.TraceMeshSDFs.TraceDistance`,
  `r.Lumen.MaxConeSteps`): mesh tracing off saved 0.00 `[measured 2026-12-06]`.
- Screen-trace detail (`...ScreenTraces.HZBTraversal.*`): screen traces off saved nothing `[measured 2026-12-06]`.
- `r.DistanceFields.*`, `r.AOGlobalDF*`: memory and build-time sizes, and the far-clipmap layout; the whole blocking
  map off moved 0.27 ms `[measured, sweep table]` and Lumen needs it.
- `r.LumenScene.Radiosity.*` (probe resolution, filters): radiosity off saved 0.10 to 0.31 ms `[measured]`.
- `r.Lumen.ScreenProbeGather.GatherOctahedronResolutionScale`: breaks the brightness `[measured 2026-12-05]`.
- `r.Lumen.ScreenProbeGather.ShortRangeAO`, `r.Lumen.SceneLighting.*`, `r.Lumen.ProbeHierarchy.*` (beyond one debug
  name): not in this program file by those names `[measured 2026-12-10]`.

## Not established

- Any default or saving above: memory and guesswork until read and measured live.
- Whether the card's second work queue is usable at all under the injector (1 and 2).
