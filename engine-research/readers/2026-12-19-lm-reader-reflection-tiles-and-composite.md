# 2026-12-19, /lm background reader (static only, the game never touched): the reflections' tile list, the composite, the time blend [ID SH2-045]

For the live round of note 2026-12-19g (the `reflwipe` switch, b113). Read from the exe on disk with the session's own
`fn.py` / `callers.py` (dev-archive/recon/2026-12-19-sh2-045-picture-lists/reader/) plus a small all-chunks variant.
Addresses are exe VAs, base 0x140000000. **Nothing here was run.** What the exe itself shows is `[inferred-static]`; what
rests on memory of the UE 5.1 shader source (no access to Epic's source, see note 2026-12-18e) is `[reported]` or
`[hypothesis]` and says so. No shader bytecode was read: every "the shader does X" below is from source memory.

## 0. One correction to note 19g first

`[rbp - 0x10]` in 0x143504590 is not the tile list itself: it is the **resolve tiles' dispatch-count buffer**
(`ReflectionTileParameters.ResolveIndirectArgs`), the +0x10 field of the 0x40-byte tile block that
0x143502270 returns (copied to `rbp-0x20 .. rbp+0x1F` at 0x143504CD6..CF1). The resolve, the time blend and the
smoothing filter are each dispatched indirectly with it: one 8 x 8 group per listed tile. Same meaning as 19g ("both
run only over the listed tiles"); only the name is sharper. `[inferred-static]`

## 1. The composite (0x14346C960): reads the reflections everywhere, uses them only where they are wanted

What the exe shows `[inferred-static]`:

- 0x14346C960 is the pass-building lambda of `DiffuseIndirectComposite(DiffuseIndirect=%s%s%s) %dx%d`
  (format string at 0x14346CFC5), called from the per-view loop of the indirect-lighting function at 0x1434841DE /
  0x1434841EC / 0x143484209 (with value 5 once, or 2, 1, 0 when a renderer yes/no at 0x1438FEFA0 is set: most
  likely the Strata/Substrate tile types; with it off the composite runs once).
- **It is a full-screen pixel pass over the eye's whole render rectangle**: the rectangle handed to the pass builder
  0x14346A140 is View + 0x2478..0x2484 (copied at 0x14346D01B..D03C). So the pixel shader runs at every pixel of the
  eye, not per tile.
- **Which picture is the reflection:** the four "denoiser output" pictures are copied as one 32-byte block from the
  caller's per-view slot into the pass parameters (+0x40..+0x5F, at 0x14346CBD3..CBE3). The caller stores the
  return value of the Lumen reflections function (0x143504590) into the 4th of them, slot + 0x18 (0x143483917 then
  0x1434839E6 `mov [r14+0x18], rax`; the second-queue path does the same at 0x143477ED1). So the reflection is
  parameter +0x58 of the composite.
- **The "is a reflection wanted here" numbers are the same ones the tile marking uses:** the composite's
  MaxRoughnessToTrace / 1-over-fade-length come from 0x1434F8BA0, which reads the globals 0x147E190B0 (0.4 in the
  file, r.Lumen.Reflections.MaxRoughnessToTrace) and 0x147E190B4 (0.1, the fade length). The reflections function
  hands the same 0x147E190B0 into the tile classification (0x143504C1C, `rbp + 0x160`, passed at 0x143504CB9). Same
  global, same frame: the composite and the marking cannot disagree through these numbers.

What the shader does `[reported, UE 5.0/5.1 source from memory, NOT checked against this exe's shader]`:
`CombineRoughSpecular` in DiffuseIndirectComposite.usf computes the fade alpha per pixel from roughness and, in the
non-clear-coat branch, adds the traced reflection **inside an `if (FadeAlpha > 0)` branch**, with Epic's own comment
that the traced picture "can be uninitialized where not needed and contain NaN". So in the stock shader:

- a pixel with alpha 0 (outside any reflecting tile by construction) never uses the picture: **neither finite
  garbage nor a NaN survives there** (it is a branch, not a multiply by 0);
- a pixel with alpha > 0 uses it at weight alpha. Finite garbage there shows at full strength.
- Not remembered with confidence: the clear-coat branch (`ClearCoatLayerCombine`). If it lacks the same branch, a
  clear-coat pixel could carry a NaN through `x * 0` `[hypothesis]`.
- A NaN that does reach scene colour goes into DLSS, whose own history smears it over neighbours and lets it fade
  over many frames `[hypothesis]` (it would match Tefa's "fades out like a dimmer", note 18f).

So, if the shader is stock: **leftover memory can only be seen at pixels whose roughness asks for a reflection but
whose 8 x 8 tile was not in the list (or was listed and not written).** The 19f measures fit that: the leftover shows
where the room's reflective surfaces are, at full strength.

## 2. The tile list (0x143502270, `ReflectionTileClassification`): fresh per eye, per call, nothing kept

`[inferred-static]` unless marked:

- Called once per Lumen-reflections call at 0x143504CD1. The only other route (0x143504C4B..C93: take a tile list
  handed in from outside) needs a non-null input, DownsampleFactor 1 and tile size 8: it is the water pass's
  (caller 0x143903B3B passes the water's own tile list). The opaque call passes null (0x1434838EF / 0x1434838F4), and
  with tuning.cpp's DownsampleFactor 2 the shortcut is never taken at all.
- Sizes: the dispatch for the marking is ceil(eye rectangle / 8) groups (View + 0x2478..0x2484, 0x1435022E9..234B);
  the list buffer `Lumen.Reflections.ReflectionResolveTileData` holds ceil(buffer width / 8) x ceil(buffer height / 8)
  entries (scene-textures size + 0x10, 0x14350234F..23BA), i.e. **sized for the whole family picture, never short of
  room**; `Lumen.Reflections.ResolveTileUsed` is an R8_UINT tile grid of the family size (desc at 0x143502479..2498,
  format 0x39); two 1-dispatch argument buffers (ResolveTileIndirectArgs, TracingTileIndirectArgs).
- Passes: `TileClassificationMark(%dx%d)` (pass lambda 0x1434E7D00; its parameters get write access to
  ResolveTileUsed, both argument buffers and the half-size `ReflectionDownsampledDepth` from the tracing block,
  0x1435024A7..2548), then `TileClassificationBuildLists` (0x1434E71F0), then, because DownsampleFactor is 2,
  `TileClassificationBuildTracingLists` (0x143502910) with its own `ReflectionTracingTileData`. The "(Overflow)"
  variants run only when the 0x1438FEFA0 yes/no is set (second calls at 0x143502607 / 0x143502686).
- **Nothing is kept across frames:** none of the three functions touches the eye record (View + 0x2488), the
  read-only flag word (View + 0xA490) or the camera-cut byte, and none writes any global (searched all three dumps).
  Every buffer is a new frame-graph buffer each call. A "stale list from before the pause" is ruled out by the code.
- What decides a tile `[reported, source memory]`: the marking shader reads the G-buffer at each pixel of the tile
  (pixel = group thread + View.ViewRectMin from the eye's constant block), and marks the tile when any pixel is lit
  and its fade alpha (the same MaxRoughnessToTrace / fade as the composite) is above 0. The list is then compacted
  by BuildLists, and the argument buffer's count is initialised by the marking pass (it is the one given write access
  to both argument buffers).

So the list is per eye rectangle, built from this frame's G-buffer, with the composite's own threshold. For it to be
"short" for the right eye while paused, the marking shader must read something other than what the composite reads.
The one input the CPU side cannot pin is **the eye's constant block (view uniform buffer): the marking, resolve and
filter shaders place their pixels by View.ViewRectMin from that block, while the dispatch size and the composite's
viewport come from the CPU rectangle View + 0x2478** `[hypothesis]`. If the right eye's block said a different
origin while paused, the right eye's resolve would write somewhere the composite never looks, and the composite would
show leftover everywhere the right eye has a reflective surface: this would also fit 19f's "the right eye's render
rectangle read one to one from the sheet".

## 3. The time blend (0x14350C3D0, `UpdateHistoryReflections`)

Arguments at the one call (0x143505B95) `[inferred-static]`: graphics builder, view, scene textures, the tile block
(`rbp - 0x20`), arg5 = the filter yes/no (`[rsp+0x71]`, it also makes the step demand a kept variance picture),
arg6 = **ResolvedSpecularIndirect (unwiped)**, arg7 = **ResolveVariance (unwiped)**, arg8 = SpecularIndirect (wiped,
the output), arg9 = AccumulatedResolveVariance (wiped, the output), arg10 = queue flags.

- **What it reads:** "Temporal Reprojection" pass (0x14350CA23): the unwiped ResolvedSpecularIndirect (+0xD0) and
  ResolveVariance (+0x68); the eye's kept reflections (eye record + 0x1310), kept frame count (+0x1318), kept
  variance (+0x1320 or a system black picture), a Strata-only kept picture (+0x1328 or black), depth history (+0x1330
  or this frame's depth), the velocity picture; the tile block (+0xE0..+0x11F). Without usable history: "Passthrough"
  (0x14350CE02) reads the same two unwiped pictures (+0x30, +0x18) and the tile block.
- **Where:** both passes are dispatched indirectly over the listed resolve tiles (the tile block is copied into their
  parameters, 0x14350C9CE..CA09 and 0x14350CD85..CDA6). The CPU side gives the shader no rectangle of its own for the
  two unwiped pictures: positions come from the tile list + View.ViewRectMin. The only rectangles are for the history:
  `HistoryUVMinMax` from the eye record's stored rectangle (+0x12F0) over this frame's buffer size, and the stored
  four scale numbers (+0x1300); note 2026-12-18f measured both correct live.
- Whether the shader also reads neighbours of the unwiped picture (a 3 x 3 clamp) is not visible from the CPU side.
  The live 19f result argues against it mattering: with the filter off, the hand-back is this step's output, and the
  mess went from 77 to 5. So **this step's output inside the listed tiles is clean**; whatever the shader reads, it
  does not drag the leftover in at strength `[inferred from live 19f + static]`.
- **The history it keeps is the wiped picture:** at the end (0x14350CF77..D03E, skipped when View + 0xA490 bit 0 is
  set) it stores SpecularIndirect (arg8, wiped) as the kept reflections, AccumulatedResolveVariance as kept variance,
  and **`Lumen.Reflections.NumHistoryFramesAccumulated`** as the kept frame count. Leftover cannot enter the kept
  reflections.
- ⚠️ A third never-wiped picture: `NumHistoryFramesAccumulated` (made at 0x14350C4B0, no wipe anywhere in the step),
  written only in listed tiles, kept in the eye record (+0x1318) and read back next frame as the history frame count.
  Its format is 8-bit 0..1 (desc format 0x03), so it cannot hold a NaN; leftover there can only give a wrong blend
  weight (how fast old reflections fade). Low suspect; worth knowing if the wipe is not a cure.

## 4. Other never-wiped pictures in the reflections function (for if the wipe is no cure)

`Lumen.Reflections.ReflectionTraceRadiance` (0x14350528E) and `...ReflectionTraceHit` (0x143505368), half size with
DownsampleFactor 2, written only in traced tiles, read by the resolve's neighbour reconstruction; the ray buffer and
ray distance too. None is wiped (the only wipes in 0x143504590 are 0x143505B44 / B56) `[inferred-static]`. Same
argument as above: the filter-off result says what the resolve computes inside listed tiles is clean, so these are
weak suspects for the strong mess, possible for the faint ghost `[hypothesis]`.

## 5. The second queue

`r.Lumen.Reflections.AsyncCompute` is the global 0x1481C6B88 (registered at 0x140A1A195) and
`r.Lumen.DiffuseIndirect.AsyncCompute` 0x1481C0B18 (0x140A11D82): both in zero-filled memory, so 0 unless an ini sets
them `[inferred-static]`. At 0 the opaque reflections run in line (queue flags 2, 0x1434838E7). At 1 they take the
second-queue path (0x143477ECC, flags 4), where frame-graph memory shared between the two queues is a classic source
of "leftover" pictures. One read of both settings in the live session settles which path runs.

## 6. What this means for the round

| live result with `reflwipe` ON, paused | reading |
| --- | --- |
| clean, and the right eye's reflections look like the left eye's | the leftover was at pixels with no wanted reflection: the composite shows alpha-0 pixels, so this build's composite shader is not the stock branch (or a clear-coat path lacks it) `[hypothesis]` |
| clean, right eye's reflections missing in patches | the right eye's tile list misses tiles the composite wants (section 2) |
| clean, right eye has **no** Lumen reflections at all (shiny things look matt) | the right eye's resolve wrote elsewhere: the eye's constant-block origin while paused (section 2's hypothesis) is first suspect |
| unchanged | contradiction with 19f's filter-off result unless the filter itself writes bad values inside listed tiles: then its weights (depth / normal it reads for the right eye) are the next desk question, not the tile list or the composite |

Cheap extra reads for the same round: `r.Lumen.Reflections.AsyncCompute` and `r.Lumen.DiffuseIndirect.AsyncCompute`.

If it is no cure, desk order: (1) the filter's own inputs for the right eye; (2) extend the same stand-in to the two
trace pictures (0x14350528E, 0x143505368 both call the making function 0x141071CA0, same pattern as b113); (3) settle
the composite's branch for real by reading its shader from the game's shader library (costly).
