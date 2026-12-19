# 2026-12-19, reader for [ID SH2-045]: the bent-normal pass in the program file, and what the "22" is

Read-only: the game's program file on disk, with `dev-archive/tools/exexref/exexref.py` (strings, who points at
them, calls), `dispuse.py` (who touches a field offset) and a hand decode of the places found. The running game was
not touched. Addresses are as loaded at 0x140000000. Everything is `[inferred-static]` unless said.

## 1. The setting and everyone who reads it: ESTABLISHED

- Name text `r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal` at 0x146987E50; registered at 0x140A27F20 as a plain
  number at **0x147E192F0** (1 in the file). Its sister `...ScreenSpaceBentNormal.ApplyDuringIntegration` is the
  number at 0x1481D54B8 (starts 0: not in the file's stored data).
- The value has exactly **two readers**:

| site | function | what it gates |
| --- | --- | --- |
| 0x1435A1856 | 0x14359EC40, the big bounce-light gather function | the whole bent-normal step: only if a "reference mode" number (0x1481D56B0) is 0, this value is not 0, and bit 0x800 of the view family's show flags is set. Then it makes the picture `"Lumen.ScreenProbeGather.ScreenBentNormal"` (0x1435A18C4), runs the pass maker 0x143584DA0 (a second time for the "Overflow" kind when 0x1438FEFA0 says so), and hands back the pair {that picture, UseScreenBentNormal = 1} (0x1435A19FA to 0x1435A1A0E). Otherwise the pair keeps its default. |
| 0x143586DBE | 0x143586AB0, the bounce light's integration pass (pass names "SimpleDiffuse", "SupportImportanceSampleBRDF", "SupportAll") | only picks a shader variant: with bent normal on AND ApplyDuringIntegration on, one light format is forced. ApplyDuringIntegration is 0 here, so this site changes nothing for us. |

- With ApplyDuringIntegration 0 the bent-normal picture is used later, where bounce light and reflections are put
  onto the picture (parameter blocks named `"ScreenBentNormalParameters"`, set up at 0x143495AD0, and
  `"ScreenSpaceBentNormalParameters"`, 0x1435B78E0; fields `"ScreenBentNormal"` and `"UseScreenBentNormal"`). That
  is the stock engine's place for dimming reflections by this picture, and fits "the mess sits inside the
  reflections" `[inferred]`. I did not decode those two readers.

## 2. What the bent-normal pass reads: ESTABLISHED for the pass itself, and it is stock

The pass maker 0x143584DA0 (pass names `"ScreenSpaceBentNormal(Rays=%u)"` and `"...(Rays=%u, Overflow)"`) reads from
the view:

| view field | use |
| --- | --- |
| + 0x20 | the view's constants block |
| + 0x2478, + 0x247C, + 0x2480, + 0x2484 | the view rectangle (min x, min y, max x, max y): the work is sized as (max - min) rounded up to 8, per axis (0x1435852DF to 0x143585326) |
| + 0xB1B0, + 0xB1B4 | the depth pyramid's first-level size: scale numbers = rectangle size / (2 x that) |
| + 0xB0A0 | the view's depth pyramid picture of THIS frame |
| + 0x1EE4 | the quality number: 4, 8 or 16 rays |
| + 0xB1F8, + 0x9DE0 | shader table; the "Overflow" kind's tile data |

plus a copied block of this frame's scene pictures (made by 0x143864980 from the graph and the scene pictures, with
no view in its arguments) and a noise block. The output's size comes from the family's scene-picture size
(family + 0x138, or a global one).

- **No previous-frame picture goes into this pass**: no depth history, no scene-colour history, no upscaler history.
- **No branch on pause, camera cut, history validity or view number** in the pass maker or around its call. The only
  branches are the three gates of section 1, the ray count and the "Overflow" kind.
- NOT established: how the depth pyramid at view + 0xB0A0 is filled for the second view in the main renderer (the
  one writer I found, 0x1435FA59B, is the phone renderer's "BuildHZB(ViewId=%d)" / "MobileHZBFurthest"), and how the
  two later readers address the bent-normal picture (which rectangle, which size).

## 3. The "22": ESTABLISHED

- One function writes view + 0x261C, + 0x2650 and + 0x2654: **0x143857800** (called only from 0x143863035, in
  0x143862B50). It walks one mesh batch's relevance flags and, for each kind of drawing pass the batch belongs to,
  sets that pass's bit in a mask and ADDS the batch's element count to a per-pass counter in the view: the table
  is at view + 0x25F0, four bytes per pass (`add [view + pass*4 + 0x25F0], n` at 0x1438579AC).
- So + 0x261C is pass 11, + 0x2650 pass 24, + 0x2654 pass 25. Pass 11 is counted under the "see-through" test
  (0x143857955), passes 24 and 25 together under one flag of the same see-through branch (0x1438579DE): by the stock
  engine's shape this is the per-frame gathered ("dynamic") mesh list, pass 11 = ordinary see-through drawing, 24
  and 25 = the light-bending (distortion) kind. No naming text sits nearby; the names are from the shape.
- **Meaning of the live reading:** in play each eye is handed 22 see-through, light-bending elements gathered afresh
  every frame (effects such as mist or haze sheets); with the world paused it is handed none. The two look-alike
  blocks (+ 0x603C, + 0x8B4C) are then the per-pass drawing records of those passes `[hypothesis]`.

## 4. What this adds up to `[hypothesis]`

The bent-normal pass has no pause logic and no old pictures, so the pause does not act through it. What the pause
does remove is all see-through effect drawing in both eyes, and with it whole drawing steps. That changes which
graphics memory each remaining one-frame picture is given. An unwritten read that is there all the time (the old
double picture in play) then lands on different leftovers: junk early after a start, something harmless later.
Bent normal off removes the reading step, hence clean.

**One live reading:** in play, not paused, inside the window: switch the see-through effects off and take a picture. I did not check which
switch this build has: `r.DisableDistortion 1` is the stock engine's name for the light-bending step, and a
translucency or particle switch would do as well; `cvardiff.py`'s listing says which exist. The proof that the
switch took is view + 0x261C or + 0x2650 reading 0 in play. Mess in play with no pause = confirmed:
the trigger is the missing drawing, not the pause. Clean = killed.

## Limits

- Pass names for 11, 24 and 25 are by the stock engine's layout, not from text in this file.
- The later readers of the bent-normal picture and the main renderer's depth-pyramid step were not decoded.
