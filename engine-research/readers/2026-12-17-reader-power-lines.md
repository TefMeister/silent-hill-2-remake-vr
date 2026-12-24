# Power lines in the puddle reflections: why they are missing, what could bring them in, what a pass of ours needs (2026-12-17, the /lm reader)

Row `[ID SH2-065]`. Tefa, 2026-12-17: "any chance to just get power lines to show with the reflections as they are
right now, any chance at all of that happening?". Read only: note `modding-notes/2026-12-06-puddle-reflections-smoothness-no-power-lines.md`,
our `tuning.cpp`, the dossier's section list, and four public Epic documentation pages (links at the end). Nothing
launched or built. The game is Unreal Engine 5.1 `[reported, dossier section 1]`; the pages describe the current
engine, so every setting name from them has to be checked live before it is trusted.

Tags: **[read]** = in our file. **[doc]** = Epic's page says it. **[reported]** = my memory of the engine, not checked;
a setting name tagged so may not exist in this version (the 2026-12-06 note already met one that does not).
**[hypothesis]** = a guess that fits. **[inferred]** = two read things put together.

## 1. In one line

The puddles' dull reflection is traced against a rough stand-in of the town, and a wire is far too thin to exist in
that stand-in; no setting changes that. The realistic tries are two, in this order: a fat invisible stand-in wire
placed where each real wire hangs (cheap, one evening on the pretend headset, look unknown), or a small pass of ours
that paints the wires' mirror image onto wet road pixels (exact, days of Fable work). The engine's own planar
mirror is not possible here.

## 2. Why the wires are missing

What the puddle shows now `[read: note 2026-12-06]`: with our `r.Lumen.Reflections.ScreenTraces 0` the reflection is
Lumen's software trace only, "traced against a coarse block copy of the world". That note measured it at 2 spots: no
setting put a wire in a puddle, the per-eye screen kind included.

How that trace works, and where a wire falls out, step by step:
1. **The ray is marched through distance fields, not triangles** `[doc]`: each static mesh has a small 3D grid cooked
   with the game saying how far the nearest surface is; the engine merges them into one "low-resolution" Global
   Distance Field around the camera, and "by default, only the merged field is traced".
2. **A grid cannot hold a wire** `[doc]`: "Distance Fields cannot represent extremely thin features"; "thin surfaces
   may not have a good distance field representation"; Epic's own rule of thumb for walls is "no thinner than 10
   centimeters". A power line is 2 to 5 cm. In the merged field the cells are bigger still: about 20 cm each near
   the camera and doubling with each ring outwards `[reported: 252 cells across a 50 m first ring]`.
3. **Small things are left out before that** `[doc]`: "Lumen culls small objects from Lumen Scene for performance";
   small meshes "appear black in mirror reflections". The size limit is a setting (section 3).
4. **The wire may not be a kind of mesh the stand-in takes at all** `[doc]`: "Only Static Meshes, Instanced Static
   Meshes, Hierarchical Instanced Static Meshes, and Landscape terrain are represented." Wires in Unreal levels are
   often a bent "spline mesh" or a cable part; neither is on that list `[doc for the list; hypothesis that the
   game's wires are one of those: their class has never been read, no note names it]`.
5. **A hit needs a colour** `[doc]`: the reflection takes the hit's colour from the Surface Cache, pictures taken of
   each mesh from a few sides ("Cards", 12 a mesh by default). A mesh with no cards answers black.
