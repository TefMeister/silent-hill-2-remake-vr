# Reader, 2026-12-10: switching lamp shadows by distance (for the shadowlamps module)

Background reader of the live /lm session; nothing launched or attached. Read notes 2026-12-10c/d, the RHI reader report,
`results-2026-12-10.txt`, dossier, old UEVR logs, `tuning.cpp`, `torch.cpp`; strings in the exe via `strs.py`.
Tags: `[measured]` = our files / today's strings search; `[reported]` = my memory of UE 5.0/5.1 source, NOT read in
this exe; `[inferred]` = reasoned from measured numbers.

## 1. What SetCastShadows does to a lamp's kept shadow picture
- Shadows are the CLASSIC kind, not virtual: `r.Shadow.Virtual.Enable` read 0 on 2026-10-23 and 2026-11-13, and
  setting it 0 today changed nothing `[measured]`. So each shadowed lamp has its own picture (a cube for point lamps),
  kept by `r.Shadow.CacheWholeSceneShadows 1` (set in our UEVR `user_script.txt`), store 150 MB `[measured]`.
- `SetCastShadows` (like almost every light setter) marks render state dirty: at frame end the lamp is deleted and
  re-added, and its kept picture is thrown away with it `[reported]`. Turning shadows back on redraws every still caster
  in its radius that frame: **a one-frame spike per lamp, on the RHI thread** `[reported]`. Static lamps ignore the call.
- `r.Shadow.MaxNum{Point,Spot}ShadowCacheUpdatesPerFrame 1` measured +0.2 (nothing), and I recall it limits only
  size-change rebuilds `[reported, unsure]`. Stagger in the module: at most ONE lamp back on per frame, a margin
  (switch only when a lamp's rank moves 2+ places), the N+1th turned on early.
- ⚠️ A **Stationary** lamp with built static lighting takes its still shadows from baked data; `CastShadows false` wipes
  them for no RHI saving `[reported]`. Lamp mobility and whether static lighting is built are recorded NOWHERE in our
  notes `[measured: no hit]`. One connector read of `Mobility` + `CastShadows` per armory lamp answers it.

## 2. How much is left after b079 `[inferred from measured]`
- b078: all shadows off -1.8 ms; b079 already took 1.25 to 1.3 of it. Lamp distance tells the same: 0.7 saved 1.0 on
  b078, but on b079 1.0 saves 0.5 and 2 only 0.1 to 0.2. A kept lamp now costs a projection (a few draws) and maybe a
  fog pass `[reported]`. **Ceiling for the module: probably 0.3 to 0.6 ms.** Measure `r.ShadowQuality 0` A/B/A on b079
  at the armory first; under 0.3 ms, not worth building.

## 3. Cheaper per-lamp routes (names present in the exe `[measured]`; behaviour `[reported]`)
- **`SetForceCachedShadowsForMovablePrimitives(true)` on the N nearest only**: as I recall it overrides
  `CachedShadowsCastFromMovablePrimitives 0` for that lamp. The module turned round: James/enemies get shadows back from
  near lamps, b079's saving stays elsewhere, no lamp loses still shadows. Also a re-create (same stagger).
  `[reported, semantics unsure: one A/B with an enemy under a near lamp settles it]`
- `SetVolumetricScatteringIntensity(0)` on far lamps: colour/brightness path, NO re-create, no cache loss; lamp leaves
  the fog (one pass less). Whole fog off was only -0.6 `[measured]`. `SetCastVolumetricShadow(false)`: same, re-creates.
- No: `ShadowResolutionScale` (card work only, forces rebuild); `bAffectDynamicIndirectLighting` (old LPV flag, Lumen
  ignores it); `MaxDrawDistance` (no setter in exe `[measured]`, and it turns the lamp OFF = lamp pop);
  `bCastDynamicShadow` (same re-create as CastShadows).

## 4. The 12 candidates (armory, simulator, inner size 58, n=1 unless said; drift about 0.3)
| # | switch | result | build |
|---|---|---|---|
| 1 | WholeSceneShadowCacheMb 1024 (is 150) | +0.1 | b078 |
| 2 | CachedShadowsCastFromMovablePrimitives 0 | -1.1 / -1.03 / -0.90 (n=3) | b078, IN b079 |
| 3 | MaxNum Point/Spot cache updates 1 | +0.2 | b078 |
| 4 | Fade/MinResolution 128/64 | +0.3 | b078 |
| 5 | RadiusThreshold 0.06 / 0.08 / 0.1 | -0.2 / -0.4 / -0.3 | b078, 0.1 IN b079 |
| 6 | PerObject 0 / Preshadows 0 | -0.2 / **never measured** | b078, PerObject IN b079 |
| 7 | ParallelShadowsNonWholeScene 1 | +0.3 | b078 |
| 8 | RHICmdMinDrawsPerParallelCmdList 16 / RHICmdWidth 16 | +0.2 / -0.1 (width 12 untried) | b078 |
| 9 | Nanite.MaterialVisibility 1 | -0.2 | b078, IN b079 |
| 10 | HZBOcclusion 1 | +4.4 WORSE | b078 |
| 11 | Decal.FadeScreenSizeMult 3 | 0.0 (2 untried) | b078 |
| 12 | LightMaxDrawDistanceScale | 0.7: -1.0 (b078); 2: -0.2/-0.1, 1.5: -0.3, 1: -0.5 (b079) | left at 3 |
2+5+6+9 together: -1.25 twice (b078); b079 level 0 vs 2: 1.3 ms. Nothing else re-read on b079. Never read: section 2's
values (`r.RHICmdBypass`, `r.RHIThread.Enable`, flush switches, `ForceSerialSingleRenderPass`, D3D12 BreadCrumbs/Aftermath/DRED).

## 5. Thread tools (pretend headset only: threads2 reads the simulator's frame counter)
- `powershell -ExecutionPolicy Bypass -File "$env:USERPROFILE\github-backups\silent-hill-2-remake-vr\dev-archive\tools\optimiser\threads2.ps1" -Seconds 8 -Top 10`
  -> `frames N in 8 s = X fps`, then rows `Busy MsPerFrame Id Start`; Busy = % of one core. It cannot name threads.
- `python "$env:USERPROFILE\github-backups\silent-hill-2-remake-vr\dev-archive\tools\optimiser\waitstacks.py" --list`
  -> `id name`; the id beside `RHIThread` = threads2's `Id`; **that row's Busy is "RHI thread busy %"** (95.5 today, b078).
- `python ...\waitstacks.py --seconds 5 --threads RHIThread --top 8`: shares per "who is waiting / working" line; lines
  in wait calls = idle share (5 % today). Suspends the thread under 1 ms per sample; no debugger.
