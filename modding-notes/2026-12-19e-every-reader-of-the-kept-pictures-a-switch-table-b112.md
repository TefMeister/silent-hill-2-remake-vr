# 2026-12-19, /pd (Fable, no game run): every reader of the kept pictures, as a table of live switches (b112)

[ID SH2-045]. Desk work after note 2026-12-19d. The game was not launched; nothing here has been run.
**b112 is compiled and installed with the game closed** (= b111 + the view-compare tool reads further).

## 1. The pause gate is not the cause `[measured earlier, re-read today]`

The reader study's gate (View + 0xA490 bit 0, "the kept pictures are not renewed") is real code, but a pause does not
set it here: pausediff (b102, note 2026-12-18) looked at View + 0 .. 0xA600 in play and paused and 0xA490 was not among
the bytes that differ, and b111's lists show the histories and the kept scene picture renewed every paused frame
(note 2026-12-19d, 1.1). Dropped as a lead.

## 2. Every reader of the kept small scene picture (View + 0xAC78) and of the anti-aliasing history (View + 0xAC98 = the DLSS sheet) `[inferred-static]`

Found with `reader/dispref.py` (lists `reader/disp_ac78.txt`, `disp_ac98.txt`). Rectangles: the small picture's is
View + 0xA4A0..AC, the sheet's View + 0xACA8..BC.

| # | function | what it is | choice |
| --- | --- | --- | --- |
| A | 0x355B560 | Lumen screen traces (reflections + bounce light) | AE28, else AC78, else this frame (note 2026-12-19d: two-thirds of the mess) |
| C | 0x38B0740 | the classic "reduced picture of the frame before" (names `PrevFrameReduction`, `SSRTReducedSceneColor`) | AC78 **and** AC18 both there: the small picture; **otherwise the DLSS sheet** (branch 0x38B0A4B) |
| D | 0x3932520 | screen reflections on see-through surfaces | AE28, else the sheet, else AC78 (switch B of note 2026-12-19d: worse) |
| E | 0x38B49A0 | unnamed; takes View + 0xAD58, else the sheet | |
| F | 0x3877500 | unnamed; reads the sheet with its rectangle (0x3877620) | |
| G | 0x2123610 | unnamed, outside the renderer's block; needs the sheet and one more thing | |
| H | 0x34832C0 | unnamed; only checks AC78 is there (and a mode = 1) | |
| I | 0x38A8EC0 | a yes/no: "View + 0x2488 set and AC78 there" | |

**C is the best suspect for the leftover rectangle** `[hypothesis]`: it is the only reader that falls from the small
picture to the DLSS sheet on a second condition (View + 0xAC18, a second kept picture of the frame before, probably the
depth). If the right eye's AC18 is missing in the fault's window, C reads the 3568 x 3264 sheet: the shape of the mess.

## 3. The live switch table (each through `uevr_patch_bytes`, gone with the game; put the pattern back to undo)

Do them with switch A on, at a paused frame showing the leftover (about 24 of 255), one at a time, A/B/A:

| switch | pattern | replacement | does |
| --- | --- | --- | --- |
| A1 | `74 66 45 33 C0 49 8B C9 E8 4D 40 AA 00` | `EB 66` | (as 2026-12-19d) |
| A2 | `74 64 45 33 C0 49 8B C9 E8 DA 3F AA 00` | `EB 64` | (as 2026-12-19d) |
| C | `49 83 BE 78 AC 00 00 00 49 8B 86 A0 B0 00 00 48 89 45 10 74 0F` | the same 19 bytes then `EB 0F` | C never takes the small picture (always the sheet with the sheet's own rectangle). If the leftover CHANGES, C draws it. |
| E | `49 8D 91 98 AC 00 00 48 83 3A 00 74 0D` | the same 11 bytes then `EB 0D` | E never takes the sheet |
| F | `48 83 BA 98 AC 00 00 00 74 31` | the same 8 bytes then `EB 31` | F never takes the sheet |
| G | `49 83 BD 98 AC 00 00 00 74 14` | the same 8 bytes then `EB 14` | G never takes the sheet |
| H | `49 83 BF 78 AC 00 00 00 74 2D` | the same 8 bytes then `EB 2D` | H acts as if no small picture |
| I | `48 83 BB 78 AC 00 00 00 0F 95 C0` | the same 8 bytes then `32 C0 90` | the yes/no says no |

Each pattern must match exactly once (the tool refuses otherwise). None was run; a crash at a switch is possible:
one at a time, and note which.

## 4. b112: the view-compare tool reads to View + 0xB100

`PAUSEDIFF_VIEW_BYTES` 0xA600 -> 0xB100, so its two log lines ("steady in each and different between", "moving in play
and still through this pause") now cover AC18, AC78, AC98, the sheet's rectangle at ACA8..BC, AE28. It runs while
`sh2vr_reflprobe.txt` is on (it is, in the test dress) and needs 120 looks in each state. What to read in the log:
is the right eye's **AC18 (or AC78) null or frozen while paused**, and do the rectangles at A4A0 / ACA8 hold the right
eye's numbers (small: 1784,0 - 3568,1896; sheet: 0,0 - 3072,3264)?

## 5. Not established

Which of C to I draws the leftover (live); what E, F, G, H are (unnamed); whether a start that is messy in plain play
has the same cause.
