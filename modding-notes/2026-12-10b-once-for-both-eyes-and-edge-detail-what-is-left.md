# 2026-12-10b: "once for both eyes" and "less detail at the edges": what is left for the frame rate (/pd, Fable, no game run)

Tefa, 2026-12-10: more frame rate; two ideas to look at with no game running: (2) do more things once for both eyes,
(3) less detail at the edges of each eye. **The game was not launched. Nothing here was run.** Read: our own notes
(the measurements below are quoted from them, with their dates) and `SHProto-Win64-Shipping.exe` on disk. Scripts:
`dev-archive/recon/2026-12-10b-edge-detail/` (`strs.py` strings by pattern, `callers.py` every direct call to an
address, `fstr.py` the texts a stretch of code points at) and `xscan.py` of `2026-12-09-shared-light-store/`.

Short answer: **neither is a big lever in this game.** The second eye is mostly work done for every pixel, which
cannot be shared; and the engine's edge-detail feature reaches only two drawing steps. One cheap live test is
written down (section 3), expected to win little.

## 1. Both were tried before (found in our own notes, after I had told Tefa "not checked": my miss)

- Edge detail: `vr.VRS.HMDFixedFoveationLevel` 2, 3 and 4: no change, twice `[measured 2026-11-10 and 2026-11-13,
  simulator, n=1 each]`. The reason was written as "not reaching the card through UEVR's path", not looked up.
- Once for both eyes: the shared blocking map (b064): works, costs the same: 0/1/0/1/0 gave no difference
  `[measured 2026-12-09]`.
- The corners the lenses hide: `vr.HiddenAreaMask` does nothing under the injector; our own corner pieces: the outer
  20 % of each eye covered = -8.2 %, the WHOLE view covered = -17.7 % `[measured 2026-11-10, simulator, n=1]`.
- A one-frame capture on the card (PIX, Nsight): dead end, twice (dossier, "Dead ends, do not repeat").

## 2. Once for both eyes: what the second eye costs, and what of it could be shared

**The second eye, measured** (2026-11-10, armory, simulator, n=1 each; both eyes drawn against one eye drawn and the
other made by the frame warp): no upscaler 32.5 against 23.0 ms; DLSS Quality 20.4 against 14.4 ms. So the second
eye is about 6 to 9.5 ms, a third of the frame, and the warp's own work hides a little more. The other two thirds
are already paid once.

**What is in that third** `[hypothesis]` (from the measured tables of 2026-11-10 and 2026-12-03, and how this engine is built;
the pass list itself could not be captured):
- Work done for every pixel of each eye: the surfaces, the bounce light's gathering (6.0 ms of 25.2 at full size,
  2.6 with one eye), shadow lookups, reflections, the upscaler, the finishing passes. Two eyes are two sets of
  pixels; no sharing possible short of re-using one eye's picture for the other, which IS the frame warp.
- Work done per eye but not per pixel, the only candidates for sharing:

