# Reader: the sawn-off (and after it the tommy gun): a static plan [SH2-107]

2026-12-22, the background reader of the live session. Static only: nothing launched, attached, built, installed or
committed. Source read at commit `0f4cfd8` (the working copy of `dev-archive/native` and `mod/` had no changes);
every file:line below is of that state.

Tags: `[inferred-static]` = I READ it in our code, the pack's Lua or a note's measured table and say what it means;
`[reported]` = a note or an earlier reader report says so, I did not re-check it; `[hypothesis]` = my guess, nothing
backs it yet. Where a line says "read in code" the text is in the file at that line; everything else is deduction.

Paths: `S/` = `dev-archive/native/src/`, `L/` = `mod/UnrealVRMod/SHProto-Win64-Shipping/scripts/` (the pack's Lua).

## 0. The three things that matter most

1. **A shotgun-class gun of ours is, to the pack's Lua, THE shotgun.** `[inferred-static]` Both shotgun scripts find
   the gun by reading the weapon manager's slot and looking for "WeaponShotgun" in its name (`L/shotgun_pump.lua:157-165`,
   `:171-186`; `L/shotgun_reload.lua:123-148`). Our sawn-off sits in that slot with that class. So with NO change at
   all it gets: the pump owed after every shot, the shotgun's two-handed pump gesture, shells from the left hip that
   spend the game's **ShotgunAmmo** (12 gauge), and the pack's fire gate. That is a free first proof AND the list of
   what must be stood down afterwards.
2. **`newgun.cpp` is one gun in single globals.** Nothing in it can hold a second gun yet; it has to become a table
   of gun definitions plus a state block per gun, with "at most one of ours in the slot at a time".
3. **The shotgun's mesh frame is not the pistol's.** `[inferred-static]` The pistol mesh is x forward, z up
   (`modding-notes/2026-12-22f`, measured); the long guns' barrel is the mesh's **+Y** (`S/settings.h:450`,
   `S/frontgrip.cpp:7-11`). A parts file written like the revolver's would lie across the gun. The parts text needs a
   turn for the whole set (or the Blender writer turns it); the sign of the turn is unknown until the shotgun's
   `FX_muzzle` is printed in its mesh frame.

## 1. What is tied to "one new gun, pistol class", and what must become per-gun

### S/newgun.cpp (all read in code)

