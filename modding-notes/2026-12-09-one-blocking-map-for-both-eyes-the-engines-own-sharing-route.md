# 2026-12-09: one blocking map for both eyes: the engine's own sharing route, found in the program file; b063 (/pd, Fable, no game run)

Board row SH2-035 (Tefa 2026-12-05: the eye fix "must be instant, otherwise it's no use just normally playing";
2026-12-06: "one store shared by both eyes"). Build **b063** = b062 + `lightshare.cpp`, installed, the new part OFF.
**The game was not launched. Nothing here has been run.** Everything below was read from
`SHProto-Win64-Shipping.exe` on disk; scripts and listings: `dev-archive/recon/2026-12-09-shared-light-store/`
(`xscan.py`: strings, references, listings; `disp.py`: every use of one field offset; the listings themselves are game code and are not kept: the scripts print them again in seconds).

## 1. What was read `[inferred-static 2026-12-09]`

How it was found: the setting `r.AOGlobalDistanceFieldForceFullUpdate` is registered at 0x1409F4B80 and lives at
0x1481A3B9C; the one routine that reads it is the per-view update of the blocking map (the global distance field's
`ComputeUpdateRegionsAndUpdateViewState`), 0x143384D28.

- **An eye's scene record does not hold its blocking map; it holds a counted pointer to it, at record + 0x25A0.**
  The routine starts: view + 0x2488 = the eye's scene record; record + 0x25A0 = the map object (0x143384D3A..D75).
- **The record's constructor (0x1437D0440) takes an optional second record "to share with"**: given one, it copies
  that record's pointer and counts the object up (`lock inc [rax+8]`); given none, it makes a new object of 0x2D8
  bytes (0x1437D0B23..B65). So one map object used by several records is a state the engine itself creates (Epic's
  route for the six faces of a cube capture).
- **The per-view update asks the map object "were you already updated in this frame?"** (the object's frame number at
  +0x30 against the view family's at +0x84, unless its first-frame flag at +0x34 is set; 0x143384D7A..D94). If yes: no
  update counter step, and every clipmap's update is skipped (the flag at `[rsp+0x49]`, tested at 0x143385D96); the
  view just uses the object as it is. A second routine, 0x1433A8300, makes the same test before its own work: two
  independent uses with the same meaning.
- The map object: update counter at +0x248 (wrapped at 128), six clipmap blocks of 0x58 bytes from +0x38
  (0x38 + 6 x 0x58 = 0x248: the arithmetic closes), a camera offset at +0x250 that Lumen's own code also reads
  through the same pointer (0x14354E180, 0x14338E800).
- What changed in the world (the scene's list at scene + 0x35F8, count at + 0x3600) is appended to EVERY view's
  clipmap lists, unconditionally (0x143385B40..C55), and emptied elsewhere (0x14334B070, not in the per-view
  routine). **So the 2026-12-05 guess "one eye's update takes the changes, the other never hears of them" is NOT what
  this code does** `[disproved as stated; the true reason one eye goes stale is still not known]`.

Weaker than it reads: where the object's frame number is WRITTEN was not located; "the scene record's address is
the address the local player's list holds" rests on the 2026-12-05 live reads (exposure values found at those
addresses), not on today's reading; the names (`FSceneViewState`, `ShareOrigin`) are from memory of Epic's public
source, the offsets and the logic are from this exe.

## 2. What b063 does with it `[compile-verified 2026-12-09; unrun]`

`lightshare.cpp`: the right eye's record gets the left eye's map pointer. The left map is counted up first, then one
8-byte exchange; the right eye's own map is not freed (it keeps the count it had), so nothing dies under the render
thread, and it is put back when the switch goes off. With one object the engine's own "already updated this frame"
test makes the second eye skip the update: one map, brought up to date once a frame, nothing for the eyes to
disagree about at any moment. The left eye is the one that was right after every load seen on 2026-12-05.

It writes nothing unless ALL of this holds: the local player's list (at + 0xD0) has exactly two entries; both
records start with the scene record's function table of THIS game version (image + 0x69E6538, the one the
constructor writes); the same pair is seen three looks in a row; both pointers lead to different objects with the
same function table inside the game's image, a use count of 1 to 8 and an update counter of 0 to 128. Every read
and write is fault-guarded. Any "no" is one `lightshare: not sharing: <why>` log line and nothing else happens.