| Piece | Whole cost, both eyes | The most sharing could save | Verdict |
| --- | --- | --- | --- |
| the blocking map (global distance field) | 1.7 ms to have at all | 0 `[measured 2026-12-09]` | done in b064, no gain |
| the fog's volume (one small 3D grid per eye) | 1.6 ms at full size; 0.6 ms with one eye at DLSS Quality | about 0.5 ms (3 %) | NOT offered: the right eye would read fog built around the left eye. Far fog would look the same; the flashlight's beam in the fog, a hand's length away, would sit at the wrong depth in one eye `[inferred, geometry: 6.4 cm between the eyes is several fog cells at 1 m]`. And the fog is the thing Tefa guards |
| the far-light store (Lumen's radiance cache) | "refreshed half as often: within 0.2 ms" `[measured 2026-11-10]` | under 0.1 ms | nothing there |
| the bounce light for the fog (`r.Lumen.TranslucencyVolume`) | 0.6 ms at full size | about 0.2 ms, same objection as the fog | no |
| shadow pictures | drawn once for both eyes already `[reported: Epic's public source, from memory; not read in this exe]`; all shadows 3.8 ms both eyes, 2.25 one eye | the difference is the per-pixel lookups | nothing to share |
| the world's geometry lists, Lumen's scene | once a frame already (they belong to the scene, not to an eye) `[same weakness]` | 0 | |

So everything shareable that is left adds up to **well under 1 ms**, and the only part of size (the fog) has a
visible cost. The 2026-12-09 result (the blocking map shared, no gain) was not bad luck: the big fixed costs are
already shared by the engine, and the per-eye rest is pixels.

**What follows from it.** The second eye's cost is its pixels. The ways to cut pixels that are left: the frame warp
(parked; Tefa's "warp for the still world only" is still the largest possible win, SH2-001), the inner size (DLSS
Balanced is the floor), the size Virtual Desktop asks for, and drawing a slightly narrower view per eye (fewer
pixels in EVERY step, the bounce light and the upscaler too; a black rim at the very edge; `[hypothesis, no switch
for it checked in the injector]`).

## 3. Less detail at the edges: why the engine's switch did nothing, and what it could reach

All `[inferred-static 2026-12-10]`, addresses for this game version (image base 0x140000000).

- The feature is in the build: `r.VRS.Enable`, `r.VRS.EnableImage`, `vr.VRS.HMDFixedFoveationLevel`,
  `vr.VRS.HMDFixedFoveationDynamic`, the shader pass `GenerateShadingRateTexture` (its constants
  `FixedFoveationFullRateCutoffSquared`, `FixedFoveationHalfRateCutoffSquared`).
- **The one routine that hands out the edge-detail picture is 0x14393CF30.** It returns nothing unless, in order: three
  card-support flags are set (the first tested just above 0x14393CF5E, then bytes at 0x147E27E16 and 0x147E27E17), a
  per-platform feature bit, and then:
  `0x14393D000 call IsStereoEyeView(first view)`; `0x14393D009 rax = the engine object (pointer at 0x1482D09B8)`;
  **`0x14393D015 cmp qword [rax+0xD60], 0` / `0x14393D01D jne`**: "is a VR system registered with the engine".
  Only then is the "stereo" mark (stack + 0x30) set, and without it no fixed-foveation picture is made (0x14393D226).
- **Why it did nothing** `[hypothesis, fits both measurements; the field was not read live]`: the injector replaces
  the engine's stereo DRAWING device (engine object + 0xD80) but registers no VR SYSTEM (+ 0xD60), so that test
  fails. The level setting is read (0x14393D043, value at 0x148235D68), and then thrown away.
- **Later uses of the VR system in the same routine are guarded** (0x14393D275: `test rcx, rcx` / `je`: with none,
  the headset's own field-of-view question is skipped and the built-in centre values are used). So the gate is the
  one jump.
- **Who asks for the picture: exactly two places** (`callers.py 0x14393CF30`): 0x14330DAF6, in the routine that holds
  the texts `GBufferClear`, `BasePass`, `BasePassParallel`; and 0x14394607F, beside `Translucency(%s) %dx%d`. So in
  this engine version the edge-detail picture reaches **the base pass and the see-through surfaces, nothing else**:
  not the bounce light, not the shadows, not the fog, not the reflections, not the upscaler, not the finishing passes
  (those are most of the frame, and most are compute work that this feature cannot touch at all).

**What it could win** `[hypothesis]`: little. The ceiling is known from the corner pieces: the outer 20 % of each eye
fully COVERED saved 8.2 % at full inner size; coarser shading there saves less than covering it, only for the
surfaces the base pass draws (Nanite surfaces go another way, not through this picture `[reported, Epic's source
from memory]`), and at DLSS Balanced the surfaces are a smaller slice still. My guess: 0.1 to 0.4 ms. See-through
surfaces measured "within 0.2 ms" in all.

**The test, for a run with the game up (no build needed; the pretend headset; the UEVR connector):**
1. In play, the armory, `aba.py` baseline.
2. Read the byte at 0x14393D01D: it must be `75` (the next: `05`). Anything else: stop, wrong game version.
3. Write `EB` there (one byte: "jump always"), then `vr.VRS.HMDFixedFoveationLevel 4`, `r.VRS.Enable 1`,
   `r.VRS.EnableImage 1`.
4. `aba.py` level 0 / 4 / 0 / 4 / 0, 16 s each. Look at the outer edges of the eye pictures for blocky surfaces.
   - **under 0.2 ms**: as expected; put the byte back, close the idea for good on the board;
   - **0.5 ms or more**: worth a switch in the plugin (`sh2vr_foveate.txt`), then Tefa's eyes on the edges;
   - **no change at all**: one of the card flags is off (read 0x147E27E16 / 0x147E27E17), or the stereo-view test
     fails under the injector; note which and close it;
   - **a crash**: the guarded use at 0x14393D275 was not the only one; close it.
5. Put the byte back (`75`).

**The wider version, not built:** our own plugin setting the coarser rate on the card for every picture-sized drawing
step (what OpenXR Toolkit does for other games). It would also reach the Nanite surfaces, the lights and the finishing
passes, but still none of the compute work (the bounce light, the upscaler), and it risks blocky edges in passes that
were never written for it. Its ceiling is unknown without a pass list. Not proposed before step 4 says the small
version moves anything.

## 4. NOT established

- Anything live. The engine object's + 0xD60 under the injector was not read.
- The pass list of a frame (which steps are per eye, which are pixel shaders, which compute): still no capture.
- That shadow pictures and Lumen's scene are made once for both eyes: from Epic's public source by memory, not read
  in this program file.
- The split "one third second eye" rests on n=1 pairs in the simulator, with the warp's own cost inside the
  one-eye number.