| Line | What is there | For two or three guns |
| --- | --- | --- |
| 51-57 | one set of file names: `sh2vr_newgun.txt` (commands), `_parts`, `_pickup`, `_ammo`, `_ammo_parts`, `_state` | per gun: a name stem (`sh2vr_newgun_<gun>_parts.txt` ...). Keep the revolver's present names as its stem so b173's files still work. ONE command file and ONE state file can stay (below) |
| 56, 61 | the ammo box's look (a brown box) and 6 rounds a box | per gun (a shell box, its count) |
| 60 | at most 16 boxes, kept as bits of one number | per gun |
| 63-65 | `BASE_CLASS`, `BASE_ASSET`, `BASE_ROW` = the pistol's class, its loader path, the row "Pistol" | per gun. Shotgun: `BlueprintGeneratedClass /Game/Game/Gameplay/Weapons/Shotgun/WeaponShotgun_Alt_D_BP.WeaponShotgun_Alt_D_BP_C` (read in `L/shotgun_pump.lua:40`), row "Shotgun" (`S/settings.h:324`) |
| 69 | `CYLINDER_ROUNDS = 6`, used for the clip size (423), the first fill (88) and the state file's upper bound (179) | per gun clip size; best read from the parts file (`set clip N`) so Tefa's number needs no rebuild |
| 71 | `LOOK_SOCKETS`: the pistol's socket names for the `sockets` print | per base class. Shotgun: `FX_muzzle`, `bone_forearm`, `Holder_L`, `bone_root`, plus guesses to try (`FX_Chamber`, `bone_shell`) |
| 73-81 | the revolver's moving-part numbers (crane swing, hammer, trigger, drum step, timings) | belong to a "revolver" motion block; the sawn-off needs its own (a lever swing, maybe a hammer) |
| 85-109 | every piece of state as ONE global: the actor, the hidden game gun behind it, the look, rounds, carried, boxes taken, owned, the draw wait, the pickup, the box list, the motion state | a `struct Gun` per gun holding all of these; plus one "which of ours is out" index. `g_seen` (84), `g_since` (83) and `g_rg_was` (99) can stay shared |
| 169-184 | the state file: keys `owned`, `rounds`, `carried`, `boxes`; `rounds` refused above 6 (179) | keep ONE file. The reader ignores keys it does not know (the `while (f >> k >> v)` loop, 177-182), so the revolver keeps its plain keys and a new gun gets prefixed ones (`sawnoff.owned 1`). ⚠ an OLDER build that saves would drop the new keys (it writes only its four, 171) |
| 204-219 | `look()`: the one parts file; the log names drum / crane / hammer / trigger; "the pistol's own mesh hidden" | per gun file and part names |
| 222-259 | `pose()`, `shot_seen()`, `animate()`: only the four revolver parts; a shot = "one round less while shut" (245) | the shot detection is general and can stay; the posing is per motion kind |
| 276-287, 292-314, 317-357 | the pickup and the ammo boxes: one of each, the log says "the revolver" (355) | loop over the guns; one right-grip press takes the nearest thing of any gun |
| 363-366 | `spawn()`: finds or loads the pistol's class | the gun's own base class |
| 380 | the fallback socket `hand_r_socket` | fine for the shotgun too: all three gun classes use `hand_r_socket` `[reported: reader class-list report, section 3]` |
| 423 | `WeaponClipSize` written to 6 | the gun's clip |
| 435, 541 | "is the game's own gun in the slot yet?" asked with `gun::is_pistol` | per gun: "is the slot's gun of MY base class" (a class-name word: "WeaponShotgun") |
| 437-439 | the game is asked for `BASE_ROW` first; a no = ours alone | per gun row |
| 480-507 | the dev commands, with no gun name; `load` loads the pistol's class (505) | first word names the gun (`sawnoff draw`); no name = the revolver, so the robot's old step files keep working |
| 510-531 | the public calls (`actor`, `in_hand`, `owned`, `carried`, `take_carried`, `request_draw`, `request_away`, `part_place`, `open_cylinder`, `pickup_in_reach`), none takes a gun | each takes a gun name or index; `actor()` / `in_hand()` with no name may stay as "whichever of ours is out" (the stand-downs below want exactly that) |

`S/newgun.h:15-27` mirrors that: no gun parameter anywhere; `open_cylinder` is the revolver's alone.

### S/revolver.cpp (read in code)

- `:49` `managed()` = "newgun's gun is in hand": with two guns it must ask "the REVOLVER is in hand".
- `:55`, `:73`, `:86` `newgun::actor()`, `carried()`, `take_carried()`: the revolver's by name.
- `:24-25` dock part "drum", fallback socket `trigger_joint` (a pistol socket).
- `:60-62` the left-hip ammo spot (shared numbers, `S/settings.h:772-773`): fine to share.
- `:67`, `:70` Quest B opens and shuts the cylinder: the sawn-off needs no B at all (a tube is loaded as it is).
- The sawn-off wants a sibling file, not a branch in here (file size and the "probes in their own files" rule).

### S/holsters.cpp (read in code)

- `:77-78` one waiting press (`g_press_spot`, `g_press_s`): fine as it is, a press belongs to one spot.
- `:411-413` `long_gun_is / long_gun_owned / long_gun_in_hand` all compare with the literal "revolver" and call the
  no-name `newgun::owned()` / `in_hand()`: must look the spot's gun up by name.
- `:422-428` `draw_long` calls `newgun::request_draw()` with no gun.
- `:429-445` `draw_short` always equips the spot's game row (`:433`), with one fall-back to `draw_long` (`:435-440`).
- `:490` `newgun::pickup_in_reach()`: stays one call, answering for every gun.
- `:562` "this spot's own gun is in hand" = the manager's name equals the spot's row. For a gun of ours the game's
  name is None `[reported: 2026-12-22f]`, so this is false and `:564` (`long_gun_in_hand`) catches it: holds for the
  sawn-off the same way `[inferred-static]`.