- Switch: `sh2vr_lightshare.txt` in the profile, one number, read every second: `1` share, `0` each eye its own
  (put back live). No file = OFF (`settings.h` LIGHTSHARE_ON false) until it is proven.
- It needs no player in the world, so it also works in the main menu's restroom (where `lightfresh` never runs).
- After sharing starts or stops it asks `lightfresh` for one refresh (the right eye's far-light store was traced
  against its old map); with `sh2vr_lightfresh.txt` 0 it asks for nothing, so the two can be told apart in a test.
- b063 also carries BOUNCE_MODE 0 (the bounce light on everywhere, Tefa 2026-12-06), which this PC's profile file
  already forced on b062.

## 3. NOT established

- **Anything live.** Whether the right eye, skipping its update, really gets a complete map handed over (the
  engine's cube-capture route says yes; the injector's two eyes in ONE view family is not that case exactly).
- **The far-light store** (Lumen's radiance cache) is inside each record, not behind a pointer: not shared. Whether
  it still drifts once both eyes trace against one map is the first thing to measure. If it does: `lightfresh`'s
  store refresh alone (1.18 ms for two frames, no 10 ms map rebuild), or the store's own fields copied per frame
  (not designed; needs the store's update routine, 0x14350E118, read first).
- **The cost.** The hope that sharing halves the bounce light's fixed 2.6 ms is `[hypothesis]` and probably too
  much: the map's steady update is small, and the per-eye screen part of the bounce light cannot be shared.
- **The double picture (SH2-045).** Not explained by this reading. A cheap extra check is now possible: the switch
  works in the main menu.
- Why one eye's map goes stale (see section 1, last point).

## 4. The test, in order (the pretend headset first; `dev-archive/recon/2026-12-05-right-eye/` has the tools)

1. Start, town save, `sh2vr_lightfresh.txt` = 0, `sh2vr_lightshare.txt` = 0. `eyematch.py`: expect the eyes apart
   as on 2026-12-05 (3 of 3 starts). Read both pointers (`viewstate.py`'s records + 0x25A0): two different objects.
2. `sh2vr_lightshare.txt` = 1. The log within 4 s: `lightshare: both eyes now read ONE blocking map`. Then ONE
   `r.Lumen.RadianceCache.ForceFullUpdate 1` for a second. `eyematch.py`:
   - **about 1.0** = the shared map works;
   - **the right eye open-sky bright, far from 1.0** = the skipped eye is handed nothing: switch to 0, the design is
     wrong for this case (then: copy the left map's state instead, or refresh);
   - **a crash or a device-lost** = switch file to 0 before the next start; the log's last `lightshare:` line says
     how far it got.
3. `stalecheck.py` (the 240 m jump and back) with lightfresh still 0, three times; a 300 m walk. `eyematch.py`
   after each, with NO store refresh:
   - stays 0.97 to 1.03 = the drift is cured at the root; `lightfresh` can drop to the store only or go;
   - off, and one store refresh brings it back = keep `lightfresh` for the store only (cheap).
4. Cost: the armory, bounce on, `aba.py` share 0 / 1 / 0, 16 s each.
5. Ten starts, a load, a cutscene, back to the main menu and in again: the log must show `the eye records changed;
   starting over` or stay shared, and never a crash.
6. Then Tefa's eyes: both eyes the same after a load and through a walk with `sh2vr_lightfresh.txt` 0; and in the
   main menu restroom with the double picture showing, the switch 0 -> 1: gone or not (SH2-045).

Back to b062: `builds.py restore silent-hill-2-remake-vr 62`.
