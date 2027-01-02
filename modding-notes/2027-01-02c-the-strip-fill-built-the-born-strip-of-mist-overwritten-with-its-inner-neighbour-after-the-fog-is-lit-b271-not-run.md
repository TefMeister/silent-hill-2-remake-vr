# 2027-01-02c: THE STRIP FILL, BUILT AND NOT RUN: the strip of mist a head turn uncovers is overwritten with its inner neighbour right after the game lights the fog; behind a switch file, b271

Row SH2-082, fault F-833. Build PC, `/pd`, Fable, 2027-01-02 afternoon. **The game was not launched, and nothing here has been run.**
Follows note `2027-01-02b` section 10 ("settings are exhausted, what is left is a build"). Installed: b271, NO switch file = the game's own fog.

## 1. What was read in the game's program (no game running) `[inferred-static 2027-01-02]`

Tools: `recon/2026-12-31-bounce-light/names.py` and `fn.py`; the check that holds every address below against the program file:
`recon/2027-01-02-strip-fill/check.py` (16 of 16 "ok").

**The fog function, exe + 0x39709D0** (once per eye; rcx = the renderer, rdx = the frame builder). Its order:

| where | what |
| --- | --- |
| + 0x3971A45 | the light picture `VolumetricFog.LightScattering` is made (a picture object built in place by exe + 0x1069160), kept at `[rbp + 0x710]` |
| + 0x3971E55 | a call into the mist light grid's corner of the program (exe + 0x3594140), not read further: most likely where the fog's lighting gets the grid's pictures `[hypothesis]` |
| + 0x39726E1 | the lighting pass `LightScattering %dx%dx%d SS:%d ...` is handed to the frame (exe + 0x4006000) |
| **+ 0x39727BF** | **the picture object of `VolumetricFog.IntegratedLightScattering` is built: OUR SPOT** |
| + 0x3972B45 | the pass `FinalIntegration` is handed over: it reads the light picture |
| + 0x3972B92 on | the light picture (`[rbp + 0x710]` again) is kept as the fog's memory for the next frame |

So copies added at + 0x39727BF run after the game has lit the fog and before both of its readers: this frame's final
integration and next frame's memory. At that spot r12 is the frame builder (loaded from `[rsp + 0x68]` = `[rbp - 0x98]` at + 0x39726C9)
and `[rbp + 0x58]` is this eye's view.

**The mist light grid's function, exe + 0x3589F70** (rdx = the builder, r8 = the view). Its last pass `Integrate %ux%ux%u` is handed over
at **+ 0x358B9B6**; the two time-blended pictures (`Lumen.TranslucencyVolume.SHLightingNewHistory0`, made at + 0x358B0B3 and + 0x358B0D4,
kept at `[rsp + 0x68]` and `[rsp + 0x60]`) are made the grid's memory right after (+ 0x358B9F0 on). No jump passes the two makings
except the function's early way out.

