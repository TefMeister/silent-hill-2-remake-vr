# 2026-12-26 (reader): every fix in LTSharpe/OblivionRemasteredPerformanceFix, sorted for a port to Silent Hill 2 (UE 5.1)

Source read: github.com/LTSharpe/OblivionRemasteredPerformanceFix, branch `main` as pushed 2026-12-18 (version 2.0.2, MIT).
Read only, nothing run, nothing of theirs copied into our repos. Continues `modding-notes/2026-12-20d` and `2026-12-25b` section 2.

**Tags.** `[src]` = read in their source (the opening comment block of that file, not every line of code). `[docs]` = read in
their docs (`docs/fix-index.md`, `docs/research.md`, `docs/how-it-works.md`, `docs/porting.md`). `[inf]` = my inference, not
stated by them. Everything about UE 5.1 and about Silent Hill 2 is `[inf]` unless our own notes are named: their code and
numbers are for UE 5.3 on one PC (Ryzen 7 5800X, Radeon RX 9070 XT 16 GB).

## 0. What I read, and what is different from what we thought

- **It is not "about 40 patch sites" any more.** `docs/fix-index.md` has 240 rows (one per fix or fix group) and the settings
  file has 289 keys, all in one `[Fixes]` section plus `[General]` for the log keys (not one section per feature) `[docs]`.
  Rows by area: render 26, streaming 20, memory 19, physics 11, loading 15, npcs 38, menus 53, saves 5, guards 42,
  framegen 3, diagnostics 7, core 1.
- **Roughly 75 rows touch stock Unreal Engine code** (Part A). **The other ~165 hang on Oblivion's own code**: the 2006
  engine that runs beside Unreal, the "Altar" glue, its menus, map, saves, NPC creation, weather plugin (Part B). Those
  are not portable at all `[inf, from each row's description]`.
- **How the author measured, in general** `[docs: research.md "How we measured"]`: per-thread CPU time of every named
  engine thread (GameThread, RenderThread, RHIThread, task helpers); PresentMon frame times and GPU busy time; a stack
  sampler over all game threads (`tools/FastSampler.cs`, `tools/StackSampler.cs`) plus call counting, with the public
  UE 5.3 source to name the functions; a benchmark harness flying fixed routes; CPU-limited runs in a 720p / 854x480
  window so the CPU decides; comparisons as repeated or interleaved (A B B A) runs because two identical runs differ by
  up to +-10 %; the first 2-3 minutes after launch excluded (the start-up shader build runs then). Nearly every fix was
  found as "the stack sampler shows thread X inside function Y during the long frame", then counted with a probe.
- **Text addressed to the reader, not followed:** `AGENTS.md` and `CLAUDE.md` (which only says `@AGENTS.md`) are
  orientation for coding agents (build, install, where to grep); `README.md` has sponsor links and install steps;
  `docs/porting.md` gives commands (`python tools\find_patterns.py`, `build.ps1 -SelfTest`). None run, nothing installed,
  nothing sent. No page asked for anything beyond that.
- **A stale line in their source:** `render/indirect_args_pool.cpp` says "default 0 for now" in its opening comment; the
  index and how-it-works say it is on by default (1) `[src] vs [docs]`.

## Part A. Fixes on stock Unreal Engine code (portable in principle)

