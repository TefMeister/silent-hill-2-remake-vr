# Reader: the sawn-off's stand-in model, and what a second shotgun-class actor does to the pack and our plugin [SH2-107]

2026-12-23, the background reader of the live session. Static only: nothing launched, attached, installed, committed.
Follows `2026-12-22-reader-sawn-off-static-plan.md` (not redone here; its section 7 listed what it had not read).

Tags: `[measured]` = from a file I produced and checked; `[inferred-static]` = read in code, the meaning deduced;
`[hypothesis]` = my guess. Paths: `S/` = `dev-archive/native/src/`, `L/` = `mod/UnrealVRMod/SHProto-Win64-Shipping/scripts/`,
`D/` = `mod/UnrealVRMod/SHProto-Win64-Shipping/data/`. Line numbers of `S/newgun.cpp` are of commit `5b6bca7` (the file
was being rewritten while I read); all others are of the working copy on 2026-12-23.

What I read: `S/twohand.cpp` and `S/ik.cpp` WHOLE. `L/libs/attachments.lua` lines 770-1100, 1296-1400, 1490-1700,
1740-2310, 2470-2664 (the naming, the offsets, attach, detach, the 200 ms round). `L/main.lua`: every line holding
"weapon", "attachment" or an object search (by grep), and whole the stretches 780-1030, 2610-2680, 2855-2880,
3555-3600, 3755-3805: NOT the whole 4,210 lines. `L/shotgun_pump.lua` 150-190, 200-360, 462-522, 648-666, 736-770,
868-892, 1080-1095. `L/libs/ik.lua` 40-75, `L/libs/accessories.lua` 268-350, the two JSON entries named below.
The rest of `libs/` only by search for weapon words (no hits outside the files above and `deprecated/`).

## A. The stand-in (in the staging repo, nothing in this repo)

`staging/silent-hill-2-remake-vr/sawnoff_standin.py` (Blender, headless, a sibling of `revolver_standin.py`: same box /
rod / cut helpers, same OBJ writer, same frame). Ran on Blender 5.3 with `-b --factory-startup`, no window.
Out: `staging/silent-hill-2-remake-vr/sawnoff/sh2vr_newgun_sawnoff_parts.txt` and `sawnoff/sh2vr_newgun_sawnoff/*.obj`.

| Part | Line | Pivot (cm) | Triangles | Colour |
| --- | --- | --- | --- | --- |
| receiver (slab, barrel ring, upper tang, rear sight, pin heads) | `mesh` | 0 0 0 | 220 | metal |
| stock (the cut-off pistol grip, 40 degrees down and back) | `mesh` | 0.5 0 3.2 | 44 | walnut |
| barrel (barrel with a bored muzzle, tube, tube cap, band, bead) | `mesh` | 15 0 5 | 368 | metal |
| foreend | `mesh:foreend` | 23 0 2.9 | 44 | walnut |
| lever (boss, guard front and bottom, the loop along the stock) | `mesh:lever` | 9.5 0 1 (its pin) | 308 | metal |
| hammer (modelled down) | `mesh:hammer` | 1.5 0 5.6 | 88 | metal |
| trigger | `mesh:trigger` | 5.5 0 1.3 | 44 | metal |
| gate (a plate in the receiver's floor, hinged at its back) | `mesh:gate` | 10.2 0 1.2 | 44 | metal |

`[measured]` 1,160 triangles in all; the whole gun's box -14.25 .. 45.0 cm along x (59.3 cm long, origin to muzzle
45.0), 3.5 cm wide, -9.8 .. 7.75 high. Every file: 0 faces skipped, every triangle's clockwise front agrees with its
normals (0 back), no flat-out triangles, normals of length 1, symmetric left and right. Checked twice: by
`staging/.../check_obj.py` (the objmesh rules in Python) and by `S/objmesh.h` itself, compiled alone with g++ and run
on the eight files (parse ok, back 0, skipped 0 for each). The same Python check on the revolver's proven files gives
the same verdict (0 back), so the check agrees with what was seen right live.

