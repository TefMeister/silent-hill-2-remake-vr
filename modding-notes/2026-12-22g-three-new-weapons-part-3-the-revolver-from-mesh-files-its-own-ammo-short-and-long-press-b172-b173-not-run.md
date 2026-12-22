# Three new weapons, part 3: the revolver from mesh files, its own ammo, short and long press at the holsters (b172, b173) [SH2-107]

2026-12-22 evening, /pd, Build PC, Fable. **The game was not launched and nothing here has been run.** Everything below
is `[compile-verified 2026-12-22]` unless it carries another tag. Installed at the end: **b173** (b172 was installed for
two minutes and never run). Parts 1 and 2: `2026-12-22e-...part-1...`, `2026-12-22f-...part-2...`.

## What was built

| # | What | Where | How well known |
| --- | --- | --- | --- |
| 1 | The plugin's engine call passes lists (arrays of places, whole numbers, 2D places) | `ue.h` `Array` / `arr()`, `ue.cpp` `put()` | `[compile-verified]` |
| 2 | A small OBJ reader | `objmesh.h` | `[verified-numerically 2026-12-22]`: `tests/objmesh_test.cpp`, 38 checks |
| 3 | A gun's parts file takes `mesh <file>` lines beside the basic shapes; paint; numbers for the moving parts | `gunparts.h/.cpp` (new; the shapes half moved out of `newgun.cpp`) | `[compile-verified]` |
| 4 | A stand-in revolver made in Blender by script, seven parts apart, each around its pivot | `dev-archive/tools/blender/revolver_standin.py`; the files in `recon/2026-12-22g-new-weapons-part-3/revolver/` | the files: `[verified-numerically]` (all 1,620 triangles face out); the look in the game: not seen |
| 5 | Hammer, trigger, drum and crane move | `newgun.cpp` `animate()` / `pose()` | `[compile-verified]`; the turn directions are `[hypothesis]` |
| 6 | The revolver's OWN ammo: a count kept by the plugin, ammo boxes in the world | `newgun.cpp`, `revolver.cpp` | `[compile-verified]` |
| 7 | The draw without the game's pistol; the pistol's class loaded by us | `newgun.cpp` `draw()` / `spawn()`, `ue.cpp` `load_class()` | `[compile-verified]`; the loader is the riskiest piece, see below |
| 8 | A gun spot holds two guns: short press / long press of the right grip; the chest spot is gone | `holsters.cpp`, `settings.h` | `[compile-verified]` |
| 9 | `fire.cpp`'s "shot line" log line taken out | `fire.cpp` | done |

The hand edits outside the new files are kept as `recon/2026-12-22g-new-weapons-part-3/patch_b172.py`.

## 1. Lists in the engine call

`ue::call` could not pass a `TArray`. Now an argument may be `ue::arr(vector)` (of `Vec3`, `Vec2`, `int32_t`) or an empty
`ue::Array{}`. The game is handed OUR memory for the length of the call: the parameter block gets pointer, count, count.
That is right only for a function that READS the list (`const TArray<T>&`) and copies what it needs;
`ProceduralMeshComponent.CreateMeshSection` is one. The element kind is checked against the parameter's inner property
(`Vector`, `Vector2D`, `IntProperty`) and a mismatch is refused with a log line, like every other argument. An empty list
fits any list parameter (the zeroed block already is an empty array).

Why it should be safe `[inferred-static]`: the engine's `ProcessEvent` copies the caller's block into its frame and
afterwards destroys only the function's local values, never its parameters, so our memory is not freed by the engine.
What would show this is wrong: a crash inside the first `CreateMeshSection`, or "call refused: CreateMeshSection: an
argument does not match its parameter" (then the inner names differ from what was assumed).

## 2. The OBJ reader and the file convention

`objmesh.h` reads `v`, `vn`, `vt`, `f` (corners as `v`, `v/vt`, `v//vn`, `v/vt/vn`; negative numbers; faces of any
corner count cut into a fan) into the lists `CreateMeshSection` wants. Pure text in, lists out; the test runs it alone.

