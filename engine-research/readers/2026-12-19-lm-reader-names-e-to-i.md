# 2026-12-19 /lm background reader: names for readers C, E to I, and who could draw the leftover rectangle [ID SH2-045]

Static only (exe on disk, nothing launched, nothing copied anywhere). Tools: `dev-archive/recon/2026-12-19-sh2-045-picture-lists/reader/`
(fn.py, callers.py, dispref.py). Addresses are exe VAs (base 0x140000000). Picture work on `b111/r2-paused-both.jpg` and
`r2-paused-choice3.jpg` (the mirror picture, 1100 x 585, each eye 550 wide).

## 1. What each reader is `[inferred-static]` (event strings + UE 5.x source shape)

| # | exe | name | pass | picture / rectangle | can it run in a Lumen frame? |
| --- | --- | --- | --- | --- | --- |
| C | 0x1438B0740 | `ScreenSpaceRayTracing::ReducePrevSceneColorMip` ("SSGI SceneColorReduction", "PrevFrameReduction(LeakFree=%i)", SSRTReducedSceneColor/Alpha) | screen-space GI (SSGI) only | AC78 + AC18 there: AC78 with rect A4A0..AC and the picture's own size; else the sheet AC98 with rect ACB0..BC and size ACA8/ACAC. Both branches self-consistent. | **No.** Its only caller is H at 0x143483637, gated on DiffuseIndirectMethod == SSGI (1). SH2 runs Lumen GI (3). |
| E | 0x1438B49A0 | `ScreenSpaceRayTracing::RenderScreenSpaceReflections` (classic SSR: "ScreenSpaceReflections", "SSR StencilSetup %dx%d", "SSR RayMarch(Quality=%d RayPerPixel=%d%s) %dx%d") | classic screen reflections, full-screen ray march limited by a stencil of reflective pixels | picture: AE28 (CustomSSRInput) -> AD58 (= HalfResTemporalAAHistory, only if the cvar at 0x14822284C, r.SSR.HalfResSceneColor) -> AC98 (sheet). Rect from F. | **Only on water.** Callers: H (0x1434839B8) and the reflections pass 0x143482820 (0x143482E3B), both only when ReflectionsMethod == SSR (1); single-layer water 0x143903200 ("SLW::ScreenSpaceReflections"). This game's reflections are Lumen (3; 0x143504590 = RenderLumenReflections is the H branch taken). |
| F | 0x143877500 | the pass-parameter lambda inside E (called once, 0x1438B53C1) | part of E, not a pass of its own | PrevScreenPositionScaleBias: AE28's rect (AE40..4C) and size (AE38/3C); else the sheet's rect ACB0..BC with ReferenceBufferSize ACA8/ACAC; else this frame's ViewRect (2478..84) with the scene depth size. Also HZBUvFactor (View+B1B0), pre-exposure (B044/AC10). | as E |
| G | 0x142123610 | FidelityFX **FSR3** upscaler plugin, AddPasses (FFXFSR3* names, "FidelityFX-FSR3/...") | upscaler (FSR3, not DLSS) | AC98 only as a yes/no "history valid" (with View+A490 bit 0, ViewState, View+199C). Never samples it. | **No** while DLSS is the upscaler. |
| H | 0x1434832C0 | `FDeferredShadingSceneRenderer::RenderDiffuseIndirectAndAmbientOcclusion` ("DiffuseIndirectAndAO", "SSGI %dx%d", "%s%s(DiffuseIndirect)") | the dispatcher of GI and (in the Lumen case) reflections | its AC78 check is "SSGI and AC78 there -> call C". Not a reader itself. Pipeline state at [rdi]: +0 DiffuseIndirectMethod, +0xC ReflectionsMethod. | runs, but only calls A (via Lumen) here |
| I | 0x1438A8EC0 | `ShouldRenderScreenSpaceDiffuseIndirect` (SSGI yes/no): View+1EBC == 2 (GI method = Screen Space), r.SSGI.Quality > 0, platform, ViewState (View+2488), AC78 | none (a decision) | none | always "no" with Lumen GI |