Sets: `clip 5`, `lever_deg 60`, `hammer_deg 38`, `trigger_deg -18`, `gate_deg 25`. Colours: metal 0.045 0.05 0.065,
walnut 0.2 0.1 0.045. `[inferred-static]` the signs: all four are pitches about the part's own pin, worked out the
same way as the revolver's hammer +38 (seen right live) and trigger -18: + pitch takes a part's back DOWN, so the
lever's loop (behind its pin) goes down and forward with +60; not run.

Things to know before it is used:

1. **Eight files, not seven.** The task's "receiver with grip stock" is two files, because one parts line has one
   colour and the stock is wood. Both are plain `mesh` lines (they do not move).
2. **The frame is the revolver's (x forward), the shotgun's mesh wants its barrel along +Y** (`S/settings.h:450`).
   The script has `--yaw N`: it writes a second text, `sh2vr_newgun_sawnoff_parts.yaw90.txt` (made, with N = 90),
   with every pivot turned and `0 90 0` as every part's rest turn; the OBJ files are the same. `[inferred-static]`
   the moving parts keep working with it as `newgun.cpp` poses today (`:227-228`: the part's own pitch is added to
   its rest pitch, the rest yaw kept; the engine applies yaw first, so the pitch stays about the part's own pin).
   `[hypothesis]` 90 is the right number if the shotgun mesh's z is up: `Holder_L` at 5.7 / 26.1 / -1.4 in the mesh
   frame then reads "26 cm up the barrel, 5.7 cm to the gun's LEFT, a little low", which is where a left palm on a
   pump belongs. -90 would put it on the right.
3. **The origin is at the grip, as the pistol mesh's is; the shotgun mesh's origin is not known to be.** The pack
   hangs the shotgun's mesh 15.4 / 2.4 / -3.6 cm off the hand bone (`D/attachments_parameters.json`, the entry at
   `:97`), the pistol's only 8.9 / 1.6 / 5.8: so the set most likely needs a whole-set SHIFT too. The number comes
   from the first live socket print (`FX_muzzle`, `bone_forearm` in the mesh frame); a `frame` line in gunparts or
   an offset added to every pivot in the script.
4. `tests/objmesh_test.cpp` asks "biggest side under 15 cm" of the revolver's parts: the barrel (30 cm), the lever
   (17.6) and the stock (16.5) are over it, should the sawn-off's files be added to that test.
5. At 60 degrees the lever's loop end travels about 17 cm (picture `sawnoff/standin-lever-down-side.png`): with the
   right hand's fingers in the loop that is the hand's own move, a point for Tefa's "how is the lever worked".
6. Also there: `sawnoff/standin-side.png`, `standin-eye.png`. No .blend is kept (a .blend stores the path it was saved to, home folder and all; `--blend` makes one when wanted, outside the repos).

## B. How the pack puts the gun's visible mesh on the VR hand (our parts hang on that mesh)

`[inferred-static]`, all read in code:

