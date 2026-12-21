# 2026-12-21: the power-line bars, built from the game's own wire meshes (b138) [ID SH2-065]

/pd then two short pretend-headset runs, Build PC, Opus. Tefa, after the puddle questions (blocky vs fine reflections,
see section 5): *"7 yes 8 yes 9 stays off, too expensive in this game, unless we can completely optimize everything
around it being always on"* (7 = the hidden bars along every power line, 8 = the sharper blocky shapes worn next
headset session, 9 = ray-traced reflections only: stays off). Installed at the end: **b138** (b137 + `wirestandin.cpp`)
and the wire table in the profile. Pictures: `dev-archive/recon/2026-12-21-wires/`.

## 1. Reading the wires out of the user's own game files

- The packs are IoStore, **not encrypted** (`SHProto-Windows.utoc` flags 9 = compressed + indexed) `[measured]`: no key.
- `dev-archive/tools/wiremesh/` (new): `wiremesh` (.NET 10 + CUE4Parse 1.2.2, which knows the game as
  `EGame.GAME_SilentHill2Remake`): `list` finds **410** `Art/Enviro/CableSystem/MergeCables/MERGED_CableConnect_*_Static`
  meshes (one per stretch of town, named by level); `dump` writes each one's LOD0 points and triangles.
- The game's properties are unversioned, so CUE4Parse needs a mappings file: dumped live by the UEVR connector
  (`uevr_dump_usmap`, 42,618 names, 9,673 schemas) on a one-minute pretend-headset start. Kept on this PC only, with
  the dumps and the table: `D:\claude video game stuff\sh2-wires\` (nothing of the game's goes into the repo).
- 406 of 410 dumped; 4 have no LOD in the file (EastCity_01/05/10/20 pieces) `[measured]`.
- `wirefit.py`: vertices at one spot welded, triangles join them into groups; a group 1.5 m+ long and under 45 cm
  across is a wire; its centre line = bin means along its horizontal run, a corner every 2.5 m (up to 64), so the sag
  is kept. **Two first-run faults, fixed the same hour:** thickness measured per 2.5 m bin counted a sagging wire's curve
  as thickness (every long wire thrown out); now measured across 40 cm slices. Real 22 m wires still measure 20-35 cm
  (low-detail tubes, steep ends near poles): the limit went 20 -> 45 cm. Result: **2,044 wires, 7,349 pieces**; 8,419
  groups left out are short (clamps, insulators, stubs), 24 are over 45 cm.

## 2. `wirestandin.cpp` (b138)

Every 3 s: the loaded StaticMesh objects named `*CableConnect*` are matched to the table (by short name, once each); the
StaticMeshComponents showing one are found (the StaticMesh field read by offset); each component's pieces are put into
the world with its own location, rotation and scale. For each piece within 60 m of James one bar: the engine's 100 cm
cylinder, 30 cm across (the table's `thick` line), laid along the piece, owned by the **cable's own actor**
(`AddComponentByClass`, manual attachment) so it goes when the level piece goes; no collision, no shadow, distance-field
lighting on, main AND depth pass off (b121's way). Past 75 m it is taken down; at most 60 made per scan.
`r.Lumen.TraceMeshSDFs.TraceDistance` 3000 while any bar stands. Switches: no table = nothing; `sh2vr_nowires.txt` = off
live; a `show` line in the table = the bars drawn for the eyes (the placement check).

## 3. Live, pretend headset, the town start (`town-start-big-map`, put back by hash after) `[measured 2026-12-21, n=1 spot]`

- 52 cable meshes loaded at the town start; ~380 bars made in 7 scans, **0 failed**. No dark bars in the sky (hidden).
- **Placement right:** with `show`, the fat bars lie exactly along the game's real wires, down to the pole
  (`bars-shown-on-the-real-wires.jpg`).
- Bars on/off at the hydrant view: the road puddles change more than frame-to-frame flicker (mean pixel change 6.3 on/off
  against 4.6 for two "on" pictures) and get a little darker, but **no line shape** (`puddle-off-on-diff.png`).
- Why `[inferred, geometry]`: a wire h = 8 m up shows in a puddle only when the puddle lies between the eye and the wire,
  at about 1.7 / (1.7 + h) of the way: for a wire 10 m off, a puddle 1.75 m from James. The puddles in these views mirror
  empty sky. TraceDistance 10000 changed nothing there.
- **Control:** the b121 single test piece (`sh2vr_wiretest.txt` `30 20 4 20`) in the same run shows as a dark band
  across the left road puddle (`control-piece-puddle.png`), as on 2026-12-19: the reflection does pick bars up.
- Frame time (run 2: bars shown, the test piece, TraceDistance 10000): 13.0-13.8 ms on the simulator; not an on/off
  pair, so **the cost is not known**.

## 4. Next

1. Tefa wears b138 in the town where he saw the wires in puddles with the simple reflections ([ID SH2-065]): lines?
   too thick, too light? his word on 30 cm. `sh2vr_nowires.txt` for an on/off on the spot.
2. The cost: an on/off frame-time pair at the town start on the real headset.
3. If the band reads light: a dark material on the bars (the cylinder's default is the engine's grey).

## 5. The puddle questions answered (for the record)

The fine reflections that came back on 2026-12-05 were **not** the road's bounce light: that test switched off the Lumen
reflections themselves (`r.Lumen.Reflections.Allow 0`), which also carry the whole road's wet sheen. Fine reflections =
copied from the eye's own picture (sharp, power lines included, gone when the source leaves the screen, each eye its
own); blocky = traced against the rough copy of the town (steady, both eyes the same, no thin things). Sharp AND steady
only with ray tracing: off by Tefa's word (the top of this note).

## 6. The afternoon: Tefa on the pretend headset (monitor), tuned live to "this looks great" (b139)

Tefa walked James with WASD at the town start (mouse look did not work with decoupled pitch off; fine by him). In order,
his words and what changed (the table's settings lines are read live; plugin changes needed a restart):

1. 30 cm: *"super thick and blocky"*, slim ~95% -> `thick 1.5`. *"the fine lines that sometimes even break are fine"*.
2. *"inconsistent"*: pieces of different length stretch the cylinder's distance field differently -> `wirefit.py --bin 100`
   resamples every wire into equal ~1 m pieces (75-150 cm; 22,064 pieces), following each wire's own curve.
3. Far ones thicker; hiding them past 20 m (`range`, new) made them pop in and changed the sky's tone (Lumen's lighting
   counts the bars) -> **thinning by distance** (`fade_from`, `far_thick`, new): 1.5 cm to 2 m, down to 0.05 cm at 80 m,
   re-scaled every 0.5 s as James walks; TraceDistance now follows the range (8000), so far bars are traced in detail.
4. *"the leftmost wire is thicker"*: 530 near-duplicate wires (within 15 cm over most of their length) dropped in wirefit.
5. *"the wires that are close together they come out as one fat wire"* (his picture: wires converging on a pole). A fixed
   60 cm thinning made them *"one line ... not good"*; 25 cm: near good, far *"blended together again"* ->
   **bunch thinning by distance**: wirefit `--gaps` writes each piece's gap to the nearest earlier wire; the plugin
   leaves a piece out when that gap is under `merge_per_m` x (distance - `merge_from`) (3 cm per m past 5 m). Tefa:
   *"this looks great as far as i can tell on the monitor! thanks"*.
6. The road: `r.Lumen.Reflections.SmoothBias 0.5` (test 8) made *"the shimmering in the game super noticable"*; Tefa wants
   it *"less than the game's original"*: SmoothBias stays 0, `MaxRoughnessToTrace` 0.25 (game 0.4) -> *"3 good"*,
   shimmer *"2 normal"*. That value ignores a plain set (the 2026-11-13 note); `tuning.cpp` now falls back to a console
   command once and its row is 0.25: proven on a fresh start (*"as a console command it reads 0.25"*) `[verified-live, n=1]`.

Installed table (`sh2vr_wiretable.txt`): `thick 1.5`, `fade_from 2`, `far_thick 0.05`, `range 80`, `merge_from 5`,
`merge_per_m 3`, then the `--bin 100 --gaps` pieces; a copy beside the dumps on D:. ~740 bars at the town start; the
simulator held its 11.1 ms ceiling throughout (cost unknown on the real headset).

Open: the bars sway with the real wires ([ID SH2-098], Tefa's ask; the wires' material sway not found yet, `wiremesh mats`
started); 122 bars refused at one spot and retried every scan (F-501); the real-headset wear and cost.