6. **Ours makes it a little worse** `[read: tuning.cpp]`: we trace reflections at half size
   (`r.Lumen.Reflections.DownsampleFactor 2`; the game's own is 1). The 2026-12-06 note tried 1: "slightly crisper
   edges", no wire.

So three walls stand between a wire and the puddle: maybe not a supported mesh kind, culled as small, and thinner
than a grid cell. Only the middle one is a setting.

## 3. Flags and settings that could bring thin things in, and what to expect

First the one live read the board row already asks for, through the connector, standing under a wire: the wire
object's class (static mesh part, spline mesh part, cable part); on the part `bAffectDistanceFieldLighting`,
`bAffectDynamicIndirectLighting`, `bVisibleInRayTracing`; on its mesh whether a distance field and card data were
cooked; its thickness from its bounds `[reported names; inferred as the right first step]`. That one read says which
wall applies.

| lever | what it does | chance for a wire | cost | tag |
| --- | --- | --- | --- | --- |
| Post-process "Lumen Scene Detail" (camera or volume setting `LumenSceneDetail`, 1 by default) | "Controls the size of instances that can be represented in Lumen Scene. Larger values ensure small objects are represented, but increase GPU cost." | lifts the small-thing cull only; the wire is still thinner than a cell | more cards captured and kept; not measured here. The 2026-12-06 note: bigger card pictures (`CardMaxResolution 1024` + `AtlasSize 4096`) showed "no visible change", and atlas 1024 cost 1.03 ms more | `[doc]` + `[read]` |
| `r.LumenScene.SurfaceCache.MeshCardsMinSize` (the cull size behind that setting) | the same, as a console setting | the same | the same | `[reported]`: check it exists |
| `r.AOGlobalDistanceField.MinMeshSDFRadius` and `...MinMeshSDFRadiusInVoxels` | how small a mesh may be and still be merged into the Global Distance Field | lets a small mesh in; it then lands in 20 cm cells as nothing or as a flickering smudge | small | `[reported]` |
| `r.Lumen.TraceMeshSDFs` (already 1 here), its trace distance (`r.Lumen.TraceMeshSDFs.TraceDistance`, about 1.8 m by default) | near the ray's start the finer per-mesh grids are traced instead of the merged one | the wires hang metres above the road, so the ray is long past 1.8 m when it gets there; raising the distance to 10 m or more makes every reflection ray march many small grids | likely the dearest setting on this list: per-mesh tracing is why the default is short | `[read]` that it is 1; rest `[reported]` |
| `r.LumenScene.GlobalSDF.Resolution` (the 2026-12-06 note tried 128, down; default about 252) up | smaller cells in the merged field | at double (10 cm cells) a 3 cm wire is still under a cell; memory and update cost go up eightfold per doubling | high | `[read]` that the setting exists; rest `[reported]` |
| per-mesh "Distance Field Resolution Scale", "Two-Sided Distance Field Generation", "Max Lumen Mesh Cards" | better grids and more cards for one mesh | these are BUILD settings in Epic's editor, baked when the game was cooked; a running game cannot regenerate a mesh's grid | not available to us | `[doc]` for what they are; `[inferred]` that a mod cannot use them without re-cooking the mesh |
| Hardware ray-traced reflections | rays against real triangles: "the only way to achieve high quality mirror reflections" | yes, wires included | +2.05 ms measured 2026-12-04; off for good by Tefa's rule of 2026-11-22 | `[doc]` + `[read]` |

Reading of the table `[inferred]`: no setting or flag is likely to put a real 3 cm wire into the dull reflection.
The 2026-12-06 measurement (n=2 spots, none of these cull settings tried) agrees so far. If one cheap thing is tried
live anyway, it is "Lumen Scene Detail" up to 4 together with the two minimum-radius settings at 0, one picture
before and after at the hydrant puddle: a no costs two minutes and closes the settings road for good.

## 4. The cheap trick worth one evening: a fat stand-in wire that only the reflection sees

Idea `[hypothesis, nothing tried]`: for each real wire near James, place a plain long cylinder along it, 15 to 25 cm
thick, dark, switched off for the eyes' own picture but left in Lumen's stand-in scene. The dull reflection then has
something thick enough to hit, exactly where the wire hangs.

What it needs:
- A mesh with a cooked distance field that is in the game's files: the engine's own basic cylinder
  (`/Engine/BasicShapes/Cylinder`) if the game shipped it `[hypothesis: most cooked games carry it; not checked]`.
- The part's flags: hidden in the main picture (`bRenderInMainPass` false or hidden-in-game) while still counted
  for the stand-in scene: `bAffectDistanceFieldLighting` true, `bAffectDynamicIndirectLighting` true and
  `bAffectIndirectLightingWhileHidden` true `[reported names; the last one may be newer than 5.1: read it on a live
  object first]`.
- The wires' two ends each, read once per loaded piece of town.

The experiment, pretend headset, no build (the connector can spawn and scale an object):
1. One VISIBLE cylinder over the hydrant puddle of the 2026-12-06 pictures, 30 cm thick, 8 m up. Is it in the dull
   reflection at all? If not, stop: the road is closed and the note says why.
2. Thinner in steps (20, 15, 10, 5 cm): where does it vanish or start to flicker? That is the thinnest wire the
   reflection can carry here.
3. Hide it from the main picture with the flags above. Still in the puddle?
4. Both eyes the same (it should be: the stand-in scene belongs to the world, not to an eye `[reported]`), and no dark band on things near it
   (the stand-in also feeds the bounce light and the corner shading).

Expect at best a soft dark band where the wire is, wider than the real wire. Whether a too-thick, soft line reads
as "power lines" or as a smear is Tefa's eyes, on a picture first. Cost: a few dozen plain objects in the stand-in
scene; expected near nothing, not measured `[hypothesis]`. `r.Lumen.Reflections.SmoothBias 0.5` (2026-12-06: shapes
"stand in the puddle as clear shapes") would sharpen it and wets the whole road: a separate choice.

Which step runs last: the engine's own reflection trace, after our objects are placed; nothing of ours touches the
picture. That is this route's strength: fog, the puddle's ripples and the road's roughness all apply by themselves.

## 5. A small pass of our own

**The planar reflection actor: no.** `[doc]` It "renders the level again from the direction of the reflection"
(budget "about half your frame time"); it needs the project setting "Support global clip plane for Planar
Reflections", which is baked into the game's shaders when it is built; and it is "composited in the same pass as
Reflection Captures, which the renderer skips when Lumen Global Illumination and Reflections are enabled". Three
separate walls; any one is enough.

**A scene capture of the wires only, fed to the puddles: no** `[inferred]`. A second camera can film only a list of
objects cheaply, but the puddle's own material would have to read that film, and the puddle materials are cooked
game assets we do not change.

**Painting the mirror image ourselves: possible, a real job** `[hypothesis]`. A wire is a line between two known
points, so its reflection can be worked out with plain geometry instead of being filmed:
- For each pixel of each eye that is wet road, take the ray from the eye to that point, mirror it at the road, and
  test how close it passes to each nearby wire (a short list of line pieces, sagging wires cut into a few). Close
  enough = darken the pixel a little, faded by distance for the fog.
- It is right in both eyes, never depends on what is on screen and never pops, which is exactly Tefa's ask.
- What it needs, and how sure each is:
  1. The wires' end points per loaded piece of town, through the same read as section 3. `[inferred]` easy.
  2. Each eye's depth picture and camera numbers at the moment of the pass. The plugin reaches the scene colour
     every frame (`deband.cpp`, since b053) and reached depth under the frame warp; depth WITHOUT the warp is not
     something our notes show yet. Open.
  3. A way to know "this pixel is a puddle". The clean answer is the engine's own roughness and normal pictures;
     reaching them from our pass is not done anywhere in the mod. The fallback is a guess from the pixel's place
     (road height, facing up), which would also paint dry road. This is the hard part.
  4. The right moment: after the engine has put its reflection into the picture, before the picture goes to the
     headset, and at the inner size before DLSS if the line is to be smoothed with everything else. `deband.cpp`
     sits in the injector's copy step, after DLSS: a thin dark line added there is stable but un-smoothed.
- Which step runs last: the injector's copy to the headset, as for the fog-lines pass; ours must sit just before
  it, and it must prove itself (a test tint on the painted pixels, then compare with the wire in the sky).
- Cost `[hypothesis]`: one full-size pass that does work only on puddle pixels, a loop over at most a few dozen line
  pieces: of the order of 0.1 to 0.3 ms. The fog-lines pass costs 0.12 ms at 4096 x 2240 `[read: board, b053]`.
- Size of the job: `MODEL: FABLE`, several sessions, most of it step 3. It would be the mod's first pass that
  reads the engine's material pictures.

## 6. What I would do, in order

1. The live read of one wire (its class and flags): five minutes, and it settles which wall applies.
2. The two-minute settings try at the end of section 3, to close that road with a picture.
3. Section 4's cylinder over the puddle, visible first. A yes there is the cheapest possible answer to Tefa.
4. Only if 3 fails or looks wrong to him: decide with Tefa whether the painted mirror image is worth the sessions,
   or whether this is the one thing ray tracing would have bought.

## Sources

- `modding-notes/2026-12-06-puddle-reflections-smoothness-no-power-lines.md` (ours; measured 2026-12-06, pretend headset).
- Epic, "Lumen Technical Details": <https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine>
- Epic, "Lumen Global Illumination and Reflections": <https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine>
- Epic, "Mesh Distance Fields": <https://dev.epicgames.com/documentation/en-us/unreal-engine/mesh-distance-fields-in-unreal-engine>
- Epic, "Planar Reflections": <https://dev.epicgames.com/documentation/en-us/unreal-engine/planar-reflections-in-unreal-engine>
- The pages were read through a summarising reader, not line by line: the quoted sentences are as it gave them.
