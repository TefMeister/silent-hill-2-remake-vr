# 2026-12-19, reader for [ID SH2-045]: why the paused right eye's bent-normal picture is read unfilled

Read-only: the game's program file on disk (`exexref.py`, `dispuse.py`, hand decode). The running game was not
touched. Addresses as loaded at 0x140000000. `[inferred-static]` unless said.

**Short answer: the WHY is not found.** Everything asked about turns out per view and stock, with no pause check and
no shared slot. What is ruled out, and the one cheap live test that splits "the writer did not write" from "the
reader read wrongly", are below.

## 1. The pass maker 0x143584DA0: where it writes, can it be dropped

- **Where it writes is not in the pass's numbers.** The parameter block holds: the output picture, the scene
  pictures, a noise block, the lighting-channels picture (a system picture if none), the view's constants block
  (view + 0x20, held by count), the depth pyramid (view + 0xB0A0) with its scale numbers, a tolerance number. There
  is no rectangle and no offset among them. So the shader takes the rectangle's corner from the view's constants
  block, as the stock engine's does (thread id + the view rectangle's min). ESTABLISHED for the block; the shader
  itself is not in the program file, so "min added to the thread id" is the stock engine's way, not read here.
- **How much it works:** (max - min) of view + 0x2478..0x2484, each axis rounded up to 8 (0x1435852DF to
  0x143585326). An empty rectangle would give a count of 0; there is no other guard. ESTABLISHED.
- **Can it be dropped:** it is added as an ordinary compute pass. Its pass-flag byte is handed down from the callers
  (argument at 0x14359ECB9, kept at 0x1435A188C): **2 = plain compute** from the main lighting function
  (0x1434837BF), 4 = the separate compute queue only from the early "dispatch" function 0x143477AD0. That early
  route needs the engine's "efficient separate queue" flag (0x14825E261), which is set only for graphics cards of
  maker 0x1002 or with `-ForceAsyncCompute` (0x1432C7F8E to 0x1432C7FC9, test at 0x143FB3AA0). On this PC's card
  that flag should be off, so the separate queue is not in play `[inferred; the byte can be read live]`. No "never
  drop" marking was seen: the graph may drop the pass only if nothing reads its output, and the composite does.

## 2. The caller 0x14359EC40: once per view

- ESTABLISHED: the picture `"Lumen.ScreenProbeGather.ScreenBentNormal"` is created inside this function, which is
  called once for each view from a per-view loop (`"View%d"`, 0x14348346D; the call at 0x14348381B). Its size is the
  family's scene-picture size (both eyes side by side); each view gets its OWN picture and its own pass.
- The result, the pair {picture, UseScreenBentNormal = 1}, is written through a pointer the caller passes
  (0x1435A19FA to 0x1435A1A0E). In the main lighting function that is a local slot at [rbp + 0x20], used again for
  the next view but written afresh by each view's call. Not shared between views in any way that matters.

## 3. The consumers

- 0x143495AD0 and 0x1435B78E0 only describe the parameter blocks (names for the shader system); they are not readers.
- The real reader on this path is the composite step **0x14346C960** (`"DiffuseIndirectComposite(...)"`), run inside
  the same per-view loop. It copies the pair straight from the caller's per-view slot into its own parameters
  (0x14346CB97 to 0x14346CB9E) and reads UseScreenBentNormal for its variant (0x14346CE83). **Per-view slot, not a
  family slot, not the first view's.** ESTABLISHED.
- **No fallback to a system black or white picture** was found, neither in the gather function (it writes the pair
  only when the step runs) nor in the composite. At each view's start the main function clears only the picture
  half of the slot (0x143483671); I found no write to the number half. NOT established where UseScreenBentNormal gets
  its 0 when the step is off. Worth one look for b109: the step held at 0 from the very start of a run should look
  the same as switched to 0 live.
- With the separate-queue route (not this PC) the pair is instead copied from a per-view store (stride 0x360, pair
  at + 0x350; 0x143483D73).

## 4. Early exits before the bent-normal block

- ESTABLISHED: one only. At 0x14359ED22 a global number (0x147E1943C) = 0 makes the function hand back stand-in
  pictures and leave (0x14359EE36). It is a setting, not a per-view or pause check.
- No other jump before 0x1435A1856 skips the block; no test of view + 0xA490, of a pause or "realtime" byte. The
  three gates at the block itself (reference mode, this setting, show-flag bit 0x800) are family-wide.

## 5. What is left `[hypothesis]`

Since the picture, the pass and the reader are all per view and none looks at the pause, the fault must be in what
they are GIVEN on a paused frame: either the right view's constants block (the corner the shader adds) or the
composite's own addressing. Not decided here.

**One live test that splits writer from reader:** with the game paused and the mess showing, set
`r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal.ApplyDuringIntegration 1` (the number at 0x1481D54B8). The picture is
then used by the integration pass (0x143586AB0) instead of only by the composite.
- Clean = the picture IS filled; the composite's read is the faulty part.
- Still mess (now in the bounce light as well) = the picture really is unfilled: the pass wrote elsewhere or not at
  all, and the next step is the right view's constants block on a paused frame.

## Limits

- The shader code is not in the program file; nothing about what the shader does with the numbers was read.
- The composite 0x14346C960 was decoded only where it takes the pair, not how it addresses the picture.
