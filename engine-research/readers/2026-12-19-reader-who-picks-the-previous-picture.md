# 2026-12-19 reader: who picks "the picture of the frame before" for Lumen's screen traces [ID SH2-045]

Static only, exe on disk, nothing launched. Scripts and disassembly: `dev-archive/recon/2026-12-19-sh2-045-picture-lists/reader/`
(fn.py, members.py, callers.py, dispref.py and the fn_*.txt dumps). Addresses are exe VAs (base 0x140000000).

## The chooser: exe 0x14355B560 (SetupHZBScreenTraceParameters)
`[inferred-static]` Args: rcx = output parameter block, rdx = graph builder, r8 = View, r9 = scene textures.
Called by Lumen reflections (0x143562A73, in 0x1435625D0 "TraceScreen(%s)") and the bounce light's screen-probe traces
(0x143583F6C, in 0x143583EA0, itself called at 0x1435A8476). No TemporalAAHistory / DLSS-sheet branch.

Order of preference:
1. View+0xAE28 non-null (PrevViewInfo.CustomSSRInput.RT[0]): rect View+0xAE40/44/48/4C (MinX, MinY, MaxX, MaxY).
   Only TSR fills it (writer 0x1437543EC into ViewState+0xF78/F90); DLSS does not.
2. else View+0xAC78 non-null (PrevViewInfo.ScreenSpaceRayTracingInput): rect View+0xA4A0/A4/A8/AC (PrevViewInfo.ViewRect).
3. else current scene colour (scene textures+0x180), rect View+0x2478..0x2484, size scene textures+0x10.
Size for 1 and 2 = the picture's own size (RDG texture +0x58/+0x5C). Pre-exposure = View+0xB044 / View+0xAC10.
Output: +0x00 picture, +0x30/+0x38 UV min/max, +0x40 PrevScreenPositionScaleBias, +0x50 same for depth, +0x60 exposure.

## Pause
No pause, camera-cut or history-valid flag is read in the chooser `[inferred-static]`. The pause acts upstream:
the kept small picture is saved at 0x1433655C9 only when View+0xA490 bit 0 (bStatePrevViewInfoIsReadOnly) is clear,
Lumen only: scene colour to ViewState+0xDC8, depth to ViewState+0xD68. DLSS's history write (0x1412A11F0) has the
same gate. So while paused the right eye keeps reading the last pre-pause kept picture.
The screen-probe traces only run if View+0xAC78 is non-null (0x1435A83FE); reflections always run.

## Reading of the fault `[hypothesis]`
The 1784-column offset and the 72 % edge fit branch 2 with rect (1784,0,3568,1896) reading a 3568-wide texture whose
memory holds the left eye's DLSS sheet. Either the kept picture's memory was reused (same width, same 64-bit format)
or another picture sits at +0xAC78/+0xAE28. b111's R lines tell which.

## What a mod could overwrite
- Test, global: patch 0x14355B5F6 `74 66`→`EB 66` and 0x14355B669 `74 64`→`EB 64`. Both traces then always use
  branch 3: the current picture with this frame's coordinates.
- Per eye: before the two calls (r8 = View), save and swap the pointers at View+0xAE28/+0xAC78 (refcounted, so
  restore them after). Or after the call, rewrite output +0x00/+0x30/+0x38/+0x40/+0x60 with branch-3 values.
- Also note 0x143932520 (translucent surfaces' SSR): AE28 → View+0xAC98 (TemporalAAHistory = the DLSS sheet,
  rect +0xACB0) → AC78.
