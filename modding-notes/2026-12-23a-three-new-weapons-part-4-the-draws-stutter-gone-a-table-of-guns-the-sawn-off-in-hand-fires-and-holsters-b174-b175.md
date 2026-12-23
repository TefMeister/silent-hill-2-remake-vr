# Three new weapons, part 4: the draw's stutter gone, a table of guns, the sawn-off in the hand, fired and holstered (b174, b175) [SH2-107]

2026-12-23 08:40 - 09:10, /lm, Build PC, Fable. Three starts: b174 and b175 on the REAL headset lying on the desk
(Virtual Desktop, nobody wearing it, the controllers asleep), then b175 on the pretend headset (OpenXR Simulator + VR
Bench) for everything that needs hands. Save `prison-armory-all-weapons`. Installed at the end: **b175**.

Every line is `[verified-live 2026-12-23, n=1 session]` on the headset named, unless it carries another tag.
Nothing was worn. Tools and pictures: `dev-archive/recon/2026-12-23-new-weapons-part-4/`.

## 1. The draw's stutter

| | first draw | later draws |
| --- | --- | --- |
| b173 (pretend headset, 2026-12-22) | 39 ms | 54 ms |
| b174, real headset: a gun put away is KEPT hidden with its parts | 114.7 ms (the look alone 75.7 ms) | 0.2, 0.2, 0.5 ms |
| b175, real headset: owned guns are made ready 4 s after James is in play | 0.3 ms (revolver), 0.5 ms (sawn-off) | 0.2 ms |

- **b174:** at the put-away our actor is no longer destroyed: `SetActorHiddenInGame(true)`, parts and all. The next draw
  shows it and builds nothing. The parts are built again only when the parts text changed, a part died, or `look` is
  sent. `keep 0` gives the old behaviour back for a session. A mesh file is also read and understood once and kept
  (`gunparts.cpp`), until its file time, scale or flip changes.
- **b175:** the first draw's cost moved to the level's start (`made ready and kept hidden`: 74.9 ms the revolver, 34.8 ms
  the sawn-off, once per pawn). `warm` does it again by hand.
- **Proof that a kept gun really shows and hides** (the engine's `IsVisible` says yes for a part of a hidden actor, so it
  proves nothing): on the real headset the same picture with the revolver drawn (after its 4th draw) and put away,
  `diffshot.py`: 1604 changed pixels against a noise of 45, all in one clump: the barrel is there when drawn, gone when
  away.
- **A drawn gun is hidden until it is on the VR hand (b175).** The pack moves the slot gun's mesh from the body's hand
  socket onto the VR arm every 200 ms; until then our parts hung at the hip and then jumped (the reader's find, never
  caught by a still). Now ours stays hidden until its mesh's attach parent changes, at most 0.4 s. Measured: shown 47,
  63, 102, 130, 167 ms after the draw, every time "the pack has put it on the arm", never the time-out.
- **The put-away no longer shows the game's own gun** for the frames before the game takes it (it is un-hidden only
  when the game's unequip says no). Not seen in a picture either way `[compile-verified, ran without a fault]`.

## 2. `newgun.cpp` is a table of guns

