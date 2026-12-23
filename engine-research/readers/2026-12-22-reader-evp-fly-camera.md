# Reader's note: the fly camera in Silent Hill 2 (EVP step 4, row SH2-105)

2026-12-22, written by the session's background reader. Nothing was run, built or launched: every line below is from
reading source and notes. Line numbers are the b162 source as it stood on disk this afternoon (the main session was
editing `holsters.cpp` and adding `evplink.cpp` at the same time, so a number may have moved by a few lines).

Tags: `[read from code]` = I read the line; `[measured in a note: <note>]` = a note of ours gives the number;
`[inferred]` = my reasoning, not checked in a run.

Paths: plugin = `dev-archive/native/src/`, pack = `mod/UnrealVRMod/SHProto-Win64-Shipping/scripts/`, app =
`~/github-backups/enhanced-vr-presence/app/`.

## The short answer

1. **Only ONE thing walks James after the head, and it is UEVR's own roomscale.** We already own the switch for it:
   `roomscale.cpp` turns `VR_RoomscaleMovement` off and on again. Flying is one more reason in its list.
2. **The head's TURN reaches James through the Lua pack, not through our plugin** (three places in the pack). A kept
   head in the plugin alone does not stop James turning with the flown camera. The pack has to be told.
3. **In the plugin itself only two functions hand out the head**: `holsters.cpp` `head_pose` (room) and
   `armanchor.cpp` `head_world` (world). One small new file with one kept head, called from those two, covers every
   holster spot, the ammo pouch and the shoulders.
4. The hands do not need holding by the game: they come from the controllers, and VR Bench pins those in the room.

## (a) Every place where the headset's pose moves something

### In the plugin (C++)