**The convention of a part file:** the numbers are already in the gun's own frame of the game, in cm: x forward, y
RIGHT, z up, around the part's own pivot. A model made in Blender (right-handed) has its y turned over on the way out,
which turns each triangle's corner order over too, so in the file the corners run CLOCKWISE seen from the front. That is
the engine's front `[inferred-static]`: in the engine's own box maker (`KismetProceduralMeshLibrary::GenerateBoxMesh`,
recalled from the engine source, not re-read today) the top face's first triangle (-x,+y,+z) (+x,+y,+z) (-x,-y,+z) has
the normal +z, which is the opposite of the right-hand rule. If a part shows from the inside only, its line takes the
word `flip` (no rebuild, the parts file is read at every draw and at the command `look`).

## 3. The parts file (`sh2vr_newgun_parts.txt` in the profile)

```
<cylinder|cube|sphere>[:name] <socket or -> x y z  pitch yaw roll  sx sy sz      a basic shape, as in part 2
mesh[:name] <socket or -> x y z  pitch yaw roll  <file.obj> [scale] [flip]       a part from a mesh file (beside the parts file)
colour r g b | colour off                                                        paint for the parts after it
set <key> <number>                                                               swing_deg, hammer_deg, trigger_deg, drum_step_deg
```

A part named `drum` is hung on the part named `crane`, so it swings out with it and turns about its own pivot. The paint
is the engine's `BasicShapeMaterial` with its colour value assumed to be named `Color` `[hypothesis]`; a mesh part without
it would show the engine's grid picture.

## 4. The stand-in revolver

