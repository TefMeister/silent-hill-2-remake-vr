# 2026-12-22b: the headset on the desk can be aimed (F-505); the one-eye ghost on glass is the glass's own mirror-light store, one per eye (SH2-091); b151 to b153

/lm, Build PC, Fable, 06:15 onward, unattended (Tefa looked in once: "for whatever reason James clothing pops into
view": that is devturn, section 1). Real headset on the desk through Virtual Desktop, save `town-start-big-map`.
Scripts and pictures: `dev-archive/recon/2026-12-22b-aim-and-glass/`; `dev-archive/tools/lookat.py`.

## 1. Aiming the desk-bound headset: `sh2vr_turn.txt` now works (b152) `[verified-live 2026-12-22, real headset, n=1 start, 4 directions]`

- **Why b150's try moved nothing** `[inferred from the pack's script, not proven]`: the pack's input script writes the view's
  yaw itself in the injector's EARLY step of the eye-view building (`on_early_calculate_stereo_view_offset`,
  `rotation.Yaw = yaw`) and calls the injector's recentre at its own moments; a turn put into the rotation offset does not
  last.
- **What works:** our plugin adds the turn to the engine's view rotation in the PRE step (after the pack's early write,
  before the injector adds the headset). Everything after it sees one turned view: both eyes, the eye offsets, our post
  steps. `sh2vr_turn.txt` holds `<degrees> [mode]` (+ = right), is read every half second and HOLDS the view turned while
  it is there; the file away = no turn. Mode 1 (the turn made on the injector's result) is built and not needed.
- Proof: `turn-sheet.jpg`: 0, +90, -90, 180 degrees, both eyes agreeing in each; the log's `devturn: eye N: yaw in -3.54,
  out 86.45` lines, the two eyes' places swapping sides as they should.
- `tools/lookat.py YAW [--jpg F]` turns and takes both eyes' picture; `lookat.py off` ends it.
- **Side effect (not a fault of the mod):** the view turns, James's body does not, so his jacket and hood hang in the
  picture. For dev pictures `recon/2026-12-22b-aim-and-glass/hide.py 1` hides his whole body through the connector
  (`SetActorHiddenInGame`); `hide.py 0` shows it again. Only ever while the turn file is there.
- **b151 hung the game** at its first turn: my own endless loop (an angle wrap run on a 1e30 sentinel). b152 uses
  `fmod`. Never install b151.

## 2. The one-eye ghost on glass [ID SH2-091]

At the flower shop's panes (James at 3565, 49461, the view turned +90) the session's own eye pictures show it: a broad
dark beam over the posters, in a different place in each eye (`g0-view.jpg`, `base1.png`: left | right | which eye is
brighter). One number for it, `glass.py`: the pane's part of each eye laid over the other, blurred, the mean difference
of 255 ("beam"). As it is: 2.2 to 3.4 at the first pane, 1.5 to 2.0 at the second (the noise floor is about 0.7 to 1.1).

**The cause** `[verified-live 2026-12-22, real headset, n=2 panes, off/on/off/on/off at each]`: a see-through surface takes
its mirror light (what the pane reflects) from a store of its own, Lumen's radiance cache for translucency. **Each eye
reads its own copy, and the two copies differ.** With that one read switched off
(`r.Lumen.TranslucencyReflections.RadianceCache 0`) the beam is gone in both eyes: 3.0-3.4 -> 1.1, and 1.7 -> 0.7.

So it IS the 12-05 / 12-09 family in kind (a light store held once per eye), but NOT in its cure
`[verified-live, n=1 each]`: none of these moved the number: a full refresh of the far-light store
(`r.Lumen.RadianceCache.ForceFullUpdate 1`), a rebuild of the blocking map (`r.AOGlobalDistanceFieldForceFullUpdate 1`;
the map is one shared object since b064), the store's own budget, probe size, grid, extent, levels, spatial filter and
kept frames, the reflections' marking step and re-aiming radius, the see-through lighting grid's time blend, jitter,
grid size and "trace from the grid", the old translucency lighting volume, the fog.
- The beam stays on the same place of the glass when James steps sideways by one eye-distance at a time (6 cm, 12 cm,
  30 cm; `steps-sheet.png`): it is not a reflection seen from two places, each eye really holds different light.
- **Why the two copies differ is NOT known** `[hypothesis: each eye's store is filled by its own traces against per-eye
  lists; not read in the exe]`.
- Earlier lead put right: turning the see-through lighting GRID off (`r.Lumen.TranslucencyVolume.Enable 0`) also lowers
  the number (1.5) but flattens the glass; the grid's own store switch (`...TranslucencyVolume.RadianceCache 0`) does
  nothing (3.0). The first try of these in this session was spoiled by the view moving (the headset was touched); they
  were repeated.
- `r.SSR.Quality 0` makes one eye's pane far darker than the other (27 of 255): never set it.

**The ONE cure, built behind a switch, OFF (b153):** `sh2vr_glassfix.txt` in the profile = the mod sets
`r.Lumen.TranslucencyReflections.RadianceCache 0` (tuning.cpp, looked at every 5 s with the rows, live both ways; the
file away = the game's own 1 put back). Which step runs last: the game writes its own values at loads; the rows' check
puts ours back.
- **What it keeps and what it costs the look:** the pane's dirt, scratches, posters and the things behind it stay; both
  eyes show the same pane. The pane's sheen becomes EVEN: the bright-above, dark-below drift and the dark beams (which
  were that store's light) are gone, and what is behind the glass reads a little duller (`fix-proof.png`: top off,
  bottom on; `cure-sheet.png`). So "keeps the shading" is true of the surface, not of that drift. No gentler setting
  made the eyes agree (the list above).
- Cost: none seen; the spot sits at the headset's cap (13.90 ms off and on, 3 rounds), so a small cost or saving cannot
  be read there.
- **The one look that proves it for Tefa:** the flower shop's panes with the posters, head still, one eye closed then
  the other: off = the dark beam over the posters jumps sideways between the eyes; on (the file in the profile, 5 s) =
  the same even pane in both.

## 3. Not established

- Other glass (cars, the diner, indoor panes): only the flower shop's two panes were looked at.
- Whether Tefa's "shadows seem to come from different angles" at some spots is this store too: not looked at.
- Why b150's rotation-offset turn did not show (section 1 is a reading of the pack's script, not a test).

## 4. The second painting pass, after the engine's smoothing: thin lines in the mirror-like puddle (b155) [ID SH2-065] `[verified-live 2026-12-22, real headset, n=1 spot, off/on twice]`

Where it stands in the exe `[inferred-static, then run]`: the reflections function's filter branch ends with the call at
exe + 0x3505F0B (to + 0x4006000, the builder in r14). By then the resolve, the time blend (0x14350C3D0) and the
smoothing filter are all added, and `[rbp - 0x48]` is the picture handed back (0x143505F10). The time blend keeps its
OWN output as next frame's history, not this picture, so darkening it does not pile up from frame to frame (seen live:
the lines stay as they are over seconds). Our stand-in runs the game's call, then adds two of the engine's copy passes
on that picture (the marker trick of section 3 of the 12-22 note, a fifth marker 37 x 27): the RHI thread copies the
VIEW's part of it into a picture of ours, runs the same compute program in a second mode (a full-size pixel; the wire
tested against the level-mirror direction only; pixels whose engine ray lies further than `within` from that direction
are left alone) and copies the result back over the view's part. Which step runs last: ours, on the function's result;
after it only the engine's compositing and DLSS.

New keys in `sh2vr_wirepaint.txt`, **all default 0 = b150's behaviour exactly**:
`after 1` (second pass beside the first), `after 2` (the second alone), `after_dark N`, `after_test 1|2` (traced pixels
red / the pixels it would paint green), `after_rel 1` (not needed: the handed-back picture is counted from the view's
rectangle in the buffer, the right eye landed right first time), `part 1`, `runs 1` (section 5).

What the eyes got, James at (3565, 49461), the view as the headset lies:
- **The test tint covers the puddle's bright mirror CORE in both eyes** (`a-tests-sheet.jpg`), the part the first pass
  never reached (12-22 note, section 7). So the core IS in the handed-back picture; it only does not pass through
  `TraceRadiance`.
- **`after 2`: three thin, sharp lines lie in the puddle, about one pixel wide, in both eyes, under the wires overhead**
  (`b-after-both-eyes.png`: off above, on below; `b-after-sheet.png`: the difference against off, and off against off
  as the noise). **So yes: the lines get thinner**, from a soft band on the wet road to a line in the mirror.
- `after 1` shows the same lines plus the first pass's soft band.
- The filter branch is reached only by the half-size run (one set of second-pass pictures, 1225 x 1337, was ever made).
- Not judged: how the lines look in motion and on rougher wet road (one pixel wide may shimmer or look too sharp for
  the wet look: `after_dark` and `radius` are there to tune it); other puddles. That is Tefa's look.

b154 crashed at the first painted view (a GPU crash, "command list Close failed"): my patch put a `//` comment in the
middle of a line and it swallowed `D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE` off our descriptor heap. b155 is the fix.

