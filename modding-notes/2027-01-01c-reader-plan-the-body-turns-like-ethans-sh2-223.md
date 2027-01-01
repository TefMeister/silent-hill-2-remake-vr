# Reader's hand-back: SH2-223, James's body turns like Ethan's (read 2027-01-01, no game running)

From: the background reader of the live session. Nothing was launched, built, deployed or edited. Everything below was
read in files of `~/github-backups/silent-hill-2-remake-vr` (pack scripts under
`mod/UnrealVRMod/SHProto-Win64-Shipping/`, plugin under `dev-archive/native/`), the Village repo
(`~/github-backups/visceral-re8-vr/dev-archive/rebuild2/native/src/bodyturn.cpp`, `bodyturn.h`) and
`~/github-backups/ai-game-control-profiles/routes/silent-hill-2/KNOWN.md`.
Tags: `[inferred-static]` = read in code, `[reported]` = a note says so, `[hypothesis]` = a guess.

## 0. The three things the main session should know first

1. **The snap is not the only thing that glues the body to the head. There are TWO writers.** `[inferred-static]`
   - `main.lua:1020-1033` `applyFaceAwayFromCamera`, called from the pack's pre-engine tick (`main.lua:3701-3703`).
   - The pack's input library, `scripts/libs/input.lua`, in its "pawn rotation mode". The saved settings
     (`data/input_parameters.json`) say `pawnRotationMode: 4` = LOCKED (`libs/enums/input.lua:25`),
     `pawnRotationLockedSmoothTime: 0.0`, `pawnRotationModeDisableRotation: true`,
     `optimizeBodyRotationCalculations: false`. With these, `updateBodyYaw` (`input.lua:1077-1166`) sets
     `bodyRotationOffset = head yaw - decoupledYaw` with no smoothing and writes
     `rootComponent:K2_SetWorldRotation(0, head yaw, 0)` whenever it changed. It runs in the library's own pre-engine
     tick (`input.lua:1390`) AND again in `on_early_calculate_stereo_view_offset` for BOTH eyes (`input.lua:1424-1425`),
     which is after the tick: **it is the last writer of every frame.** The head yaw it uses is the finished view's yaw
     of the frame before (`currentHeadRotator`, filled in `on_post_calculate_stereo_view_offset`, `input.lua:1516-1525`).
   - So taking out `applyFaceAwayFromCamera` alone changes nothing to the eye: the library turns the capsule to the
     head at view time anyway. Both must stand down together.
