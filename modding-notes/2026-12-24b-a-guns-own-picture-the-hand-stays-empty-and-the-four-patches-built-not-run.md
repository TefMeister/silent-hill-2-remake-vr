# 2026-12-24b: a gun's own picture from our plugin, the hand stays empty, the four patches: built, not run

Build PC, Opus, no game running for this part. Dll `56b5c0f564c9` (Release), 18 test programs pass `[compile-verified]`.
Installed is still b179; nothing below has been seen in the game.

## 1. SH2-107: a part wears its own picture file (`src/gunpicture.cpp`, new)

Three new lines in a gun's parts file, each for the mesh parts after it:

- `picture <file.png>` (or `off`): the engine reads the file (ImportFileAsTexture2D), the part gets a changeable copy of the
  pistol's own material (`Handgun_02_A_MI`, taken from the gun's own mesh), the picture goes into `Albedo0`.
- `bumps <file.png>` (or `off`): a normal picture into `Normalmap0`.
- `value <name> <number>` (or `off`): any number of that material by its name (for the shine; the names are not known yet).

What it needs: `vt` lines in the mesh file (a part without them keeps its plain colour, one log line).

- **How long a picture lives.** The engine clears what nobody holds. Our guns are kept hidden when put away, so their parts hold
  the picture; it is read once per level. The log says how long each read took: `gunpicture: <file> read in N ms`.
- **Bumps need two things more.** (1) The engine reads every PNG as a colour picture and bends its numbers, so
  `tools/gunpicture.py bumps` writes them bent the other way (self-test: 0.73 degrees off at worst). (2) Each corner needs the
  picture's direction on the surface: `objmesh::tangents`, with tests.
- `ue.cpp` can hand the game a text and a list of tangents now.

## 2. SH2-118 and SH2-117: the hand stays empty (`src/emptywatch.h`, new)

After a load (25 s) and after a put-away (1.5 s) the hand is watched. A weapon that comes with no new squeeze of the right grip
goes back; at most 4 tries, then it is left alone and the log says so. A new squeeze, or a menu opened in play, ends the watch:
what comes then is the player's. For SH2-117 this treats the effect; the cause is still not known.
Log line: `the game drew the <weapon> by itself: put back, the hand stays empty (try n)`.

## 3. The reader's four patches of 2026-12-23

All four applied as they were: SH2-111 (a melee weapon is put away before the drink), SH2-112 (an owed rack survives a
put-away), DC-002 (who reads the pad, a log line), DC-012 (the healing model's search time, a log line).

## What the next run must show

1. `robot/melee-then-drink.txt` and `robot/owed-rack-put-away.txt` (staging, 2026-12-23-next-fixes).
2. A picture and bumps on the tommy gun; the read times; the picture still there after a put-away and a draw.
3. A load: is there a "the game drew" line, and is the hand empty after it?
4. `swap-short.txt` ten times: does a weapon that comes back go away again?