- Every 200 ms (`L/libs/attachments.lua:167`, the round at `:2479`) the pack calls `main.lua`'s callback
  (`L/main.lua:927-954`). It reads the weapon manager's slot (`pawn.Mesh.AnimScriptInstance.WeaponManageCmbSubcomp.
  EquippedWeapon`, `:872`), takes that actor's `Mesh` component (`:888`) and asks for it on the arm mesh the plugin
  named (`ik.getCurrentMesh()`, `:946`; the name comes from `S/ik.cpp:769` through `L/sh2vr_bridge.lua:139-140` and
  is looked up by full name in `L/libs/ik.lua:53-61`), at the bone `hand_r_bn` (`:950`).
- `attachToMesh` (`L/libs/attachments.lua:1895`): if that component is not already a child of the arm, it first lets
  go of whatever the right hand held (`:1975-1977`: detached and put back on its own old parent, `:2209-2223`,
  `:2123-2150`), remembers the new mesh's parent, detaches it from its own actor (`:2006-2007`) and attaches it to
  the arm (`:2023`). Then `initAttachment` (`:1749`) sets its place from a table by ID (`:1762-1769`).
- The ID is `<actor's name with the trailing number cut off>_<the skeletal mesh asset's name>` (`:865-909`): for any
  actor of the shotgun's class holding the shotgun's mesh asset it is `WeaponShotgun_Alt_D_BP_C_shotgun_05_A_rig`
  (`D/attachments_parameters.json:97`: location -15.4 / 2.4 / -3.6, rotation -180 / 65 / 0, grip animation
  "shotgun"). So OUR actor's mesh gets the same place in the hand, the same right-hand finger pose, the same pump
  marker for the left hand (`D/accessories_parameters.json:82`, socket `bone_forearm`) and the same gunstock entry.
  That holds only while our actor keeps the game's mesh ASSET on its `Mesh` component (hidden is fine; emptied or
  swapped would make a new unknown ID with a zero offset, and the pack would add it to its config, `:944-972`).
- It does NOT un-hide our hidden mesh: `main.lua`'s options switch the three visibility calls off (`:922-924`,
  honoured at `attachments.lua:1753-1761`).
- Every engine tick the pack then moves the slot actor's ROOT to the mesh's place on the arm
  (`L/main.lua:3794-3797`, "this is what aims the ranged weapons"), and the reticle starts from that root plus an
  offset picked by class name (`:877-884`, `:3767-3780`). Both take the actor from `status.currentEquippedWeapon`,
  which is refreshed only inside the 200 ms round (`:890`).
- Everything keys on the SLOT, never on "the first object of the class". The object searches I found
  (`find_all_of` in `main.lua:1315`, `:2533`, `:2625`, `:2664`; `shotgun_pump.lua:369`; `shotgun_reload.lua:160`,
  `:273`) look for parts of James (ranged part, items, montage players) or assets, not for weapon actors: a second
  shotgun actor does not confuse them.

## C. Hazards with our second shotgun-class actor in the slot and the real one hidden behind it

Ordered by how much they matter. "Seen" lines are `[hypothesis]` unless marked; the code facts are `[inferred-static]`.

1. **The pump's lock is ONE state for whichever shotgun is in the slot, and it keeps a bare pointer to the gun it
   stripped.** `L/shotgun_pump.lua:68` (`strippedWeapon`), `:293-311` (strip: the saved bytes are one set),
   `:513`, `:654` (`state.strippedWeapon or getEquippedShotgun()`), `:313-360` (restore writes into that object
   with no "is it still alive" check).
   - Seen: fire the real shotgun, do not pump, long-press for the sawn-off: the sawn-off's trigger is refused
     ("needs its pump") though it never fired; the pump gesture then plays its feedback on the HIDDEN real gun.
     The other way round the same.
   - Worse: if OUR actor is the stripped one and is then destroyed (`keep 0`, or `S/newgun.cpp:456-468` when the
     game takes the slot back) while the lock is still on and a shotgun stays in the slot, a later pump writes 2 x
     the soft-reference bytes into an object the engine may have freed. `[hypothesis]` a rare crash, minutes later.
   - Smallest fix: the stand-down the earlier plan already wants (`isShotgunWeapon` false for ours, `:157-165`)
     removes both, because ours is then never stripped and the pack resets itself (`:1088-1091`). Until then (the
     plan's steps 2-5, where the pack is left as it is) one line at the top of `restorePrepare` (`:313`):
     `if state.strippedWeapon ~= nil and uevrUtils.getValid(state.strippedWeapon) == nil then state.strippedWeapon = nil end`,
     and in the tick at `:1088` a reset when the slot's shotgun is not the stripped one.
2. **Up to 200 ms at every draw the parts are not in the VR hand.** After `swap(true)` (`S/newgun.cpp:393-404`) the
   real gun is hidden at once, but our mesh is still on our own actor, which `spawn` hung on the BODY's hand socket
   (`:377-388`); the pack moves it to the arm only at its next round.
   - Seen: an empty hand for up to a fifth of a second, the sawn-off's parts meanwhile at James's body hand (low,
     near the hip), then a jump into the hand. The revolver does the same today; a still picture cannot catch it.
     With the kept actor (part 4) it happens at every re-show as well.
   - Smallest fix: keep our actor hidden after the swap until `gun::mesh(ours)`'s attach parent is the arm mesh
     (`GetAttachParent == ik::mesh()`), checked each frame, with a time limit; then show it.
3. **Up to 200 ms at every put-away the real shotgun may flash.** `swap(false)` un-hides the real actor (`:406`)
   while the pack still holds OUR mesh on the arm; the real gun's mesh sits on its own actor at the body's hand.
   - Seen: the real shotgun for a few frames at the body's hand before the game's unequip takes it.
   - Smallest fix: in `away()` do not un-hide before the unequip; un-hide when the slot reads empty (or after a
     short wait). In the "game took the slot back" path the un-hide must stay.
4. **`status.currentEquippedWeapon` lags the slot by up to 200 ms** (`L/main.lua:890` against `:3794`).
   - Seen: nothing: for that moment the pack moves the root of the actor that just left (hidden either way). Named
     only so nobody hunts it. A shot in that window would start from the old actor's root: the plugin's own fire
     calls our actor directly, so no.
5. **`S/twohand.cpp` takes ours as the shotgun it is by class, and that is mostly right.** No pointer is cached
   across a swap: `:200` ends the two-handed hold when `gun::mesh(w)` changes, `:198` reads the slot's gun fresh
   each tick through `gun::equipped()` (`S/gun.cpp:22-27`). Our parts follow, since `:319` / `:363` move OUR mesh.
   What is wrong for a sawn-off:
   - `:309`, `:334-335`: "is a shotgun" by name, so with LT held the drawn left hand slides back up to 10 cm along
     the barrel as on a pump (`S/settings.h:462`). Seen: the hand sliding off the short fore-end. Fix: not while
     the gun is `newgun::actor()`, or slide only when the gun has a part named `pump`.
   - `:342-348`: `frontgrip::key_of` (`S/frontgrip.cpp:183-189`) gives "Shotgun", so the left hand bone goes to the
     hidden mesh's `Holder_L`, 26 cm up the barrel. On the stand-in the fore-end runs 16.4 .. 29.6 cm from the
     origin, so it may even fit once the set's shift is known; if not, the fix is the earlier plan's step 10 (a
     part named `foreend` instead of the socket).
   - `:203`: on a swap in the middle of a two-handed hold the old mesh gets its hand-relative place written back
     after the pack may already have put it back on its own actor. Seen: nothing lasting (the pack sets the place
     again when that gun returns, `attachments.lua:1769`).
6. **`S/ik.cpp` has nothing that looks at a weapon.** It only builds the arms, tells the Lua their name (`:769`)
   and takes the hand overrides. One edge: when the arms are rebuilt (`:758`) or hidden for a cutscene
   (`L/main.lua:928` returns nothing, so `attachments.lua:2548-2550` lets go), the pack puts the gun's mesh back on
   its own actor. Seen: for the game's guns the gun at the body's hand; for ours the PARTS at the body's hand, and
   in a cutscene that shows James's gun the real one stays hidden behind ours. Fix if it ever shows: put ours away
   (the kept, hidden actor) when a cutscene starts.
7. **A failed attach is never tried again for that component** (`attachments.lua:2476`, `:2556`, `:2566-2568`; the
   list is not even cleared at a level change). The game's guns live with the same rule. With our actor KEPT
   between draws its mesh's full name stays the same, so one failed attach would leave the sawn-off out of the VR
   hand until the actor is made anew. Fix if seen: spawn a fresh actor (`keep 0` once) or clear that entry.
8. **The pack's fire-ready hook answers for every shotgun-class object** (`L/shotgun_pump.lua:747-761`, hooked on
   the class at `:823`). With two actors alive, a status line that asks the hidden one gets the pump's answer, not
   the gun's own. Seen: only a misleading log line.
9. **The reticle** (`L/main.lua:877-884`): by name, ours gets the shotgun's offset 5. Right as long as ours is on
   the shotgun's mesh; nothing to fix.

Not found, though looked for: any "first object of class WeaponShotgun..." lookup; any cache of the weapon's MESH
pointer in `main.lua` beyond `status.currentWeaponMesh` (`:896-905`, used only for looked-at items, not guns).

## D. Still unknown (one live look each)

- Whether `GetEquippedRangedWeapon` (`S/gun.cpp:25`) follows the slot for a shotgun-class actor as it did for the
  pistol's. If not, `twohand`, `smooth`, `ammocounter`, `evplink` and `holsters` would all keep seeing the REAL
  shotgun while the pack sees ours.
- Whether our actor has a `RegisteredFirePoint` after its spawn (`L/main.lua:3571`, `:3768` need it for the aim and
  the reticle). The revolver's shots went along the gun's line, so the pistol class had one.
- The shotgun mesh's frame and origin (A.2, A.3).
