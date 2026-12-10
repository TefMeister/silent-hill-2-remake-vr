# The armory frame is held by one processor thread (the RHI thread): what we knew, and which switches could lighten it

From: the background reader of the 2026-12-10 live session. Nothing launched. Read: our notes and dossier, the
board (read only), the game's program file on disk with `strs.py`, and the game's packed files searched BY NAME
only (nothing extracted). The coordinator's measurement of today (b078, pretend headset, armory, n=1 run) is taken
as given.

Tags: `[measured]` = a note's own number or today's strings search; `[reported]` = my memory of Unreal 5.1, not
read in this exe; `[hypothesis]` = a guess.

## 1. What our notes already know

| date | where | what was found | status |
| --- | --- | --- | --- |
| 2026-10-23 | note `performance-baseline`, the board's lines 41 and 249 | armory, 30 % size: frame about 20 ms with the card at 9 to 10 ms; `stat unit` game thread 18 to 20, RHI thread 17 to 19. "The processor is the wall." Lua scripts off: only 1 ms. `r.GTSyncType` nothing. Detailed stat groups are stripped from this build; only `stat unit` works `[measured, n=4]` | the 20 ms was later explained (next row) |
| 2026-11-05 | notes `optimiser-step-1` / `step-2`, dossier 6 | per-thread time: render thread 11 to 13 ms a frame, game thread 6 to 9, "nothing maxed" (the scene drifted). Then stack samples (`waitstacks.py`): **7 ms of every frame was our own connector dll** rewriting a file six times a frame, four on the game thread and two on the RHI / present thread under one lock. Connector out: 19 -> 13.0 ms; `VR_SynchronizationMode` 0: 11.2 ms = the simulator's 90 a second cap `[measured, A/B/A, n=2]` | closed as "the floor was the connector". The simulator costs about 1.1 ms itself on that thread (its preview paint, the `StretchDIBits` 4 to 5 %) |
| 2026-11-10 | note `optimiser-step-3` | "about 12 to 13 ms does not shrink with the size at all (shadows, the fog's grid, Lumen's scene, geometry)"; all shadows off 1.4 to 3.8 ms `[measured, n=1]` | read then as card work that ignores size. **Today's thread sample says it is the RHI thread** |
| 2026-12-04 | note `2026-12-03c` | 55 settings swept, 50 moved under 0.25 ms; `r.LightMaxDrawDistanceScale` 3 costs 0.47 ms in the gun room, 0.05 switches the room's lamps off `[measured]` | the only measured proof that the NUMBER of lamps costs time |
| 2026-12-06 | note `2026-12-06` | the bounce light is "a fixed block that does not shrink with its quality or the picture's size"; inner size 58 -> 40 saved 0.72 ms `[measured, n=1]` | same picture as today |

- **Left open on the board** (line 249, `[FLAT]`): the same armory spot flat, with no UEVR: how much of the floor is
  the game itself. Never run.
- **A draw-call count was never taken.** No note holds one; the stat groups that would print it are stripped.
- ⚠️ **Every sweep so far was read while the card was the limit or with the connector's 7 ms in the frame.** A switch
  that only cuts draw commands could not show there. "Within noise" for view distance, HZB occlusion, decals, shadow
  radius and small shadow casters is therefore NOT proof for today's case; they are worth one more reading at inner
  size 30 to 58 in the armory `[hypothesis]`.
- Worth one check today: that the connector in the profile is the fixed one (2026-11-05: the 1.0.0 breadcrumb
  writes sat on exactly this thread). Today's sample found no such share, so probably yes.

## 2. Switches present in the program file `[measured 2026-12-10, strings]`

All the coordinator's patterns were run (237 names). The ones that matter here are in section 3; also present and
worth a READ (expected value in brackets, `[reported]`): `r.RHICmdBypass` (0), `r.RHIThread.Enable`,
`r.RHICmdFlushRenderThreadTasks` and its five per-pass forms (0), `r.RHICmdMergeSmallDeferredContexts` (1),
`r.RHICmdMinCmdlistForParallelSubmit` (1), `r.Shadow.ForceSerialSingleRenderPass` (0), `r.RDG.MergeRenderPasses` (1),
`r.RDG.CullPasses` (1), `r.RDG.ParallelExecute.PassMin` / `PassMax`, `r.GPUScene.UploadEveryFrame` (0),
`r.MeshDrawCommands.ParallelPassSetup` (1), `r.ParallelInitViews`, `r.D3D12.BreadCrumbs`, `r.D3D12.NvAfterMath`,
`r.D3D12.DRED`. A wrong value in the first group would by itself explain a serial RHI thread.
**Not in the program file:** any `r.D3D12.` descriptor-heap or command-batching knob, any `r.Visibility.*`, any
`r.Shadow.MaxNum...Lights` cap.

## 3. Up to 12 to try, most promising first

Defaults and meanings `[reported]`; savings `[hypothesis]`. Measure at inner size 58 or lower, armory, A/B/A, and
watch the RHI thread's busy share as well as the frame.

