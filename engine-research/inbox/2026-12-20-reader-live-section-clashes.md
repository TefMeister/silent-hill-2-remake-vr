# 2026-12-20 reader: where main.lua's lower section acts against our C++ (now that it is known to run)

Background reader for the /pd session [ID SH2-086, SH2-008, SH2-078/081]. Static only: nothing launched or attached,
nothing copied anywhere. Follows `2026-12-20-reader-pack-settings.md` and the coordinator's live check (F2 moved James
100 cm; r.RayTracing 1, Radiosity/RadianceCache HWRT 1).

## 0. Who runs last

- Pad: C++ plugins first (file-name order), the Lua pack last (dossier 3b) `[inferred-static 2026-10-26]`.
- Pre-engine tick: the plugin's tick before the scripts' tick (note 18c, from measurements) `[inferred]`. The same
  order is assumed for the post-engine tick (the injector runs its plugin loader before its Lua loader) `[hypothesis]`.
- So in one frame: our pre-engine tick (ik solve + smoothing, roomscale, cutscreen, traversalview's tick) -> the
  pack's pre-engine tick (the cutscene override from the game's flag, SH2VR_CUT_OVER/FREEZE, face-to-camera snap,
  pushing/roomscale) -> the world tick -> our post-engine tick (crosshair, fade panel) -> **the pack's post-engine block
  (gun root placed, recenter_view, OverrideControlRotation) last of all**. Its control rotation is seen by the camera
  in the NEXT world tick (and by the camera manager's picture a tick after that, note 18c, n=5). Our view-offset hooks
  (cutscreen/realcam pre-view, twohand/rhbolt/torch/drawnpose post-view) run at render time and have the last word on
  each eye's place, but none of them undoes a yaw the pack put into the camera.

## 1. Ranked by how likely the wearer feels it

### 1. The every-tick recenter_view + View:OverrideControlRotation (main.lua 3796-3824): the turning model itself

What it does `[read]`: every post-engine tick, unless `ui.isViewLocked()`: reads the headset's raw yaw, calls the
injector's `recenter_view()`, and sets the game's control rotation to (stick turn - headset yaw) with the headset's
pitch and roll. So the head's yaw is handed INTO the game's camera every tick and the injector's own turn offset is
kept at about zero. The stick's smooth turn (180 deg/s) and the RB 180 are added here. This has been the baseline of
every wear since 2026-10-23, apart from b092-b096 `[inferred-static]`.

Against ours:
- **The move's-end stray frame [SH2-008]: the pack's block is a stronger suspect than input.lua's recenter.** During
  a vault or climb the pack's own cutscene state locks the view (section 2), so this block pauses and the head's yaw
  piles up in the injector's offset. The tick the lock lets go, this block does in ONE go: recenter now (offset to zero
  at once) + control rotation that the camera takes a tick later and the camera manager's picture a tick after that.
  For one or two frames the eye = the old camera with the head's turn removed = James's facing: exactly the stray frame
  `[hypothesis, strong: it matches the b091 measurements of note 18c without needing input.lua]`. b097's one-tick hold
  in input.lua cannot help if this block recentres in the same tick.
- **Every head turn in play** `[hypothesis]`: if the camera manager's picture really lags the control rotation by a
  tick (18c, n=5) while the recentre is immediate, the eye under-turns by one tick's head yaw while the head moves and
  catches up when it stops: a slight swim of the world on head turns, at the game's frame rate. A check needs no wear:
  in our post-view hook, log (eye yaw - stick yaw) against the headset's yaw per frame on the pretend headset with a
  head-yaw sweep: equal = no lag; behind by one frame's turn = this.
- traversalview.cpp's offset watch and glide read `get_rotation_offset`: in play the pack keeps it at ~0, so the
  watch only sees anything when the lock is on `[inferred-static]`.
