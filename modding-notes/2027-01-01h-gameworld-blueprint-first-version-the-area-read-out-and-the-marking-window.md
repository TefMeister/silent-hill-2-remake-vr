# 2027-01-01h: Gameworld Blueprint, the first version: the area read-out and the marking window

IDs: `SH2-185` (the app), `SH2-237` (a simple copy of the levels), `SH2-238` (taking the game's own enemies away),
`SH2-239` (idea: the collision layer over what the player can reach). An ordinary session with Tefa at the PC; the game ran
once on the pretend headset for the read-out (nobody wore anything), build b264 untouched.

## What Tefa asked for (2027-01-01, word for word in `mod-ideas` inbox 2027-01-01c to g)

The placing app of 2026-12-29, in a first shape that changes nothing in the game: the game's world as plain blocks in a
builder window ("it doesn't have to look like the game, it just has to have the floors, furniture ... no ceiling is
needed"), flown through freely, and things put down, turned, resized, removed and joined into steps "to show you how i want
thos things in the game ... like a really cool and interactive marker". Named by him: **Gameworld Blueprint**. With
collision ("so i cannot place a med box half way inside the tabletop"), every small thing shown ("even if in gough cubes"),
and the Enhanced VR Presence layout. His go: "please build the first version of the app".

## 1. The read-out (`dev-archive/blueprint/readout.py`) `[measured 2027-01-01, n=2 runs, one area]`

- The save `mannequin-room-door`, the pretend headset, b264. One run: **6,605 drawn things** (5,875 shapes, 708 instanced
  components holding 20,904 copies, 22 figures) and **625 points** (spawners, ambush points, items, doors, save points,
  triggers), 0 unreadable, 1,541 shapes named, **27 s**, a 4.7 MB file. The loaded part of the world round James is about
  260 m across: four levels' statics (`Lv_EastCity_12/13/19_Static`, `Lv_MartinStreetEncounter_Static`) and their logic.
- How: the connector's `objects_by_class` names every component and gives its address (subclasses included; full names
  carry the level and the owning actor). A short Lua script in the game then reads each one's numbers from memory, 400
  components a call. The offsets (found by reading James's root component and matching his known place):
  `SceneComponent` +240 the world box (middle, half sizes, 6 doubles), +576 the turn (x y z w), +608 the place, +640 the
  scale; `StaticMeshComponent` +1416 the shape; `StaticMesh` +512 its own box (`ExtendedBounds`);
  `InstancedStaticMeshComponent` +1536 the copies (`PerInstanceSMData`, 128 bytes each, a 4 x 4 table of doubles, row
  vectors, local to the component). The field offsets +296 (`RelativeLocation`), +1416, +512, +1536 are the connector's own
  type listing; +240, +576, +608, +640 are not named fields (read by matching) `[measured, n=1 object, then 6,605 plausible
  results]`. The run checks +608 against +296 on James's root first and stops if they disagree.
- The hidden / visible bits (+392, +393): the hidden bit (0x800) gives 98 hidden things, plausible; the visible bit as
  read (0x10) came out false for nearly everything, so it is NOT used `[disproved as a reading, cause not looked for]`.
- **The connector's Lua, learnt the hard way** (none of our tools had used it): functions are called with a DOT, not a
  colon (`uevr.api.find_uobject(...)`, `uevr.uobject_hook.get_objects_by_class(...)`); `find_uobject` returns a plain
  object that `get_objects_by_class` refuses as a class; an object's fields and functions are NOT reachable by name
  (`pawn.RootComponent` is nil, `pawn:K2_GetActorLocation()` is nil); `mcp.read_property(<address as a number>, "Name")`
  gives an object field as an address and nil for a struct; `mcp.read_double / read_int / read_ptr(<address>)` read memory;
  there is no `io`. So: addresses from the HTTP side, numbers by raw reads.
- Seen in the point list and worth knowing: the makers' spawners are `LyingFigure_SP_FW_C`, `Creeper_SP_C`,
  `MysteriousFigure_SP_C`, `LyingFigure_SP_FW_CineA_C`, with `SHAmbushPoint_C`, `TriggerSpawner_BP_C`, `SpawnPoint_BP_C`;
  our own placed mannequin shows as `Monster_SP_C_2147473134` (a name numbered from the top = made while the game ran).
  Items are `ItemBase_BP_C`; the med kit box is `ItemsContainer_FirstAidKit_BP_C`. A `RecastNavMesh` and a `MaiWallNavMesh`
  are in the world (for `SH2-239`; not read).

## 2. The window (`dev-archive/blueprint/app`, `build.bat`, README there)

C# on Windows' own .NET Framework 4 and opengl32 (nothing to install), the Enhanced VR Presence look (its Term / Themes /
kit files copied). 15,107 blocks for this area after the sorting (grass components over 4,000 copies, fog boxes, occluders,
hidden helpers, the game's spare copies at 0,0,0 and James himself left out). What it does: the README.

**The no-sinking rule** (`Placing.cs`, pure, no window): a mark with STOP on is only left where its block is free of every
shown solid block and every other mark (the 15-direction separating test on turned blocks, 0.1 mm slack); a move that would
sink it in ends at the surface, found by halving. `[verified-numerically 2027-01-01]`: put from above on a bed, its
underside is 0.1 mm from the surface; pushed 8 cm down it moves 0.000 cm; with STOP off it goes in; lifted 60 cm and
dropped it is back.

**Tests** `[verified-numerically 2027-01-01, on a copy of the area in a test folder]`: `--selftest` 23 of 23;
`--uitest` (the window's own buttons and sliders pressed by the program, no mouse) 19 of 19: a spawn spot picked and
REMOVE IT, a health drink placed on the desk (it landed on the handgun lying there, free of everything), turn 45, down
30 cm refused at the surface, size 200 %, pose / when / note, a step on it, AFTER chosen, STOP off then 5 cm into the desk,
DELETE and UNDO, every top-row button. The first run of that test found one real fault (the list was filled after the pick,
an out-of-range fault on the first mark): fixed.

**Seen by me in three pictures** (the room from a corner, from above, at eye height): the desk, the med kit on it, the
mannequin behind it, the spawner, the litter and the walls read as what they are. **Not seen by Tefa yet**: whether the
blocks "resemble the game world enough" is his to say.

## 3. What is not done, and what is rough

- One area only. Each further area is one run of `readout.py` at a save there (27 s plus the game's start).
- A block is an outer box: a table is solid to the floor (nothing goes under it with STOP on); real collision bodies and
  the walking map are `SH2-239`.
- The placeable kinds' sizes are set by eye, not measured.
- The list is READ by Claude; nothing turns its lines into `sh2vr_places.txt` lines by itself yet. Its words were chosen to
  match that list (`what=enemy / item / move / remove`, `where=`, `facing=`), and the mod's places list already knows
  enemy, item, move and remove, so most lines can be taken over nearly as they are.
- Monitor only: not built for Window View's controller buttons.
