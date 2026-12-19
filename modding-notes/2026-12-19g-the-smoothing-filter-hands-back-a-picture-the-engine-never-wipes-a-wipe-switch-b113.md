# 2026-12-19, /pd (Fable, no game run): the smoothing filter hands back a picture the engine never wipes; a wipe as a switch file (b113)

[ID SH2-045]. Desk work after note 2026-12-19f. **The game was not launched; nothing here has been run.**
b113 is compiled and installed with the game closed. Addresses are exe VAs (base 0x140000000); the function dump is
`dev-archive/recon/2026-12-19-sh2-045-picture-lists/reader/fn_143504590.txt`.

## 1. The answer to "what does the bilateral filter read with the wrong size": nothing; it WRITES INTO an unwiped picture `[inferred-static]`

The Lumen reflections function (0x143504590, once per eye, and again for the front layer and water) makes four
full-size pictures (the family's size, 3568 x 1896 at 58 %):

| picture | made at | wiped? |
| --- | --- | --- |
| `Lumen.Reflections.ResolvedSpecularIndirect` | 0x14350553A | **never** |
| `Lumen.Reflections.ResolveVariance` | 0x1435055BD | **never** |
| `Lumen.Reflections.SpecularIndirect` | 0x143505B03 | at once, 0x143505B44 (the engine's whole-picture wipe 0x1440290C0, all noughts) |
| `Lumen.Reflections.AccumulatedResolveVariance` | 0x143505B2B | at once, 0x143505B56 |

- The resolve step ("ReflectionResolve", 0x143505965) fills the first pair, and the smoothing step ("BilateralFilter",
  0x143505E00) writes its result back into the first picture (its output is made from `[rbp - 0x48]` at 0x143505C35).
  Both run **tile by tile over the list of reflecting tiles** (the same tile buffer, `[rbp - 0x10]`, handed to both
  pass calls), so every pixel outside a listed tile keeps whatever lay in that memory before.
- **What the function hands back depends on the filter** (the end of the function):
  - filter ON (`[rsp + 0x71]` = 1): `mov rbx, [rbp - 0x48]` at 0x143505F10 = **the unwiped first picture**;
  - filter OFF: rbx stays the wiped `SpecularIndirect` (0x143505B28, jump at 0x143505B9D);
  - the front-layer and water forms (`[rbp + 0x7E8]` not 0, 0x143505AE1): no time blend at all, **the unwiped
    picture is handed back always**.
- The filter's own inputs are ordinary: the time-blended picture, its variance, the view's constants, the scene
  pictures' block, the tile lists, five numbers. No rectangle of its own, no kept picture, nothing sized per eye.

This is the live finding of note 19f read from the other side: `r.Lumen.Reflections.BilateralFilter 0` took the paused
mess from 77 to 5 of 255 **because the function then hands back the wiped picture**, not because the filter spreads
bad values. It also fits the rest:

| seen live | reading |
| --- | --- |
| the leftover is the DLSS sheet, one texel for one pixel, in the eye's rectangle (19f section 8) | leftover memory of an output-size picture, shown where nothing was written; no wrong-size read is needed |
| with each picture in its own memory (`r.RDG.TransientAllocator 0`) a faint clean second picture; with sharing on, magenta and green noise | a reused whole picture against shared memory of other formats |
| every switch "only moves which leftovers are picked up" (b109, b110), the front-layer switch cleaning once and then not | what lies in the memory depends on the order pictures were made in, which any switch changes |
| a pause triggers it, the first minutes more | a paused frame makes fewer pictures (the "22 of something" of the reader's report), so the right eye's picture lands on other memory `[hypothesis]` |
| `r.Lumen.Reflections.Temporal 0` gives the same damage in both eyes (2026-12-18 night) | without the time blend the unwiped picture is handed back as well (same exit) `[inferred-static]` |

## 2. Not established

- **Who shows the unwritten pixels.** Outside the listed tiles nothing should read the picture. Either the composite
  reads it there anyway (a not-a-number in leftover memory survives a blend of weight 0), or the right eye's tile list
  misses tiles it should hold. Not decoded (the composite 0x14346C960 and the tile marking were not read for this).
  If it is the second, the wipe turns the junk into "no reflection" in those tiles of the right eye while paused: to
  look for live.
- **The faint ghost with the filter off.** Then the wiped picture is handed back, so the ghost must come through the
  time-blend step (0x14350C3D0) reading the unwiped resolved picture near or outside the tiles. Not decoded. The wipe
  covers it either way.
- Why the right eye and not the left, and the bottom edge at 0.906 (now most likely another picture laid over the
  lower part of the same shared memory `[hypothesis]`).
- That the bit set on the description is "can be drawn to": taken from the engine setting the same bit on the same
  two descriptions right before the two wipes it does itself (0x143505AE7, 0x143505B08).

## 3. The cure as a switch (b113, `reflwipe`, OFF by default) `[compile-verified]`

`dev-archive/native/src/reflwipe.cpp/.h`. With `sh2vr_reflwipe.txt` in the profile, the two making calls
(0x14350553A, 0x1435055BD) are pointed at a stand-in that does what the engine does for the sister pictures: sets the
"can be drawn to" bit on the description, makes the picture, adds the engine's own wipe for it. The wipe is added right
after the making, so it runs before the resolve step. **The engine's resolve and smoothing steps run last, over our
wipe**: we only decide what untouched pixels hold.

- Known bytes checked first: the ten bytes before each call, that each call goes to the making function
  (exe + 0x1071CA0; arithmetic checked on the file on disk: both land there), and the wipe's first eleven bytes.
  Anything else: nothing is touched, one log line.
- Only the four address bytes of each call are written, with every other thread stopped and none standing on a call.
- Taking the file away puts both calls back (a live A/B/A without a restart). A count line every 30 s while on.
- Cost: two whole-picture wipes more for each eye and frame (and for each front-layer or water run): to measure live.
- It works beside the picture list (rdglist): that one stands in the making function's entry, this one in two callers.

## 4. Fault F-485 / [ID SH2-077]: the view-compare tool's cut-off line `[compile-verified]`

`pausediff.cpp`: both reports ("steady in each and different between", "moving in play and still through this pause")
now print a head line with the totals and then as many lines as they need, 24 offsets or runs each
(`PAUSEDIFF_PER_LINE`), up to 4,000 (`PAUSEDIFF_MAX_SAID`, was 60). To check live: the last "still k/n" line reaches
past view + 0xAC98.

## 5. The live round (GATE: VR CLAUDE, the real headset on the desk, Opus)

Profile still in the test dress. `repro045.py`, `pause045.py play pause`:

1. No switch file: the paused right eye is the mess (about 75 of 255). (If a start shows no mess, the round cannot
   decide: start again.)
2. Create `sh2vr_reflwipe.txt` while paused; the log says "reflwipe: ON". Next picture:
   - about 2 of 255 = clean: the cure. Also look at the right eye's reflections while paused against the left's
     (missing reflections = the tile list is short, section 2).
   - unchanged: the unwritten read is somewhere else; the log's count line says whether the stand-in ran at all.
   - a crash at the switch: note it; the description bit is the first suspect.
3. Delete the file: the mess is back (A/B/A). Then the file there from the start of a run.
4. Frame time with and without (the cost of the wipes).
5. A cure counts only after 10 pauses over 2 starts AND no in-play mess in 6 starts (the standing bar).
