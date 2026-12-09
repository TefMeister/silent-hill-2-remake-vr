# 2026-12-09 reader: where the shared blocking map is stamped "done this frame", and the per-view order (b063 / SH2-035)

From: the background reader of the 2026-12-09 live session (desk work only, the exe on disk, nothing run, nothing attached).
For: the owner of `ENGINE-DOSSIER.md` section 28 and `modding-notes/2026-12-09-one-blocking-map-...md` (fills "Not located: where the object's frame number is written").
Method: `dev-archive/recon/2026-12-09-shared-light-store/xscan.py` plus a throwaway reader of the `.pdata` chained unwind entries (the pieces `xscan func` prints are often chained fragments, not whole routines: 0x143384D28 is one; its real start is 0x143384B60). No listings kept.

## 1. The stamp is written at the END of the whole per-view update `[inferred-static 2026-12-09]`

- The routine at 0x143384D28 is a fragment of **0x143384B60** (chain 0x143384B60 -> 0x143384B83 -> 0x143384D28; prologue `mov r11, rsp; push rbp; sub rsp, 0x7A0`). In it: rdx = the view, r8 = the scene, r9 = the view's own distance-field info (view + 0x26E0). The test at 0x143384D7A..D94 only READS +0x30 / +0x34.
- 0x143384B60 has exactly one caller: 0x1433A8621 in **0x1433A8520** (the whole per-view distance-field update; Epic's `UpdateGlobalDistanceFieldVolume` by shape). It first calls 0x1433A8300 (camera-offset routine, same "already done" test, skips when stamped), then 0x143384B60, then records all GPU update passes.
- **The write: 0x1433AE95F..0x1433AE982, the last thing before the routine's only `ret` (0x1433AE99D):** `map = view.record[+0x2488] -> [+0x25A0]`; `byte [map + 0x34] = 0`; `dword [map + 0x30] = [view + 0x10 (family)] + 0x84`. Every exit path reaches it (the "no distance-field objects" early exit at 0x1433A85C9 too).
- The map object's constructor (0x1437CCCD0, called at 0x1437D0B43) sets +0x30 = 0, +0x34 = 1 (first frame), +0x35 = 0, +0x36 = 0.
- So: the first view through 0x1433A8520 records the full update, THEN stamps the object; any later view with the same family frame number skips. The stamp is written after the update is recorded, never before.

## 2. Who calls it, in what order `[inferred-static 2026-12-09]`

- 0x1433A8520 has one caller: 0x14335F373 in 0x14335EFB0, inside a plain loop `for i = 0 .. renderer[+0x4D0]-1` over `renderer[+0x4C8] + i * 0xB5E0` (the renderer's view array, view size 0xB5E0), in index order, one call per view, after setting that view's GPU mask (view + 0x13B0). 0x14335EFB0 is called from 0x1433627AD (in 0x143360F00) and 0x1435DD0F4 (in 0x1435DBFF0).
- One renderer = one view family, so every view in that loop has the same family and frame number `[inferred-static; that all views of one renderer point at the same family is Epic's design, not re-checked in this exe]`.
- With `VR_RenderingMethod` 0 (native stereo, the plugin's START_SAFE default) the injector's two eyes are two views of one family `[reported: UEVR's documented behaviour; the 2-entry ViewStates list seen live 2026-12-05 fits]`. Then view 0 updates and stamps, view 1 skips, all within one render-thread pass and one render graph: the skip can only happen AFTER the other view's update was recorded.
- Which eye is view 0 does not matter: whichever runs first updates with its own camera (6 cm apart, the clipmaps snap to a page grid), the other reuses it `[inferred-static]`.

## 3. The skipped eye still gets the whole map `[inferred-static 2026-12-09]`

- The map object owns the GPU textures: pooled references at +0x290, +0x2A0, +0x2A8, +0x2B0, +0x2B8.., +0x2D0 (created when +0x290 is null, 0x143384F18). Before the skip test, every view's info gets add-referenced copies of them (info + 0x230/0x238/0x240/0x248/0x250/0x258/0x270 at 0x1433853DE..0x14338583B).
- In the clipmap loop, a skipped clipmap (`[rsp+0x49]` set, 0x143385D9B -> 0x143386B2E) still writes the view's info clipmap bounds (stride 0xE60) from the shared clipmap state ([r14 + 0x0..0x14]). Only the update-region lists stay empty, so 0x1433A86DD..0x1433A8751 sees "nothing to update" and records no update passes for that view.
- So with one object the second eye reads the same textures and clipmap layout the first just updated. "Right eye open-sky bright" is NOT what this code predicts for one family `[inferred-static; the live test decides]`.

## 4. Side effects of sharing, read from the same code

- `[inferred-static]` Scene changes are appended to the map's clipmap lists by EVERY view (0x143385B40..C55, before the skip test). With one object they are appended twice a frame: the first view's copy is used up by its update, the second view's copy (the same boxes) waits and is redone at the next update. Harmless to the picture; some extra update work. `[hypothesis]` small.
- `[inferred-static]` With the frame warp on (`VR_RenderingMethod` 3, one eye per frame) the frame numbers differ, nothing is skipped, and the shared map is updated by each eye in turn. Still one consistent map, no saving.
- `[inferred-static]` Race at the swap: 0x143384B60 reads the pointer once (cached at [rsp+0x50]), but 0x1433A8300, 0x1433A89F4, 0x1433A8C82 and the stamp each re-read record + 0x25A0. A swap landing inside one view's update can stamp or clear +0x36 on the other object: one frame wrong at most.
- `[inferred-static]` Leak on "the eye records changed; starting over": the right eye's own object keeps the use count the old record had, and nobody owns it any more (its GPU textures stay allocated). One leak per re-share; not a crash.
- `[inferred-static]` Way back (switch 0): the right eye's own map heard no scene changes while parted from it (its lists were never appended), so it is stale where things changed. A full map rebuild (`r.AOGlobalDistanceFieldForceFullUpdate` one frame) is needed, not only the light store. Check that `lightfresh::request` in the mode used does the map step.

## 5. If sharing still fails live: the safe alternative (sketch, nothing built)

- **Copying the left object into the right per frame is not safe and does not work:** the content is on the GPU in textures the object owns (+0x290..+0x2D0, add-referenced pointers); a byte copy of the 0x2D8 bytes would copy texture pointers without counts (a double free later) and the vtable/use count, and copying only the bookkeeping (+0x30..+0x288: six blocks of 0x58 from +0x38, counter +0x248, offset +0x250..+0x260, +0x288) would make the right object claim content its own textures do not have. A real copy means GPU texture copies on the render thread: not minimal.
- **Minimal alternatives, in order:**
  1. Keep two maps but make their schedules identical: staggered updates off (0x147E18864, `r.AOGlobalDistanceFieldStaggeredUpdates` 0), so each eye updates every clipmap every frame. A console setting, no code. Costs the staggering saving. `[hypothesis]` that the staleness is a schedule effect.
  2. lightfresh's full rebuild as now (proven 8 of 8, 10 ms once).
  3. If sharing works but something odd stays: share the other way round (left gets right's pointer); by section 2 it should make no difference, so a difference would itself be a finding.

## What was measured vs guessed

- Read from the exe (addresses above): the stamp's place and order, the single call chain, the view loop, the texture ownership, the constructor's initial flags, the skip path filling the info.
- Not measured: anything live; that native stereo is one family (UEVR behaviour + the 2-entry list); the names (Epic's routine names are from memory of the public source).
