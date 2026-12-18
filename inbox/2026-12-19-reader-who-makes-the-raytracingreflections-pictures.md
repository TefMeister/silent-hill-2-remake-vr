# 2026-12-19, reader for [ID SH2-045]: who makes the three "RayTracingReflections" pictures

Read-only: the game's program file on disk (`exexref.py`, hand decode). The running game was not touched. Addresses
as loaded at 0x140000000. `[inferred-static]` unless said.

**Short answer: the three pictures are a dead lead.** They are made once per frame for the whole family, BEFORE the
per-view loop, whatever the views' reflection methods are. In a frame where both views use Lumen reflections nothing
writes them and nothing reads them, and a picture no step uses is never given memory.

## 1. Who creates them: ESTABLISHED

- The site that runs here is in function **0x143482820** (ends 0x143483221; one caller, 0x14336470E): the engine's
  "reflections and sky light onto the picture" step. Its scopes are named `"SkyLightDiffuse"` and
  `"ReflectionIndirect"`.
- The three creations are at 0x143482AA1 (`"RayTracingReflections"`), 0x143482AE6 (`"...HitDistance"`) and
  0x143482B04 (`"...ImaginaryDepth"`), each followed by a call to CreateTexture (0x141071CA0), then three write-views
  of them (0x143482B45 to 0x143482BA3). Size = the scene pictures' size divided by a factor from 0x143793FA0 (the old
  ray-traced reflections' screen percentage); with the factor 1 that is the 3568 x 1896 seen live.
- **They are NOT inside the per-view loop.** The loop starts after them, at 0x143482BA8 (`"View%d"` at 0x143482BE9)
  and steps one view (0xB5E0 bytes) at a time to 0x1434831B0. So "once per frame, after the second eye's Lumen set"
  is simply this function's turn in the frame, not one eye taking a branch.
- Gates for the creation are family-wide only: two show-flag tests (0x143482840, 0x143482853), one global number
  (0x1481D54C8, the same "visualise" number the Lumen dispatch tests), and "is any view a reflection capture".
- The other two creation sites belong to other paths: 0x1437A46A0 (the old ray-traced reflections themselves, with
  their "MaterialBuffer" and "BookmarkBuffer") and 0x143903200 (water, names starting "SLW.").

## 2. What fills them: ESTABLISHED, and not on this path

Inside the loop, per view, from the view's method record ([rbx] = bounce-light method, [rbx + 0xC] = reflections
method) and the answer of 0x143793E30 (the old ray-traced reflections' options, first byte = on):

- **Reflections method 3 (Lumen): the whole loop body is skipped** (0x143482CC7 `cmp ecx, 3; je 0x14348318E`, the
  loop's end). Also skipped: bounce light Lumen with reflections method 1 (0x143482CD0 to 0x143482CD8).
- Old ray-traced on: scope `"RayTracingReflections %d"`, call 0x1437A46A0 fills the three (0x143482D10 to 0x143482D77).
- Else method 1 (screen space): scope `"ScreenSpaceReflections(Quality=%d)"`, call 0x1438B49A0 fills the colour one
  (0x143482D88 to 0x143482E3B).
- Neither: straight to the sky and reflection-capture part (0x143483008); the three are not touched.

No path was found where a view skips the fill but still hands the pictures on: the hand-on (below) sits behind the
same two tests.

## 3. Where they go next: ESTABLISHED for this function

Only after one of the two fills: the denoiser (scope `"%s%s(Reflections) %dx%d"`, 0x143482EA4, a call through the
denoiser object) or the time filter (0x14374D0B0, 0x143482FDD), then the composite further down. For a Lumen view
none of this runs here; its reflections are put on by the bounce-light composite (0x14346C960, report 5).

## 4. Why "one of two views": it is not per view

The creation is per family, so the question falls away. The live list agrees: both eyes have their
`Lumen.Reflections.*` set and there is no screen-space picture, so both views read method 3 and both skip the loop
body `[inferred from the live list + static]`. That `r.RayTracing.Reflections 0`, `r.SSR.Quality 0` and
`r.ReflectionMethod 1` do not remove the three fits: none of them is among the creation's gates.

## 5. What this leaves `[hypothesis]`

- The two frames' lists being identical says the fault is not a picture made or not made through CreateTexture.
- The picture that shows as leftovers (an eye's finished 3072 x 3264 picture on a 3568 x 3264 sheet) is not made
  through CreateTexture at all, so it enters the frame as an OUTSIDE picture handed to the graph (a kept picture from
  an earlier frame, such as the upscaler's). The useful next list is therefore of pictures REGISTERED from outside
  each frame (name, size, who registers), clean frame against messy frame. I did not look for that function's
  address.

## Limits

- The view's method record is read at [rbx] and [rbx + 0xC]; that 3 means Lumen and 1 screen space is the stock
  engine's numbering, supported here by the pass names on each branch.
- The inside of 0x1437A46A0 and 0x1438B49A0 was not decoded (not reached on this path).