Layout learned from F: `FTemporalAAHistory` = RT[2] (+0x00), ReferenceBufferSize (+0x10), ViewportRect (+0x18). So for the sheet:
**ACA8/ACAC = reference size, ACB0..ACBC = the rect** (the 19e note's "ACA8..BC" is both together).

Other readers of the same fields found today (not in the A to I list): 0x14385CFA0 = the screen-space denoiser (SSD; reads
A4A0 for history; used by SSR/SSGI, not Lumen); 0x1436CC290 = planar-reflection prefilter TAA (PlanarReflection views
only, takes AC98 as input history); 0x14374BF20 and 0x1412A1CDB/0x1412A209B call AddTemporalAAPass (0x14374D0B0) with
AC98 (default TAA path / the DLSS plugin's fallback; not traced further).

## 2. The leftover picture, measured `[measured, 1 picture each of 2 runs]`

- Right edge at 0.720 of the eye (column 946 of 550..1100), bottom edge crisp at 0.906 (row 529..530 of 585).
- Matching the rectangle's content against the left eye (normalised cross-correlation): **vertical magnification 1.72**
  (a clear peak; = 3264/1896), offset 0 (starts at the top). Horizontal magnification is poorly fixed (1.7 to 2.3 fit
  about equally; the scene is mostly horizontal lines), offset 0.58..0.61 of the eye width. The content is the upper right
  part of an eye picture: the hole in the wall and the top of the box are recognisable, enlarged.
- **0.722 = (3072 - 1784) / 1784**: the right eye's render-size rectangle (1784,0 - 3568,1896, the numbers of both
  A4A0 and this frame's ViewRect) read one texel for one pixel from a 3568-wide picture whose content stops at column
  3072 = the DLSS sheet. That model also gives the 1.72 enlargement and the 0.58 offset.
- **0.906 is not a ratio of the listed sizes.** The nearest, 3264/3568 = 0.915, would put the edge 5 rows lower than
  measured. Under the model above it is texel row ~1718 of the source. It may be an output-side limit (a scissor, or the
  edge of a surface) rather than the picture's size. Open.

## 3. Ranking for "who draws the leftover" (with switch A on)

1. **Something outside A to I** `[hypothesis]`: a pass that reads a scene-sized (3568-wide) picture by pixel position
   while that picture holds the sheet's contents. The 19d round was run with memory sharing ON and the
   `r.RDG.TransientAllocator 0` form was never tried with the switches: if the leftover is gone with sharing off + A on,
   it is memory reuse, not a wrong reader.
2. **D (0x143932520), translucent surfaces' material SSR** `[hypothesis, weak]`: the only reader besides A shown live in
   that frame (switch B changed the picture). It reads the sheet with the sheet's own rect; it would give exactly the
   measured mapping IF the right eye's ACB0..BC holds 1784,0,3568,1896 (b112's pausediff prints it). Against it: A+B
   (23.9, 52 %) = A alone (24.1, 52 %), so D's choice of picture does not change the leftover; and it only paints
   see-through surfaces.
3. **E / F (classic SSR)** `[inferred-static]`: only on single-layer water with reflections set to SSR; Lumen
   reflections are live here. Would need a water surface in view.
4. **C** `[inferred-static]`: SSGI only; does not run with Lumen GI. **The 19e "best suspect" is withdrawn.**
5. **G, H, I** `[inferred-static]`: never sample a picture (FSR3 only / dispatcher / yes-no).

## 4. Live checks this suggests (for the next /lm, one at a time)

- b112 pausediff: the right eye's ACA8..ACBC and A4A0..AC in play and paused (if ACB0 = 1784, rank 2 rises).
- A on + `r.RDG.TransientAllocator 0`, paused: leftover gone = memory reuse (rank 1).
- Switches C, G, I from the 19e table are expected to change nothing (they do not run); E/F also nothing unless water is
  in view. Useful only as a cheap confirmation.