2. **Village does NOT snap the body while walking.** `[inferred-static, bodyturn.cpp / bodyturn.h of rebuild 2]` There
   the dead zone holds while walking too (Tefa 2026-11-26, in `bodyturn.h`: "i should be able to walk and look around
   without the body turning at all, then at an angle ... walking forward must follow hmd direction not where the body is
   facing"), and the left stick is turned by (head - body) so the walk goes where the head looks. The board's "walking
   follows the head" means the walk's DIRECTION. The plan below still starts with "stick pushed = body on the head at
   once" because that is exactly today's behaviour while walking and so the smallest safe step; the Village-like walk
   is stage 2 and needs one thing measured first (section 4, R1).
3. **Village carries a stick turn over to the body whole** (`bodyturn.cpp:131-138`: `base` = the view's yaw with the
   headset's own turn taken out; a change of `base` is added to the body). Without that, every right-stick turn would
   look like a head turn and the body would chase it with the lag.

## 1. What `applyFaceAwayFromCamera` does `[inferred-static]`

- Reads: `currentPawn.View:GetViewRotation()` (the game's own view part on James) and the pack setting
  `camera_relative_rotation` (0.0 in `data/sh2_config.json`).
- Writes: `currentPawn.Movement:RotationSnapAbsoluteStatic(rotator(0, view yaw + offset, 0), 0.0, currentPawn, nil)`:
  the game's own "snap James to this direction" on his movement part, second number 0.0. It does not touch the control
  rotation, a mesh or the camera. What the function does inside the game (actor rotation at once, or a turn the game
  plays) was not read `[hypothesis: at once, the 0.0 looks like a duration]`.
- When: every pre-engine tick, unless `ui.isInputDisabled()` or a traversal is playing
  (`Traversal.CurrentlyPlayingTraversal`; b073, so a vault keeps the game's own line).
- What the view yaw is: the pack's post-engine tick (`main.lua:3815-3870`) calls `recenter_view()` every tick (so the
  injector adds no yaw of its own) and gives the game `View:OverrideControlRotation(pitch, turnStep - hmdYaw, roll)`.
  `turnStep` is the right stick's running sum (smooth turn, or snap turn; `use_snap_turn` is false in the saved config).
  So the game's control direction IS the head's world direction, one tick late, and the snap puts James on it.
- After a cutscene or a load the same block starts `turnStep` from `currentPawn:K2_GetActorRotation()` (b216, SH2-197,
  SH2-200): "the game left James at yaw ...: the game's is kept".

## 2. Who else reads James's facing, and what a body up to 25 degrees behind does to it

| Place | Uses the facing for | With a lagging body |
| --- | --- | --- |
| `input.lua` LOCKED mode (above) | writes it (to the head) | BREAKS the feature unless overridden: last writer `[inferred-static]` |
| `main.lua:3855-3863` re-base after cutscene / load | reads James's yaw once, to aim the view where the game left him | does not matter IF the new rule starts from James's own yaw and writes nothing in that first tick `[inferred-static]` |
| Walking, left stick | the game's own movement, relative to the control direction (= the head) `[hypothesis]`; BUT `roomscale.h` says "this game walks by root motion" `[reported, measured 2026-11-13]`, and a root-motion walk goes along the BODY unless the game turns him first | unknown: could walk up to 25 degrees off the head for the first steps. Stage 1 avoids it (stick pushed = on the head at once). R1 |
| `headwalk.cpp` (our roomscale walk) | nothing: it moves James along the head's measured offset (`g_w`), swept, and never asks which way he faces | does not matter `[inferred-static]` |
| `wallfade` (inside `headwalk.cpp:68-88`) | nothing: the sight line runs along the head's offset from James's spot | does not matter `[inferred-static]` |
| `viewease.cpp` | nothing: only the eye's place | does not matter `[inferred-static]` |
| `holsters.cpp` | nothing: the five spots are measured from the HEADSET, turned with the head's yaw only (`holsters.cpp:4-5`, `:132`) | works as today; the drawn hip is then up to 25 degrees (about 15 cm at the back spots) away from the spot. A design question for later, not a fault |
| `armanchor.cpp` / `arms.cpp` | with `headanchor` in `sh2vr_arms.txt`: the arm copy is squared to the headset each tick. Without the file (the default, "all off without the file" `[reported, note 2026-12-22c]`) the shoulders ride the capsule | default: the shoulders stay with the body while the head turns, as real shoulders do; the hands stay on the controllers (the solve's targets), reach changes by up to about 8 cm `[inferred-static + arithmetic]`. Likely better; measure the "hand bone off its target" line |
| `input.lua:1247-1300` mesh offset | the body mesh is pushed back 20 cm (`headOffset.X = 20`) along the CAPSULE's forward | at 25 degrees the neck sits about 8 cm to the side of the head's back line: look for the collar or jacket in the picture when looking down. KNOWN: with the view turned by the dev helper "his jacket hangs in the picture" `[reported]` |
| Gun: `main.lua:3808-3813` | nothing: the weapon's root is put on the hand every post tick; the crosshair comes from the weapon (`main.lua:3782-3795`) | should not matter; whether the game's bullet asks James's facing was not read `[hypothesis: no]`. Measure one shot |
| Aim stance (LT) | the game's own; it may turn James to the control direction itself `[hypothesis]` | unknown, measure |
| `melee.lua` | nothing of the facing in the script: it plays the montage on `pawn.Mesh` and fires the game's own trace notify (root motion translation off) | the swing's picture is on the lagging body; the hit most likely follows the weapon in the hand `[hypothesis]`. Measure one hit |
| Interaction, vaults | the game's own. KNOWN line 672: a vault "needs him square to the obstacle"; line 999: the head was turned to face the window, then E, 5 of 5 `[reported]` | RISK: looking at a window 20 degrees off the body and pressing interact may not start. Cure ready: a press of interact counts as "follow at once" for a moment (R2) |
| `doorpush.cpp`, `weaponline.h` | nothing: controller and weapon points against the door leaf | does not matter `[inferred-static]` |
| `newgun*.cpp`, `torch.cpp` | hand and head only (the `yaw` words there are part or hand angles) | does not matter `[inferred-static]` |
| `flyhold.cpp:41`, `traversalview.cpp:264`, `places.cpp:95`, `firstperson.cpp:137` | log lines, the dev "here" command, the kept pose while the app's camera flies | do not matter; the rule must stand down while `flyhold` holds |
| `sh2vr_bridge.lua:135-153` (`sh2vr_turn`, dev helper) | sets actor, control and root rotation | the rule must take a jump of James's yaw it did not make as the new body direction |

Not found reading the facing at all: `doorpush.cpp`, `wallfade.cpp`, `viewease.cpp`, `roomscale.cpp`, `headwalk.cpp`,
`leanrule.h` (grep for actor / control rotation calls: no hits).

## 3. Settings that touch this `[inferred-static]`

- Pack, `data/input_parameters.json`: `pawnRotationMode 4` (LOCKED) with smooth time 0.0 = the second writer;
  `pawnRotationModeDisableRotation true` = the library does not turn the VIEW and ignores the right stick (main.lua
  does both itself); `pawnPositionMode 1` = NONE (the library's own roomscale is off); `aimMethod 1` = UEVR.
  The library also has modes 5 SIMPLE and 6 ADVANCED (`libs/body_yaw.lua`: a 50 degree dead zone, then a turn whose
  speed grows with the head's speed). They are the pack author's own "body turns late" and would be a two-line try, but
  main.lua's snap overrides them in the tick, they have no named lag, no "stick pushed" rule and no test: not advised.
  `input.setOverridePawnRotationMode(input.PawnRotationMode.NONE)` switches the library's writer off without touching
  the saved file.
- Pack, `data/sh2_config.json`: `movement_type 2` ("Follows Head"; 1 = "Game (no roomscale)" sets the head's yaw to 0
  in the control direction), `use_snap_turn false`, `camera_relative_rotation 0.0` (added to the snap's yaw).
- Profile `config.txt`: `VR_AimMethod=0`, `VR_MovementOrientation=0`, `VR_DecoupledPitch=true`, `VR_SnapTurn=false`,
  `VR_RoomscaleMovement=true` in the file but decided at every look by `roomscale.cpp` and kept off since b241
  (`headwalk.cpp`) `[reported, note 2027-01-01]`. None of them turns the body. `VR_DecoupledPitch` is why only the yaw
  matters here.

## 4. The plan: smallest safe build

**Where.** The rule as pure numbers in a new header `dev-archive/native/src/turnrule.h` with
`tests/turnrule_test.cpp` (same shape as `leanrule.h` / `leanrule_test.cpp`: a `Numbers` struct, a `State` struct, one
`step` function, a little world in the test, `check(...)` lines; `tests/run.sh turnrule` runs it alone). The game side in
a new `bodyturn.cpp` / `bodyturn.h`, ticked right after `roomscale::tick` (which runs `headwalk::tick`) and before
`arms::tick` / `ik::tick`, so the shoulders of the same tick come from the turned body.

**The named numbers** (one table, `settings_play.h`, `BODYTURN_NUMBERS`):

| Name | Value | From |
| --- | --- | --- |
| `free_deg` | 25.0 | Village, worn: "this is really good now" |
| `lag_s` | 0.18 | Village, worn: "that is great" |
| `settle_deg` | 1.0 | Village `SETTLE_DEG` |
| `min_rate_deg_s` | 25.0 | Village `MIN_RATE_DEG_S` (a turn never crawls) |
| `stick_at` | 0.2 | the profile's `VR_JoystickDeadzone`: left stick past this = walking |
| `follow_after_press_s` | 0.0 | R2's cure, off until a measurement asks for it |

**The rule** (Village's own step, `bodyturn.cpp:140-149`, plus the stick):
- first frame, or after any stand-down: body = James's own yaw as the game has it, nothing written;
- a change of the view's yaw that the headset did not make (the right stick, a re-base) is added to the body whole;
- left stick pushed: body = head, a running turn ends;
- else, head within `free_deg` of the body and no turn running: the body stays;
- past it a turn starts and runs until within `settle_deg`: each frame the step is
  `min(|off|, max(|off| * (1 - exp(-dt / lag_s)), min_rate_deg_s * dt))`.
  From 30 degrees that is on the head in about half a second.

**What replaces the per-tick snap.** The plugin writes James's yaw itself, once a tick, and only when the rule's yaw
differs from his: the same game call the pack uses (`Movement` part, `RotationSnapAbsoluteStatic`, yaw, 0.0, James,
none); if `ue::call` cannot make that call, `K2_SetActorRotation`. Each start and end of a turn logs head, body and
James's yaw read back.
- The head's world yaw: the `rotation` handed to `on_post_calculate_stereo_view_offset`, eye 0 (the very number the
  library's LOCKED mode uses).
- The headset's own yaw: `API::VR::get_pose(hmd)`; `base = head world yaw -/+ that`. The sign is NOT known from reading
  (the simulator counts + = left in radians, the engine + = right): the first run decides it (M5), one named constant.
- The gate stays the pack's: main.lua keeps its line `if not ui.isInputDisabled() and no traversal` and, while the plugin
  has taken the turn over, sends the plugin `sh2vr_bodygate` "1" / "0" on a change and once a second instead of
  snapping. The plugin turns James only with the gate at 1, its own "James is the player's" (`roomscale.cpp`, what
  `headwalk::tick` gets as `may_walk`) and `flyhold` not holding.
- The pack stands down by a RUN-TIME word, not the build's PORTED list: the plugin sends `sh2vr_bodyturn` "1" / "0" (on
  a change and every second, like `sh2vr_newgun`); `sh2vr_bridge.lua` keeps `SH2VR_BODYTURN`. With it true: main.lua
  skips `applyFaceAwayFromCamera`, and `input.setOverridePawnRotationMode(NONE)` is set; with it false both are exactly
  as today (`setOverridePawnRotationMode(nil)`).

**Off switch:** `sh2vr_nobodyturn.txt` in the profile (looked for once a second, like `sh2vr_noroomscale.txt`): the
plugin sends "0" and does nothing, the pack snaps as before. Off is then today's code path, not a copy of it.

**Which step runs last:** today the library's write at view time. With the override it is the plugin's write in the
pre-engine tick, then the game's own tick (which may turn him while he walks: that is why stage 1 keeps him on the head
then). Proof built in: the turn's log line carries James's yaw read back in the NEXT tick; if it is the head's and not
the rule's, something still writes after us.

**Stage 2, only after Tefa has worn stage 1:** the dead zone while walking too (Village's real shape), which needs the
walk to go where the head looks with the body off it (R1), and the question whether the holster spots should ride the
body now.

### Risks

- R1 the walk's direction with the body off the head (root motion). Stage 1 sidesteps it; stage 2 must measure it.
- R2 interaction and vault starts may want James square. Measured in M6; cure = `follow_after_press_s`.
- R3 a third writer nobody read (the game's own aim stance, quick turn on RB, a grab). M8 / M9 and the read-back line.
- R4 the collar, jacket or a shoulder in the picture at 15 to 25 degrees, looking down. M10.
- R5 the sign of `base` wrong: a stick turn would then count double or as a head turn. M5 shows it at once.
- R6 the gate: the plugin turning James where the pack would not (inventory, a memo, a puzzle view). The pack's own
  gate word covers it; a script reset forgets it, hence the once-a-second repeat.
- R7 KNOWN disagrees with itself about today's behaviour on the pretend headset (line 425 and 998: the head's yaw turns
  James; line 455 and 672: it does not). So M0 first, on the build as installed.
- R8 cost: one event a second, two game calls a tick at most. Read the `selfprof` line.

### What to measure on the pretend headset (head yaw by `head_pose_command.json`, radians, + = left)

- M0 (before the build) head 0 to 20 degrees: does James's yaw follow today? Which writer: once with the library's mode
  overridden by hand.
- M1 head to 20: James's yaw unchanged (within 0.5). Back to 0: unchanged.
- M2 head to 30 in one go: James on the head within about 0.6 s, no overshoot, one "turn started" and one "ended" line.
- M3 head 30 to -30: one turn, the short way round.
- M4 head at 20, VR Bench's left stick forward: James's yaw = head in the next tick; his track runs along the head's
  direction (two positions).
- M5 head still, right stick held for 90 degrees: head minus body stays under 2 degrees the whole time (the sign of `base`).
- M6 the EastCity_13 window vault (`tools/sim/vaulttrace.py`) with the head 20 degrees off the body at the press: does it
  start, 5 tries; after it the body is on the game's line and the view does not jump (`sh2vr_viewtrace.txt`).
- M7 a load and a cutscene end: the pack's line "the game left James at yaw X ...: the game's is kept" reads as before
  and James's yaw is X after it.
- M8 one handgun shot with the body 20 degrees off: the hit is where the gun points. Then LT held: does James's yaw move?
- M9 one melee hit on the mannequin with the body 20 degrees off: `OnMeleeTraceSuccess` comes.
- M10 pictures at head 0, 15, 25, looking 30 degrees down: no collar, no jacket edge new in the picture.
- M11 the arms report line ("the hand bone off its target by mean ..., most ...") at head 0 and 25, robot hands forward.
- M12 `sh2vr_nobodyturn.txt` present: M1 shows today's behaviour again within 1 s.
- M13 the new module's line in the cost log.

What a person must judge afterwards (Tefa, headset): whether 25 / 0.18 feel like Village here, and whether the missing
stepping feet are noticed (this build turns the whole body smoothly; James's own turn-on-the-spot steps were not looked for).

## 5. Already decided or said, from the notes `[reported]`

- Note `2026-12-31c` (lines 316-318, 339-341): Tefa's words as on the board; "ideas, not built"; the snap named as the cause.
- Note `2027-01-01` section 1, last line: "The body turning in small steps (SH2-223) did not fall out of this: its own row."
  The free lean there is 25 cm, our own walk never asks the facing.
- Note `2027-01-01b`: nothing on the body's turn.
- KNOWN.md "turn" lines that matter: 425, 455, 672, 998 (R7); 781 (jacket in the picture with the view turned); 776
  (the head's yaw is radians, + = left); 999 (the vault by script, head turned to the window first).
