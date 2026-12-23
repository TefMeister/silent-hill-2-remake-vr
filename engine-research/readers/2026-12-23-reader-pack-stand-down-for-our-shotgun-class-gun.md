# Reader: the pack's stand-down for a gun of ours on the shotgun's class, ready to apply [SH2-107]

2026-12-23, the background reader of the live session. Static only: nothing launched, installed, committed; nothing
under `mod/` or `dev-archive/` touched. Follows `2026-12-23-reader-sawn-off-standin-and-second-shotgun-hazards.md`
(its hazard 1 is change 3 here).

Tags: `[measured]` = a check I ran on files I made; `[inferred-static]` = read in code; `[hypothesis]` = my guess.
`L/` = `mod/UnrealVRMod/SHProto-Win64-Shipping/scripts/`, `S/` = `dev-archive/native/src/`. Line numbers of the Lua
files are of the UNEDITED files.

## What is ready

In `~/github-backups/staging/silent-hill-2-remake-vr/standdown/`:

- `shotgun_pump.lua`, `shotgun_reload.lua`, `sh2vr_bridge.lua`: the edited copies, ready to copy over the pack's.
- `<name>.diff` beside each: a unified diff with the repo's own paths (`git apply` from the repo's root).
- `orig/`: the three files as they were when copied. `apply_standdown.py`: makes the copies and diffs from `orig/`.

`[measured]` `luac -p` (Lua 5.4.6, found on this PC, nothing installed) passes on all three copies and on the three
originals. The originals were byte-identical to the pack's files at the time of the copy, and `git apply --check`
of each diff against the repo raised no complaint. Not run in the game.

## The three changes (each marked `2026-12-23 (SH2-107)` in the file)

1. **`sh2vr_bridge.lua`: the event `sh2vr_newgun`.** A global `SH2VR_NEWGUN` (nil at start), declared beside the grip
   globals (after `:19`), and a handler in the event chain (before the `sh2vr_ik_mesh` branch, `:139`): data = the
   gun's name sets it, empty data clears it; one log line on a change.
2. **Both shotgun scripts: `isShotgunWeapon` answers false while `SH2VR_NEWGUN` names a gun** (`L/shotgun_pump.lua:157`,
   `L/shotgun_reload.lua:123`; four lines each, right after the nil test).
3. **`shotgun_pump.lua`, safe even with the stand-down off:**
   - at the top of `restorePrepare` (`:313`): if the stripped gun is no longer alive, forget it and its saved bytes,
     and never write into a dead object handed in;
   - in the tick that runs while a pump is owed (`:1088`): if the shotgun in the slot is ANOTHER actor than the
     stripped one, `M.reset("another shotgun in hand")`. Compared by full name (two actors of one class differ in
     the number at the end); a name that cannot be read counts as "the same", so a doubt never drops a lock.

## What each script's reset does, and whether anything is left half-done `[inferred-static]`

**The pump** (`L/shotgun_pump.lua`). With ours named, `getEquippedShotgun()` (`:180`) gives nil, so:
- no pump owed: nothing runs at all (the tick leaves at `:1085`);
- a pump owed on the REAL shotgun when ours is drawn: the tick calls `M.reset("unequipped")` (`:1088-1091`, `:653-664`):
  the lock, the "stuck" hand, the pull and the wait for the trigger's release are all cleared, and the real gun's
  stripped prepare animation is written back (`restorePrepare`). Nothing half-done. One thing to know: **the real
  shotgun's owed pump is forgotten**, so it fires without a pump when it comes back. The game's own unequip does the
  same today; say if the plugin should remember it instead.
- the gate the plugin reads (`M.isBlockingFire`, `:546-548`) is false, so `sh2vr_gate` goes to "gate=0" and the
  lowered trigger is free; the fire-ready hook (`:760`) and the after-shot hooks (`:702`, `:714`) pass ours to the
  game untouched; `lockFromPlugin` (`:539-544`) does nothing, so `S/fire.cpp:277` may keep sending `sh2vr_shot`
  for ours with no effect. **No C++ change is needed in `fire.cpp` for the stand-down itself.**

**The shells** (`L/shotgun_reload.lua`). With ours named, `handleReload` (`:627-634`) sees no shotgun: a shell held
in the left hand is destroyed by `M.reset("unequipped")` (`:609-616`), otherwise only the "tube empty" flag is
cleared. **Nothing is lost**: the game's ShotgunAmmo is taken only when a shell goes IN (`:551`), never at the grab.
The hip grab, the port, the triggers zeroed on an empty tube (`:647-652`) and the block of the game's own reload
(`:590-607`, used at `L/main.lua:2872-2877`) all stop for ours.

## What the stand-down leaves to the plugin `[hypothesis]`, each needs the live look

1. **The game's own "prepare" after each shot now runs for OUR gun.** The pack no longer strips our actor's prepare
   animation (weapon +0xC38 and +0xC68, 48 bytes each, `L/shotgun_pump.lua:41-43`, `:293-311`), and the pack's own
   comments say the body's prepare "spins James in VR if replayed" (`:348`, `:387`). If the pump animation plays on
   James or the view turns after a shot of the sawn-off: zero those two soft references on OUR actor once at its
   spawn (it is ours alone, nothing to restore), and answer "ready" by our own lever state.
2. **The game's own reload is no longer blocked on our empty tube**, and it would spend the game's 12 gauge. The
   plugin's button layer keeps pad X from the game (earlier reader's plan), so it may never start; watch the game's
   ShotgunAmmo count across an empty sawn-off.
3. A script reset of the pack forgets `SH2VR_NEWGUN`: send it again every second, as the flashlight's event is.

## How the plugin sends an event the bridge receives today `[inferred-static]`

One call, from any module that includes `bridge.h`:

    bridge::tell_lua("sh2vr_newgun", name);   // name = "sawnoff", or "" when none of ours on the shotgun's class is out

- the sender: `S/bridge.cpp:84-87` (`tell_lua` -> UEVR's `dispatch_lua_event(event, data)`), declared at `S/bridge.h:33`;
- the existing example asked for: `S/fire.cpp:277` (`bridge::tell_lua("sh2vr_shot", told == 1 ? "Shotgun" : "Rifle")`);
- the pattern to copy for "on a change and once a second": `S/torch.cpp:201-202` (`sh2vr_light`);
- the receiving end: `uevr.sdk.callbacks.on_lua_event` in `L/sh2vr_bridge.lua:75`.

Send the name only for a gun whose base class is the shotgun's (the revolver must send ""): the pistol-side scripts
in `main.lua` do not read the global, and a named revolver would switch the pack's shotgun scripts off while the
real shotgun cannot be out anyway, so it would do no harm, but "" keeps the meaning clean.

## Order of use

The change 3 half works alone: the pump file can go in before the plugin sends anything (nothing reads
`SH2VR_NEWGUN` until it is set). All three files can be installed together; the stand-down switches on only when
the plugin first sends a name.
