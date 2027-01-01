# 2027-01-01b: the head past a wall goes dark, kept actors by name, the held weapon pushes doors; b249 to b253

The second unattended `/lm` window of the night (Tefa: "headset needs rest ... pc is all yours"), pretend headset and desk,
04:55 to about 05:40. Save used: `mannequin-killed-gun-and-drink-taken` (through `saveswap.py`; Tefa's 14 saves put back by
hash after each of the five runs). Nothing here has been worn by a person. **b253 is installed.**

## 1. The head past a wall: the picture goes dark (SH2-235); b249, b250, b252

**Who owns the camera fade** `[inferred-static 2027-01-01, our own source]`: one fade of the game's camera
(`SetManualCameraFade`), shared by four of ours through `cutfade.cpp`: the cutscene screen (`cutscreen.cpp`), the load black
(`loadblack.cpp`), the death (`deathview.cpp`) and the cutscene skip (`cutskip.cpp`); the game's own fade tracks write the same
fade. `cutscreen::frame_begin` forgets the frame's wish first, the owners ask in the tick, and `fade_at_view` puts the wish back
at the last step before each view is drawn.

**Which step runs last:** `wallfade::tick` is the LAST in the frame to ask (after `cutscreen::tick`), through a new
`cutscreen::shade(amount)` that gives way: the darker of what another of ours asked in this frame; nothing at all while the fade
standing in the camera is the game's own (another colour than our marked black). `shade_end()` switches the fade off once, unless
somebody else holds one. The wish is then put back before each view like every other.

**The rule** (`wallfade_rule.h`, 26 number tests), decided by `headwalk.cpp` at each view:
- only while James has been STOPPED for 0.15 s (asked to go, went less than half; a kerb stops him for a frame or two) and the
  head is past the free lean (25 cm);
- a level line at the head's own height, from over James's spot to 12 cm past the head, is asked of the game (the same line
  `steadyroof.cpp` asks: the drawn triangles); where on it the first surface stands is found by five halvings (one line when it
  is free, six when it is not);
