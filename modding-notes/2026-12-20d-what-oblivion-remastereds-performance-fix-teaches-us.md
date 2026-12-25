# 2026-12-20d: what the Oblivion Remastered performance fix teaches us (SH2-049 and more)

> **2026-12-24, measured on the real headset (note 2026-12-24): their explanation holds (the worker way alone loses 0.7 ms, bundling
> removes the loss), but against the game's own way SH2 gains nothing. Stays off.**

Tefa (2026-12-20): *"the mod that increases performance massively for Oblivion Remastered ... is there anything you can
use in this game from these mods, as they are for UE5 games"*. Read, nothing run: the three downloads (2.0.2 Steam, OBSE64,
GamePass; the Steam zip's hash matches the author's own GitHub release, so they are genuine), the 2,591-line settings file
and the project's `docs/how-it-works.md`. Project: LTSharpe/OblivionRemasteredPerformanceFix on GitHub, **MIT licence**,
built by its author with Claude Code. Their DLL patches Oblivion Remastered's exe (UE 5.3) at about 40 places, each checked
against that exe's bytes, so **the DLL itself cannot work in Silent Hill 2** (UE 5.1, other code). What carries over is the
findings and the ideas, each re-done against our exe. (A lookalike repo under another account exists: only the author's.)

## 1. The big one: their "parallel translation" IS our worker way [SH2-049], and they found why it loses

- Our `rdgworkers.cpp` (b086) flips the render graph's one-thread request so every pass list is translated by a worker
  thread. Theirs (`RdgParallelTranslate`) does the same for UE 5.3 ("Unreal 5.5 made this the default"), for +22-25 % fps
  where the RHI thread is the limit `[reported, their measurements]`. Ours won 0.25-0.67 ms indoors and LOST 0.40-0.47 ms
  outdoors (2026-12-17, n=3), so it stayed off.
- **Their explanation of the loss** `[reported]`: each worker's chunk goes to the graphics card as its own package (about
  115 a frame instead of 5), and the driver pauses at every package boundary: 2-3 ms of GPU time a frame, which only shows
  where the GPU is the limit. That is our pattern: outdoors in VR the card is the limit `[hypothesis: fits, not measured
  for us]`. **Their cure, `RdgSubmitBatch`**: hold finished chunks up to 1 ms and hand them over in groups of up to 32,
  through the engine's own existing merge; same commands, same order.
- **Our cheap first try, no code:** Silent Hill 2's exe has the engine's own merge and submit settings as console
  variables `[read: the exe's strings]`: `r.RHICmdMergeSmallDeferredContexts`, `r.RHICmdMinCmdlistForParallelSubmit`,
  `r.RHICmdMinDrawsPerParallelCmdList`, `r.RDG.ParallelExecute.PassMin` / `PassMax` (how many passes share one worker list,
  defaults 1 / 32 `[reported]`). With the worker way on, raise PassMin and/or turn the merge on, and time the outdoor street
  again A/B/A. If the switches cannot make big enough packages, port their batching (a hook at the submit; MIT, credit).
- **A safety point we did not know** `[reported]`: with parallel translation, a buffer the RHI thread moves at the frame's
  start can leave a view pointing at freed memory (Epic's UE-217692, fixed in 5.5); they saw one crash from it. Their
  guard: a frame fence, or pause the buffer tidying while translation runs. **Ours has no such guard**: before the worker
  way is ever a default, it needs one (or the tidying off while it runs).

## 2. Cheap switch tests (the cvar exists in our exe `[read]`), each an A/B/A on the pretend headset

| their fix | the engine switch in SH2 | what it does |
| --- | --- | --- |
| GpuSceneParallelUpload | `r.GPUScene.ParallelUpdate` | streamed-in objects' scene data written on all helper threads, not one (they saw up to 50 ms waits) |
| (Lumen scene) | `r.LumenScene.ParallelUpdate`, `r.LumenScene.PrimitivesPerTask` | read the current values first |
| PSO precompile | `r.pso.PrecompileThreadPoolSize*`, `...PercentOfHardwareThreads` | shader preparation threads: fewer first-time hitches |
| StreamRegisterGranularity | `s.LevelStreamingComponentsRegistrationGranularity` | how much of a streamed level registers per frame (town hitches) |
| (loading) | `s.AsyncLoadingTimeLimit` | loading time per frame |
| IndirectArgBufferPool | `d3d12.AllowPoolAllocateIndirectArgBuffers` | 5.5's default |

## 3. Ideas that would need code (only if a measurement says the cost is there)

- **LumenScanCull** (Epic's 5.6 idea backported): Lumen's per-frame check of every object for its cards, 37-44 ms of helper
  thread time summed in their open world down to 3-3.7. Measure first whether Lumen's scene update is a real cost in our
  town (the profiler's `LumenScene` stats).
- **LumenCardsNarrow**: send only changed card table entries (0.8 ms render thread on a ride in theirs).
- **StreamBehindLoadingScreen / DrawBehindLoadingScreen**: their loading-screen work; worth a read for SH2-073 (the world
  spinning behind our loading screen).

## 4. Credit

Everything above is LTSharpe's research (MIT); anything we port is credited in our credits file and the commit.

## 5. Permissions (added 2026-12-20 /ms, Tefa pasted the mod's Nexus permissions)

The GitHub repo says MIT, but the author's Nexus page asks people to ask first before modifying the files, using their
assets, using them with generative AI, or making forks, and **does not allow converting them to other games under any
circumstances** (corrected 2026-12-25: this note said "ask first" for that too). The two disagree, so we follow the stricter one:
**the findings and ideas (which engine switches to try, why the worker way loses) are ours to use, with credit; none of
their code is ported, and none of their files uploaded, until the author says yes.** Checked: nothing of theirs is in our
mod today. Their three zips stay on this PC, never in a repo.

2026-12-25: a message to the author was written for Tefa to send (what we used, which of the two permissions counts for the
source, and a yes or no per fix: ViewRenameGuard, RdgSubmitBatch, LumenScanCull, LumenCardsNarrow, the two loading-screen
ones). The author answered the same day: **the source on their GitHub may be used under its
MIT terms** (name, link and licence text with anything taken). The Nexus files are not part of that. The rule above is replaced
by this for the GitHub source; what is worth porting is judged in `2026-12-25b`, section 2.
