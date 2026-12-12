# What a newer UEVR would bring (SH2-061): a gamma-hook fix that names this game, and an eye-staleness guard in joeyhodge's fork

**Status:** 🆕 new · **Priority:** medium-high. Answers the first step of `[ID SH2-061]` ("read what changed between
PureDark's fork base and the newest UEVR nightly"), and adds a check for the start crash inside UEVR
(exe+0x2ae8984, seen again on 2026-12-10).

## What is public

Read online on 2026-12-12 through the GitHub API (commit lists, compares, commit messages and diffs in the viewer).
Nothing was downloaded, nothing copied. All `[reported 2026-12-12]` unless tagged otherwise.

1. **How far apart they are `[measured 2026-12-12, GitHub compare]`.** PureDark's `AFW` branch (newest commit
   2026-08-20) split from praydog's UEVR at 74b76bc (2026-07-26). praydog's master has had only **four** commits since
   then, and none at all after 2026-08-30 (its head 4ee5c6b is UEVR-nightly 01143; PureDark's own `master` branch sits
   on the same commit). So "a newer mainline UEVR" means exactly these four, against the 50 commits of AFW work:
   - 1bf5922 (08-23): a build-date fix in the CI, nothing at run time.
   - 90d1c81 (08-27, praydog): "D3D12: fix long standing bug with barrier transitions of destination" (the copy
     helper's barrier for the destination picture).
   - **0ff01bd (08-30, Remleo, PR #433): "FRenderTarget: fix the gamma hook landing on a garbage vtable slot."** The
     check for the gamma slot compared an empty "not found" value with 0, which reads as "found"; UEVR then wrote its
     gamma function into whatever slot that gave and swapped the render target's function table for that copy: a
     silent corruption. In the UEVR log it shows as a failed search followed by "Hooked FRenderTarget!" on the next
     line, and the second eye keeps the gamma the hook was meant to fix. The commit message says that with this fix
     and a matching search fix in praydog's UESDK, the hook installs properly on **Silent Hill 2** (gamma slot 5), The
     Outer Worlds 2 and Gylt, "and the second eye matches the first".
   - 4ee5c6b (08-30, praydog): the UESDK update that carries that search fix (UESDK itself is not public to us; the
     API answers 404).
   PureDark's AFW branch has neither the fix nor that UESDK (it uses its own UESDK copy since 2026-07-14)
   `[measured 2026-12-12, AFW commit list]`.
2. **joeyhodge's fork (default branch `ue57performance`) is the busy one:** about 20 commits since 11-26, mostly
   other games. One that touches our set-up: **4c6a656 (2026-12-08), "Add an opt-in guard for stale OpenXR eye
   submits"**, in the release `121126protonwinepatches_pr46` (2026-12-11). Setting `OpenXR_GuardNativeFixStereoSubmit`
   (menu: "Guard Native Fix Stereo Submit (Experimental)"), off by default. It only runs for D3D12 with the Native
   Stereo Fix on and the ordinary packed OpenXR submit (not with texture-array submit, async wait or wait-only
   pacing). When the right eye's packet is a stale one (the engine did not draw both eyes after a split; a short miss
   of one or two engine frames), it skips handing the scene to the headset for that one frame and keeps the separate
   UI layers; the menu counts the frames it withheld. Its own warning: both eyes may briefly lose the scene.
3. **Unchanged:** praydog/UEVR (last push 2026-08-30), UEVR-nightly (01143), PureDark's AFW (beta.6 of 2026-08-13;
   last push 2026-10-30), praydog/SH2R-UEVR (2024-11-30), jbusfield/SH2_UEVR (2026-10-19) `[measured 2026-12-12]`.

## What it means for us

- **A one-minute check with no change to anything:** search a kept UEVR log of ours for "Hooked FRenderTarget!" and
  the line just before it. A failed gamma-slot search right before it means our AFW build writes into a wrong slot of
  the render target's function table on every start `[hypothesis until the log is read]`. That is memory corruption
  inside the game's own render target; whether it has anything to do with the null-pointer start crash inside UEVR at
  exe+0x2ae8984 is not known `[hypothesis]`, but it is the one crash-shaped difference between our build and the
  nightly that names this game.
- It may also matter for anything that differs between the eyes in brightness or colour (the commit says the second
  eye keeps the unfixed gamma) `[reported for this game; not seen by us]`.
- For SH2-061 itself: moving to the nightly gains these four commits and loses everything in AFW (the frame warp, the
  Native Stereo Fix as we use it from b058, PureDark's UESDK fixes). A cherry-pick is not ours to do in his file; the
  cheaper paths are (a) the log check above, (b) asking PureDark whether a beta.7 picks up #433, or (c) joeyhodge's
  fork, whose AFW flavour beta.6 already ships, and which keeps adding Native Stereo Fix work such as the guard in
  item 2 `[inferred from the release notes of beta.6 and the fork's log]`.
- The guard in item 2 is the public tool for what we call eye lag (two eyes showing two game moments): it trades a
  stale right eye for one dropped scene frame. Only worth a try if eye lag is seen with the Native Stereo Fix on.

## Next step it unlocks

`[PD]` read the newest kept UEVR log for the gamma-slot lines. If the bad pattern is there: the start-crash dumps'
stacks against the render target's function table, then a 20-start comparison of the AFW build against
joeyhodge's newest release (the plan SH2-061 already names).

## Sources

- praydog, UEVR, compare of the AFW base and master, commits 1bf5922, 90d1c81, 0ff01bd, 4ee5c6b: https://github.com/praydog/UEVR/commits/master
- Remleo, UEVR PR #433 "Fix the gamma hook landing on a garbage vtable slot" (merged 2026-08-30): https://github.com/praydog/UEVR/pull/433
- PureDark, UEVR AFW branch and releases: https://github.com/PureDark/UEVR/tree/AFW · https://github.com/PureDark/UEVR/releases
- joeyhodge, UEVR fork, commit 4c6a656 and release `121126protonwinepatches_pr46`: https://github.com/joeyhodge/UEVR/commit/4c6a656 · https://github.com/joeyhodge/UEVR/releases
- praydog, UEVR-nightly (checked, no change): https://github.com/praydog/UEVR-nightly/releases
- praydog, SH2R-UEVR and jbusfield, SH2_UEVR (checked, no change): https://github.com/praydog/SH2R-UEVR · https://github.com/jbusfield/SH2_UEVR