- a surface met: dark from 12 cm in front of it to 12 cm through it;
- the line free (he was stopped by something low or by something no line sees): dark from 60 to 100 cm, further than anyone
  leans over a desk (Tefa's own case, b236, must stay free: a head OVER a desk is in free air);
- the darker of the two; the darkness changes by at most a twelfth a frame (full in a sixth of a second);
- the line cannot be asked: the plain distance, 40 to 70 cm.
`sh2vr_nowallfade.txt` in the profile = off. `headwalk`'s "stopped by something" line now says what the line met.

**Why not the prompt's plain "40 to 70 cm from a stopped James":** a desk stops James too, and Tefa leans over desks; and the
first wall tried was no wall to the line at all (below).

**Measured on the pretend headset** `[measured 2027-01-01, n=1 each]` (`tools/sim/wallfade.py`; the head moved by
`head_pose_command.json`):
- b249, the first street's end (James stops at -9418 37667): no darkening at all. The thing there is a **chain-link fence: the
  game's sight line passes through it** (free to 120 cm). That made the "line free" rule (b250).
- b250, the same fence: the mod's darkness 0 at 60 cm, 0.25 / 0.50 / 0.75 at 70 / 80 / 90, 1.00 from 100 cm, back to 0 at 60;
  1199 frames shown, 0 left to another fade. **The final picture** (the pretend headset's own screenshot): mean brightness 70 of
  255 at 40 cm, 48 at 80 cm, 1.5 at 100 cm, 70 again at 40 cm.
- b250, a second spot (-10039 31386, stopped by something unseen, a surface 110 cm on): the darkness FELL from 0.75 to 0.07 as
  the line first reached that surface. A fault of the rule: b252 takes the darker of the two (test added).
- b252, a dark room (James put at -9570 31159, a wall in front): the surface read at 54 to 56 cm (ten readings); head 60 cm:
  darkness 0.70 (the rule says 0.71); 70 cm and on: 1.00; back at 60: 0.70; at 30: 0. In the same room from -9770 31177,
  stopped by a desk with that wall 2 m on: dark by distance, the wall read at 205 to 208 cm, no lightening.

**A trap for the next test:** `eyeshot.py` photographs the game's picture at the upscaler, BEFORE the camera fade is laid over it:
it read 55 of 255 while the headset's picture was black. A fade is proven with the pretend headset's own screenshot, never with
eyeshot.

**b251 is not a build:** its compile had failed (a variable named `far`, which the Windows headers take) and my command line
went on to number and start the old file. Its result line says so; b252 is the same change built properly.

**Not known:** how it feels (a black view may be worse than a wall's inside for some; a `[VR USER]` row); stairs and slopes (a
level swept move stops James at a rise until the game's own walking lifts him: if he stays stopped longer than 0.15 s with the
head 60 cm on, the picture would dim: not seen at the kerb of the first street, not tried on stairs); whether the faint band at
the very top of the fully dark picture (seen in the screenshot) shows in a real headset.

## 2. Kept actors by name (SH2-204, F-796); b253

Read first: of the eleven places of note `2026-12-31` section 8, all already remove through `ue::destroy_actor` (guarded by
`modewatch::may_remove`, b222). Seven of them (`places_enemy.cpp` four, `places_item.cpp` two, `places_mark.cpp`) hold a
`ue::Held` or remove an actor found in that same frame among the class's live objects: nothing kept. **Four kept a bare address:
`hands.cpp` (`g_actor`), `ik.cpp` (`rig->actor`), `newgun.cpp` (`Gun::actor`, `Gun::theirs`).**

Built: `ue::Kept` (`ue.h`): a `Held` that reads and writes like the address it replaces; it reads as null once the object is
gone OR another object stands at that address. The four are `Kept` now, and a `static_assert` at each removal refuses a bare
address coming back `[compile-verified 2027-01-01]`. One place needed its meaning kept by hand: `newgun::watch` asked "was a gun
ever made" by `actor == nullptr`; it asks `was_set()` now (a gun that went with its level must still be cleared away).

Run on the pretend headset, b253 `[measured, n=1]`: one start (one load), 4.5 minutes: hands and arms made as before, no
`modewatch: THE/REFUSED` line, no crash. **Not shown: a second load** (no way found in the time to load from inside play without
a pad; James's health cannot be set through the connector's ready call), and no new gun was drawn. Whether F-796 was ever the
cause of the lost game mode (SH2-145) stays `[hypothesis]`.

## 3. The held weapon pushes doors (SH2-233); b253, built, NOT proven

Tefa: "weapon collision so i can push a door open with the tip of the weapon, or any part of it."

`doorpush.cpp` (the hand's push, SH2-085) asks per point whether it is on a door leaf. It now has five points: the two hands and
the held weapon's middle, tip and butt (`weaponline.h`, 11 number tests): the game tells the weapon mesh's middle and the ball
around it (`KismetSystemLibrary.GetComponentBounds`); the weapon's line runs from the right hand through that middle; the tip
one ball (0.9 of it, at most 110 cm) past the middle, a long gun's butt one ball before it when that lies 12 cm or more behind
the hand. Any held weapon (`gun::held()`: guns and melee). **A point faster than 2.5 m/s is a swing and is left to the melee**
(the pack starts its attack at that speed). The weapon is asked for only while a door leaf is near. The log says the reach once
per weapon ("the held X pushes doors too: its middle N cm from the right hand, the ball around it N cm") and the pushes made.

**Not proven** `[compile-verified]`: on the pretend headset the mod's own holster logic puts back any weapon the game hands
James without a holster draw ("holsters: the game drew the Pistol by itself: put back"), so a weapon in hand needs the robot's
hand at a holster, and the robot needs VR Bench switched on BEFORE the game starts; `startsim.sh` does not do that. The steps are
on the row. **Not known:** whether a skeletal weapon mesh's ball is blown up by the game (the reach would be too long; the log
line says the number), and whether the ball's middle is far enough from the hand on every weapon to give a direction.

## 4. Facts for the next run

- A free door for push tests near the first street: `SingleDoor_Mist_BP_C_0` at -11878 39461 (z 13), not locked, its leaf at
  -11902 39461; James put at -11992 39462 113 stands 90 cm in front of it, facing it (his turn -7).
- The weapon manager's `RequestEquipWeapon(["WoodenPlank", true])` and `(["Pistol", true])` answer true on this save, and the
  mod's holsters take the weapon away again within a second (by design). `GetLastUsedMeleeWeapon` says WoodenPlank there.
- Writing `head_pose_command.json` 20 times a second works (the simulator takes the file away each time; a rename onto it is
  refused while it reads: write the file itself and try again).
- The pretend head at yaw 0 looks along the room's -z; on this save the room's +x is the world's +Y and the room's -z the world's +X.
