# 2026-12-22: the power lines' own drawing step, designed: paint the wires into the reflection's ray picture [ID SH2-065]

/pd, Build PC, Fable, 01:10-02:1x. **Nothing launched, nothing built, no code in the mod yet.** Tefa stopped the desk
work at 02:1x to save usage while the Village session runs; this note is where it stands. Addresses are exe VAs (base
0x140000000), this game version only. Tool: `dev-archive/recon/2026-12-22-wirepaint/strfind.py` (a string by a PART of
its text, with its references), listing `fn_copytexture.txt` beside it.

## 1. The idea (replaces the reader's "paint onto wet road pixels after the fact", inbox 2026-12-17 section 5)

The Lumen reflections function (0x143504590, once per eye) shoots ONE ray per half-size pixel and keeps, per pixel:
the ray's direction (`ReflectionRayBuffer`), the road point's depth (`ReflectionDownsampledDepth`), what the ray saw
(`ReflectionTraceRadiance`) and how far it went (`ReflectionTraceHit`). Then the engine's own resolve, time blend and
smoothing turn that into the puddle picture.

**Our step sits between the trace and the resolve: for each pixel's ray, how close does it pass to each nearby wire?
Close enough and nearer than the ray's own hit = that pixel's `TraceRadiance` is darkened by the share of the pixel
the wire covers.** Everything after is the engine's: the puddle's roughness blur, its ripples, the time blend, DLSS.
So the reader's hard part ("which pixels are puddle") disappears: the engine has already chosen the pixels and the
directions. Both eyes right by construction, nothing depends on what is on screen, no pop.

**Which step runs last:** the engine's resolve (0x1435059xx "ReflectionResolve"), time blend and bilateral filter, all
AFTER ours; ours changes their input only. It proves itself with test views (below) before any wire is judged.

## 2. What was read in the exe `[inferred-static]` unless said

| what | where |
| --- | --- |
| the reflections function's arguments | rcx = the renderer, rdx = the frame builder (kept in **r14**), r8 = the VIEW (kept in **r13** until 0x143505E13) |
| the view's rectangle | view + 0x2478 (min x, min y, max x, max y), read at 0x143504877 (and already `REFLPROBE_VIEW_RECT`) |
| the function's own numbers | **[rbp + 0xF0]** = the downsample factor, **[rbp + 0xF8/0xFC]** = the view's size / factor, **[rbp + 0x100/0x104]** = the buffer's size / factor (0x143504895-0x143504941) |
| `ReflectionRayBuffer` made | call at 0x1435049FC, format 0x0A (four half floats), result to [rbp + 0x118] |
| `ReflectionDownsampledDepth` made | call at 0x143504A98, format 0x0D (one 32-bit float), result to [rbp + 0x128] |
| `ReflectionTraceRadiance` / `TraceHit` made | 0x14350528E (format 9) / 0x143505368 (format 0x15): already stood in by `reflwipe` |
| the trace passes added | the call at 0x143505444 (0x1435625D0) |
| `ResolvedSpecularIndirect` made | 0x14350553A (already stood in by `reflwipe`): **after the trace passes are added, before the resolve pass is added = our place in the order** |
| a picture's description | 0x38 bytes: flags at 0, clear value 8..0x1B, size at 0x20, depth/array 0x28, mips, samples, FORMAT byte at 0x2E, GPU mask 0x30 |
| the engine's copy step `AddCopyTexturePass(builder, from, to, info)` | **0x14402AB80**; `info` is 0x3C bytes (size, from-position, to-position, slices, mips); the pass is flagged Copy (8) only, so it is CULLED when nobody reads its output |
| the engine's wipe 0x1440290C0 | has two forms inside: "ClearAction" (0x1440293A7) and "ClearQuad" (0x1440296E1) |
| pass names are in the shipping exe | "GenerateRays%s", "ReflectionResolve", "CopyTexture(%s -> %s)" |

Not found: the engine's public source for 5.1 (no access from this account), so the four pictures' exact contents are
from memory of the engine and are to be proven live first: ray buffer = world direction in xyz (w = cone angle or
weight); depth = distance along the view in cm, 0 or less = not traced; trace hit = distance, the sign marking a hit;
pixel (x, y) of these pictures = the view's own pixel (x, y) x factor, counted from the view's corner.

## 3. How our step reaches the GPU without touching the engine's records

1. **At the making of `ResolvedSpecularIndirect`** (reflwipe's stand-in, the render thread; the stub also keeps r13 and
   rbp): four tiny marker pictures of odd sizes (37 x 19, 21, 23, 25; same format as the picture each stands for) and
   eight engine copy passes: A = one pixel of each of the four pictures INTO its marker, B = one pixel of each marker
   BACK into its picture. B keeps A alive (its output is read by the resolve), and all eight are ordinary engine passes.
