# Gameworld Blueprint

A window to SHOW what should change in a game's world: the game's own rooms as plain blocks, flown through freely with no
game running, and numbered marks on them. Tefa's idea and name (2027-01-01): "the app is just a way to show you what you
need to work on, like a really cool and interactive marker". Silent Hill 2 first. IDs: the app `SH2-185`, the copy of the
levels `SH2-237`, taking the game's own enemies away `SH2-238`.

**Where it stands (2027-01-01): the first version, built and tried by its own tests; Tefa has not used it yet.**

## The two halves

1. **`readout.py <area name>`** (the game must run, with the UEVR connector): reads everything the game has placed in the
   part of the world loaded round James (every drawn thing's place, turn and size; every copy of an instanced shape; the
   figures; the game's own enemy spawn spots, items, doors, save points) into ONE file. 27 seconds for 6,600 things and
   625 points. Nothing in the game is changed.
2. **`dist\GameworldBlueprint.exe`** (no game): draws that file as blocks, one colour per sort, and takes the marks.

The area files are the game's own layout: they stay on this PC, outside every repo (`D:\Gameworld Blueprint\<game>\areas`),
and are never uploaded. The marks (`<area>.marks.json`) and the list Claude reads (`<area>.list.txt`) lie beside them.

## What the window does

- **Fly:** right mouse button to look, W A S D Q E to move (Shift slow, Ctrl fast), the wheel. F1 to James's place,
  F2 from above, F3 cuts everything above the camera away (upper floors, roofs), F4 no cut. Ceilings are off at the start.
- **Sorts, each with its lit button:** floors, walls, ceilings, furniture, small things, plants, other, enemies, the
  makers' spawn spots, items, doors, save points, the unseen helpers. The name and size of whatever is under the pointer
  is written in the line under the buttons.
- **Marks, numbered MK-001 upward, never used twice:** PLACE a new thing (an enemy, an item, one of our guns, or a copy of
  a thing the game has, in its real size) · MOVE a thing of the game · REMOVE a thing of the game (an enemy's spawn spot,
  an item, a chair) · SOMETHING HAPPENS HERE (a step: picked up, opened, comes near) · NOTE.
- **A mark's sliders:** left / right, back / ahead, down / up (to the millimetre), turn, tip, roll, size. Arrow keys nudge.
- **Nothing sinks in:** with "Stops on things" ticked a mark stops at the surface of every shown block and every other
  mark, and DROP stands it exactly on what is below. Unticked, it may float or sit inside ON PURPOSE, and the list says
  `stop=off`, so nobody has to guess.
- **Steps:** a mark can wait for another (`after`), with what sets it off in words (`when`): 1 the key is picked up,
  2 the mannequin appears. A yellow line joins them.
- **The list:** one line per mark in the words of the mod's places list (`what= kind= where= facing=`), written after
  every change. UNDO (60 steps).

## What the blocks are, honestly

A block is a thing's OUTER box, in its real place, turn and size. A table is a solid block up to its top: nothing can be
put under it while "Stops on things" is ticked. Scattered litter whose box is far bigger than its bits is an outline, not a
block. Stains painted on the floor have no body and are not shown. Grass in the thousands is left out. The placeable kinds'
sizes are rough (set by eye); "copy of the picked thing" has the game's real size. The game's true collision bodies and its
walking map (what the player can reach) are the next step: `SH2-239`.

## Build and test

`build.bat` (the C# compiler of Windows' .NET Framework 4; OpenGL through Windows' own opengl32: nothing to install).

    GameworldBlueprint.exe                         the window, on the area read last
    GameworldBlueprint.exe --selftest <folder>     the rules, with no window, on a COPY of an area (23 checks)
    GameworldBlueprint.exe --uitest <folder>       the window's own buttons pressed by the program, on a COPY (19 checks)
    GameworldBlueprint.exe --shot <png> <area> x y z yaw pitch    one picture, for checking the drawing

`kit\`, `app\Term.cs`, `TermButton.cs`, `Themes.cs` and the fonts are copies from enhanced-vr-presence (the family's look).

## Where the numbers in readout.py come from

Measured on build b264 (2027-01-01), checked at every run against James's own place: a component's world box at +240,
its turn at +576, its place at +608, its scale at +640; a static mesh component's shape at +1416; a shape's own box at
+512; an instanced component's list of copies at +1536 (128 bytes each). A game update can move them: the run then stops
with a plain message instead of reading rubbish.
