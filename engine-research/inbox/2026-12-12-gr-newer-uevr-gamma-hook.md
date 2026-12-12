# /gr 2026-12-12 -> engine-research: what mainline UEVR has that our AFW build lacks (SH2-061)

**For:** ENGINE-DOSSIER §13 (the early-start crash) and the board row `[ID SH2-061]`, whose first step reads:
*"read what changed between PureDark's fork base and the newest UEVR nightly (the stereo hook's null-pointer handling
above all: the start crash at exe+0x2ae8984 is inside UEVR, twice on 2026-12-10)"*.

**Found** (topic: [`external-research/topics/2026-12-12-what-a-newer-uevr-would-bring.md`](../../external-research/topics/2026-12-12-what-a-newer-uevr-would-bring.md)):
PureDark's AFW split from praydog's UEVR on 2026-07-26; mainline has only four commits since, none after 08-30, and
none touches the stereo hook's null-pointer handling `[measured 2026-12-12, GitHub compare]`. One of them, PR #433
(Remleo), fixes the render target gamma hook writing into a wrong slot of the function table when the slot search
fails, and names Silent Hill 2 (slot 5) as a game where, with the matching UESDK fix, it now installs properly and the
second eye's gamma matches the first `[reported]`. AFW has neither change `[measured]`.

**Suggested change.** Add to §13 / SH2-061: first read a kept UEVR log for a failed gamma search directly before
"Hooked FRenderTarget!" (that is the bad pattern); if present, our build corrupts a render-target function table on
every start, a candidate to compare the start-crash stacks against `[hypothesis]`.