Made by `dev-archive/tools/blender/revolver_standin.py` (Blender 5.3, no window): frame, grip, barrel, crane, drum
(six chambers through it, six flutes), hammer (modelled DOWN), trigger; 1,620 triangles. Built in the pistol mesh's
frame from part 2's measured numbers (muzzle 17.1 / 0 / 4.2, trigger 5.1 / 0 / 0.95). The model library was looked at
first: its revolvers are Meshy's (not to be used here) or single lumps from the local 3D maker, none with its parts
apart; so this one is made from plain shapes by script. Pictures: `recon/2026-12-22g-new-weapons-part-3/standin-*.jpg`
(shut from the side, shut and swung out from the player's side). The blend file is in the model library
(silent-hill-2 / weapon / revolver-standin). The same writer is the road for a bought model later: parts apart, one OBJ
each around its pivot.

Pivots (the game's frame, cm): frame 0/0/0, grip -0.2/0/0.9, barrel 6/0/4.2, crane 4.4/-0.6/0.7 (the hinge, low and a
little left), drum 2.5/0/3.05, hammer -0.9/0/4.4, trigger 4.6/0/0.6.

**NOT known: whether the grip sits in James's hand.** The grip was placed from the pistol's magazine socket
(-0.2 / 0.1 / -2.9) by reasoning, not by a picture.

## 5. The moving parts

- A shot = one round less in the gun with the cylinder shut. Then: the hammer is down for 0.06 s, comes back to cocked
  over 0.20 s while the drum turns `drum_step_deg` (60); the trigger is pulled at the shot and lets go over 0.15 s. At
  rest the hammer is cocked while there is a round, down when empty.
- The cylinder open (B, `revolver.cpp`): the crane rolls `swing_deg` over 0.15 s; the drum rides on it.
- Directions `[hypothesis]`, from the engine's turn conventions as recalled: crane -80 (roll), hammer +38 (pitch),
  trigger -18 (pitch). A wrong one is put right by changing the sign in the parts file's `set` line, then `look`.
- Dev commands for this: `shot` (the parts move, nothing is fired), `open 1` / `open 0`.

## 6. Its own ammo

The revolver no longer touches `HandgunAmmo`. The plugin keeps `carried` in `sh2vr_newgun_state.txt` (now: owned, rounds,
carried, boxes). Ammo boxes: `sh2vr_newgun_ammo.txt`, one box a line `x y z yaw count` (world cm, at most 16); each lies
there as a small brown box (or the look of `sh2vr_newgun_ammo_parts.txt`) until a right grip within 30 cm takes it; its
count goes onto `carried` and the box is remembered as taken (one bit a line). The holsters ignore a grip in reach of a
box, as for the lying gun. `revolver.cpp` takes each round from this count. Dev commands: `carried N`; `boxes 0` = every
box lies again (also re-reads the file).
- NOT done: the wrist counter (the game's own widget copy) still shows the game's numbers for a pistol-class gun; the
  state is still one for all saves.

## 7. The draw without the game's pistol

`draw()`: the game is asked for its Pistol as before. When it says NO (James has none), ours goes into the slot alone at
once (b171 waited 1.5 s first and then needed the class in memory). `spawn()` loads the pistol's class through
`ue::load_class` when it is not in memory: three static functions of `KismetSystemLibrary` in a row,
`MakeSoftClassPath(text)` -> `Conv_SoftClassPathToSoftClassRef` -> `LoadClassAsset_Blocking`; the engine builds its own
path structures and we only carry their bytes from one call to the next, so no structure layout is assumed. Each step
checks the kinds of its input and return value and refuses with a log line.
- What is NOT known: whether the game treats a gun in the slot as in hand when its own equip never ran (the arm, the aim
  state, the fire gate); whether those three functions exist under these names in this build (a refusal line says so).
- Test alone first: the dev command `load` on a save where James has no pistol.

## 8. Short press / long press (Tefa 2026-12-22: "short pistol long revolver, short shotgun long lever action sawn off", "short press for tommy gun, long for rifle")

- A spot whose second gun is owned: the press starts a wait; the grip let go before `HOLSTER_LONG_PRESS_S` (0.4 s) = the
  short press's gun; held that long = the long press's gun, with a longer buzz (0.18 s) the moment it trips.
- A spot whose second gun is NOT owned draws at the press as before (nothing to tell apart, no wait). This is what
  "a long press for a gun not owned yet does the short press's draw" comes to, without making every draw wait for the
  let-go. So today only the right hip changes, and only once the revolver is owned.
- A press with that spot's own gun in hand (either of the two) puts it back at once.
- A short press where James has no gun of the game's for the spot but has ours draws ours (the mirror of the rule
  above). It asks the Items component for the count of the weapon's row `[hypothesis: a weapon James owns counts 1]`;
  if that is wrong nothing worse happens than today's "could not draw".
- The table `settings::HOLSTER_LONG_GUN` names the plugin's own gun per spot: `revolver` at the right hip. The sawn-off
  goes to the right shoulder's entry. The left shoulder is the other way round (the NEW gun, the tommy gun, takes the
  SHORT press, the rifle moves to the long one): it needs a short-press entry too, written when the tommy gun exists.
- The chest spot (`REVOLVER_SPOT`, the `at_revolver` branch) is gone.

## What the first live run must show (the /lm part, pretend headset), in this order

1. The start: no "call refused" lines; `newgun: state:` shows the four values.
2. `draw`: the log's `gunparts: mesh <part>` lines (seven), `look: 7 part(s) made (1620 triangle(s) ...)`; a picture: the
   revolver from files in the hand, the faces showing from outside (else `flip`), painted dark (else the colour value's name).
3. `shot`, then a real shot: hammer, trigger, drum a sixth. `open 1`: the drum swings out to the LEFT on its crane.
4. `carried 12`, the reload (`revolver-reload.txt`): rounds in, `carried` down, the pistol's `HandgunAmmo` unchanged.
5. An ammo box: `where` for a place, a line in `sh2vr_newgun_ammo.txt`, `boxes 0`, a right grip there.
6. The hip: short = pistol, held 0.4 s = revolver (the buzz), a press with either in hand = back.
7. `hurt.py` again (the revolver still hurts).
8. A save where James has no pistol: `load`, then `own 1` and the hip's long press.

## Not done, said plainly

Not run; not seen in any headset; no sounds of its own; the pistol's damage, spread and range; no inventory entry, no
name, not in the game's saves; the wrist counter; the grip's fit in the hand. The sawn-off (lever action: ask Tefa once
how many shells), the tommy gun, route (a), the list for Tefa's bought models: all still to come.