- `:564-568`, `:573-577`, `:588-592`: the put-back, the wait, the two draws: per spot, already general once
  411-428 are.
- `:671` the "show the ammo" line picks `newgun::carried()` when ours is out: needs the gun in hand's own count.

### S/settings.h (read in code)

- `:322-326` the spot table: one game row per spot (Pistol / Shotgun / Rifle); `:337` the count 5.
- `:346-347` the long press (0.4 s) and its buzz: shared, fine.
- `:351` `HOLSTER_LONG_GUN = {"revolver", "", "", "", ""}`: the sawn-off is `"sawnoff"` in the second place. The
  comment at `:348-350` already says the left shoulder needs a short-press entry too (section 3).
- `:749-751` the rounds offset 0xBB4, the three class names `ammo.cpp` accepts, the clip fallback 10: the shotgun's
  class is already in the list, so `ammo::rounds / set_rounds / fill` work on a shotgun-class gun of ours unchanged.
- `:756` `PISTOL_CLASS`; `:316` `QUEST_B`; `:720` the shotgun's 0.8 s floor between shots.

### The stand-downs

- `S/reload.cpp:262` and `S/rack.cpp:91` (read in code): "the gun in hand is newgun's: no magazine / no slide".
  **The sawn-off does not need them**: both files stop at `!gun::is_pistol(w)` one line later and a shotgun-class gun
  is not a pistol. They stay correct as long as `newgun::actor()` means "whichever of ours is out". A tommy gun on
  the pistol's class WOULD hit them (section 5).
- `S/fire.cpp:231` (read in code): the pad's X is cleared only while a pistol reload is managed. Not needed for the
  sawn-off: `S/buttons.cpp:322` never lets pad X reach the game at all.
- `S/fire.cpp:236`: the trigger waits for `rack / reload / revolver`: add the sawn-off's own "busy" (a shell in the
  hand, the lever owed) here.
- `S/fire.cpp:79` and `:277`: a shot by an object whose NAME holds "Shotgun" is told to the pack as "Shotgun"
  (`sh2vr_shot`); `:247`: any non-pistol waits for the pack's gate. Our sawn-off's object name holds "Shotgun"
  `[inferred-static]`, so both fire for it. To stand down: `if (weapon == newgun::actor()) -> our own gate`.
- `S/fire.cpp:185-186`: the pace: not a pistol, not "Rifle" = the shotgun's 0.8 s. Right by accident; make it per gun.
- **The pack's Lua, the shotgun's pump** (read in code): `L/shotgun_pump.lua:157-165` (the name test), `:473-497`
  (the lock after a shot: it also strips the gun's prepare animation by writing at weapon +0xC38 and +0xC68,
  `:41-42`, `:293-311`), `:539-544` (`lockFromPlugin`), `:546-548` (the gate the plugin reads), `:749-766` (its
  `IsFireReady` hook answers for ANY shotgun-named object), `:874-890` (the pump hand needs the pack's attachment
  whose ID holds "WeaponShotgun"), `:905-910` (the two-handed flag `SH2VR_TWOHAND` counts as "on the pump").