2. **In the command lists' `CopyTextureRegion`** (deband already stands there): a copy INTO a marker gives us the
   engine's real picture as its source, in a state a copy may read: we copy all of it into a picture of our own. The
   copy FROM the radiance marker gives us `TraceRadiance` in a state a copy may write: there we run our compute pass
   (reads our four copies, writes our own result) and copy the result over it. **We never ask for a state change on an
   engine picture and never guess one.**
3. The view's numbers ride along in the copy itself: the B copy's source x (0..36) is the number of a slot the render
   thread filled (camera position, view axes, projection, sizes), so no thread has to guess which eye a copy is for.
4. **The command list's compute state is put back exactly**: a shadow of what the engine set since the list's Reset
   (pipeline, descriptor heaps, compute root signature and its arguments; list functions 10, 11, 25, 28, 29, 31, 33,
   35, 37, 39, 41), replayed after our pass. A list first seen mid-way (no Reset seen) is never painted on.
   (Considered and dropped: the engine's own "external work finished" call that DLSS uses; it only works on the
   default context and needs two more addresses.)

## 4. The wires as spans, not bars

A hanging wire is a chord plus a sag: `B(u) = P0 + u (P2 - P0) + 4 u (1 - u) S`. That shape survives the component's
move, turn and scale, so the table stays in the mesh's own space like today's pieces. `wirefit.py --spans` (to write):
fit each centre line (1 m bins), split where the fit is off by over 3 cm; a new table `sh2vr_wirespans.txt` in the
profile. About 2,000 spans in the town instead of 22,000 pieces; 50 to 100 near James.

Per pixel and span: a bounding-ball reject, then two rounds of "closest points of the ray and the wire's tangent line";
coverage = the wire's width against the pixel's footprint at that distance (eye to road plus road to wire), a box
filter, so a far wire fades into a thin grey line by itself (no thinning tables, no bunch rules); darkening =
`radiance *= 1 - k x coverage x fog(distance)`. Live numbers in `sh2vr_wirepaint.txt`: darkness, width, fog length, and
the test views (1 = tint every traced pixel, 2 = depth bands, 3 = ray direction as colour, 4 = one fake wire over
James), which settle section 2's "to be proven" list in one start.

Cost `[hypothesis]`: two views x about 0.8 M pixels x up to 128 spans, most pixels out at the depth test: 0.1-0.4 ms.

## 5. Still to do, in order (FABLE)