Columns: **what** (one sentence) · **cost** it removes · **stock switch** (an engine console variable that does the same
with no code; "in our exe" = our note 2026-12-20d found the name in Silent Hill 2's exe strings) · **how they measured** ·
**engine functions / port size** (their file under `src/OblivionPerfFix/src/`, size as a rough guide).
"Port" always means: find the same code in our exe again by pattern and re-check it against UE 5.1; none of their
patterns can match our exe.

### A1. Level streaming, loading and garbage collection (the "first visit to a new street" group)

| Fix | What | Cost | Stock switch | How they measured | Engine functions, port size |
| --- | --- | --- | --- | --- | --- |
| `StreamRegisterGranularity` | While playing, a streamed-in level's parts are registered one at a time between the engine's clock checks instead of 10 at a time `[src]` | game-thread hitch while a level streams in (9-14 ms pieces, 40-55 ms frames) `[src]` | **yes: `s.LevelStreamingComponentsRegistrationGranularity`, stock default 10, in our exe.** Their key sets it to 1 `[src]` | lab rides on one road: frames >= 30 ms 8 -> 0, time over 16.7 ms -42 % `[docs]`. Cost: a streamed cell shows 0.1-0.3 s later | Only a detour on `UWorld::AddToWorld` to switch the value back to 10 behind loading screens (`s.LevelStreamingActorsUpdateTimeLimit` >= 1000 ms is Oblivion's loading mode). For us: the cvar alone, or a few lines that set it by our own "load screen up" flag. `streaming/stream_granularity.cpp`, 852 lines for all three keys `[src]` |
| `StreamInBudget` | While playing, less time per frame for adding streamed objects (4 -> 1 or 2 ms) and for reading their files (5 -> 3 ms) `[docs]` | game-thread hitch burst while a row of cells streams in (22-29 ms frames) | **yes: `s.AdaptiveAddToWorld.AddToWorldTimeSliceMax` and `s.AsyncLoadingTimeLimit` (in our exe; stock default 5 `[inf]`).** Whether 5.1 has the AdaptiveAddToWorld group at all is not checked `[inf]`; without it the plain `s.LevelStreamingActorsUpdateTimeLimit` (stock 5 ms `[inf]`) is the knob | 4K, 60 cap: slowest frame of the burst 28.8 -> 22.4 ms, time over 16.7 ms 118 -> 21 ms `[docs]`. Far cells finish up to 0.8 s later | same detour as above; nothing to port beyond setting the values |
| `StreamInHeavySkipMs` | When the frame is already 17 ms long, the next piece of the level being added waits one frame `[docs]` | moves streaming work out of already slow frames | no | 4 + 4 alternating rides: frames >= 20 ms in the burst 73 -> 21 `[docs]`; "gain from a model" in the index | reads three `UWorld` fields inside `AddToWorld` (`CurrentLevelPendingVisibility`, `WorldType`, `bMatchStarted`) and needs a frame clock. Small once `AddToWorld` is found: 100-200 lines `[inf]` |
| `StreamOutEndPlaySlice` | When a level leaves the world, its actors get their "end play" call N at a time instead of all in one frame (Epic's UE 5.6 design) `[docs]` | game-thread hitch at stream-out (4-14 ms per cell; 3 of 9 frames >= 33 ms on a 15-minute ride) | no (5.6 has `s.LevelStreamingRouteActorEndPlayForRemoveFromWorldGranularity`; 5.1 and 5.3 do not) | counted on a recorded ride with their ledger `[docs]` | hook on `UWorld::RemoveFromWorld`'s `IncrementalUnregisterComponents` call, calls `AActor::RouteEndPlay`. `streaming/endplay_slice.cpp` 19 KB: medium |
| `ResetLoadersNoFlush` | Renaming an object no longer waits for every background load to finish (Epic's UE 5.4 change) `[docs]` | game-thread hitch up to ~20 ms when something is renamed while files load | no | a recorded play (a bow draw); the log counts calls with loads in flight `[docs]` | entry jump on `ResetLoaders(UObject*)`, uses `GetPackage`, `FindExistingLinkerForPackage`. 15 KB: small. Only helps if our game renames objects during loads: count first |
| `ParallelFileReads` | The engine's container file reader keeps up to 8 reads going at once instead of one after the other `[docs]` | render-thread wait for a burst of file blocks **on the first visit of a place in each session** (8-9 ms wait, frame 30-33 ms instead of 17) | no. (The engine's block cache is another path; they call the stock reader when it is on) | a probe that logs every request and every read: 23-28 blocks asked within 0.2 ms, served in 8-9 ms; with 8 in flight 0.7-4.7 ms; texture blocks worst wait 217 -> 13 ms `[docs]` | replaces one vtable slot, `FGenericFileIoStoreImpl::StartRequests` (matched whole), wraps `ServiceNotify`. `streaming/parallel_file_reads.cpp` 31 KB + a large self-test. Medium; the 5.1 reader has to be read first `[inf]`. UE 5.7 replaced this backend |
| `GcPassAfterBusy` | The once-a-minute garbage collection waits (up to 0.5 s) for a calm frame instead of landing on a busy one `[src]` | game-thread hitch: a 7-17 ms pass on top of a streaming frame; in 9 of 77 counted sudden drops | partly: `gc.TimeBetweenPurgingPendingKillObjects` moves how often, not onto which frame `[inf]` | their ledger over three recorded plays `[docs]` | one call inside `UEngine::ConditionalCollectGarbage` (the `GetTimeBetweenGarbageCollectionPasses` call) rerouted; sets the engine's own `bShouldDelayGarbageCollect`. 581 lines, but most is the "busy" bookkeeping; the core is small. They state 5.4-5.7 keep the same order; 5.1 not stated `[src]` |
| `GcPrepAhead` | Levels waiting to be freed are prepared for the collection a few at a time in the second before the pass `[docs]` | game-thread: ~5 ms of a 14.5 ms pass after a long ride (57 levels waiting) | related: `LevelStreaming.ShouldReuseUnloadedButStillAroundLevels 0` prepares every level at once when it leaves (named by them; they run 1) | one recorded play; log line per pass `[docs]` | calls `FLevelStreamingGCHelper::PrepareStreamedOutLevelForGC` under the GC lock. 45 KB: large for what it gives |
| `GcMarkPriority` | Helper threads doing a part of the collection run at normal priority so Windows does not take their core away `[docs]` | game-thread wait inside a pass (16.5 ms where ~7 was expected, once) | no | inferred from one run; **"the gain in the game is not measured yet"** `[docs]` | two call sites of `UE::GC::ProcessAsync`. The collector was rewritten around UE 5.2, so 5.1 has other code here `[inf]`. Skip |
| `PsoCompileThreadPool` | Pipeline (shader) compiles run on the engine's own pipeline thread pool, not on the task helpers `[src]` | loading freeze / long stalls **only with a cold driver shader cache** (33 s freeze -> 4 s) | **yes: `r.pso.PrecompileThreadPoolSize` (read-only, start-up only; in our exe)**; they set logical processors minus 2 | cold-cache starts with the CPU limited to 4 / 6 / 8 cores. **Warm cache: no difference in 5 runs** `[docs]` | ini line only. Warning from them: the pool alone hung 125 s in their game until `TaskWaitDeadlockGuard` was in |
| `TaskWaitDeadlockGuard` | A task worker waiting for tasks is also woken by its stand-in worker, so all workers can no longer sleep forever `[docs]` | crash guard (render thread 120 s timeout with a cold cache on few cores) | no | a stock crash dump + live stack samples; 4-core job-object tests `[docs]` | one vtable slot in the task graph's worker wait (`TaskGraph.cpp`, old front end). 31 KB. Only if we ever see that hang |
| `PsoPrecompileFast` | The start-up pipeline build runs at the engine's fast pace in menus and loading screens, at the game's pace in play `[docs]` | the build otherwise runs 100-200 s into play, with lower fps (34-36 instead of 41-53) and longer load screens meanwhile | partly `[inf]`: the `r.ShaderPipelineCache.*` batch size / batch time variables set the two paces; which mode a game asks for is game code | time from launch to "precompile finished" in the log (22-25 s instead of 110-148 s); fps right after arriving `[docs]` | wraps `FShaderPipelineCache::SetBatchMode`; the "not playing" signal is Oblivion's freeze state, so that half is ours to write. 49 KB. **First question for us: is the bundled-cache build still running when play starts?** |
| `StreamBehindLoadingScreen` | Once loading is idle, textures stream in while the load screen is still up, so the fade-in does not wait for them `[src]` | load screen end: 99-710 ms texture wait -> 0.3-1.9 ms | the engine parts are stock (`r.Streaming.PoolSize`, the streaming manager's non-blocking update, "stream all resources") | WPR trace by a contributor; their `DoorDiag` timeline `[docs]` | **the trigger is Oblivion's own transition object and fade gate** (1,197 lines, nearly all game-specific). For us only the idea: run the texture streamer's update per frame while our load screen is up |
| `DrawBehindLoadingScreen` | The frozen new area is drawn for 3 frames behind the opaque load screen so the first-time work is not in the first visible frame `[docs]` | first frame after a load screen (load picture gone 76-500 ms sooner) | the switch is stock: the viewport's `bDisableWorldRendering` / `SetEnableWorldRendering` | lab door and fast-travel tests `[docs]` | game-specific trigger again; the idea fits SH2-073 / SH2-089 (our black behind the load screen): the world can be drawn there for a few frames with nobody seeing it |
| `PrepareCollisionBehindLoadingScreen` | New collision is handed to physics with a zero-time step before the picture returns `[docs]` | one frame of 120-270 ms right after a load screen -> 18-60 ms | no | stack samples of that frame: Chaos `ComputeIntermediateSpatialAcceleration` with the game thread waiting `[docs]` | cause is Oblivion's freeze clearing `UWorld::bShouldSimulatePhysics`; only relevant if our game freezes the world the same way during loads `[inf]` |
| `UnfreezeBehindLoadingScreen`, `FadeVtFlushSkip` (both off) | world runs ~1 s unseen before the fade; the game's own `r.VT.Flush` mid-fade skipped | look of the fade-in | `r.VT.Flush` is a stock command | contributor's captures | Oblivion's fade code. Not for us |
| `MenuLoadKeep` (+ `MenuLoadPreload`, `MenuInputContextCache`) | Things a menu loads on the game thread stay loaded across garbage collections `[docs]` | game-thread stall at each menu open | no | timing of menu opens | hook on `FSoftObjectPath::TryLoad`, sets the engine's root flag. The idea is engine-level, what gets kept is game-specific |
| `StringTableMemo` | A string table's asset reference answer is remembered `[docs]` | menu-open time | no | menu-open timing | `FStringTableEngineBridge::GetAssetReference`. Small, menu-only |

### A2. Graphics memory and buffers (hitches when new things stream in; render / RHI thread waits)

| Fix | What | Cost | Stock switch | How they measured | Engine functions, port size |
| --- | --- | --- | --- | --- | --- |
| `GpuSceneParallelUpload` | New objects' scene data is written by all helper threads, not one `[src]` | render-thread wait when many instances arrive (~50 ms on one helper; worst frame 50-55 -> 38-43 ms) | **yes: `r.GPUScene.ParallelUpdate`, default 0, live, in our exe** `[src]` | stack sampling ("worker residue") at one arrival; flight -5.5 % time over budget `[docs]` | none: it is only that variable. `render/gpuscene_upload.cpp` 157 lines |
| `IndirectArgBufferPool` | Small "indirect argument" buffers come from the shared buffer pool instead of one driver allocation each (Epic's default since 5.5) `[src]` | steady render-thread memory-creation work; "a small gain", **not shown to remove any visible stall** `[src]` | **yes: `d3d12.AllowPoolAllocateIndirectArgBuffers`, read-only, default 0 before 5.5, in our exe**: has to be set before the engine starts (ini / command line) | counted creations per ride: 401 -> 11, 188 -> 0, 496 -> 0 `[src]` | none for us if the ini line takes |
| `NaniteInitialRootPages` | Nanite's big page buffer starts one step larger so it is never re-made mid-play `[src]` | a one-off freeze (up to 1.7 s near the video-memory limit) the first time a session needs more than 2048 root pages | **yes: `r.Nanite.Streaming.NumInitialRootPages`, default 2048, read-only, ini `[SystemSettings]`**; they set 3072 (+32 MiB) `[src]` | long frame's stack: `Nanite::FStreamingManager::ProcessNewResources` -> `ResizeByteAddressBufferIfNeeded` -> `CreateCommittedResource`; five stock runs vs one each with 3072 / 4096 `[docs]` | none. Whether our game ever passes 2048 root pages is not known `[inf]` |
| `UploadMemoryKeep` | The D3D12 upload pools are kept between streaming bursts instead of destroyed after 20 frames `[docs]` | render-thread wait 25-41 ms per burst (110 -> 14 ms hitch time at the worst spot) | partly: **`d3d12.FastAllocator.MinPagesToRetain`** (default 5; they raise it to 24). The 20-frame lag itself is fixed in code. Their warning: `r.DistanceFields.UseNewAtlasUploadBufferShrink=0` makes it much worse | stack sampler: render thread waiting on the upload allocator's lock while one thread is in the driver | `FD3D12Adapter::EndFrame`'s three clean-up calls. Inside `streaming/stream_churn.cpp` (77 KB for three fixes): medium |
| `GpuPoolKeepMB` | Empty 64 MB texture / 32 MB buffer blocks are kept (up to 384 MB) instead of destroyed 20 frames after going empty `[docs]` | 1-9 ms on the render thread per re-made block, once 17 ms on a streaming thread with the render thread behind its lock; ~70 blocks re-made in two minutes of riding | no (20 frames fixed in code "up to the newest Unreal Engine") | counted pool creations against flat video-memory use; stack samples | D3D12 pool allocators' clean-up in `EndFrame`. `memory/gpu_pool_keep.cpp` 30 KB: medium |
| `GpuPoolSpareAhead` | One spare block per growing list is made ahead on a background thread (Epic's newest design, extended to textures) `[docs]` | 35-43 ms waits when a **new** 64 MB texture block is made under the allocator's lock | no | recorded play: four new blocks, three visible drops | `FD3D12PoolAllocator::CreateNewPool` vtable slot. 75 KB: large |
| `ResidencyFreshNew` | Just-made video memory counts as "used now", so it is not paged out at the next submit `[docs]` | GPU wait 80-96 ms when memory use is above 70 % of the budget | related: `D3D12.ResidencyManagement` (they tried 0: submission thread -16..-21 %, RHI thread -6 %, no fps change, risky on cards under 16 GB) | frames with CPU threads only waiting for the GPU | replaces `ResidencyManagerInternal::BeginTrackingObject` (D3DX12Residency, "unchanged to 5.7.4"). 24 KB: medium |
| `LumenKeepArrayCapacity`, `LumenGroupsPrior` | Lumen's scene arrays keep their capacity instead of shrinking and re-growing with big copies `[docs]` | render-thread wait 25-63 ms in Lumen's scene update at the same spots every time | no | stack sampler: render thread waiting for a helper copying memory in `FLumenSceneData::ResetAndConsolidate` | `ResetAndConsolidate`'s `RemoveAt` / `ResizeShrink` calls, `UpdateLumenScenePrimitives`' grow. Medium. Their arrays hold 1.5-2 million entries; ours will be far smaller `[inf]` |
| `GpuSceneKeepCapacity`, `InstanceBufferFloor` | The GPU scene buffers keep their size instead of being re-made at every power-of-two step, both ways `[docs]` | render-thread stall 22-118 ms when the instance buffer is re-made; a small buffer flipping ~2,100 times a minute | no | stack: `FGPUScene::UpdateBufferState` -> `ResizeStructuredBufferSOAIfNeeded` -> kernel allocation | call sites of `ResizeStructuredBufferIfNeeded` in `FGPUScene`. Medium |
| `DfObjectBufferKeep`, `DfMappingReserve`, `DfAddSpread`, `DfAtlasKeep` (off) | The distance-field scene's lists and buffers keep their room; a big batch of far objects is spread over 1-3 frames `[docs]` | render-thread: one 28-43 ms frame when ~17,000 shapes arrive; 140-176 ms when the brick atlas is re-made near the memory limit | no | frame interval at one road spot, n = 2 per arm: 41-43 -> 24-30 ms | `FDistanceFieldSceneData::UpdateDistanceFieldObjectBuffers`, `ResizeBrickAtlasIfNeeded`, `ProcessPrimitiveUpdate`. 77 KB together: large |
| `CaptureShadowPoolKeep` | A scene capture no longer makes the engine destroy and re-make the world's 256 MB virtual-shadow-map page pool `[docs]` | ~23 ms on the render thread after each such capture | no | set-up time after a capture, in the stats line | wrapper round `FVirtualShadowMapArray::Initialize` (cache manager shared with a capture that has no view state). 21 KB. **Only matters if our game uses scene captures while virtual shadow maps are on**: one check `[inf]` |
| `TransientHeapKeepMB` (off) | A transient heap unused for 16 frames is kept | re-making a 128 MB heap at each local-map open | no | not yet measured ("0 until measured") | `FRHITransientHeapCache::GarbageCollect`. Not for us |
| `InstanceClearReserve` | Clearing a big instanced mesh reserves its command list once instead of ~30 re-allocations `[docs]` | ~22 ms of game thread in one frame (56-64 ms frame) | no | stack: `FMallocBinned2::Realloc` under `UHierarchicalInstancedStaticMeshComponent::ClearInstances` | one call redirect. Small; needs big instanced meshes being cleared |
| `OsPageCache`, `OsPageCacheAsyncRelease` | Memory blocks the allocator gives back to Windows are kept 5 s and reused; other releases go to a background thread `[docs]` | page faults halved; streaming index passes 24-26 -> 14-16 ms at one spot, **frame counts within noise at 4K** | no | every call traced, A B B A in one game | the allocator's OS alloc / free calls. 39 KB |
| `CommandAllocatorTrim`, `AllocatorTrimCopyFloor` | Idle D3D12 copy command allocators (about 1 MiB each, 350-450 after a load) are released when near the video-memory budget | video memory (-0.36 GB), not frame time | no | counted constructions per queue; DXGI budget log | `ObtainCommandAllocator` / `ReleaseCommandAllocator` and the constructor. 55 KB. Only if we are short of video memory |
| `CmdMemPregrow` | Command memory is made ahead behind the first load screen (AMD cards, 16 GB and up) | hitches from the AMD driver's first-time 1 MB chunks (frames >= 33 ms 21 -> 5 on one slice) | no | headless driver study + interleaved flights; "not a claim about real play" | 82 KB, AMD-driver-specific. Not for us |
| `UploadPagePreGrow`, `UploadPageScreenRelease`, `LoadStagingRam`, `LoadStagingRamGiveBack`, `LoadPeakKeepsBack`, `LoadPeakDrain` | The upload allocator's pages are made ahead / given back around a load screen so the memory peak of a load stays under the budget | video-memory peak during loads (stalls only near the budget) | `d3d12.FastAllocator.MinPagesToRetain` again | DXGI budget samples once a second | `FD3D12FastAllocatorPagePool::RequestFastAllocatorPage`, `CleanupPages`; all keyed to Oblivion's "loading screen now" state. Large, and only for a card that is nearly full |
| `MemoryRelief`, `SharedMemoryGpu` | The memory-keeping fixes stand down when Windows runs short of RAM, or on a GPU that shares RAM | safety net for the fixes above | n/a | one observed driver timeout with 0.87 GB RAM free | needed only if the keep-fixes are ported |
| `RayTracingBuildBatch`, `RtSceneBufferKeep`, `RtSceneBufferGrowToPeak` | Ray-tracing structure builds batched; the ray-traced scene buffer kept | render-thread stalls with hardware ray tracing | n/a | stack samples | **not for us: we build around ray tracing off** |

### A3. Steady per-frame cost (render thread, helper threads, game thread)

| Fix | What | Cost | Stock switch | How they measured | Engine functions, port size |
| --- | --- | --- | --- | --- | --- |
| `LumenScanCull` | Lumen's every-frame check of every object group is skipped for blocks of 64 groups that provably cannot change (Epic's 5.6 idea) `[src]` | steady **helper-thread** time (37-44 -> 3.0-3.7 ms summed per frame; 8-10 ms of one thread `[src]`), and cache pressure on other threads; frames >= 18 ms 13.8 % -> ~11 % | no direct one. Related stock variables: `r.LumenScene.SurfaceCache.MeshCardsMergeInstances` (default 0 = one group per instance `[src]`; 1 would shrink the list but changes what Lumen sees `[inf]`), `r.LumenScene.ParallelUpdate`, `r.LumenScene.PrimitivesPerTask` (both in our exe) | one run off, three on, switched live, "a first measurement, the size depends on the place"; proof mode ran both scans and compared: 0 differences in 170 million tasks `[docs]` | whole body of `FLumenSurfaceCacheUpdatePrimitivesTask::AnyThreadTask` is the pattern; dirty list from `PrimitiveGroupIndicesToUpdateInBuffer`. 949 lines + 32 KB self-test: large. Does nothing at Lumen "Low". **Their cost comes from ~2 million groups in an open world; count ours first** (the profiler's Lumen scene-update scope) `[inf]` |
| `LumenCardsNarrow` | Only the changed entries of Lumen's per-instance card table are sent to the card, not every instance of a touched object `[src]` | render thread ~0.8 ms in each frame where something changed (a lab ride) | no | lab only; proof build compared every upload: 0 differences in 272.5 million instances `[docs]` | last loop of `UpdateLumenMeshCards` + the lists' reset in `UpdateLumenScene`. 1,784 lines: the largest render port. Needs objects with many instances |
| `BoneUploadStores` | The bone-matrix copy loop writes with plain stores instead of masked stores, which are very slow on GPU upload memory `[docs]` | steady render thread: 32.7 % -> 1.1 % of its samples with ~7,200 bones a frame | maybe `[inf]`: the loop is the engine's ISPC `UpdateBoneData_CopyBones`; `r.GPUSkin.CopyBones.ISPC 0` picks the plain C++ copy if a shipping build keeps that variable (not checked) | stack sampler: one loop = a third of the render thread | five tiny byte patches (AVX2 / AVX / AVX-512 variants), each mask checked. Small, **if** our exe has the same compiled loop; with a handful of skinned characters the gain is small `[inf]` |
| `ClothConfigCache` | The per-frame deep copy of every cloth piece's settings is skipped when it would come out identical `[docs]` | steady game thread (8 % of it, 12.99 -> 12.46 ms, with ~2,000 copies a second) | no ("stock UE 5.3, unchanged up to 5.6") | call counting + stack samples | one call in `FClothSimulationProxy::Tick_GameThread` (`FClothingSimulationConfig::Initialize`). Small; only with a lot of Chaos cloth |
| `PhysAnimNoEmptyLock` | A physical-animation component with nothing to drive returns at once | game thread, per character | no | their tick split named it | `UPhysicalAnimationComponent::UpdateTargetActors`. Small |
| `RigTraceReuse`, `RigVmHashMemo`, `RigLogicMapCache`, `RigImportTemplate` | Control Rig: a repeated identical trace answered once; rig set-up hashes and name maps remembered | game thread per character / at character creation | no | tick split + stack samples | `UControlRig::Execute`, `URigVM::ComputeVMHash`, RigLogic. Only for games with many Control Rig characters |
| `ChaosMaxPayloadSize` | Very large collision bodies go into the search tree instead of a list every query walks first | game thread, every scene query | **yes: `p.MaxPayloadSize`** (default 100000; they set 10000000) | counted ~730 bodies over 1 km | none. Only if the level has many huge bodies |
| `PhysicsSubstepCap` | One physics step for frames up to 30 ms (0.03 / 4 instead of 0.02 / 6) | game thread at low frame rates; "not bit for bit" | yes: `MaxSubstepDeltaTime` / `MaxSubsteps` under `[/Script/Engine.PhysicsSettings]` in Engine.ini | - | none |
| `NavQueryPriority` | Path-search tasks run on foreground helpers, not only background ones | game-thread wait when background helpers are busy | **yes: `TaskGraph.TaskPriorities.NavTriggerAsyncQueries`** (default `bnn` -> `nnn`) | - | none |
| `NavmeshBuildNoBusyWait`, `BusyWaitFlagCheck`, `NavLinkFast` | Navmesh tile builds never run inside another task's busy wait; streamed nav tiles linked with less searching | rare game-thread stalls (82 ms to 2.6 s) while navmesh tiles build during streaming | no | stack sampler: a helper inside `RecastBuildLayers` nested in a busy wait | one byte in the tile generator's task start; `dtNavMesh::addTile`. Only with a navmesh that is built or streamed at run time |
| `VtStreamingUploads` (off) | More streamed virtual-texture pages per frame, so detail arrives sooner after a load | look, not speed | `r.VT.MaxUploadsPerFrame.Streaming` (they found ini lines do not stick because the game's scalability sets 4 afterwards). Whether 5.1 has the `.Streaming` variant is not checked `[inf]` | contributor's captures | none |
| `FoliageDetailTrim` (off, trade-off) | Coarser Nanite detail in the main view | **GPU: 1.4-1.7 ms less in dense foliage; visible** | `r.Nanite.ViewMeshLODBias.Min` 0.5 (not checked for 5.1 `[inf]`) | GPU time in dense foliage | none. The only GPU-side saving in the whole project, and it changes the look |
| `SeparableSkinAbove4K` | Skin shading quality lowered when the render is wider than 3840 pixels | a picture bug (magenta specks), not speed | `r.SSS.Burley.Quality 0` | - | worth remembering only if we ever see specks on skin at headset resolutions `[inf]` |
| Chaos streaming-in set: `PhysicsTreeTimeSlicing`, `PhysicsFlushParallel`, `ParallelStaticBodies`, `PipelinedBodyCreation`, `DirtyTreeQuickInsert`, `BulkIndexInsert`, `PhysicsInternalFlushParallel`, `PhysicsQueueShrinkOnce`, `PhysicsPushParallel`, `PhysicsDestroyBatch`, `BodyRemovalSpread`, `NpcBodiesOneLock` | New collision of a streamed area is created, filed and removed on several threads or over several frames | game-thread and physics-thread hitch when thousands of static bodies arrive (foliage fields of ~1,000 bodies each) | none that helped: they tried `p.Chaos.EnableAsyncInitBody`, `p.Chaos.AccelerationStructureUseDirtyTreeInsteadOfGrid`, `p.aabbtree.DynamicTreeLeafCapacity`: no gain | stack samples in `ComputeIntermediateSpatialAcceleration`, per-step timers in their log | Chaos internals, ~470 KB of source together. Very large, and only for worlds that stream thousands of bodies at once |
| Water plugin set: `WaterCaptureFsrSkip`, `WaterCaptureNoRhiFlush`, `WaterCaptureNoOcclusionWait`, `WaterCaptureFastMeshScan`, `WaterInfoSkip`, `WaterRebuildSkip`, `WaterInfoSpread`, `WaterInfoAfterCrossing` | Epic's Water plugin's "water info" picture is redrawn less often and with less wasted work | render / game thread per redraw | no | stack samples | `UpdateWaterInfoRendering_RenderThread`, `UWaterSubsystem`. Only for a game that uses Epic's Water plugin |
| `ObjectReplaceCrashGuard` | A rare fatal error in `StaticAllocateObject` becomes a log line | crash guard | no | a crash report | only if we see `UObjectArray.cpp` fatal errors |
| `FrameGenAsyncCompute`, `FrameGenPacingTuning`, `FrameGenCameraInfo`, `FrameGenCrashGuard`, `FrameGenOffRaceFix`, `FrameRateLimitAtStart`, `CapSleepSkip` (off), `MenuCloseCapSkip` | AMD frame generation and frame-rate-cap handling | - | - | - | not for VR |

### A4. Diagnostics (the measuring tools, each off by default)

| Tool | What it records | How | Port size |
| --- | --- | --- | --- |
| `HitchLedger` | For every game-thread frame of 25 ms or more: where its time went, in four cuts (before the world update = async loading, travel, streaming visibility; the actor update = tick groups incl. the wait for physics; the rest = garbage collection, Slate, drawing, **the wait for the render thread**; the cap's sleep), plus the GPU frame time (`GGPUFrameTime`), whether the start-up shader build is running and how many pipelines it handed out, menu / load screen up, the player's position; every 10 s a summary so slow frames can be counted per hour `[src]` | clock reads at `UEngine::UpdateTimeAndHandleMaxTickRate`, `OnWorldPreActorTick`, `OnWorldPostActorTick`, `FTickTaskSequencer::ReleaseTickGroup`; a fixed ring, written to CSV by a background thread; `tools/stutter_ledger.py` ranks causes by ms per hour. **Blind spot they name: garbage collection is not timed on its own** `[docs]`. ~0.15 microseconds per frame in the self-test | 844 lines. Our `hitchlog.cpp` (b196) is the same idea; what theirs adds: the four engine cuts, the "sync" wait for the render thread, the shader-build counter and the per-hour summary |
| `HitchLedgerTickSplit` | Game-thread time per (tick kind, class of the ticked thing, tick group) in 2 s windows, and each slow frame's top 3 | timing stubs on the tick task's `ExecuteTick`, the tickables' `Tick`, the timer manager's three delegate calls and six direct calls of `UWorld::Tick`; ~45 ns per timed call, ~0.4 ms a frame in a crowd | 48 KB. Useful only when the game thread is the limit |
| `DoorDiag` | Per load: the load-screen timeline, each "stream all" wait, render-target pool misses | game-specific hooks | idea only |
| `[General] GpuMemoryRecord` | Every D3D12 heap and resource made and freed, with size, name, time, caller | device hooks, fixed table | 69 KB |
| `[General] GpuPassMarkers` | Render pass names into the crash breadcrumbs (AMD only) | `RHIPushEvent` / `RHIPopEvent`; costs 0.25-0.5 ms RHI a frame while on | AMD only |
| `[General] CrashReport`, `HangReport`, `GpuCrashReport` | On a crash, hang or GPU device loss: module + offset, stack, last 512 events, last minute of memory and frame times | exception handler + monitor thread | 164 KB; we have our own |
| start-up `[host]` line, `[stage]` / `[hook]` lines | How the game runs (Windows / Wine), where the DLL loaded, other mods' hooks met | - | - |

## Part B. Fixes that hang on Oblivion's own code (not portable; listed so the list is complete)

All `[docs: fix-index.md]`; the verdict "Oblivion-only" is `[inf]` from each row naming the old engine, Altar, or the
game's own classes and addresses.

**Weather and lights (the game's `AtmosphericToolRuntime` plugin).** `AtmosphereDirtyFilter` (the weather system re-marked the
sun, moon, fog and sky dirty ~3,700 times a second whether or not a value changed; found by counting `MarkRenderStateDirty`
calls; render thread 13-20 points less busy) · `AtmosphereLightFastPath`, `AtmosphereLightCloudPath` (brightness-only light
changes use the engine's light update instead of a full re-add). **The method carries over, the code does not:** count
`MarkRenderStateDirty` and `FScene::AddLight` per second in our game; a game that re-adds a light every frame pays the same way.

**NPC creation and pacing (38 rows).** `NpcCreationPacing` (far, unseen characters built under a per-frame budget) with its
sub-keys `PacingOwnerWalk`, `PacingHairActor`, `PacingFlowProgress`, `PacingBaseGate`, `PacingGateBoundFrames`,
`PacingGateCalmMs`, `PacingGateNearM`, `PacingGateShownHoldMs`, `PacingGateShownHoldEnd`, `PacingGateDueHold`,
`FadeInUnseen` · `NpcFadeInNoRebuild` (the fade-in no longer rebuilds every mesh each frame) · `CreatePreload`,
`CreatePreloadNear`, `CreatePreloadEarly`, `CreateAhead`, `CreateAheadSlackMs`, `CreateAheadPool`, `CreateAheadLevelled`,
`CreateAheadDueMs`, `CreateAheadMenuKeep` (character files loaded and characters half-built ahead) · `ClothRegisterLite`,
`ClothRegisterLiteRefresh`, `ClothBuildDefer`, `EquipRefreshOneSpawn`, `EquipRefreshKeepActor`, `EquipRefreshKeepCloth`
(robes built once instead of up to three times) · `AnimTeardownParallel`, `CreatureAnimPreload`, `PowerAttackAnimKeep`
(old-engine animation data) · `PerceptionLosPrefetch` (NPC line-of-sight checks on helper threads) · `RepathParallel`,
`RepathDefer`, `RepathEarly` (NPC path searches on helper threads) · `FarPawnMoveHalfRate`, `FarPawnMoveHz`, `FarHorseMove`
(far characters move at half rate) · `OtFrameTrim`, `LooseMissCache` (old-engine thread waits, missing-file lookups) ·
`WaterLineGate` (characters look for water only where there is water).

**Cells of the old engine.** `CellBufferPacedEvict`, `CellEvictSplit`, `HeadCancelNoWait`, `RowPreload`, `CellObjectPreload`,
`CellObjectPreloadRelook`, `FlowOverlapsOnce`.

**Start-up and loading of the old engine.** `ShaderScreenAfterDriverChange`, `ImpactPreload`, `StartupBarFinish`,
`PluginPrefetch`, `TopicSort`, `FormCastCache`, `OwnerScanHint`.

**Menus, map, settings (53 rows).** `DisplayModeCache`, `MonitorNativeFromWindows`, `FullscreenAllResolutions`,
`MonitorNativeCache` · `MenuFileCache`, `MenuFilePrefetch` · `MenuScreenshotFilter`, `ScreenshotReadbackConvert`,
`ScreenshotParallel`, `GpuMenuShot`, `GpuMenuShotSpare`, `GpuMenuShotProbeAhead`, `GpuMenuShotBuffersAhead`,
`MenuShotRebindFix`, `ScreenshotReadbackKeep`, `CaptureFsrCopySkip` · `SlotClickPayloadCopy`, `ItemSortMemo`, `ItemTileFast` ·
the map: `MapPopupSpread`, `MapPopupSpreadMouseQuiet`, `MapIconKeep`, `MapIconKeepInOpen`, `MapIconBuildOnce`,
`MapTileCarry`, `MapOpenSplit`, `MapOpenSplitIcons`, `MapOpenPageFirst`, `MapIconAhead`, `MapPageAhead`, `MapPageAheadIdle`,
`MapPageSlateAhead`, `MapLocalCaptureLazy`, `MapLocalCaptureOnce`, `MapLocalCaptureInsideLater`, `MapLocalShadersAhead`,
`MapLocalListOnce`, `MapHiddenListLater`, `MapPlayerTurnReuse`, `MapCaptureAnimWakeFix`, `MapTitleFix` · menu building:
`MenuPrebuildLoad`, `MenuPageAhead`, `MenuHintAhead`, `MenuOldHintDrop`, `MenuUnusedPageDrop`, `MenuPreviewRefreshOnce`,
`MenuPreviewRefreshLater`, `MenuGpuWarm`, `MenuOpenFlashFix` (uses the stock `r.AllowOcclusionQueries` for one frame),
`UnfreezeClothSkip`, `UnfreezeClothCarry`, `FrozenClothStretchFix`, `RestoreFsrAfterAltTab`, `VramCounterFix` · settings
rows: `HdrMenuRows`, `HudAspectRow`, `DlssRayReconstruction`, `HdrMenuBackground`, `HdrSaveThumbnail`, `HdrGamma22`.
All of these shorten or repair Oblivion's own menu opens (0.35-0.74 s down by 43-45 %), measured by timing the open.

**Saves.** `SaveBytesBulk`, `SaveBytesBulkRead`, `SaveThumbnailAsync`, `SaveRefIdIndex`, `SaveDataBulk`,
`AutosaveFollowsMenu`, `SaveThumbLeftoverFix`.

**Game bug fixes and crash guards of the game's own code (42 rows).** `NameLookupCrashGuard`, `PrePlacedRecordGuard`,
`RiderBindGuard`, `FurnitureStandUpFix`, `GateParentStateFix`, `TrapCrashGuard`, `HorseFadeCrashGuard`,
`StarlightWorldChangeFix`, `StarlightLoadFix`, `SceneClockCarry`, `SwitchLookRestoreFix`, `StuckEffectLookFix`,
`EffectShaderAfterLoadFix`, `PersuasionSubtitleFix`, `PersuasionWheelResetFix`, `CloudEmptyLayerFix`,
`PairedRefLoadedGuard`, `GoneObjectCommandGuard`, `TaskMapReadGuard`, `PadBluetoothFix`, `RiddenHorseRemovalFix`,
`BowSneakAttackFix`, `ArmsAfterSwimFix`, `CompassMountedHeadingFix`, `HorseTurnDeadBand`, `WeaponCameraStateFix`,
`InventoryScriptWalkFix`, `WorldSoundPositionFix`, `SwimSoundPositionFix`, `WaterVolumeDryGroundFix`, `ArrowHitSoundFix`,
`HavokPickWarningGuard`, `PairReleaseOnce`.

**Already judged by us, listed for completeness.** `RdgParallelTranslate` (+ its defrag guard and frame fence),
`RdgSubmitBatch`, `RdgSubmitBatchMacOff` (the batching off under Wine on a Mac), `ViewRenameGuard`.

## Part C. What they tried and did NOT ship (saves us the same tests) `[docs: research.md "Tried and not shipped"]`

- `r.RDG.Events=0`: render thread -0.3 ms a frame, no fps change on their PC, and it removes the pass names profilers use.
- `D3D12.ResidencyManagement=0`: submission thread -16..-21 %, RHI thread -6 %, no fps change, risky under 16 GB of video memory.
- `r.RDG.ParallelExecute.PassMin` 4 or 8: a third fewer command lists, nothing else.
- `tick.AllowAsyncTickDispatch`, `tick.AllowAsyncTickCleanup`, `a.ForceParallelAnimUpdate`: at most 0.07 ms.
- `r.Streaming.PoolSize 6000`, `p.EnableDeferredPhysicsCreation 1`: no effect on travel hitches.
- UE 5.4+ defaults tried on 5.3 (the PSO precompile pool with a warm cache, `r.RayTracing.AsyncBuild`, transient skin-cache
  scratch, a bigger upload heap): nothing beyond noise.
- Spreading GPU work of newly streamed geometry (`r.LumenScene.SurfaceCache.CardCapturesPerFrame`,
  `r.RayTracing.Geometry.MaxBuiltPrimitivesPerFrame`): the 4K GPU spike is resolution-bound work, not these builds.
- **A contradiction to keep in mind:** the same table says `s.AdaptiveAddToWorld.AddToWorldTimeSliceMax 2` and
  `s.LevelStreamingComponentsRegistrationGranularity 2` gave "no gain" (4K, 2 + 2 runs, one spike window), while the later
  shipped `StreamRegisterGranularity=1` / `StreamInBudget=1` report clear gains on other roads. So the gain depends on what
  streams in (many heavy components per actor), and is not a given `[inf]`.
- Their own summary of the GPU side: virtual shadow maps, Lumen reflections, Nanite's visibility buffer and post-processing
  are the big GPU costs and **"we found nothing to save without changing the look"**.

## Part D. The five most likely to help Silent Hill 2 in VR (RHI / render thread indoors, graphics card outdoors, stutter on first visits) `[inf]`

A plain warning first: **nothing in this project makes the graphics card's work smaller without changing the picture**
(their own words, Part C), so it has nothing for our outdoor limit; and their big render / RHI thread win was the
parallel translation we already measured as no gain here. What is left for us is mostly the first-visit stutter.

1. **`StreamRegisterGranularity` + `StreamInBudget`: three engine variables, no code.**
   `s.LevelStreamingComponentsRegistrationGranularity` 10 -> 1, and smaller per-frame budgets for adding and reading
   (`s.AsyncLoadingTimeLimit`, the AddToWorld time slice). Aimed exactly at long frames while a new street streams in. Price:
   the new part shows 0.1-0.8 s later. Measure before: long frames on new ground with our `hitchlog`, split into "async
   loading" and "adding to the world" the way their ledger cuts the frame. If the cvars help, the only code worth writing is
   putting the stock values back while our load screen is up.
2. **`ParallelFileReads`: the first-visit-per-session file wait.** It is the one fix whose symptom is "slow only the first
   time a place is seen in a session, because Windows has not read those blocks yet": the render thread waits 8-9 ms for a
   burst of texture blocks read one after the other. Measure before: time the render thread's wait in the virtual-texture /
   texture streaming request in long frames on new ground (their probe logged every request and read). Port: one function of
   the container reader, medium, with a real self-test; re-read it in 5.1 first.
3. **The graphics-memory "keep" family: `UploadMemoryKeep`, `GpuPoolKeepMB` (then `GpuPoolSpareAhead`, `ResidencyFreshNew`).**
   Texture and buffer blocks destroyed 20 frames after going empty and re-made at the next burst, 1-9 ms on the render thread
   each, 35-43 ms for a brand-new 64 MB block, worse near the video-memory budget, which is where VR sits. Free first test:
   `d3d12.FastAllocator.MinPagesToRetain` 5 -> 24. Measure before: count D3D12 pool creations per minute on a walk through new
   streets against flat video-memory use (their sign that the same memory is being re-made). Port: medium for the two keeps,
   large for the spare.
4. **The two start-up / live switches for the render and RHI threads: `r.GPUScene.ParallelUpdate 1` and
   `d3d12.AllowPoolAllocateIndirectArgBuffers 1`** (plus `r.Nanite.Streaming.NumInitialRootPages 3072` as a cheap guard against
   one long freeze). No code, already in our 2026-12-20d list; what is new is their own verdict: the first is a real gain only
   when many instances arrive at once (50 -> 40 ms worst frame), the second is "small, removed no visible stall". Worth one
   A/B/A each, not more.
5. **The shader-build state at the start of play (`PsoPrecompileFast`'s finding), read with a ledger column.** Their stock game
   kept building the bundled pipeline cache at the slow "background" pace for 100-200 s into play, with lower fps and longer
   load screens meanwhile. One number answers it for us: is `FShaderPipelineCache` still precompiling when the player has
   control, and for how long? If yes, the pace is set by engine variables and a start-up wait; if no, drop it.
   `r.pso.PrecompileThreadPoolSize` only matters with a cold driver cache (their warm-cache result: no difference).

Runners-up, in order: `GcPassAfterBusy` (only if a 7-17 ms collection pass is found inside our long frames; their ledger
cannot see it directly, a timer round the pass can); `LumenScanCull` (only if Lumen's scene update shows real helper-thread
time in the town: their cost comes from two million object groups, a town has far fewer); `StreamOutEndPlaySlice` (if the
long frames sit at stream-OUT); `CaptureShadowPoolKeep` (one check: scene captures with virtual shadow maps on);
`DrawBehindLoadingScreen` as an idea for SH2-073 / SH2-089.

## Credit and licence

Everything above is LTSharpe's research and code (MIT, github.com/LTSharpe/OblivionRemasteredPerformanceFix); several fixes
are their backports of Epic's later engine changes, each named with Epic's commit in their docs. Anything we port carries
their name, the link and the MIT text, as agreed on 2026-12-25.
