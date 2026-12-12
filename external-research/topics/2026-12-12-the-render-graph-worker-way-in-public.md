# The render graph's "one-thread way" is on the public record, and so are the knobs that make the worker way pay

**Status:** 🆕 new · **Priority:** high. Bears on `[ID SH2-049]` (the worker way: pays at the armory, loses in the
town) and on the open points of `modding-notes/2026-12-10h-...` (the three bytes at 0x3fea038) and
`modding-notes/2026-12-11-the-cores-test-part-2-...` (section 6, "if it is the extra lists: the narrower version").

## What is public

Read online on 2026-12-12 (Epic's developer forum, a community copy of the UE 5.4.4 settings with source excerpts).
Nothing was downloaded, nothing copied. All `[reported 2026-12-12]` unless tagged otherwise.

1. **The render graph asked for the one-thread way by design in that era.** A June 2023 forum question
   (ssentinel96, engine version not given) found that `QueueAsyncCommandListSubmit` only translates in parallel
   when a parallel pass set's `bParallelTranslate` flag is true, and that `FRDGBuilder::SetupParallelExecute` always
   left it false. No answer from Epic on the page. This is the same thing our reader and the 12-10h note found in the
   game's own code (the constant "priority disabled" at the render graph's one call), seen by someone else in
   Epic's source. So the note's line "Epic left it off in 5.1" `[reported, from memory]` now has a public source.
2. **When Epic did switch it on, it cost time until the batches were made bigger.** A July/August 2025 thread
   ("Why ParallelTranslate made our game slower?", the version discussed is 5.5): turning
   `r.RHICmd.ParallelTranslate.Enable` on cost the poster about 1.6 ms a frame (i7-13700 + RTX 4060); Lance Chaney
   (Epic) reproduced about 0.2 ms in an empty project. Luke Thatcher (Epic) gave the cause: with parallel
   translation, the thread that submits to the card does much more work (in 5.5 the D3D12 barrier tracker makes many
   more small barrier command lists), so the card starts each frame later. The cure that worked: fewer, larger
   translate jobs, `r.RHICmd.ParallelTranslate.MaxCommandsPerTranslate` from its default 256 to 2048 ("the sweet
   spot"; another user won at 1024). Epic said 5.6 removed that barrier tracker.
3. **Many small command lists also cost on the card.** A July/August 2026 thread (5.5 -> 5.7, RTX 3050/3060): the
   same frame got slower on the card because small passes were split into many small command lists; turning
   `r.RDG.ParallelExecute` off helped, `r.RDG.ParallelExecute.PassMin 16` helped less. The poster's colleague
   measured that putting all render-graph jobs back on the RHI thread cost about 5 ms, i.e. by 5.7 the render graph's
   lists ARE translated on workers by default. Luke Thatcher (Epic) suggested counting `ExecuteCommandLists` calls per
   frame before and after, which is what our `count.py` already does.
4. **How the render graph groups passes into one worker list (UE 5.4.4 excerpts on the community settings wiki):**
   `r.RDG.ParallelExecute.PassMin` (default 1, "the minimum span of contiguous passes eligible for parallel execution
   for the span to be offloaded to a task") and `r.RDG.ParallelExecute.PassMax` (default 32, the maximum span). In
   `SetupParallelExecute` a run of eligible passes becomes a parallel set only when it reaches PassMin, and the set is
   closed and a new one started when its workload reaches PassMax. 5.1's version of this code was not seen.

## What it means for us

- The town loss fits the public pattern exactly: the worker way adds lists, and each extra list is more
  finalize-and-submit work for the one thread that hands work to the card, plus small lists on the card itself
  `[hypothesis, matching items 2 and 3; our own note named the same suspect]`.
- **A cheaper first try than the code cave of the "narrower version":** with the three bytes in, raise
  `r.RDG.ParallelExecute.PassMin` and `PassMax` so the same passes go out as fewer, bigger lists (for example PassMin
  4 / 8 / 16 with PassMax 64 / 128). Both settings are named as present in this game in our reader's list of
  2026-12-10 (`dev-archive/recon/2026-12-10c-rhi-thread/reader-rhi-thread-limit.md`); they are console settings, so
  they can be flipped live through the connector or `sh2vr_devcvars.txt` `[hypothesis: that 5.1 groups passes the way
  5.4.4 does was not checked]`. Measure lists and submits per frame with `count.py` at the town start and at the
  armory, each way, A/B/A, as the 2026-12-11 note already lays out.
- Do not look for `r.RHICmd.ParallelTranslate.*` in this game: everything public about those settings is 5.5 or
  later `[hypothesis; a string search of the exe settles it in seconds]`.
- Nothing public was found about UEVR and this game's RHI thread specifically (one search; only flat-screen
  settings lists and the traversal-stutter patch, already known).

## Next step it unlocks

`[FLAT]` on the pretend headset, the named armory save and a town spot: the three bytes in, then PassMin 1 / 8 / 16
(PassMax 32 / 128), frame time and `count.py` each; if fewer lists turn the town's loss into a win, the worker way can
become the default with the grouping settings beside it in `tuning.cpp`.

## Sources

- ssentinel96, "Why Parallel translation of RHI Command is implemented but not come into effect on all platforms?",
  Epic Developer Community forum, 2023-06-19: https://forums.unrealengine.com/t/why-parallel-translation-of-rhi-command-is-implemented-but-not-come-into-effect-on-all-platforms/1204370
- "Why ParallelTranslate made our game slower?", Epic Developer Community forum, 2025-07/08, replies by Lance Chaney
  and Luke Thatcher (Epic): https://forums.unrealengine.com/t/why-paralleltranslate-made-our-game-slower/2653204
- "Worse GPU performance on RTX3060 after migration from UE5.5 to UE5.7", Epic Developer Community forum, 2026-07/08,
  reply by Luke Thatcher (Epic): https://forums.unrealengine.com/t/worse-gpu-performance-on-rtx3060-after-migration-from-ue5-5-to-ue5-7/2834437
- indxzero, UE 5.4.4 console-variable wiki, `r.RDG.ParallelExecute.PassMin` and `.PassMax`:
  https://indxzero.github.io/ue544cvarwiki/articles/r.rdg.parallelexecute.passmin ·
  https://indxzero.github.io/ue544cvarwiki/articles/r.rdg.parallelexecute.passmax
