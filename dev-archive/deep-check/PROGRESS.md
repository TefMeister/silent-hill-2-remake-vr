# Deep check: progress

`/dc` reads this mod's own code area by area, with no game running, and writes what is wrong into `FINDINGS.md`.
A file whose code has not changed since the commit named here is skipped next time; one that has changed gets only
`git diff <that commit> -- <file>` read.

Paths are under `dev-archive/native/src/` unless they begin with `scripts/` (the pack's script folder under `mod/`).

## The areas (by what the player would notice)

| Area | State | Read at | Findings |
| --- | --- | --- | --- |
| Hands and guns | **read 2026-12-23** | `aaa4d92` | DC-001 to DC-014 |
| Cutscenes and screens | not read | | |
| Picture and lighting | not read | | |
| Loading, saves and start | not read | | |
| Menus and input | not read (two of its files read as callers, see below) | | |
| The shared bottom layer | in part, as callers | `aaa4d92` | |

## The machine's pass, 2026-12-23 (at `aaa4d92`)

- A clean build of a copy in a scratch folder with every warning and the compiler's deep analysis on: built; 41 deep
  warnings, 11 ordinary ones. In this area: one, and it cannot happen (`hands.cpp` 105). The others are in files of
  other areas and are leads for their runs: `gamebridge/bridge.c` (a text that may lack its end mark at 111, 141, 440,
  497; an empty pointer at 448), `reflwipe.cpp` 117 and 199, `rdglist.cpp` 158.
- The mod's own tests: 14 programs, all passed.
- Scripts: all 64 Lua files pass the syntax check.
- File sizes: no file of ours in this area over 800 lines (`ik.cpp` 826 and `handpaste.cpp` 827 sit just past the soft line).

## Hands and guns: the files

Read whole, 2026-12-23, at `aaa4d92`:

`ammo.cpp` `ammocounter.cpp` `armanchor.cpp` `arms.cpp` `drawnpose.cpp` `fingers.cpp` `fire.cpp` `frontgrip.cpp`
`ghosthand.cpp` `gun.cpp` `gunparts.cpp` `hands.cpp` `holsterfile.cpp` `holsters.cpp` `ik.cpp` `ikstretch.cpp`
`meleesound.cpp` `newgun.cpp` `newgun_hold.cpp` `newgun_impl.h` `newgun_lying.cpp` `pullback.h` `rack.cpp`
`reload.cpp` `revolver.cpp` `rhbolt.cpp` `sawnoff.cpp` `sleeve.cpp` `smooth.cpp` `tommy.cpp` `twohand.cpp`
`scripts/sh2vr_bridge.lua`

Read in part:

- our own edits (the whole difference against the bundled pack, commit `e70b4fb`) in `scripts/shotgun_pump.lua`,
  `scripts/shotgun_reload.lua`, `scripts/rifle_bolt.lua`, `scripts/rifle_reload.lua`, `scripts/libs/hands.lua`,
  `scripts/libs/hands_animation.lua`, `scripts/libs/ik.lua`; the rest of those files is the pack's and was not read;
- `settings.h` and its four sister files: only the lines the files above use;
- `scripts/libs/ik.lua`: the one height line `ik.cpp` was ported from.

Not read (still owed to this area):

- `animation.cpp`, `handspot.h`, `ikmath.h`, `carry_math.h`, `smooth_math.h`, `sleeve_math.h`, `objmesh.h` (the
  number helpers; each but `animation.cpp` and `ikmath.h` has its own test, which passed);
- the small `.h` file of each module above (what it offers was read from its `.cpp`);
- our edits in `scripts/main.lua` (119 lines) and `scripts/libs/input.lua` (45 lines): they belong to cutscenes and
  to menus and input, and go with those runs.

Moved to another area: `handpaste.cpp` (the hands' own drawing pass for the frame warp) goes with picture and lighting.

## Read as callers of this area (whole, at `aaa4d92`; findings were not hunted in them)

`plugin.cpp` `ue.cpp` `ue.h` `controllers.cpp` `input.cpp` `bridge.cpp` `buttons.cpp`; `padhold.cpp` in part.

## The other areas' files (for the split; nothing read yet)

- **Cutscenes and screens:** `cutscreen.cpp` `cutscreen_internal.h` `cutevents.cpp` `cutfreeze.cpp` `cutwatch.cpp`
  `realcam.cpp` `firstperson.cpp` `traversalview.cpp` `fadepanel.cpp` `crosshair.cpp` `screenfx.cpp` `camshake.cpp`
  `grabsoff.cpp` `doorpush.cpp` `roomscale.cpp`; our edits in `scripts/main.lua`.
- **Picture and lighting:** `handpaste.cpp` `ownmask.cpp` `velstats.cpp` `warp.cpp` `warpscale.cpp` `ghostfix.cpp`
  `deband.cpp` `cornermask.cpp` `tuning.cpp` `devcvars.cpp` `torch.cpp` `shadows.cpp` `shadowlamps.cpp` `bounce.cpp`
  `lightfresh.cpp` `lightshare.cpp` `reflprobe.cpp` `reflwipe.cpp` `rdglist.cpp` `rdgworkers.cpp` `dlssprobe.cpp`
  `decalhide.cpp` `cmdcount.cpp` `gpustate.cpp` `eyeshot.cpp` `pausediff.cpp` `wirepaint.cpp` `wirepaint_gpu.cpp`
  `wirestandin.cpp` `wiretest.cpp` `placelog.cpp`.
- **Loading, saves and start:** `startsafe.cpp` `params.cpp` `keyfile.cpp` `json_mini.cpp`; the launcher
  (`dev-archive/launcher/src/`); `dev-archive/tools/saveswap.py`.
- **Menus and input:** `buttons.cpp` `input.cpp` `padhold.cpp` `devturn.cpp`; our edits in `scripts/libs/input.lua`.
- **The shared bottom layer:** `plugin.cpp` `common.cpp` `ue.cpp` `controllers.cpp` `bridge.cpp` `selfprof.cpp`
  `evplink.cpp` `flyhold.cpp` `gamevalues.cpp` `gamebridge/bridge.c`.

## Next

Menus and input (small, and DC-002 and DC-007 both sit on its edge), then cutscenes and screens (the most open
faults on the board).