- **The pack's Lua, the shotgun's shells**: `L/shotgun_reload.lua:123-148` (the name test), `:176-195` (the ammo row:
  the weapon's own `WeaponAmmoItem.RowName`, else "ShotgunAmmo"), `:212-223` (`RemoveItem`), `:522-560` (one shell in:
  +1 at +0xBB4), `:590-607` and `L/main.lua:2865-2876` (the game's own reload blocked while the tube is empty),
  `:647-652` (both triggers zeroed while empty).
- **The smallest stand-down** `[hypothesis, not built]`: one new bridge event (`sh2vr_newgun`, data = the gun's name
  or empty) setting a global in `L/sh2vr_bridge.lua` (beside the handlers at `:75-96`), and one early `return false`
  in each script's `isShotgunWeapon` while it is set. Two scripts, one line each, plus the handler. The pack then
  sees "no shotgun in hand" and resets itself (`L/shotgun_pump.lua:1088-1091` calls `M.reset("unequipped")`).
- **An alternative for the ammo only** `[hypothesis]`: write a row name that is not in the Items table into OUR
  actor's `WeaponAmmoItem` (the layout is in `S/ammo.cpp:60-65`). Then the pack's shell script, `ammo::carried` and
  the game's own reload all find no ammo for it and nobody can spend 12 gauge. What the game does with a row it
  does not know is NOT known (the earlier reader says `GetItemCount` fails, -1).

### Others that tell guns apart by class name (read in code; each treats the sawn-off as the shotgun)

`S/twohand.cpp:166-170` and `:309` (two-handed hold, the hand slides as on a pump), `S/frontgrip.cpp:183-188`
(left hand on socket `Holder_L` of the HIDDEN shotgun mesh, 26 cm up the barrel: likely past a sawn-off's front
`[hypothesis]`), `S/evplink.cpp:157-162` (told to the app as gun 2), `S/ammocounter.cpp:140-149` (the wrist counter
shows the game's ShotgunAmmo count for it), `S/gamevalues.cpp:70` (the spots' help texts: "the shotgun").
`L/main.lua:878-882` picks a reticle offset by class name.

## 2. What the shotgun class differs in

| Thing | Value | How well known |
| --- | --- | --- |
| Rounds in the gun | the same int at weapon **+0xBB4** | `[inferred-static]` read in `L/shotgun_reload.lua:24` and `S/settings.h:749-750`; `[reported]` the robot loaded 3 of 3 shells through it on b162 (2026-12-22c). KNOWN |
| Clip size | 6 on the game's shotgun; a plain field `WeaponClipSize` on the actor | `[reported]` reader class-list report (decoded from the unpacked file). Writing it on our own actor worked for the pistol-class gun (22f). The sawn-off's OWN number: **UNKNOWN, Tefa's to say** (22g: "ask Tefa once how many shells") |
| Parent class | `SHItemWeaponRangedSingleAction` (the pistol's is `SHItemWeaponRanged`): two extra fields, the "prepare" animation and its data | `[reported]`. What it MEANS for a spawned second actor: see the unknowns |
| Pellets, spread, range, damage | 6 traces a shot, spread (3,4)/(0.5,0.5), 3500 cm, 35 damage, `ShotgunDamage_C` | `[reported]`, plain fields: can be widened for a sawn-off on our one actor; none written by us yet |
| Ammo row | `ShotgunAmmo` (inherited by our copy) | `[reported]`; the 20 gauge is the plugin's own counter as for the revolver `[inferred-static]` |
| Reload flow | shells one by one: left hip + left grip = a shell in the hand, let go within 16 cm of the port = +1; the port = `bone_forearm` moved 8 down and 4 back; no B, nothing opens | `[inferred-static]` `L/shotgun_reload.lua:22-42`, `:370-412`; ran on the robot `[reported]`. It is the PACK's, not ours |
| The pump owed after each shot (b161/b162) | the plugin tells the pack of each long-gun shot; the pack locks; unlock = left grip on the front (or the two-handed hold) + LT + 8 cm back | `[inferred-static]` `S/fire.cpp:77-80`, `:273-279`; `L/shotgun_pump.lua:39`, `:537-544`; `[reported]` 3 of 3 on the robot. The way out: `sh2vr_noshotgate.txt` |
| Sockets on the shotgun's mesh | `FX_muzzle`, `bone_forearm` (the pump), `Holder_L` (the left hand's place: 5.7 / 26.1 / -1.4 cm in the mesh frame) | `[inferred-static]` names read in the pack and `S/settings.h:481`; `Holder_L`'s place `[reported: measured 2026-11-05]`. KNOWN |
| Mesh frame | barrel along +Y | `[inferred-static]` `S/settings.h:450`. The muzzle's distance, the trigger's place, the stock: UNKNOWN (no socket print of the shotgun exists) |
| Where the gun hangs | `hand_r_socket`, the visible mesh moved onto our arm's hand by the pack's attachment, ID = class + mesh name | `[reported]` (`S/frontgrip.cpp:4-6`); same ID as the real shotgun, so the same place in the hand `[inferred-static]` |

**Unknown, each needs one live look:**

- `[hypothesis]` Whether the game treats a second shotgun-class actor in the slot as the weapon in hand, as it did
  for the pistol's class. Likely (same manager, same slot), not proven.
- Whether the game's own after-shot "prepare" (its pump animation and the ready flag) runs for OUR actor, and
  whether the weapon's own fire (slot 0x750, the plugin's trigger) refuses a second shot while it is not "ready".
  `S/settings.h:733` says that fire has "no aim check"; nothing says whether it has a ready check.
