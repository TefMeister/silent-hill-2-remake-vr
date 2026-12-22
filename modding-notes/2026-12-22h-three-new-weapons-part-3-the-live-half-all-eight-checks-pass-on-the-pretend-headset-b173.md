# Three new weapons, part 3, the live half: all eight checks pass on the pretend headset (b173) [SH2-107]

2026-12-22 21:45 - 22:00, /lm, Build PC, Fable. Pretend headset (OpenXR Simulator + VR Bench), two starts
(prison-armory-all-weapons, then first-encounter-autosave-a). Installed before and after: **b173**, unchanged: no build
was needed, not one guess of note `2026-12-22g` had to be put right. Nothing was worn; what only eyes and hands in a
real headset can judge is listed at the end.

Every line below is `[verified-live 2026-12-22, n=1 session, pretend headset]` unless it carries another tag.

## The eight checks

| # | Check | Result | The evidence |
| --- | --- | --- | --- |
| 1 | The start | pass | `newgun: state: owned 1, 4 round(s) in it, 0 of its own carried, ammo boxes taken (bits) 0`; no refusal from the new code (the one `call refused: EncompassesPoint` is `placelog.cpp`'s, older than this job) |
| 2 | The look from mesh files | pass | seven `gunparts: mesh` lines (every triangle "facing as their normals say"), `look: 7 part(s) made (1620 triangle(s) from mesh files), 0 line(s) not understood`; picture `recon/2026-12-22g-new-weapons-part-3/b173-revolver-from-files-side.jpg` |
| 3 | The moving parts | pass (trigger not seen) | pictures `g9-sheet.jpg`: hammer back with rounds in, forward when empty; `open 1`: the drum out to the gun's LEFT on its crane; a real shot by the robot's trigger: rounds 4 -> 3, the game's fire and shell events ran |
| 4 | Its own ammo | pass | `carried 12`; the robot's reload: `ROUND IN at 8.9 cm: 3 -> 4 of 6; carried 12 -> 11`, again `4 -> 5`, `11 -> 10`; the game's `HandgunAmmo` 42 before and 42 after |
| 5 | An ammo box | pass | a line in `sh2vr_newgun_ammo.txt` at the hand's place, `boxes 0`: `1 box(es) in the file, 1 lying`; a right grip: `AMMO BOX TAKEN at 0 cm: its own ammo carried 10 -> 16`; after a restart: `taken (bits) 1`, `0 lying in the world` |
| 6 | Short / long press at the right hip | pass (the buzz not judged) | short: `let go = the Pistol, kept held 0.4 s = the revolver`, 0.18 s later `drew the Pistol`; a press: `put back the Pistol`; held: 0.40 s after the press `the long press: the revolver drawn`; a press: `put back the revolver`. The right shoulder (no second gun) `drew the Shotgun` at the press |
| 7 | It still hurts | pass | a Lying Figure 60 cm down the gun's line: 180 -> 130 -> 80 -> 30, `LastHitBy` the player's controller. Done with the revolver ALONE (James had no pistol), so it also proves check 8's gun does damage |
| 8 | No pistol owned | pass | `GetItemCount("Pistol")` 0; `load`: `ue: load_class ...: BlueprintGeneratedClass ...WeaponPistol_BP_C` (no crash, no refusal); the hip's long press: `asked the game for its Pistol first (it said 0)`, spawned, `DRAWN`; the robot's trigger: `shot performed #1`, `FIRED`; a press: `AWAY ... put away with 4 round(s)`. A SHORT press there: `the game has no Pistol to draw: the spot's other gun instead` and the revolver came |

Also asked: at the armory the hands stayed empty for 25 s after the put-away (`the manager holds null`), so part 2's
"the pistol comes back by itself" stays a thing of the street save's danger state `[hypothesis]`.

## What each guess of note 22g turned out to be

- **Which way the faces show:** the convention was right (corners clockwise seen from the front). No `flip` needed.
- **The paint's colour value `Color`:** works: the grip is brown, the metal grey. The metal reads mid grey under the
  flashlight and the red room light, lighter than the 0.1 it was given; a darker or shinier metal is a matter of taste
  for the real headset.
- **Lists handed to the engine's call (our memory for the length of the call):** seven `CreateMeshSection` calls a
  draw, four draws, no crash.
- **Turn directions:** hammer (+38) and crane (-80) are right by the pictures. The trigger (-18) and the drum's step
  were not seen: both move for under 0.3 s, and a sixth of a turn of a six-fold drum looks the same before and after.
- **The grip in the hand:** the fist closes round the grip, the trigger finger lies along the guard; from the side it
  looks held, perhaps a centimetre low. Good enough to wear; the pivots are in the Blender script if Tefa wants it moved.
- **The item-count ownership check:** `GetItemCount("Pistol")` read 0 on the save without one and the short press fell
  through to the revolver, so "a weapon James owns counts at least 1" holds at least for the zero side.
- **The engine's loader:** the three `KismetSystemLibrary` calls exist under those names and return the class. Whether
  the class was already in memory before the `load` this time was not read first (part 2 measured it absent on this
  save `[reported]`); the path through the loader itself ran.

## New things seen

- **Every draw of the revolver costs a hitch of 40 - 55 ms** `[measured, n=2 draws]`: the log's first `gunparts: mesh`
  line to `look:` took 39 ms (first draw) and 54 ms (a later one). That is four to five frames at 90 Hz, at every draw,
  because the seven parts are read from disk and built again each time. To fix before Tefa judges the draw's feel:
  read the files once, build the parts once and keep them (hidden while away), or at least keep the parsed lists.
- With no pistol owned, what stands behind our gun in the slot is whatever James held (the wooden plank here): it is put
  back and unequipped at the away, and the `ALONE` word is not printed. The status line then calls `IsFireReady` on the
  plank and logs one `call refused` (a blemish of the status line, nothing else).
- The log's line for the short press's fall-back reads "right grip HELD ... the long press" although the grip was let
  go: wording only.
- No log line says the longer buzz was sent, so it cannot be read back; it must be felt.

## How to photograph a gun in the hand on the pretend headset (new, and why earlier pictures were poor)

James's arms ride his body, which sits about 80 cm under the pretend head, so from the head the gun is a sliver at the
bottom of the view however high the robot's hand goes, and looking down shows the jacket. What works: leave the robot's
hand at `R=0.10,1.62,-0.42` and move the simulator's HEAD beside the gun: head at x -0.12, y 1.66, z -0.47 m, yaw -90
(looking right), pitch 0: the gun fills the middle of the right eye from its left side, 30 cm away. Put the head back
to 0 / 1.7 / 0, yaw 0 before any holster or reload step (the spots are measured from the head).
`recon/2026-12-22g-new-weapons-part-3/shots.py` takes one picture per hand pose and cuts out the right eye, enlarged.

## Tools added (`dev-archive/recon/2026-12-22g-new-weapons-part-3/`)

`shots.py` (above), `count.py <row>` (how many of an item James carries), `box-hold.txt` / `box-take.txt` (the ammo box),
`hip-no-pistol.txt` (check 8: long press, fire, back, short press, back); `prep.py nopistol` in the 22f folder (slow the
enemies, give nothing). `hip-short-long.txt` ran as written.

## The reader

One background helper, static only: `engine-research/inbox/2026-12-22-reader-sawn-off-static-plan.md`. Its three
findings that shape the sawn-off `[inferred-static]`: (1) a shotgun-class gun of ours IS the shotgun to the pack's Lua
(pump owed, hip shells spending the game's 12 gauge) until stood down; (2) `newgun.cpp` is one gun in single globals and
must become a table of guns first; (3) the long guns' mesh frame has the barrel along +Y, not +X as the pistol's, so the
parts set needs a whole-set turn. Its ten-step build order is the plan the next prompt starts from. Not acted on today.

## Not judged here: needs the real headset (Tefa's list)

1. Hip, right grip: quick press = pistol, held = revolver. Is 0.4 s the right length, and is the longer buzz felt?
2. The revolver's look and size in the hand; the grip's fit; is the metal dark enough?
3. A shot: hammer, trigger and drum seen moving? B: the drum out to the left, rounds in one by one from the left hip, B shut.
4. The stutter at the draw (40 - 55 ms measured): felt?
5. No sound of its own yet, the wrist counter shows the pistol's numbers: known, not faults of this build.

## Next

1. The draw's hitch away (parts built once and kept).
2. The sawn-off, by the reader's steps 1 - 5 (none needs Tefa); before step 6: how many shells it holds, and how the
   lever is worked in VR (asked once, 2026-12-22 22:0x).
3. Then the tommy gun, route (a), the wrist counter, the list for Tefa's bought models.