## 5. The cost, and what cuts it `[measured 2026-12-22, real headset, flower shop spot unturned, 15.2 ms a frame, 3 rounds A/B each]`

| A | B | B - A |
| --- | --- | --- |
| no painting (the file away) | b150's painting | **+0.70 ms** (15.19 -> 15.89) |
| b150's painting | `part 1` (our copies take only the view's part of each trace picture) | -0.04 (nothing) |
| b150's painting | `runs 1` (the full-size run left alone) | **-0.44** (15.89 -> 15.44) |
| b150's painting | `after 1` (the second pass added) | +0.25 |
| no painting | `after 2`, `runs 1`, `part 1` (the lean set) | **+0.36** (15.11 -> 15.47) |

- So the copies were never the cost; the full-size run's pass is most of it. With `runs 1` the picture at this spot
  differs from b150's by less than two pictures of b150 differ from each other (1.35 against 1.66 of 255): nothing seen
  to be lost `[measured, n=1 spot]`. What the full-size run feeds is still not known.
- The lean set draws the thin lines for about half of what b150's painting costs.
- The glass view of section 2 sits at the headset's cap (13.90 ms): costs cannot be read there.
- State-o-matiC said "frozen: the window does not answer Windows" before both batches while the game ran and its
  heartbeat counted frames (the flat window does not answer while the headset has the game): its verdict could not be
  used; the readings are the mod's own heartbeat with James there (`abfile.py`, which throws a reading away at a pause,
  a box or a load).

## 6. The old bars' retry fault (F-501): written, not seen again

`wirestandin.cpp`: one refusal ends that cable's turn for the scan; three scans in a row and the cable is left alone
until its level loads again, its name in the log. With the bars switched on for under a minute at the town start and
the flower shop (b155): 662 bars made, 0 refused. So the fix is `[compile-verified]`, the refusal itself not reproduced.

## 7. Left installed: b155

Same picture as b150 (painted power lines on, old bars off): no turn file, no glass fix file, `sh2vr_wirepaint.txt`
back to `radius 1.2 / dark 0.9 / fog 60`. Saves put back by hash. Never install b151 (hang) or b154 (crash).

The session's raw eye pictures (126 files, 78 MB: every `*-eyes.png`, the per-setting `t-*.png`, the `b-after*` and
`c-*` pairs) are not in the repo: moved to this PC's `D:\SH2 builds\recon-raw\2026-12-22b-aim-and-glass\`. The sheets
named above are in the repo.