- `SHRangedCmbSubcomp.SingleActionWeaponReadySaves` and `WeaponsAmmoCounts`: keyed by class or by row is unknown
  `[reported: second reader report]`. If by class, putting OUR shotgun-class gun away could overwrite the real
  shotgun's saved rounds or ready state. The revolver did not mix rounds with the pistol `[reported: 22f]`, which
  leans the good way.
- Whether `SetMeshHidden` hides the shotgun's mesh as it did the pistol's.
- With the pack stood down for our gun: does the game start its own reload or prepare on it by itself?
- The loader on the shotgun's class (a save with no shotgun): `ue::load_class` itself is still unrun for the pistol.

## 3. The left shoulder: what a short-press entry needs

Today (read in code): the table has ONE game row per spot (`S/settings.h:322-326`) and ONE optional plugin gun per
spot that is always the LONG press (`:351`). `draw_short` can only equip the row; `draw_long` can only draw ours
(`S/holsters.cpp:422-445`). The left shoulder needs the reverse: ours (tommy gun) short, the game's rifle long.

Smallest change `[hypothesis, a design]`:

1. In `settings.h`, beside `HOLSTER_LONG_GUN`, a twin `HOLSTER_SHORT_GUN[]`, "" = the game's row. Rule: an entry
   that names a gun = ours; "" = the spot's game row. Left shoulder: short "tommy", long "".
2. In `holsters.cpp`, one helper pair `draw_slot(spot, which)` / `slot_ready(spot, which)`: ours = `newgun` by name
   (ready = owned), the game's = `equip(row)`. `draw_short` and `draw_long` become the two calls of it.
3. The wait (`:573-577`) starts when the spot has two different guns and the one of OURS is owned; otherwise the
   press draws at once (today's rule, so nothing changes until the tommy gun is owned: "until the tommy gun exists
   both are the rifle", `settings.h:344`).
4. The put-back (`:564-572`) already covers both: ours by `in_hand`, the game's by its name.
5. The fall-back at `:435-440` mirrored: the short gun missing = the long one drawn.
6. Things at the same place to keep in mind: the flashlight is the LEFT grip's at the same spot
   (`settings.h:375`), no clash; with the rifle locked the right grip is the bolt (`holsters.cpp:490`,
   `rhbolt::claims_rg()`), which already outranks a press; the rifle then costs a 0.4 s hold at every draw.
7. The spot texts for the app: `S/gamevalues.cpp:70`.

## 4. Build order for the sawn-off, smallest steps

Each step is one build; "the run must show" is what the log or a picture has to say before the next step.
Wait for the revolver's eight checks (22g) first: steps 1-2 reuse exactly what they prove.

1. **`newgun.cpp` per gun, no new behaviour.** A gun table (name, base class, loader path, row, class word, file
   stem, clip, motion kind) and a state block per gun; the commands take a gun name; the state file gets prefixed
   keys. Only the revolver is in the table.
   *The run must show:* the revolver's 22g checks again, unchanged (the state line with its four values, draw, away,
   reload); old `sh2vr_newgun_state.txt` still read.
2. **The sawn-off as a table row, dev command only, NO parts file, the pack untouched.** `sawnoff own 1`,
   `sawnoff draw` at the armory save (James has the shotgun).
   *The run must show:* "ours swapped INTO the manager's slot"; `status`: the ranged part's gun is ours, the row
   reads None, rounds N of the clip we wrote; `sawnoff sockets` prints `FX_muzzle`, `bone_forearm`, `Holder_L` in
   the mesh frame (this gives the frame's turn and the gun's length); the game's own shotgun mesh in the hand,
   where the real one sits.
3. **It fires, the pack's pump as it is.** The robot's shotgun steps (`recon/2026-12-22c-hands-and-reloads`).
   *The run must show:* a shot (rounds -1, pellets hurt an enemy: `hurt.py`), then "trigger refused: the shotgun
   needs its pump / bolt first", the pump gesture, a second shot. And the answer to the big unknown: with
   `sh2vr_noshotgate.txt` in, do two pulls give two shots, or does the game's own "prepare" hold the second.
