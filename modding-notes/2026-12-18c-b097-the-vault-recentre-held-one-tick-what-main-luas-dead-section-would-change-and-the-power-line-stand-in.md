# 2026-12-18c (/pd, Opus, nothing launched; b096 -> b097): the vault's recentre held one tick; what main.lua's dead section would change; the power-line stand-in designed

02:33 to 02:50, Tefa asleep. Follows `2026-12-18b-main-lua-stops-loading-before-its-last-section-and-three-other-finds.md`.
**The game was not launched and nothing here has been run.** Installed at the end: **b097** = b096 + the new
`scripts/libs/input.lua` (the C++ plugin is b096's, unchanged).

## 1. The vault's stray frame: b097 [ID SH2-008] `[compile-verified 2026-12-18: luac parses; not worn]`

### Where the hand-over really is `[inferred-static 2026-12-18, from the code and b091's measurements]`

The input library (`libs/input.lua`) is switched off while a move plays: `libs/montage.lua` and `libs/ui.lua` answer its
`is_input_disabled` question. The tick it is switched back on, `updateIsDisabled()` (pre-engine tick) fires the
`recenter_view` callbacks, two of them:
- `libs/uevr_utils.lua`: `uevr.params.vr.recenter_view()`, the injector's own recentre: the turn offset jumps;
- `libs/input.lua`: `M.resetView()` (decoupledYaw nil, bodyRotationOffset 0); in the same tick `initDecoupledYaw()`,
  `updateAim()` (`SetControlRotation`) and `updateBodyYaw()` run and set the view direction again.

This install's settings (`data/input_parameters.json`): aimMethod 1 (UEVR), pawnRotationMode 4 (LOCKED),
`pawnRotationModeDisableRotation` true, so the input library never writes the eyes' yaw itself
(`on_early_calculate_stereo_view_offset` skips it): what the eyes see = the game's camera + the head's turn since the
last recentre.

The plugin's offset watch runs in the plugin's pre-engine tick. In the tick it saw the offset jump, the game's camera
(`PlayerCameraManager:GetCameraRotation`, the frame just drawn) was still at the vault's yaw and the camera part
already had the new one; the camera manager had it one tick later (n=5). Read together: the Lua tick recentred in tick
T (after the plugin's read), the game turned the camera part in tick T's world tick, the camera manager took it into
the picture only in tick T+1. Frame T: the old camera with the head's turn already gone = James's facing. This order
(the plugin's tick before the scripts' tick in the same pre-engine tick) is inferred from the measurement, not read
in the injector's code.

### The change

`updateIsDisabled()`: when the input comes back on, the input library's own part (`M.resetView()`) stays in that
tick; the injector's recentre is made `RECENTER_HOLD_TICKS` (1) tick later, at the top of the next pre-engine tick.
A hold is dropped if a new move switches the input off first, and on a level change or a script reset.
`RECENTER_HOLD_TICKS = 0` = the old behaviour. Line written to our log when it fires: `lua: input: the move's end: the
injector's recentre made 1 tick(s) after the input came back (b097)`. Any other path that recentres (the view-lock
change in `libs/ui.lua`) is untouched.

**What b097 predicts, and how to read the wear:**
- The offset watch line (`traversalview: probe: the injector's turn offset JUMPED ...`) must now show the camera
  ("the frame just drawn") at the NEW yaw in the tick the offset jumps, not at +-90.0. That is the proof, from the log
  alone; the pretend headset can show it too if a vault can be made there (it could not on 2026-12-18b).
- Tefa, looking left mid-vault: no frame of James's facing.
- **If the inference above is wrong** (the recentre itself is what turns the game's camera), b097 shows a frame with the
  head's turn counted TWICE at the move's end (looking further left than the head), or the same stray frame one tick
  later. Either says: back to `RECENTER_HOLD_TICKS 0` and read the injector's tick order.
- The b090/b091 branch in `main.lua` sits in the dead section (section 2), so it is inert and was left alone.

Kept: builds `First person in vaults/v0.1.0-b097` (13 files; `scripts/libs/input.lua` added to the build list
`PROJECT.conf` and to `build.sh`'s PATCHED list). The installed b096 copy of `input.lua`: `D:\SH2 builds\_backup-2026-12-18-0237-before-b097-input`.

## 2. What main.lua's dead last section would change if it ran [ID SH2-068] `[inferred-static 2026-12-18; nothing switched on]`

Lines 3755 to 4176 of `scripts/main.lua` (the pack as bundled). The script stops at 3755 (`reticule.registerCustomTargetCallback`
is not in `libs/reticule.lua`), so everything below has never run here. If that one call were fixed (made safe or
removed), these would start, all at once:

| # | what (lines) | what it would do | what we have instead / the risk |
| --- | --- | --- | --- |
| 1 | the reticle aim point (3755) | the reticle's start and direction from the weapon's fire point | our C++ draws the crosshair (`crosshair.cpp`) and aims (`fire.cpp`); two answers to one question |
| 2 | the post-engine tick: the weapon placed on the hand every tick (3782) | "This is what aims the ranged weapons": the gun's root set to the attachment's place and turn | our C++ owns hands, ik, fire, reload (`PORTED`); a second writer on the same gun, every tick |
| 3 | the post-engine tick: the head's hand-over every tick (3788-3816) | `recenter_view()` EVERY tick + `View:OverrideControlRotation` from the headset's yaw and the stick's turn step | a second head hand-over beside the input library's; with b097 three things touching the turn. The biggest change of all: the whole turning model |
| 4 | the door push by hand (3835) | a hand hitting a door adds a swing force (`AddPhysicForce`, scale 0.1) | nothing of ours pushes doors; may be what the board's "double doors work weird" row wants `[hypothesis]` |
| 5 | a 0.2 s timer (3865) | spring-arm camera lag on/off from the settings; vault and climb counted as a cutscene (`setIsInCutsceneOverride`); the map item puts the default buttons back | our C++ handles the vault view (`traversalview.cpp`); "vault = cutscene" would change the hands, the input and the fade during every vault |
| 6 | `on_level_change` (4004) | cleanup, the save-slot limit, the hands rebuilt, the head hidden, a ray-tracing toggle 10 s after every level, the orbit camera centred | hands are ours (C++); the head is hidden by our C++; the ray-tracing toggle: see 8 |
| 7 | the F2 key (4022) | moves James 1 m forward | a debug key, should not ship |
| 8 | the ray-tracing timer (4044) and the settings callbacks | `enable_raytracing` is **true** in the saved settings: creating the menu would call `applyRaytracingMode(On)`; the "visual glitch" fix flips ray tracing on and off every 10 s when switched on (it is off) | **ray tracing is off for good by Tefa's rule (2026-11-22)**: the saved value would switch it ON. Must be set false before any of this runs |
| 9 | **`configui.create(configDefinition)` (4121): the pack's whole "Silent Hill 2 Config" menu** | its settings (`data/sh2_config.json`, 96 values) are loaded only here | **today every `configui.getValue(...)` in main.lua's live part reads nothing** (33 settings, 52 reads: snap turn, the turn step, the pistol's manual reload and slide, the light, the hands type, sprint mode, always aim ...): the code runs on its nil branches. Switching this on changes all of them at once to the saved values. The C++ reads `sh2_config.json` itself (`hands.cpp`) and is not affected |
| 10 | Praydog's camera-shake hooks (4126) | `LegacyCameraShake` hooked: shake scale 0 | our rule (no screen shake in VR) wants exactly this; nothing in our C++ hooks camera shakes today (checked: no source file names them) |
| 11 | the script-reset handlers (4150) | unhook the shakes, reset the manual reload, pump, bolt | housekeeping for 10 and the weapon scripts |

The 9th row is the new find: it says the live part of main.lua has been running with every one of its own settings empty
`[inferred-static: configui.getValue looks the name up in a map that only configui.create fills; a name another
module's panel also defines would read that panel's value instead, not checked name by name]`. It is also a likely
reason why some of the pack's features "do nothing" here.

**Not switched on.** If Tefa wants parts of it, the safe order is one row at a time, each as its own small script of
ours, never the section as a whole: 10 (the shake hooks: matches a standing rule), then 4 (the doors, if the double
doors want it), then 9 only after `enable_raytracing` is set false and each of the 33 settings is checked against what
the live code does with it now. Rows 2, 3 and 1 clash with our C++ and b097 and should stay off.

## 3. The power-line stand-in designed [ID SH2-065] `[hypothesis: a design; nothing built or tried]`

What is known: the cables are merged static meshes (`SM_MERGED_CableConnect_BPnn`, StaticMeshComponent) with every
lighting flag on `[verified-live 2026-12-17]`; no setting puts a wire in a puddle, even with
`r.Lumen.TraceMeshSDFs.TraceDistance` 3000 and every small-thing limit at 0, and that costs nothing measurable at one
spot (12.75 ms both ways) `[measured 2026-12-18b, n=1]`. So the reflection does trace per-mesh distance fields far
enough; the wire's own distance field is just too thin to hold. The stand-in gives the trace something thick.

### The parts

1. **The wires' shape, offline, from the user's own game files.** A merged mesh holds several wires of one span, so
   "a wire's two ends" cannot be read off the actor. A small tool of ours (CUE4Parse / FModel export of every
   `SM_MERGED_CableConnect_*` static mesh, LOD0 vertices) clusters each mesh's vertices into its separate wires and
   fits each wire's centre line as a few straight pieces (a sagging wire, 4 to 8 pieces). Output: a text table,
   mesh name -> wire pieces in the mesh's own space. Made on the user's PC from their own files (no game data in our
   repo), once per game version. `[hypothesis: that the meshes export and the vertices cluster cleanly]`
2. **The stand-in, in the plugin (a new `wirestandin.cpp`).** Every few seconds, for the `SM_MERGED_CableConnect`
   components in the loaded levels within about 40 m of James: one stand-in actor per cable mesh, with one
   `StaticMeshComponent` per wire piece, the engine's own 100 cm cylinder (`/Engine/BasicShapes/Cylinder`, the way
   `cornermask.cpp` already loads `/Engine/BasicShapes/Cube`) scaled to the piece's length and to a thickness T,
   placed with the real component's world transform. Made with `AddComponentByClass`, so they are registered (the
   connector's plain spawn makes an unregistered object, the 2026-12-18b note). Taken away when the level piece goes.
3. **Unseen by the eyes, seen by the reflection.** On each piece: `bRenderInMainPass` false (or hidden in game with
   `bAffectIndirectLightingWhileHidden` true, if 5.1 has it: read it on a live object first),
   `bAffectDistanceFieldLighting` and `bAffectDynamicIndirectLighting` true, `CastShadow` false, no collision, a dark
   material (the wires' own, if their material can be set on a cylinder; else the cylinder's default with a dark tint).
4. **One setting with it:** `r.Lumen.TraceMeshSDFs.TraceDistance` raised (3000 cost nothing measurable at n=1; a frame
   time over a walk decides it), so the stand-ins are traced as meshes, not only in the coarse merged field.

### The order of tries (each one a stop or a go)

1. **Pretend headset, the plugin's test door, no wire table yet:** ONE visible cylinder over the hydrant puddle
   (the 2026-12-06 pictures), 30 cm thick, 8 m up, `TraceDistance` 3000. In the dull reflection at all? No = the road
   is closed (say so and why). Yes = go on.
2. Thinner (20, 15, 10, 5 cm): the thinnest that still shows and does not flicker = T.
3. The same cylinder with the main-pass flag off: still in the puddle, both eyes the same, no dark band on nearby
   walls (the stand-in also feeds the bounce light)? A picture for Tefa: does a soft line of thickness T read as a
   power line?
4. Only then the wire table (part 1) and the plugin part (part 2), then a frame-time walk under the wires.

Cost guess `[hypothesis]`: a few dozen to a few hundred plain cylinders near James, a few more cards in the stand-in
scene: expected small; `TraceDistance` is the one to watch. Which step runs last: the engine's own reflection trace,
after our objects are placed; nothing of ours touches the picture, so fog, ripples and the road's roughness apply by
themselves. If try 1 or 3 fails, what is left is the reader's painted mirror image (`engine-research/readers/2026-12-17-reader-power-lines.md`
section 5): `MODEL: FABLE`, several sessions, Tefa's decision.

## 4. Not done

- The game's inbox (11 notes older than a week) was not drained this session.