**The order in a frame: the grid is made BEFORE the fog.** In the picture list of 2026-12-19 (`recon/2026-12-19-sh2-045-picture-lists`)
the grid's pictures are numbers 363 to 367 and the fog's 938 to 949, each eye. `[inferred-static]` So the fog is most likely lit from
THIS frame's grid, not last frame's. That **weakens the `[hypothesis]` of note 2027-01-02b section 4** ("the engine builds the fog before
this frame's light grid"): it is downgraded here, not disproved, because which of the grid's pictures the fog's shader reads, and at
which place, is in the shader and cannot be read from the program file. What still stands from that note is what was measured: the
stripes need the grid, and are born whatever the two memories are set to.

What the order changes: a strip the turn uncovered has no memory in the grid either, so the grid's cells there hold one raw frame of
traced light (its time blend has nothing to blend with). The fog's fresh strip is lit from those raw cells. That fits "one level for the
strip's whole width" just as well: a grid cell is about 3.6 degrees wide, a fog strip at the recipe's shake about 8. `[hypothesis]`

## 2. What was built: `native/src/stripfill.cpp`, `stripfill_gpu.cpp`, `stripfill_math.h` (b271)

OFF unless asked. `sh2vr_stripfill.txt` in the profile = on, looked at twice a second, live; words: `fog 1 | grid 0 | pad 1 | max 0.34 | test 0..2`.
No file = both calls put back as they were; with no file from the start not one byte of the game is touched.

- **"fog 1" (the default with a file):** in the fog's light picture, the columns (and rows) this frame's turn uncovered are overwritten
  with the first column (row) that WAS in last frame's view. No step is born at the strip's inner edge; the strip then drifts to its
  true level through the fog's own memory.
- **"grid 1" (off unless written):** the same fill in the light grid's two time-blended pictures, after the pass that writes them. The
  fog is lit later in the frame, and the grid keeps the filled pictures as its own memory. Built because of section 1's order finding:
  if the raw grid cells are the source, this is the fill at the root, and "fog" is the fill at the symptom. Each can be run alone.
- **Which step runs last.** "fog": ours, over the game's lighting pass, before both readers. "grid": the game's fog lighting, reading
  what we filled. For "grid" that is a lever that annotates the input, not the output: if the fog reads the grid's other pair of
  pictures (`SHLighting0/1`, not time-blended), "grid 1" will do nothing for the fog. The run says which.
- **How a strip is known** (`stripfill_math.h`, `tests/stripfill_test.cpp`, 21 checks against an answer from angles alone
  `[verified-numerically 2027-01-02]`): this frame's and last frame's turn of the eye (the view's eye-to-world matrix at view + 0x550,
  checked by shape against its neighbour at + 0x4D0 at every use; the projection found by shape as wirepaint does) give, for each edge,
  the run of columns or rows whose direction lay outside last frame's view. A right turn gives the right edge; looking up gives the top
  rows (row 0 is the top). Only the turn is used, not the step the eye took. Each strip is widened by `pad` cells; a strip over `max` of
  the picture is a cut and left alone; a last frame older than 0.25 s is not "last frame". The corner slivers a level turn makes at the
  top and bottom are not taken for rows (found by the test: the first version counted them).
- **How it reaches the card:** exactly wirepaint's way, and copies only, no shader of ours. Render thread: a tiny 3D marker picture
  (41 wide; wirepaint's are 2D and 37 wide) and two of the engine's own copy passes, one cell into the marker, one cell back. RHI
  thread (`deband`'s stand-in for CopyTextureRegion): the copy into the marker hands us the engine's picture readable: the source column
  and row go into two small pictures of ours; the copy from the marker hands it to us writable: the strip's columns and rows are written.
  No state of an engine picture is changed or guessed. No pass is added before `deband`'s stand-in is in, because a marker copy made as
  it stands would write one cell of nothing into the picture.
- **The two stand-ins** are calls re-pointed at stubs (the game's own call first, its answer kept, then ours); written with every other
  thread stopped (`callpatch.h`, the shared form of what reflwipe and bouncewipe each carry). Only when the bytes before each call and
  each call's target are the ones read on 2027-01-02.
- Move-only beside it: the view's shape checks from wirepaint.cpp into `viewshape.h`.

`[compile-verified 2027-01-02]` the plugin builds with no new warning; all 58 number-test programs pass; the two stubs' bytes were
disassembled and read back as intended by `check.py`.

## 3. What is NOT established

- **Nothing was run.** Not that the passes are accepted by the frame builder for a 3D picture (wirepaint's are 2D), not that the
  engine's copy step copies one cell of a 3D picture the way its 2D path does, not the cost.
- That the view's projection found by shape is the eye's own in every mode. wirepaint's log found it at view + 0xF0 in 40 runs and at
  + 0x90 in 11; the log line "stripfill: the view read: ..." says which, with its four numbers.
- That an eye is told from the other by the sign of its off-centre (over 0.02). On the flat screen both are near nought: one "eye".
- That the fill is invisible. Filling a strip with one stretched column is itself a smear for one frame; in even mist that is the
  point, in front of a lit shop window it may show. Tefa's eyes decide, on the wide road.
- Whether the fog reads the grid's time-blended pictures (then "grid 1" helps) or the other pair (then it does nothing).

## 4. The proof run (for /lm, real headset on the desk; the recipe of note 2027-01-02b section 10.1)

Each line's outcome and what it means:

1. **The file with `test 1`, standing still.** The log must say "ON: standing in ..." and, 20 s later, fills ordered = fills done, columns
   written. The picture must show a smeared band an eighth wide at the RIGHT edge of each eye's mist.
   - no band, counts nought, "the copies not stood in yet" counting up: deband's stand-in is not in (needs a present; should clear itself).
   - no band, "not a 3D picture" counting up: the description's kind bits are not what was read; stop, read the description in the log.
   - no band, fills done = ordered: the copies run but not into the picture that is shown: the order claim of section 1 is wrong.
   - a band at the LEFT: the column order is mirrored; flip it in `stripfill_math.h`, nothing else.
   - a crash or a device-removed: take the file away before the next start; the engine's copy step does not take 3D pictures this way.
2. **`test 2`.** The band comes once in 64 calls. Fading over several frames (eyeburst's frames) = our fill is in the fog's memory, as
   meant. Gone after one frame = the memory is kept from elsewhere: then the fill cannot carry over and only the birth frame is cured.
3. **`fog 1` alone on the recipe**, base before and after. Under 0.35 = the cure. Between 0.35 and 0.7 = it helps; go to 4.
   No change from the cure-less base (1.1) with fills counted as done = the stripe is not in the strip's own birth value: then the raw
   grid cells light the strip for several frames AFTER its birth, which is what "grid 1" is for.
4. **`grid 1` alone, then both.** If "grid 1" alone changes nothing at all (same number, fills done), the fog reads the other pair of
   pictures: the next build fills `SHLighting0/1` as well (their making is at + 0x358B016 and + 0x358B039; where the
   function keeps them is not read yet).
5. Standing calm (`stillmist.py`) and the cost (`gputime.py`) for whatever won; then the switch live for Tefa on the wide road.

The diagnostic that would show the DERIVATION is wrong, not a knob: in 3, the log's "widest strip" against the recipe. At 300 degrees a
second and 36 drawn frames a strip is 8.3 degrees, which the test program puts at 10 to 30 of 223 fog columns. A widest strip of 1 or 2
columns, or "no turn" in nearly every call while the head shakes, means the view's matrices are not the ones the fog is drawn with.