4. **Away and back, twice; then the real shotgun.** `sawnoff away`, draw the game's shotgun at the shoulder.
   *The run must show:* "the game's own gun put back", our rounds kept, and the REAL shotgun's rounds and ready
   state unchanged by ours (the two unknown maps). Then the other way round.
5. **The look.** The parts file for the sawn-off (a Blender stand-in with parts apart: receiver, barrel, fore-end,
   lever, hammer, loading gate), a `frame` turn for the whole set in `gunparts` (from step 2's numbers).
   *The run must show:* `look: N part(s) made`, the game's mesh hidden 1, a picture: barrel along the hand's line,
   faces outward.
6. **Its own shells (20 gauge), the pack's shell script stood down for our gun.** `sawnoff.cpp` beside
   `revolver.cpp`: left hip + left grip = a shell, let go at the part named `gate` (fallback `bone_forearm`) = +1
   from `newgun`'s own count; the bridge event from section 1 (or the unknown ammo row); ammo boxes from the gun's
   own file.
   *The run must show:* shells in, `carried` down, the game's `ShotgunAmmo` count the same before and after; the
   pack's log silent ("unequipped") while ours is out; the game starts no reload of its own on an empty tube.
7. **The lever instead of the pump, the pack's pump stood down for our gun.** Our own "lever owed" after each shot
   and after loading an empty gun, in `sawnoff.cpp`; `fire.cpp:79` / `:247` use it for our actor; the lever part
   swings. The gesture is Tefa's call (section 6).
   *The run must show:* shot, refused, lever, shot, three times; no `sh2vr_shot` sent for ours; the game's own
   prepare does not fight it (step 3's answer decides whether its animation must be stripped as the pack does at
   weapon +0xC38 / +0xC68).
8. **The right shoulder's long press.** `HOLSTER_LONG_GUN[1] = "sawnoff"`, the three helpers by name.
   *The run must show:* short = shotgun, held 0.4 s = sawn-off with the long buzz, a press with either in hand =
   back; the revolver's hip unchanged.
9. **The pickup and the draw without the game's shotgun.** The lying sawn-off from its own pickup file; on a save
   with no shotgun: `sawnoff load`, then the long press.
   *The run must show:* "PICKED UP", owned kept in the state file; the class "loaded by us"; in hand ALONE and it
   still fires.
10. **The loose ends that show wrong numbers or places:** the wrist counter and the "show the ammo" line take our
    count; the left hand's place on a short gun (a part named `foreend` instead of `Holder_L`); the app is told a
    gun number of its own; pellets and spread from `set` lines.
    *The run must show:* the counter reads our shells; the left hand on the fore-end in a picture.

## 5. The tommy gun, in short (after the sawn-off)

- Held trigger: `S/fire.cpp:238` queues a shot only on the trigger's fresh press (`if (edge)`); an automatic gun
  needs "held and the pace has passed" for that one gun, with its own pace beside `:185-186`.
- Which class: `[hypothesis]` the pistol's (a magazine, so `reload.cpp` and `rack.cpp` could serve it if their
  sockets become named parts, and then the stand-downs at `reload.cpp:262` / `rack.cpp:91` must NOT fire for it),
  but then it is a one-handed gun to `twohand.cpp` and the pack; the rifle's class gives the two-handed hold and a
  bolt owed after each shot. Not decided here.
- The left shoulder's short press: section 3.

## 6. Questions only Tefa can answer (none blocks steps 1-5)

1. How many shells the sawn-off holds.
2. How the lever is worked in VR: the left hand pulls it like the pump, a flick of the right wrist, or a button.
3. Whether the left hand must be on the gun to fire it (the "LG held grips the gun" rule) or it is a one-hand gun.

## 7. What I did not read

`S/twohand.cpp`, `S/ik.cpp` and `L/main.lua` only by search, not whole. The pack's `libs/` (attachments,
accessories) not at all: how the visible mesh gets onto the hand is from our own notes. No game file, no log, no
profile file was opened.
