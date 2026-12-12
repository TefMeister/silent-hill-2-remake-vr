# /gr 2026-12-12 -> engine-research: the render graph's worker way, from the public record

**For:** ENGINE-DOSSIER §6 (frame time), which has no entry yet for the render graph's RHI-thread replay; and the open
points of `modding-notes/2026-12-10h-the-cores-test-...` §3 and `modding-notes/2026-12-11-the-cores-test-part-2-...` §6.

**What it answers.** 12-10h §3 says: *"Epic left it off in 5.1 and switched render-graph parallel translate on only in
later engine versions `[reported, from memory]`."* The 12-11 note §6 says: *"If it is the extra lists: the narrower
version (the worker way only for lists over a draw threshold)."*

**Found** (topic: [`external-research/topics/2026-12-12-the-render-graph-worker-way-in-public.md`](../../external-research/topics/2026-12-12-the-render-graph-worker-way-in-public.md)):
a 2023 Epic forum question saw `bParallelTranslate` always false in `FRDGBuilder::SetupParallelExecute` (a public
source for the "from memory" line); Epic's own replies of 2025 and 2026 say parallel translation costs submit-thread
and card time until the lists are fewer and bigger (MaxCommandsPerTranslate 256 -> 2048 cured it in 5.5); in UE 5.4.4
`r.RDG.ParallelExecute.PassMin` / `PassMax` (defaults 1 / 32) decide how many contiguous passes share one worker
list `[reported]`.

**Suggested change.** Swap the tag on the 12-10h line for `[reported 2026-12-12]` with the forum link, and add to §6 /
the SH2-049 FLAT row: before writing the code cave, try the three bytes with PassMin 8 or 16 and PassMax 64 or 128
(both settings are in this exe) and count lists per frame at the town `[hypothesis: 5.1's grouping not seen]`.