| # | Where | What the head moves | Tag |
|---|---|---|---|
| A1 | `holsters.cpp:99-105` `head_pose` (UEVR `get_pose(0)`, tracking space), used only by `spot_tracking` `:119-133` | every body spot: the five holsters (`:467`), the map spot (`:332`), the flashlight spot (`:382`), and the pistol's ammo pouch through `left_hand_to_spot_cm` (`:413-416`, called from `reload.cpp:270`) | [read from code] |
| A2 | `armanchor.cpp:23-48` `head_world` (a bare component the injector keeps on the headset, `set_hand(2)` at `:40`) | with `headanchor` in sh2vr_arms.txt: the arm copy is turned and moved under the headset every tick (`armanchor.cpp:49-70`, called from `ik.cpp:796-799`). Without the key (b162's default) nothing. Also read by the measuring lines `arms.cpp:83` (log only) | [read from code] |
| A3 | `roomscale.cpp:59-77` | nothing by itself: it only switches UEVR's roomscale off while the game steers James. It is the lever for (c) | [read from code] |
| A4 | `torch.cpp:69` (`HAND_HMD`) | the flashlight's light hangs on the headset when it is not in the left hand; placed by UEVR, so it flies with the camera | [read from code] |
| A5 | `cornermask.cpp:69` (`HAND_HMD`) | the eye-corner mask rides the headset. It belongs to the PICTURE: must keep following the real (flown) head | [read from code] |
| A6 | `handpaste.cpp:508-519` `hands_now` | the hands' places against the head, for the picture's hand paste. Picture work: must use the real head | [read from code] |
| A7 | `traversalview.cpp:420-421` | a log line only (head against the room's centre when a move begins) | [read from code] |
| A8 | `ghosthand.cpp:87`, `warpscale.cpp:289`, `evplink.cpp:208-211` | recorders and the state file: they read poses, move nothing | [read from code] |

Not head-driven, checked: `ik.cpp` (the arm copy rides James's CAPSULE: `ik.cpp:775-781` writes its place from
`CapsuleHalfHeight`; the hand targets are the two controller components, `ik.cpp:468`), `arms.cpp`, `ikstretch.cpp`,
`hands.cpp`, `sleeve.cpp`, `smooth.cpp`, `doorpush.cpp`, `rack.cpp`, `reload.cpp` (apart from the pouch above),
`twohand.cpp`, `frontgrip.cpp`, `rhbolt.cpp`: none reads the head. `gun.cpp:52-57` `gun::hmd()` (the game's camera
manager) has **no caller** anywhere in the source. `firstperson.cpp` and `realcam.cpp` read the game's camera, never the
headset; `realcam` only works inside a flat-screen cutscene. `[read from code]`

### In the Lua pack (this is where the head TURNS James)

| # | Where | What it does | Tag |
|---|---|---|---|
| L1 | `main.lua:3799-3828` (inside the `on_pre_engine_tick` at `:3658`) | every tick: reads the headset's turn (`get_pose` of the hmd, `:3801`), calls UEVR's `recenter_view()` (`:3806`), then writes James's control rotation from the stick's turn minus the head's yaw, with the head's pitch and roll (`OverrideControlRotation`, `:3824`) | [read from code] |
| L2 | `main.lua:3686-3687` -> `applyFaceAwayFromCamera` `main.lua:1005-1018` | every tick (not in a traversal): snaps James to face where the view looks (`RotationSnapAbsoluteStatic`). The view is L1's, so James's body turns with the head | [read from code] |
| L3 | `libs/input.lua:1077-1120` `updateBodyYaw`, fed by `:1516-1523` | the pack's input library turns James's root to the view's yaw (`K2_SetWorldRotation`). The repo's data says rotation mode 4 = LOCKED (`data/input_parameters.json:29`, `data/sh2_config.json:98`; names in `libs/enums/input.lua:20-28`) | [read from code]; whether the installed data files say the same: not checked (the game folder is off limits to me) |
| L4 | `shotgun_reload.lua:331-347`, `rifle_reload.lua:350-366` (and `main.lua:1368-1383`, which stands down when our C++ reload is in) | the shell / round pocket at the hip is built from the headset's WORLD place (`controllers.getControllerLocation(2)`): it flies with the camera | [read from code] |
| L5 | `libs/input.lua:1181-1225` `updatePawnPositionRoomscale` | the pack's OWN roomscale. Off in the repo's data (`pawnPositionMode` 1 = NONE, `data/input_parameters.json:26`), so today UEVR's does the walking | [read from code] |

There is no Lua pack under `dev-archive`; the pack lives under `mod/`. `[read from code]`

### What moves by UEVR itself

- **James's capsule**: UEVR's roomscale (`VR_RoomscaleMovement=true`, `VR_RoomscaleMovementSweep=true`,
  `mod/UnrealVRMod/SHProto-Win64-Shipping/config.txt:102-103`) walks the pawn under the head. `[read from code]` for
  the setting; that it is what moved the body is `[measured in a note: roomscale.cpp's header comments and
  2026-11-13 measurements quoted there]`.
- **The picture**: UEVR adds the headset's place and turn to the game camera. That is the fly camera itself: wanted.
- **The two controller components**: UEVR places them from the room poses. They do not depend on the head as long as
  the room's centre point and the turn offset stay as they are `[inferred]`. Trap: L1 rewrites the turn offset every
  tick (see (b) 3).
- UEVR's own head aim is off: `VR_AimMethod=0`, `VR_DecoupledPitch=true` (`config.txt:50`, `:68`). `[read from code]`

## (b) What a "fly is on" switch has to do, place by place

The kept head = the headset's pose in the tick `evplink::fly()` went from off to on. `evplink::fly()` already exists
(`evplink.cpp`, `bool fly()`), and it already drops to off when the app's file is older than 2 s.

**The one place: a new small file, `flyhold.cpp` / `flyhold.h` (about 60 lines), not `ik.cpp` and not `evplink.cpp`**
(evplink is the file thread and the state; ik.cpp is at 826 lines). It would offer:

- `flyhold::tick()` first in `on_pre_engine_tick` (before `holsters::tick`, `plugin.cpp` tick list): reads
  `evplink::fly()`; on the off-to-on edge it keeps (1) the head in the ROOM (`API::VR::get_pose(get_hmd_index())`),
  (2) the head in the WORLD (the raw reading of armanchor's follower) and James's place at that moment; on the
  on-to-off edge it lets go and tells the pack.
- `flyhold::head_room(pos, quat)`: the real head, or the kept one while flying.
- `flyhold::head_world(pos, rot)`: the real head, or the kept one (moved by however far James has moved since) while
  flying.
- `flyhold::on()`.

Two spaces are needed because the plugin itself uses two: the holsters work in the room (on purpose: the comment at
`holsters.cpp:89-92` says the game's camera did not follow the headset on the simulator), the shoulders in the world.

| # | What to change | Lines touched |
|---|---|---|
| A1 holsters, pouch, map spot, torch spot | the body of `head_pose` (`holsters.cpp:99-105`) asks `flyhold::head_room` | 1 function, every spot follows |
| A2 shoulders (`headanchor`) | the last line of `armanchor::head_world` (`armanchor.cpp:47`) goes through `flyhold::head_world`. Both callers (`armanchor.cpp:55`, `arms.cpp:83`) follow | 1 line |
| A3 James's capsule | `roomscale.cpp:31-50` `game_steers()`: one more reason, `if (evplink::fly()) return "the fly camera";` right after the pawn check. The file then switches `VR_RoomscaleMovement` off, logs it, and puts the old value back when flying ends or the app goes | 1 line; the proof line is already there (`roomscale: off (the fly camera)` / `back on`) |
| A4 flashlight on the head | first build: leave it (the light flies with the camera; with the flashlight in the left hand nothing happens). A hold would mean taking the light off the headset and writing its place ourselves | none |
| A5, A6 corner mask, hand paste | nothing: they belong to the picture and must follow the flown head | none |
| L1 + L2 + L3 James's turn | the pack must be told: `bridge::tell_lua("sh2vr_fly", "1" / "0")` from `flyhold::tick`, a new `SH2VR_FLY` flag in `sh2vr_bridge.lua` (beside `SH2VR_FREEZE`, `sh2vr_bridge.lua:113-115`), and in `main.lua` while the flag is set: **skip `recenter_view()` and use the head's turn as kept at the edge** in `:3801-3806`. Then L2 and L3 see a view that no longer turns and need no change of their own `[inferred]` | about 8 Lua lines |
| L4 shell and round pockets | first build: leave them (say so in the log: no shells from the pocket while flying), or return the kept place in the two functions under the same flag | none, or 2 x 3 lines |

Three things to know before building:

1. **Which step runs last.** `roomscale.cpp` asks every 0.1 s (`ROOMSCALE_CHECK_S`, `settings.h:66`) and writes the
   setting off the game thread (`roomscale.cpp:53-56`). So for up to a tenth of a second after FLY goes on UEVR may
   still walk James a little. The app's camera never jumps (3 cm a tick at most, `FlyCam.cs:13`), so the drift is small,
   but measure it: James's place at the edge against his place two seconds later, one log line. `[inferred]`
2. **The pack's own roomscale-off for pushing** (`main.lua:3743-3754`) saves and restores the same setting. If a push
   starts while flying, it would save "false" and restore "false" afterwards. Rare; the fly test should not be run at a
   pushable object. `[read from code]`
3. **L1 is the trap.** If only the control rotation is frozen and `recenter_view()` still runs each tick, UEVR's turn
   offset keeps cancelling the real head's yaw: the picture would then NOT turn with the flown camera at all (it could
   only slide). Both halves of L1 must be held together. `[inferred]` from reading `main.lua:3801-3828`; what
   `recenter_view` does inside UEVR is from memory of UEVR's source, which is not in this repo.

What the state file should say while flying: `cam_w` and `hmd_room` must be the SAME head sample (the app builds its
room-to-world map from the two, `FlyCam.cs:46-56`, called once after fly is on at `MainWindow.cs:521`). `evplink.cpp`
already writes both from one sample (`evplink.cpp:116`), so the map is "the room is the world" and stays
right whether that head is the kept or the real one. `[read from code]`

## (c) What our plugin cannot hold, because UEVR does it, and the switch for each

| UEVR does | Can we stop it? | The switch |
|---|---|---|
| walks James under the head (roomscale) | yes | `vr->set_mod_value("VR_RoomscaleMovement", "false")`, as `roomscale.cpp:55` does now (`API.hpp:1479` `set_mod_value`, `:1503` `get_mod_value`). `VR_RoomscaleMovementSweep` needs no change once the first is off |
| places the picture from the head | not wanted | none |
| places the two controllers | not needed (VR Bench pins them in the room) | if ever needed: `API::VR::set_standing_origin` / `set_rotation_offset` (`API.hpp:1242-1256`) pin the room against the game camera |
| places every "motion controller state" part on the headset (armanchor's follower, the flashlight, the corner mask) | no: UEVR writes them each view | read the kept value instead (A2); or take the state off the part (`API::UObjectHook::remove_motion_controller_state`, used at `torch.cpp:54` for the close light) |
| turns the aim with the head | already off | `VR_AimMethod=0`; the calls exist if ever needed: `API::VR::set_aim_allowed(false)` (`API.hpp:1438`), `set_aim_method` (`:1428`) |
| re-centres the view | only the pack asks for it (L1) | hold the pack's call; `API::VR::recenter_view` is `API.hpp:1413` |

Not found: any UEVR setting named for a "free" or "detached" camera. `VR_CameraForwardOffset / RightOffset / UpOffset`
(`config.txt:55-57`) move the picture from the head, but the fly camera already moves the head itself. `[read from code]`

Worth knowing: a setting written with `set_mod_value` lives in UEVR's memory. If the game is closed while flying, and
UEVR saves its settings on the way out, `VR_RoomscaleMovement=false` could land in config.txt. `startsafe.cpp` puts
back only three other settings at load (`settings.h:218`). Cheap cure: end flying before quitting (the app's file goes
stale after 2 s and `roomscale.cpp` restores), or add the key to the start-safe list. `[inferred]`

## (d) How the two other games did it

**Condemned 2** (`condemned-2-vr/dev-archive/port-project/src/vr_head_pose.cpp:91-96, 130-136, 160-166`;
`vr_evp_link.cpp:120-142`):
- One head sample feeds everything. When fly goes on, the sample of that moment is kept (`g_fly_head`, `g_fly_q`) and
  every reader of the head through `LastHands` (the hand IK, the state file) gets the kept one.
- Only the picture follows the real head: the real head's place minus the kept one is added to the game camera
  afterwards (`FlyOffset`, used at `vr_camera_probe.cpp:274-277`).
- The switch is one bool set from the file thread every 50 ms, off when evp.json is older than 2 s.

**Village** (`visceral-re8-vr/dev-archive/rebuild2/native/src/puppet.cpp:542-559`, `holsters.cpp:153-175`,
`lua/visceral_re8_bridge.lua:57-64, 333-337, 879-883, 936-941`, `lua/visceral_re8_origin.lua:79-83`):
- The plugin only publishes the switch (a bridge slot, `S_FLY`); the Lua scripts, which own the body there, hold the room
  step, the body's place, lean, crouch and turn where they were, each with its own "as it was when the switch went on".
- The body spots (pouch, holsters) keep the head of the moment flying began, inside the one function that makes a spot
  (`holsters.cpp` `body_spot`).
- The lean fix stands down while flying (`leanfix.cpp:46-48`).

**What carries over to Silent Hill 2:**
- Condemned's shape exactly for the plugin: one kept head, taken at the edge, handed out by the function everyone
  already calls. Here that is two functions (room and world) instead of one.
- Village's lesson for the pack: where scripts own the body's turn, the plugin can only publish the switch and the
  scripts must hold their own piece. Silent Hill 2 is in between: the walk is UEVR's (one setting), the turn is the
  pack's (L1).
- Village's `body_spot` is the same idea as A1, in the same place (the one function that makes a spot).
- The files, the 2 s rule, `cam_w` = `hmd_room`, the robot's controllers pinned in the room by VR Bench (EVP
  `docs/GAMES-LOG.md`, Condemned 2 entry): unchanged.
- Does NOT carry over: Condemned's `FlyOffset` (there the port draws the picture itself; here UEVR already puts the
  real head into the picture).

## What I could not find or check

- Whether the INSTALLED pack's data files match the repo's (rotation mode 4, pack roomscale off): the game folder and
  the UEVR profile folder were off limits.
- What UEVR's `recenter_view` and roomscale do inside: UEVR's source is not in this repo; (b) 3 and the "re-bases the
  room's centre" behaviour are from memory. One run settles both: fly 0.5 m aside and 40 degrees round (Condemned's
  test) and read James's place, his facing, and the two hand bones before and after.
- On the simulator the game's camera sat 167 cm from the headset follower `[measured in a note: modding-notes
  2026-12-22c, section 3]`. So nothing in a fly test should be judged from the game's camera manager; use the
  follower (`armanchor::head_world`) and the room poses.
- Whether the pretend headset turns James at all today: note 2026-12-22c says James's body may not turn with the
  simulator's head ("the 90 degrees may be the simulator's"). If L1 to L3 do nothing on the simulator, the Lua part of
  the hold cannot be proven there and has to wait for the real headset.
