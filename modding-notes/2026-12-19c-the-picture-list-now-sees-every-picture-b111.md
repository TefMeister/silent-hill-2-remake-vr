# 2026-12-19 midday, /pd (Fable, no game run): the picture list now sees every picture of a frame (b111)

[ID SH2-045]. Desk work, part N of the prompt of 2026-12-19b. **b111 is compiled, installed with the game closed, and
has not run yet.**

## 1. Found in the game's program file

1. **The function that takes a kept picture into the frame** (`FRDGBuilder::RegisterExternalTexture(kept picture,
   name, flags)`) is at **exe + 0x3FFF360** `[inferred-static]`. Found from the only text beside it: the fallback name
   `L"External"` (exe + 0x5F12B68). Its two short callers load that name when a picture has none: exe + 0x3FFF650
   (pictures; jumps to 0x3FFF360) and exe + 0x3FFF330 (buffers; jumps to 0x3FFF100, not ours).
   - Arguments: rcx the builder, rdx a pointer to the reference (so `[rdx]` is the kept picture), r8 the name, r9b flags.
   - First bytes: `40 55 53 56 41 54 41 56 41 57 48 8D 6C 24 D1` (six pushes, then `lea rbp, [rsp - 0x2f]`).
   - Inside: `[picture + 8]` is the card's texture; the call at 0x3FFF398 (0xF27DB0) looks it up among the ones already
     taken in this frame and leaves early when found; the picture's own description comes from its third virtual
     function (0x3FFF3BC) with the name pointer at + 0, the size at + 0x34 / + 0x38.
2. **Every picture of a frame passes one constructor: exe + 0x1069160** (this, name, description, flags)
   `[inferred-static]`. Both the making function (exe + 0x1071CA0) and the taking-in function (call at 0x3FFF4D0) call
   it. First bytes `48 89 5C 24 10 48 89 6C 24 18`.
3. **Why b110's list had no 3568 x 3264 picture: the DLSS plugin's making of its output is built into the plugin's own
   code** `[inferred-static]`: at exe + 0x12A0A99 it loads the name `L"DLSSOutputSceneColor"` and calls the constructor
   directly (0x12A0AA0), never the making function. So "no such sheet is made inside the frame" (note 2026-12-19b,
   1.10) was a blind spot of the list, **not** a fact: the sheet IS made in the frame, once per eye. Whether an older
   one is also handed in from outside is exactly what b111 shows.

## 2. b111: three stand-ins instead of one

`dev-archive/native/src/rdglist.cpp` (one stub shape for all three; known bytes checked first; written with every other
thread stopped; off unless `sh2vr_rdglist.txt` asks). The list `sh2vr_rdglist.tsv` has three new columns at the end:
kind, picture, texture.

| kind | where | what a line is |
| --- | --- | --- |
| M | exe + 0x1071CA0 | a picture made by the making function (as b110) |
| R | exe + 0x3FFF360 | a kept picture handed in: its address, the card's texture, 72 bytes of its own description (size at + 0x34) |
| T | exe + 0x1069160 | every picture, at its constructor |

So an M line is followed by its T line; an R line is followed by a T line only the first time that picture is taken in
in a frame; **a T line alone is a picture whose making is built into its caller** (the DLSS output among them).
`rdgcmp.py` knows the kinds. A frame now gives about three times as many lines (the default of 6000 is still several
frames).

## 3. What to look for live `[hypothesis, from the engine's public source, nothing measured]`

The engine's screen traces (the bounce light's and the reflections') read "the picture of the frame before". They pick
it from what the view kept: a picture kept specially for them at the small size (3568 x 1896, the right eye at 1784),
or, when that is missing, the anti-aliasing memory, which with DLSS is **the DLSS output sheet** (3568 x 3264, the eye
at 0,0) with a rectangle and a size written beside it. A paused frame does not renew what a view keeps. If the paused
right eye is handed the sheet while the coordinates still say "small picture, at 1784", the result is exactly note
2026-12-19b 1.5. The test: in the R lines of the right eye's part of the frame, in play against paused, is a
3568 x 1896 kept picture replaced by a 3568 x 3264 one named DLSSOutputSceneColor? Then the cure is to hand the right
numbers (or the right picture) to that one read.

## 4. Not done

Part N.3 as written (reading the plugin's code for how it keeps the sheet): not read; the live list answers it in one
round (an R line with the sheet's name and size, or none).