| # | setting | try | does, plainly | look for |
| --- | --- | --- | --- | --- |
| 1 | `r.Shadow.WholeSceneShadowCacheMb` | read; then 512 or 1024 | the store for lamps' kept shadow pictures. If it is too small for a room with many lamps, shadows that could be kept are redrawn every frame | nothing in the picture; more card memory |
| 2 | `r.Shadow.CachedShadowsCastFromMovablePrimitives` | 0 | for every lamp with a kept shadow picture, the moving things (James, enemies, doors) are redrawn into a copy every frame. Off = that second pass per lamp is gone | James and enemies cast no shadow from fixed room lamps. The flashlight moves, so it is never kept and should be unaffected: check |
| 3 | `r.Shadow.MaxNumPointShadowCacheUpdatesPerFrame`, `r.Shadow.MaxNumSpotShadowCacheUpdatesPerFrame` | 1 each (default -1 = no limit) | at most one lamp's kept shadow picture is rebuilt per frame | a lamp's shadow appearing a few frames late when entering a room |
| 4 | `r.Shadow.FadeResolution` / `r.Shadow.MinResolution` | 128 / 64 (default 64 / 32) | a lamp whose shadow would be small on screen (far, or a small lamp) casts none: fewer shadow passes and fewer light draws | far lamps' shadows fading out earlier; light through thin far things |
| 5 | `r.Shadow.RadiusThreshold` | 0.06 (read first; the game sets it by quality) | small objects stop casting shadows: fewer draws in every shadow pass | small props (bottles, handles) without shadows |
| 6 | `r.Shadow.PerObject` 0, `r.Shadow.Preshadows` 0 | 0 | the separate small shadow passes made per moving object per lamp | James's and enemies' shadows from some lamps gone or changed |
| 7 | `r.ParallelShadowsNonWholeScene` | 1 (is 0) | lets those per-object shadow passes be recorded on helper threads | nothing; a crash would be new |
| 8 | `r.RHICmdMinDrawsPerParallelCmdList` / `r.RHICmdWidth` | 16 / 12 or 16 (are 64 / 8) | more, smaller command lists turned into card calls on helper threads instead of the one thread | nothing in the picture; it can also get slower: A/B/A |
| 9 | `r.Nanite.MaterialVisibility` | 1 (default 0) | skips the per-material drawing step for materials not on screen (each material of the detailed meshes is its own draw) | a surface missing or black for a frame when turning fast |
| 10 | `r.HZBOcclusion` | 1 (is 0; swept 2026-12-04 while the card was the limit) | hidden-object tests done in one card step instead of one small query draw per object | objects popping in late behind doors and corners |
| 11 | `r.Decal.FadeScreenSizeMult` | 2 or 3 (default 1) | small or far stains and marks are dropped sooner; each is a draw | wall and floor marks fading out nearer than before |
| 12 | `r.LightMaxDrawDistanceScale` | 0.7 (3 was measured: +0.47 ms) | lamps switch off nearer; each lamp is several draws plus its shadow | ⚠️ the opposite of the "lamp pops in" cure of 2026-12-04; only to prove how much a lamp costs |

Also, not a switch: `r.D3D12.BreadCrumbs`, `r.D3D12.NvAfterMath`, `r.D3D12.DRED` add a little bookkeeping to every
command on this thread when on. They are start-up only. Read them; if any is 1, one start with it off.
`r.ViewDistanceScale` 0.6 (swept card-limited) is the plain test of "fewer objects = shorter RHI thread".

## 3b. Instanced stereo: no

- `vr.InstancedStereo` reads 0, and it is a start-up, cook-time setting: the game's shaders must have been built
  with the stereo form of every vertex program `[reported]`.
- Evidence looked for: the names `InstancedStereo`, `vr.InstancedStereo`, `MobileMultiView`,
  `bSupportsInstancedStereo` occur **0 times** in the main pak, its table of contents and the global shader
  container `[measured 2026-12-10, by name only]`. The settings files inside the pak may be compressed, so this is
  weak; but a flat game has no reason to ship those shader forms, and there is no sign that it does.
- The strings in the program file (`INSTANCED_STEREO`, `GeneratedInstancedStereo.ush`, `NANITE_MATERIAL_MULTIVIEW`)
  are the engine's own generic code, present in every Unreal 5.1 game.
- It would not help today's case anyway: under the frame warp one eye is drawn a frame, and the 12.2 ms is one view.
- **Verdict: cannot be switched on in this shipped game** `[reported + weak measurement]`.

## 4. How many shadow-casting lamps

- The only count on record: **59 lights within 40 m of the gun room spot, 57 with a designer's draw distance** (booth
  RectLights 5 to 7 m, ceiling lamps 10 to 15 m, chandeliers 7 m) `[measured 2026-12-04, the connector]`.
  **How many of them cast shadows was not recorded.** One connector read answers it: `CastShadows` and `Mobility` per
  light component within 40 m.
- All shadows off saves 1.8 ms today; the flashlight's own shadows were 1.2 ms `[measured 2026-12-03, A/B/A, n=2]`
  and are already off by Tefa's word. So the room lamps' shadows are worth roughly the remaining 0.6 to 1.8 ms.
- **A cap on the number of shadow-casting local lights: none in 5.1 without virtual shadow maps** `[reported]`, and
  no such name is in the program file `[measured]`. What exists: rows 1 to 4 above (keep them between frames, limit
  the rebuilds, drop the small ones).
- **Keeping local-light shadow pictures between frames: yes, it exists and is on** (`r.Shadow.CacheWholeSceneShadows`
  1): it works for lamps that do not move, for the things that do not move; rows 1 to 3 are its knobs.
- Ours to build if the count is high: the plugin switching `CastShadows` off on all but the nearest few lamps (the
  same call `torch.cpp` already makes for the flashlight).

## Not established

- Any default or saving in section 3. Whether the armory's lamps are of the kind whose shadows can be kept.
- What share of the 12.2 ms is draws, what is light and shadow passes, what is the bounce light's many small steps.
- The flat, no-UEVR reading of the same spot (the board's open row): it would say how much of this is the injector.
