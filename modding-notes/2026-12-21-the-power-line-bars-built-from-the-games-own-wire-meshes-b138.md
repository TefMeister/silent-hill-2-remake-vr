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