- roomscale.cpp: no clash with this block (it toggles `VR_RoomscaleMovement`, see 5).
- Decoupled pitch: kept. The control rotation's pitch = the headset's pitch ("item indicators"), but with
  `VR_DecoupledPitch=true` the injector leaves camera pitch out of the eye, the stick's up/down is zeroed by both
  buttons.cpp and the pack. The rule holds `[inferred-static; that decoupled pitch also drops roll is reported, not read]`.
- cutfreeze/cutscreen eye hold and the 714 cm: **not this block.** The 714 cm is the cutscene moving James 7.3 m
  (camera manager moved, note 20b, n=3). During the hold the block is paused: SH2VR_FREEZE -> the pack's cutscene
  state from the first frozen frame -> view locked. What remains is ONE `recenter_view` at lock-on (ui.lua `updateUI`,
  "recenter the view so that we're facing the locked UI") plus cutscreen.cpp's own `recenter_view()` (cutscreen.cpp 70);
  with the offset kept at ~0 by this block, that is at most one tick of head turn `[inferred-static]`. The injector's
  `recenter_view` resets the turn only, not the place `[reported from UEVR source memory, not re-read]`.

Smallest stand-down: none is small; this IS the stick turn and the head-to-James turn. Two flags would make it
testable:
- `SH2VR_PORTED.turnhold`: on the first tick(s) after `ui.isViewLocked()` goes false, set the control rotation but skip
  `recenter_view` (b097's trick, moved to where it matters). Cheap, aimed at SH2-008.
- `SH2VR_PORTED.headturn`: the whole block stands down (A/B only: the injector then turns the eye by itself, but James
  stops facing the view and the stick turn is lost until a C++ stick turn exists).
Verdict: KEEP, add `turnhold` first.

### 2. The vault/climb as a cutscene (lower 0.2 s timer, 3880-3890) `[read]`

`isPawnTraversing` is true only for Vault (3) and Climb (4), not crawl or squeeze. On a change it calls
`uevrUtils.setIsInCutsceneOverride(true/false)`; ui.lua's "cutscene" game state (`data/ui_parameters.json`) then:
- `handsWhenInGameState 3` -> hands hidden -> the bridge sends `hidden=1` -> **ik.cpp 729 hides OUR VR arms** for the
  whole vault or climb, though traversalview's setting says the VR arms stay ("arms drawn") `[inferred-static]`.
  Squeezes and crawls keep the arms (not traversals by the pack's test): two rules for one kind of move.
- `inputWhenInGameState 3` -> input.lua off (its end-of-move recenter is b097's subject).
- `remapWhenInGameState 3` -> the pack's pad block skipped (stick X then reaches the game during the move).
- `lockedUIWhenInGameState 2` -> view locked: section 1 paused, one recenter at lock-on.
- `on_cutscene_change(true)` -> `pawnModule.hideArmsBones(false)`, `hideHead(false)` (neck bone shown),
  `melee.disable(true)`.
- Timing: up to 200 ms late on and off (a timer), and a later writer can flip it (the pre-engine tick writes the
  override on the game's flag changes, input-mode changes and pushing; the last writer wins).

Our cutscreen.cpp reads the GAME's flag (`SHCharacterStatics::IsCharacterInCutscene`), explicitly not the pack's wider
state (cutscreen.h); roomscale.cpp, firstperson.cpp and buttons.cpp read the game's flag too `[read]`. So the override
does not start our flat screen; cutscreen.cpp already undoes the pack's "UI follows the head" while flat (cutscreen.cpp
~370) `[read]`.

What the wearer sees: arms vanish in vaults and climbs (and come back up to 0.2 s late); the end-of-move view hand-back of
section 1. Smallest stand-down: `SH2VR_PORTED.traversalcut` around the timer's traversal part, BUT section 1's block
must then still pause during a move (else it turns James off the game's line, the b072/b073 wall-walk): gate it with the
same `isPawnTraversing` test. Verdict: ASK TEFA whether arms should show in vaults (the squeeze answer of b079 says
yes); then stand down with the gate.

### 3. The gun's root placed on the hand every post-engine tick (3784-3788) `[read]`

`attachments.getActiveAttachmentTransforms`: the gun MESH (a child of our arm's `hand_r_bn`, smooth.h) is where our
solve put it; the pack then moves the weapon ACTOR's root (with its fire point) to that place plus a base rotation and
the sights offset. This is what makes the game's own shot (fire.cpp's door B uses the weapon's own fire) leave from the
gun in the hand. It runs after our pre-engine solve and smoothing, so it follows the smoothed hand `[inferred-static]`.

Clash: twohand.cpp and rhbolt.cpp turn the gun at render time (post-view), after this; if the next tick's solve puts the
mesh back on the right hand before this block reads it, a two-handed shotgun or rifle fires along the ONE-hand line,
not along the barrel the eyes see `[hypothesis]`. Test without wear: two-handed shotgun at a wall, compare the impact with
the drawn barrel's line. Verdict: KEEP (standing it down = shots from the game's camera aim). PORT later into C++ (read
the twohand target before placing the root).

### 4. Praydog's camera-shake hooks (4133-4156) `[read]`

Live now: `LegacyCameraShake` `BlueprintUpdateCameraShake` and `ReceivePlayShake` get the native flag (0x400) and a
Lua hook. Note 20c built camshake.cpp precisely to avoid this (a forced-native BP function on a half-built object fits
an old crash, dossier 3 `[hypothesis]`). Ours already disables the shake modifier, so these add only risk.
Smallest stand-down: `SH2VR_PORTED.camshake` around both hooks and their reset at 4157+. Verdict: stand down.

### 5. on_level_change (4011-4021) and the start-up callbacks

- `hideHead(true)` (and `on_cutscene_change` -> `hideHead`, the create callback) with `hide_head` true: hides
  `neck_02_bn`; shadows.cpp unhides it whenever it finds it hidden (shadows.cpp ~144). A tug-of-war on one bone; at
  worst a frame of missing head shadow `[inferred-static]`. Stand-down: `hide_head` false in the saved file (no code).
- `regenerateHands(3)`: `ik.destroyAll()` does nothing under the port (no Lua rigs), but `hands.destroyHands()` ALWAYS
  fires its destroy callbacks (hands.lua 855-858) -> main.lua 753 detaches both grip attachments -> the gun and the
  flashlight model leave the hand until the 200 ms grip timer hangs them back, on every level change and once at start
  `[inferred-static]`. Mostly during a load. Keep (or skip `regenerateHands` under `SH2VR_PORTED.hands`).
- `delay(10000, fixRaytrace)`: inert while `enable_raytracing` is false AND `fix_no_raytracing_visual_glitches` is false.
  **Keep the fix FALSE**: with it true, the create callback and every level change switch ray tracing ON for 0.5 s,
  and the 5/10/20 s timer repeats it. With `enable_raytracing` false the create callback now calls
  `applyRaytracingMode(Off, true)`: it writes Raytracing Off into the game's profile and GameUserSettings and sets all
  five cvars to 0 (good; it also cures r.RayTracing 1 at the NEXT start, since that cvar is normally read-only once the
  renderer is up) `[read; the read-only part hypothesis]`. tuning.cpp needs nothing new.
- `centerOrbitCamera` (fix_orbit_camera_offset true): `SpringArm:SetCustomCameraData("CopilotCenteredOrbit")` after each
  level: moves the game's camera arm, which firstperson/traversalview (mode 1 glide) and cutfreeze's pin read
  `[inferred-static]`. Wearer effect unknown. ASK / measure the arm before and after a level change.
- `cleanup()` wipes the pack's `status` (cutscene state, the roomscale cache, the flashlight cache): harmless except as in 6.

### 6. Anything else

- **F2** (4029): moves James 1 m forward through anything. Stand down (`SH2VR_PORTED.f2`) or delete; our hotkey rule
  is the numpad.
- **Pushing toggles `VR_RoomscaleMovement`** (pre-engine tick, live part): it caches the value at push start and puts
  it back at push end; roomscale.cpp does the same on its own signals. Overlap order roomscale.cpp-off -> push start ->
  roomscale.cpp-on -> push end leaves roomscale OFF until the next push `[inferred-static, rare]`. Keep, note it.
- **The map item turns the pack's remaps off** (0.2 s timer, `remapEnabled` false): while the map is up the pack's pad
  block is skipped, so the right stick's X reaches the game (the game's own camera turn) instead of the pack's turn
  `[inferred-static]`. Low.
- **Sprint toggle written into the game's profile at every start** (`interaction_sprint_mode` 2 ->
  `SprintToggleable=true` + `SaveUserProfile`). Fine if buttons.cpp expects a toggle; ASK if hold is wanted.
- **Save-slot limit 200** at every level (`applySaveSlotLimit`): touches the save system the named-saves library uses.
  Keep, note it.
- **`uevr_ui_headLockedUI` true**: the 2D UI follows the head in play (previous report). ASK.
- Door push: already stood down by the coordinator (`SH2VR_PORTED.doorpush`).

## 2. Does SH2VR_PORTED reach main.lua?

Most likely YES; the "no shared globals" line in KNOWN.md / dossier 30 rests on a test that cannot show it:
- That test used the 2026-12-18 marker copy (`D:\SH2 builds\_backup-2026-12-18-0159-before-sh2vr-deploy\...\main.lua`).
  There the only statement between the last marker that arrived and the first that did not, apart from calls whose
  functions all exist, is b092's top-level `os.getenv("APPDATA")` (its line 3784), right BEFORE
  `function sh2vrViewTrace` (3785). If `os` is not opened in the injector's Lua, the script stopped there, the
  globals below were never set, and the bridge read nil for that reason alone `[inferred-static]`. ("`io.open` gives
  nothing" fits the same cause.)
- Against "not shared", from wear:
  - ik.lua (a required library) reads `SH2VR_PORTED.ik` and `SH2VR_IK_MESH_NAME` (set by sh2vr_ported.lua and
    sh2vr_bridge.lua). The gun hangs on OUR arm mesh's hand bone (smooth.h), and the gun smoothing was worn and
    measured (b023). That only happens if `ik.getCurrentMesh()` saw both globals `[inferred-static]`.
  - main.lua's pre-engine tick reads `SH2VR_FREEZE` (set by the bridge). b124 on the pretend headset showed no hands
    in the frozen pictures, n=3 (note 20b): the freeze reached the pack's cutscene state `[inferred from verified-live]`.
- So the reload / buttons / fire stand-downs most likely work.

**But if `os` really is missing, that matters now:** `os.clock()` sits in live code: main.lua 1097 (the double-tap
check, first thing in the mode-2 pad block, so the rest of that block — the pump/bolt trigger block — would fail every
poll), melee.lua (88-173), rifle_bolt.lua, rifle_reload.lua `[read]`.

**How to settle both in one go:**
- Live read, connector Lua:
  `return type(os), type(io), tostring(SH2VR_PORTED and SH2VR_PORTED.buttons), tostring(package.loaded["libs/configui"] ~= nil)`.
  The last value says the connector shares the scripts' state; if it is false, the first three prove nothing.
- Fail-safe, one line in main.lua's pre-engine tick, once (needs a deploy):
  `uevr.params.functions.dispatch_custom_event("sh2vr_say", "main.lua sees PORTED.buttons=" .. tostring(SH2VR_PORTED and SH2VR_PORTED.buttons) .. " os=" .. type(os))`.
  `lua: main.lua sees PORTED.buttons=true os=table` = all fine; `nil` = the stand-downs never worked; `os=nil` = the
  os.clock lines above are broken.
