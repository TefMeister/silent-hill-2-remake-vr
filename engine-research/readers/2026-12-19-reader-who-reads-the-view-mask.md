# 2026-12-19, reader for [ID SH2-045]: who reads the 16-bit mask at view + 0xA494

Read-only: the game's program file on disk, scanned with `dev-archive/recon/2026-12-09-shared-light-store/disp.py`
(every instruction in the code section whose memory operand carries the 32-bit offset 0xA494 from a register that is
not the stack), then the hits decoded by hand. The running game was not touched. Addresses are as loaded at 0x140000000.

## 1. What the field is: `View.ShadingModelMaskInView`, proven `[inferred-static, the program's own text]`

At 0x1437471EB the word at view + 0xA494 is read and handed straight to the format text
`"View.ShadingModelMaskInView = 0x%x"` (0x1469D4D40), in the function that prints `"Visualize ShadingModels"`
(starts 0x143747160). The working idea about WHAT it is, is right. Bit 7 = the hair shading model, bit 4 = clear coat,
by the engine's usual numbering `[inferred, not read from this file]`.

## 2. Every site that touches it: six, of which three read `[inferred-static]`

| address | function start | what it does | bits |
| --- | --- | --- | --- |
| 0x143839D59 | 0x143839D00 | sets it to 0 (the view's start-of-frame reset; the flag word at + 0xA490 beside it) | all |
| 0x14386D625 | 0x14386D580 | ORs in the drawn meshes' bits (the known writer) | all |
| 0x143708F54 | 0x143708E86 (a piece of the subsurface function) | `test word [view + 0xA494], 0x220`: per view, zero = this view gets no `"SubsurfaceScattering(ViewId=%d)"` pass | **5 and 9** (skin profile, eye) |
| 0x1437471EB | 0x143747160 | the debug text above | all, for printing |
| 0x143756A0F to 0x143756B19 | 0x1437566F0 | sixteen single-bit copies into the `"VisualizeShadingModels"` pass's numbers | each of 0 to 15, debug view only |

That is the whole list. Also searched: + 0xA495 (the high byte alone) gives only mis-decoded bytes, no real
instruction; + 0xA496 nothing.

## 3. The answer to the question

- **No instruction anywhere tests bit 7 (0x80) or bit 4 (0x10) of this mask**, other than the debug view's copies.
- **None of the readers is inside or near the Lumen reflections** (0x143504590 to 0x14350C3D0), the bounce-light
  gather, hair strands or the composite. The only pass keyed on the mask is subsurface, and it looks at bits 5 and 9.
- So "a pass keyed on bit 7 is skipped while its output is still read" cannot happen THROUGH THIS FIELD in this
  build `[inferred-static]`. Bit 7 going off with the menu up is a symptom (no hair-shaded mesh passed into that
  view's drawing), not a switch anything reads.

## 4. What the evidence suggests instead `[hypothesis]`

- The subsurface site is the one real per-view pass switch here: if bits 5 and 9 were BOTH to drop in one eye, that
  eye would skip its subsurface pass while the other keeps it. The live report says only bit 7 changes, so this is
  not it unless a fresh look at the mask with the menu up shows bits 5 or 9 differing between the eyes. Worth one
  read: the mask of BOTH eyes, in play and with the menu up.
- Since the mask is only a by-product, the thing to chase is what makes the hair-shaded mesh drop out of the view
  with the menu up (hidden, or the view's mesh pass set up differently), and whether the same thing drops what a
  reflections step writes. A check that costs one run: does bit 7 also drop in the engine's pause WITHOUT a menu
  (which is clean)? If yes, the mask has nothing to do with the mess.
- The flag word beside it, view + 0xA490 (set in the same writer, eight separate bits; read in many places), is the
  kind of field passes ARE keyed on. pausediff did not report it changing, so it is not a lead today; noted only
  because a scan of its readers would be the next static step if a bit there is ever seen to move.

## 5. Limits of this scan

- It finds reads made from the view's own address with the full offset. A read through a pointer to a part inside
  the view (a smaller offset) would not show. The reset, the writer and all three readers use the full offset, so
  this is unlikely but not excluded.
- Function starts are from the program's unwind table; 0x143708E86 is a piece of a larger function, not its entry.