A `Def` per gun (name, label, the game's class, its loader path, the game's row, the class word, the file stem, clip,
box size and look, motion kind) and a `Gun` state block per gun. Two rows: `revolver` (the pistol's class) and
`sawnoff` (the shotgun's class, `WeaponShotgun_Alt_D_BP_C`). At most one of ours in the slot: a second draw is refused
with one line. A dev command's first word may name the gun (`sawnoff draw`); none = the revolver, so every old step
file runs unchanged. The state file keeps the revolver's plain keys and `sawnoff.owned` ... for the others; b173's file
was read as it was. Files per gun: `<stem>_parts.txt`, `_pickup.txt`, `_ammo.txt`, `_ammo_parts.txt`; stems
`sh2vr_newgun` and `sh2vr_newgun_sawnoff`. The public calls take the gun's name (`newgun.h`); `revolver.cpp` asks for
"revolver", `holsters.cpp` for the spot's entry of `HOLSTER_LONG_GUN`.

The revolver again after the rewrite: state read, hip short press = the pistol, held = the revolver (the new log line
`the long buzz sent ... 0.18 s`), put back; the robot's reload `1 -> 2 -> 3 of 6, carried 16 -> 14`; a shot by the
trigger; `HandgunAmmo` 42 throughout.

Small things of prompt AO done: the status line asks `IsFireReady` only of a class that has it; the short press's
fall-back logs "right grip let go ... the short press: the game has no gun for it" (not run: it needs a save without
the pistol); the long buzz has its log line. New dev commands: `keep 0/1`, `warm`, `part <name> <degrees>` (a named
part held turned, for pictures; not run).

`newgun.cpp` is at **780 lines**: the next thing added there needs the split first (pickups and boxes into their own
file is the natural cut).

## 3. The sawn-off: the reader's steps 2 to 5, and 8

- **Step 2, it is the weapon in hand.** `sawnoff own 1`, `sawnoff draw`: the game equips its Shotgun, ours takes the
  slot; the ranged part names OURS as its gun (the unknown of the plan: it follows the slot for the shotgun's class as
  for the pistol's); its row reads None; rounds 5 of the clip we wrote (5 is a stand-in number).
- **The shotgun mesh's frame, measured** (`sawnoff sockets`, cm in the mesh's own frame): `FX_muzzle` 0 / 60.35 / 5.40;
  `bone_forearm` 0 / 23.25 / 1.29; `Holder_L` 5.73 / 26.14 / -1.42; `FX_Chamber` -1.55 / 12.13 / 5.30; `bone_trigger`
  0 / 1.05 / 0.67; `bone_root` 0 / 0 / 0. So: the barrel is +Y, up is +Z, the gun's LEFT is +X, the origin sits at the
  trigger, the real shotgun is 60 cm from trigger to muzzle. A parts set written like the revolver's (x forward) needs
  a yaw of +90 on every part.
- **Step 3, it fires.** By dev command (the weapon's own fire): 5 shots, 5 -> 0, two of them 0.5 s apart: the game's
  own "prepare" does NOT hold a second shot on this route. By the robot's trigger with the pack untouched: shot 5 -> 4,
  `the pack is told that the shotgun fired: its pump is owed`, the second pull `trigger refused: the shotgun needs its
  pump / bolt first`, the pump gesture (left grip on the front, LT, back and forward) opens the gate, the third pull
  fires 4 -> 3. So, as the reader said, to the pack ours IS the shotgun. **Not done: damage to an enemy** (the armory
  has none; the revolver proved the route on 2026-12-22).
- **Step 4, away and back.** Twice: its rounds kept (0, then 5, then 3), the game's own shotgun `rounds 6 of 6` behind
  it every time, the game's `ShotgunAmmo` 51 before and after everything. The plan's worry about the game's saved
  rounds per class did not show.
- **Step 5, the look.** The reader's stand-in (Blender by script, no generator): eight OBJ parts, 1,160 triangles,
  59 cm long; `tools/blender/sawnoff_standin.py`, files in `recon/2026-12-23-new-weapons-part-4/sawnoff/`.
  `install-sawnoff.py` writes the yaw-90 set into the profile, shifted 0 / -4.45 / -0.63 cm so the stand-in's trigger
  lies on the game's trigger bone. `look: 8 part(s) made (1160 triangle(s))`, the game's mesh hidden 1. Picture
  `b175-sawnoff-side.jpg`: in James's right hand, barrel along the hand's line, the right way round, faces outward.
  The receiver is behind the hand in that picture; the lever, hammer, gate were not seen moving (nothing moves them
  yet except hammer and trigger, which now move on every gun that has those parts: not seen either).
- **Step 8, the right shoulder (b175).** `HOLSTER_LONG_GUN[1] = "sawnoff"`. The robot: a short press = `drew the
  Shotgun`, a press = back, a press held 0.4 s = `the long press: the sawnoff drawn` with the long buzz, a press = back.

## 4. Seen, not faults of this job

- `call refused: SetOutOfAmmo: no such function on this object's class` once per sawn-off draw: `ammo::fill` asks every
  gun for the pistol's empty pose. One line in `ammo.cpp` (only a pistol-class gun).
- Drawing one of ours in the same moment another was put away (dev commands 3 s apart were fine, the same second was
  not): the game says no to its own gun right after an unequip, and ours comes ALONE. It works (check 8 of 22h), the
  log says so.
- Every run still ends "crashed 0xC0000409" at the console quit, as all of 2026-12-22's did; one dump today. Older than
  this job (the last 12 runs: 11 of 12).

## 5. How to check a gun on the real headset on the desk (new)

The controllers are asleep there, so the hand sits at the tracking origin, 1.5 m in front of and a little above the
eye, and the gun is seen muzzle-first: good enough for "is it there", useless for its look.
`recon/2026-12-23-new-weapons-part-4/diffshot.py A.png B.png` counts the pixels two eye pictures differ in;
`tools/lookat.py 0 --full F.png` takes them. `parts.py` lists every run-time part and its owner through the connector
(its "drawn by the engine" column is NOT proof of anything for a hidden actor). The look itself: pretend headset, the
robot's hand at `R=0.10,1.62,-0.42`, the simulator's head for a LONG gun at x -0.45, y 1.66, z -0.62, yaw -90
(the pistol's -0.12 / -0.47 is too close for 60 cm of gun).

## 6. The reader (one background helper, static only), and what was done with it

1. `engine-research/inbox/2026-12-23-reader-sawn-off-standin-and-second-shotgun-hazards.md`: the stand-in (used, step
   5) and nine hazards of a second shotgun-class actor. Acted on: 2 (hidden until on the arm) and 3 (the real gun not
   shown at the put-away), both in b175. Open: 1 (the pack's one pump-lock for whichever shotgun: fire the real one,
   skip the pump, draw ours and ours is refused; a bare pointer to the stripped gun), 5 (the left hand goes to the
   hidden mesh's `Holder_L`, 26 cm up, and slides as on a pump), 7 (a failed attach is never retried for a kept actor).
2. `engine-research/inbox/2026-12-23-reader-pack-stand-down-for-our-shotgun-class-gun.md`: ready edits of
   `shotgun_pump.lua`, `shotgun_reload.lua`, `sh2vr_bridge.lua` in `staging/silent-hill-2-remake-vr/standdown/` (a
   global `SH2VR_NEWGUN` set by the event `sh2vr_newgun`; both scripts answer "no shotgun" while it names a gun; an
   alive check for hazard 1), syntax-checked, **not applied, not run**. The plugin's side is one call,
   `bridge::tell_lua("sh2vr_newgun", name)`, on a change and once a second.

## 7. Not judged here: needs Tefa in the headset

1. The draw of the revolver and of the sawn-off: is any stutter left? Does the gun appear in the hand cleanly (it now
   comes about a tenth of a second after the grip)?
2. The right shoulder: quick = the shotgun, held = the sawn-off. The stand-in's size and place in the hand, where the
   left hand lands on it.
3. Still open from 22h: the revolver's look, its hammer / trigger / drum, the 0.4 s, the long buzz.

## Next

1. Tefa's two answers (asked 2026-12-22): how many shells the sawn-off holds; how the lever is worked in VR.
2. The pack's stand-down applied and run, then the sawn-off's own 20 gauge shells (`sawnoff.cpp`, the plan's step 6);
   `newgun.cpp` split first.
3. The lever (step 7), the pickup and the draw without the game's shotgun (step 9), the loose ends (step 10: the left
   hand on the fore-end, the wrist counter).
4. Then the tommy gun.