1. `wirefit.py --spans` and the table (the dumps are on this PC, beside the old tables).
2. `gpustate.cpp` (the shadow and replay), `wirepaint.cpp` (game thread: table, cables, spans near James; render
   thread: markers, passes, the view's numbers found by their shape and checked every frame), `wirepaint_gpu.cpp`
   (our pictures, the compute program, the copies); reflwipe's stub keeps r13/rbp and gains the two capture-only
   sites; deband's copy hook hands copies over first. Off unless `sh2vr_wirepaint.txt` is in the profile.
3. A number test of the span maths against a brute-force closest distance (tests/).
4. Live, pretend headset first: test views 1-4, then the wires, then the bars off (`sh2vr_nowires.txt`) and an
   on/off cost pair; then the real headset; then Tefa's eyes.

## 6. Built and run the same night (b140 to b146, /pd then /lm, Fable; pretend headset, then the real one on the desk)

Tefa, 02:1x: go on once the Village window is done; it was closed at 02:5x. Code: `dev-archive/native/src/wirepaint.cpp`,
`wirepaint_gpu.cpp`, `wirepaint_math.h`, `gpustate.cpp`, `settings_wirepaint.h`; reflwipe's stub keeps r13 and rbp and
stands in the two extra making calls; deband's copy stand-in hands copies over first; `wirefit.py --spans` made
**3,196 hanging spans** from the 406 cable meshes (worst miss: median 0.0, 95 % under 2.5 cm, max 11.6 cm);
`tests/wirepaint_test.cpp` (4,000 rays against a brute-force answer: none wrong; rays ALONG a wire needed Newton steps
with the curvature term and two starts). Pictures and tools: `dev-archive/recon/2026-12-22-wirepaint/`.

What the live runs settled (section 2's "to be proven" list) `[verified-live 2026-12-22, n=1 start each unless said]`:

| question | answer |
| --- | --- |
| does a pass of ours in the middle of the engine's lists leave the game whole? | yes: 7 starts, in play up to 5 minutes each, no crash in play, the picture clean; 0 lists "not known" (gpustate) |
| the reflections function runs how often? | **twice per eye a frame**: once at factor 2 (the half-size pictures) and once at factor 1 (full size). Both are painted since b145 |
| the pictures' pixels | counted from the VIEW's corner (both eyes painted with the region 0..view/factor), although both eyes' pictures are buffer-sized |
| the depth picture | the road point's distance in **cm**; **negative = not traced** (-1, or the distance with a minus) |
| the ray picture | a unit direction in the world, up = +z; w is small (0.01-0.13: the cone) |
| the hit picture | **negative = a hit at that distance, positive = a miss** (then the wire counts however far) |
| the view's matrices | projection at view + 0xF0, **eye-to-world at view + 0x550** (world-to-eye at + 0x4D0; found by shape, the eye must be near James; looked for in the main menu it took the wrong one, b143) |
| the road point rebuilt from them | three probed pixels, 2.6 m, 2.6 m and 19 m away, all at z = 15 (James's feet are at about 17) `[measured]` |
| the copies dropped as unused | yes, in the full-size run (it never reads its ray and depth pictures again); cured by the pass flag "never dropped" for the length of our five calls (the byte at exe + 0x402ACDD, 8 <-> 0x18) |
| cost, real headset on the desk, town start | 14.5 ms off, 15.0 ms on, A/B/A/B: **+0.5 ms a frame** with 160 spans (the dev counter cmdcount was on throughout) |

What the eyes got so far: test view 1 tints the WET ROAD's reflection red in both eyes (seen in the session's
pictures); with the wires on at 6 cm and at 20 cm across, a soft dark band lies on the wet road beyond the kerb, where
the wires overhead mirror (`sim-r3-diff.png`, `b145-r10-diff.png`: with against without, the difference amplified). The
bright puddle by the kerb at the town start did NOT change in any test: its shine does not come from these ray pictures
`[measured, n=1 spot]`; what draws it is not known. Test views 2 and 6 (bands, chequer) never showed on the rough road.

Not done: a look at true wire width in a mirror-like puddle (the pretend headset's picture is too coarse; the real
headset on the desk looks at the town map, and neither a pad turn through the connector nor turning James moves the
mod's own view direction). **That look is Tefa's, worn.** Open as well: a crash dump at every quit (7 of 7 today; whether
b139 did the same is not checked); the 0.5 ms (four whole-picture copies and a full-size pass per view: room to cut).

## 7. Later the same night (b147 to b150): the real headset at the flower shop, what the step reaches and what it cannot

The real headset on the desk looks along world yaw -15 from wherever James stands, so James is moved instead
(`recon/2026-12-22-wirepaint/goto.py`): **(3565, 49461)** by the flower shop gives wires overhead, a mirror-like puddle
two metres ahead, wet pavement and the wet road, all in one picture (`glass-2.jpg`). There
`[verified-live 2026-12-22, real headset, n=1 spot]`:

- **Test view 9 (every pixel of the ray picture painted purple), `f-test9.jpg`: the wet road, the puddles' rims and
  wet patches turn purple; the bright mirror CORE of the puddles stays grey.** So the core's shine does not pass
  through `TraceRadiance` in either reflections run. Test view 1 in numbers: the puddle's green falls 3 % where a full
  tint would cut it to a quarter. What draws the core is not known (a see-through water surface lit by the sky's own
  picture is the first guess `[hypothesis]`); nothing painted here can put a wire in it, and the blocky reflections
  never put anything in it either.
- **Why true-size wires hardly showed on the wet road: the engine's ray is one random pick out of the road's whole
  shine lobe**, so a 2.4 cm wire tested against it is spread over the lobe. b149 adds **`sharp`** (default 1, with
  `within 35` degrees): where the engine's ray lies near the direction a level mirror would send it (the road, a
  puddle's rim), the wire is tested against that mirror direction; elsewhere the engine's own ray stays. With it the
  with/without difference on the far wet road shows soft bands running along the wires (`g-sharp-far.png`); the
  engine's resolve and smoothing still soften them. Whether that reads as "power lines" is Tefa's eyes.
- The probe on the real headset, the half-size run: 1 of 24 pixels traced at this spot (the pavement is rougher than
  `MaxRoughnessToTrace` 0.25, our own setting since 2026-12-21): the reflection the step can paint is sparse here.
- `devturn` (b147, b150: `sh2vr_turn.txt`) was meant to turn the view for such runs. The pack told to turn James:
  nothing moved. The injector's rotation offset turned by 60 degrees (it reads -15.3 degrees, the view's yaw): the
  log shows the new value, the picture does not change `[verified-live, n=1 each]`. Left in as a file-only dev helper
  that does not work yet; what holds the view's yaw is not found.
- The crash dump at every quit is the known one of the window-close quit (KNOWN.md, 2026-12-11): no crash folder of
  today in the game's own crash place.

**Left installed: b150** = b146 + sharp + test views 8/9 + devturn. Earlier text: **b146**, with `sh2vr_wirepaint.txt` (`radius 1.2`, `dark 0.9`, `fog 60`) and `sh2vr_wirespans.txt` in
the profile, and `sh2vr_nowires.txt` (the old bars off). Off again: take `sh2vr_wirepaint.txt` away (live, no restart).
