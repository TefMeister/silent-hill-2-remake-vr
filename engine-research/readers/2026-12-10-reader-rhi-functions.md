# Reader, 2026-12-10: the RHI thread's functions (PARTIAL: stopped on the coordinator's word) + the decal passes

Static only. Read: `dev-archive/recon/2026-12-10f-rhi-thread-profile/armory-b080.json` through `tree.py` (2.5 %, 12.4 ms),
two ghidrust looks at the exe (one decompile, one function lookup, one string search). **ghidrust was loading the PC and
distorting the live frame timings (12.4 -> 17 ms): its busy process (my session's, 2400 s of processor time) was
stopped at 19:3x; the six idle ghidrust processes of other sessions were left alone.** Tags: `[inferred-static]` =
shape read in the exe; `[reported]` = memory of UE 5.1 source; `[hypothesis]` = guess.

## 1. What is named so far
| RVA | name I believe | sure | evidence |
|---|---|---|---|
| 0x3fa8ab0 | `FRHICommandListBase::Execute` (the command loop) | fairly | `[inferred-static]` sets byte +0x34 = 1 (bExecuting), copies +0x15c to +0x158 (CurrentGPUMask = InitialGPUMask), copies 16 bytes from arg 2 to +0x20 (the two pipeline contexts), then calls each command through a register (ExecuteAndDestruct) |
| 0x3f9e0db | a queued lambda command that runs a SUB-list's `Execute` on the immediate list's contexts | medium | own pdata entry 0x3f9e0db-0x3f9e1d2, called from inside Execute's loop and calling Execute again: the not-in-parallel branch of `FRHICommandListImmediate::QueueAsyncCommandListSubmit` `[inferred-static + reported]` |
| 0x3f9d960 | the RHI-thread task body of `FRHICommandListExecutor::Submit` (execute lists, then finalize + submit) | low-medium | root of the RHI thread under the task system, holds Execute and the two submit calls `[inferred from the tree]` |
| 0x3f9dfc1 / 0x3f9e5b4 -> 0x32b9dc0 -> 0x32bc920 -> 0x32b0fd0 -> 0x32a5eb0 | `RHIFinalizeContext` / `RHISubmitCommandLists` -> D3D12 context Finalize / `SubmitPayloads` -> `ExecuteCommandLists` (with barrier flush) | hypothesis | D3D12RHI address range (0x32xxxxx), ends in D3D12Core + driver; 11.2 % + 3.1 % = 1.8 ms. Your 32 submits a frame fit "one per finalized context". Not decompiled: how many calls each makes is NOT established |
| the rest (0x3267640, 0x329d7a8, 0x32a87c0, 0x3fa8980, 0x3269560, 0x3266b70, 0x3266d10, 0x3269320, 0x32b6310, 0x32cb9f0, leaves) | not reached | - | 0x3267640 (13.6 %, ends in the driver) and 0x32bb235 (driver) are D3D12 command-context work: draw/PSO/root-argument setting is my guess `[hypothesis]` |

## 2. Found without ghidrust, from the tree: the present path costs 2.1 ms ON the RHI thread `[measured, b080 sample]`
- 0x32cb9f0 -> 0x32ca2e5 -> 0x32ca4fe (16.9 %) -> sl.interposer -> UEVRBackend (14.8 %) -> **OBSMirror OpenXR layer
  8.0 % (1.0 ms)** -> xrfps layer -> window_view_layer -> simulator 7.1 % (its GDI preview 4.2 %). **DiscordHook64.dll
  2.5 % (0.3 ms)** also sits there. The simulator's share goes away on the real headset; the OBS mirror layer, the
  xrfps layer and Discord's overlay hook would NOT. Worth one A/B each (layer off / Discord overlay off).

## 3. What decides parallel translation in 5.1 `[reported unless said]`
- `QueueAsyncCommandListSubmit` translates sub-lists on worker tasks only when `GRHISupportsParallelRHIExecute` is true
  AND the caller passed a translate priority other than Disabled; lists under `MinDrawsPerTranslate` draws (from
  `r.RHICmdMinDrawsPerParallelCmdList` 64) are merged into batches. Otherwise each sub-list is executed inline on
  the RHI thread, which is exactly what 0x3f9e0db shows (55 % = 6.9 ms).
- The D3D12 RHI sets `GRHISupportsParallelRHIExecute` once at start in its constructor (beside other `GRHISupports*`
  globals). There is no cvar for it: a ghidrust search for "Translate" over the exe's strings found no
  parallel-translate cvar or task name `[measured, one search, list cut at 60 but past the cvar area]`.
- So the only lever is the global bool, patched before the first frame, IF it reads false. Unknown: its address
  (find the D3D12 constructor's run of global byte writes), its value, and whether this build's D3D12 contexts
  survive it (crash risk, `[hypothesis]`). Lowering `r.RHICmdMinDrawsPerParallelCmdList` to 16 measured +0.2
  (nothing) on b078, which fits "the flag or priority is off" better than "batches too small" `[inferred]`.

## 4. The decal passes (your new numbers) `[reported]`
- UE 5.1 sorts each decal material into render stages: **BeforeBasePass = DBuffer** (3 targets A/B/C + depth),
  BeforeLighting = GBuffer decals, **Emissive** (scene colour, 1 target + depth, after the base pass) and
  **AmbientOcclusion** (the AO target, 1 target). A DBuffer decal ALSO draws in the Emissive stage when its material
  has Emissive Color connected (the blend description's "write emissive"); the same for the AO stage with the AO pin.
- So the 1-target pass is most likely **Emissive**. It has MORE draws (686) than the DBuffer pass (583) per eye, so
  some decals there are emissive-only or non-DBuffer decals. Check in a capture: an HDR scene-colour target
  (R11G11B10 / RGBA16F) = Emissive; an R8 target = AO.
- Both stages draw the same visible-decal list, so both follow `r.Decal.FadeScreenSizeMult`; decals are box draws
  with no occlusion test. NB: `FadeScreenSizeMult 3` measured 0.0 ms on b078: either the decals are large on screen
  or the fade needs the decal's own FadeScreenSize set (0 = never fades) `[reported]`.

## Not done (stopped)
Decompiling 0x3267640 and the other D3D12 functions; the call counts behind the submit path; finding
`GRHISupportsParallelRHIExecute`. Each needs ghidrust on the 140 MB exe: run it only while no timing is measured.
