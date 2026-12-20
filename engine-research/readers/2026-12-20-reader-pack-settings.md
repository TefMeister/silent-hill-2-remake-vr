# 2026-12-20 reader: the pack's settings menu, setting by setting [ID SH2-086]

Background reader for the /pd session. Nothing launched, nothing attached, nothing copied into the game or the profile.
Read: `scripts/main.lua`, `scripts/libs/configui.lua`, `libs/reticule.lua`, `libs/ui.lua`, `libs/config/ui_config.lua`,
`libs/config/reticule_config.lua`, `libs/collision.lua`, `libs/attachments.lua`, the four weapon scripts,
`sh2vr_bridge.lua`, `data/sh2_config.json` (repo AND the installed profile copy), the profile's `log.txt` of the
17:47 start, the game's `GameUserSettings.ini` (read only), the plugin sources. Notes 2026-12-18b, 2026-12-18c section 2,
2026-12-20c.

## 0. READ THIS FIRST: the "everything reads nil" premise looks wrong for today's install

1. **`libs/reticule.lua` DOES define the function.** `function M.registerCustomTargetCallback(callback)` is at line 1002
   of `scripts/libs/reticule.lua`, in the repo copy and in the installed copy (both unchanged since 2026-11-05; the
   installed libs and main.lua match the repo byte for byte) `[read]`. So the call at main.lua line 3762 is not a call
   of nil and is not what stops the script `[read]`.
2. **The marker test of 2026-12-18b was run on a different main.lua.** Its copy is kept:
   `D:\SH2 builds\_backup-2026-12-18-0159-before-sh2vr-deploy\files\scripts\main.lua`. In it the missing marker sits
   after b092's additions, which today's main.lua no longer has: a top-level `os.getenv("APPDATA")`, new global
   functions and a top-level `sh2vrViewTrace(...)` call (its lines 3783-3797), plus b090-b095 edits inside the
   post-engine block `[read]`. What stopped THAT copy is not settled (`os` missing from the injector's Lua is one
   candidate) `[hypothesis]`; it says nothing about today's copy.
3. **Three things in today's files say main.lua DOES reach `configui.create(configDefinition)`** `[inferred-static]`:
   - the installed `data/sh2_config.json` was rewritten at the 17:47 game start today, and differs from the repo copy in
     two values someone changed through the menu: `enable_raytracing` **true** (repo false) and
     `fix_no_raytracing_visual_glitches` false (repo true) `[read]`. Only configui writes that file, and only for a panel
     that `configui.create` made (the deploy does not copy it: `tools/build.sh` PATCHED list) `[read]`;
   - if the panel did not exist, the bridge's `configui.setValue("light_type", ...)` (sent once a second by torch.cpp)
     would land in the default panel and rewrite `config_default.json` within a second; that file is dated 2026-11-05
     `[read; inferred-static]`;
   - with `hands_type` nil the grip callback (main.lua 939-945) returns no hand part, so the pack would never hang the
     gun on any hand; twohand.cpp is written on the fact that the pack holds the gun on the right controller
     ("UEVR puts the gun back on the right hand by itself the next frame") `[read; inferred-static]`;
   - also matching: the game's `GameUserSettings.ini` holds `Raytracing=On` (written 17:48 today, and already in the
     2026-11-22 backup), and tuning.cpp's note "the game puts these back to 1 from its own Raytracing setting (the file
     rewrote itself to On at exit)" is exactly what `applyRaytracingMode(On, true)` does: it writes Raytracing On into
     the player profile and GameUserSettings and calls `SaveSettings()` `[read; inferred-static]`.
4. **One read settles it in seconds, game running** (connector Lua, read only):
   `local c=require("libs/configui"); return c.getPanelID("hands_type"), tostring(c.getValue("enable_raytracing"))`
   -> `sh2_config  true` = the whole lower section runs today; `config_default  nil` = the 18b stop is real.
   Or: does a "Silent Hill 2 Config" panel show in the injector's menu.

If 3 holds, the "dead section" of note 2026-12-18c is LIVE today, including: the pack's ray-tracing switch (with
`enable_raytracing` TRUE), the every-tick `recenter_view` + `OverrideControlRotation` turn, the pack's gun placement
each tick, the F2 debug key (moves James 1 m), Praydog's shake hooks (so camshake.cpp doubles them, harmless), the vault
counted as a cutscene, and **the pack's door push by hand** (collision.lua makes its hand colliders from
`collision_parameters.json`'s active profiles, so the contact callback can fire) **beside b127's doorpush.cpp: two
pushes on one door** `[inferred-static]`.

The table below therefore gives, for every setting, BOTH answers: what the code does with nil (the stop is real) and
with the saved value (the section runs).

## 1. How the lookup works `[read: configui.lua]`

`getValue(id)`: `itemMap[id]` names the panel; no entry -> the default panel `config_default`; the value is
`configValues[panel][id]`. `itemMap` is filled by `createPanel` (each layout id) and by `load` (EVERY key in the saved
file, so the 33 leftover keys below also become readable once `sh2_config` loads). `onCreate`/`onCreateOrUpdate`
callbacks fire in `load` for every loaded key, so a create runs every registered callback once with the saved value.
`setValue` on an unmapped id writes into `config_default` (no `itemMap` entry made, since that panel exists).
**No other panel defines any of main.lua's names** `[read]`: gunstock (made live at main.lua line 39), attachments,
remap, interaction, flicker_fixer and the dev panels use their own names; `uevr_ui_*` and `uevr_reticule_*` come from
`ui.getConfigurationWidgets` / `reticule.getConfigurationWidgets`, expanded INTO main.lua's own panel (line 568, 572)
and made nowhere else live; `uevr_input_config_*` belong to `libs/config/input_config.lua`, which nothing loads (the
input library reads `data/input_parameters.json` instead). `config_default.json` holds none of these names.

## 2. Counts

- **63 menu settings**: 54 in main.lua's own list + 6 `uevr_ui_*` + 3 more `uevr_reticule_*` from the libraries.
  (8 more ids are labels/groups: title, two groups, five "status" texts.) `[read]`
- **96 saved keys** = those 63 + **33 leftovers** of older versions (section 4).
- **Read by code that runs** (if the section runs, section 0): 43 settings do something; 20 are read but changeless
  (18 pistol numbers behind the C++ reload port, `snap_turn_angle` with snap off, `always_aim` with the button layer).
- **If the 18b stop were real**: main.lua's top part reads 19 names (all nil) and the shotgun/rifle scripts read 18 (all
  nil); everything else is never read.

## 3. The table

Saved = the INSTALLED profile copy (repo copy in brackets where it differs). Default = `initialValue` in main.lua.
"Live" = main.lua lines 1-3761 or a weapon script; "lower" = lines 3762-4182 (the disputed section). C++ = our plugin.
Verdict: KEEP-NIL (the nil behaviour is fine / ours already does it), KEEP-SAVED (needs the saved value), PORT, ASK TEFA.
RT = touches ray tracing.

### Control

| setting | saved | default | read where | nil does | saved does | C++ | verdict | RT |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| movement_type | 2 | 2 | lower 3803 (post-engine tick) | head's yaw used for the turn | the same (only 1 zeroes it) | traversalview.cpp, roomscale.cpp (the head hand-over) | KEEP-NIL; part of the turn decision below | no |
| handedness_type | 2 | 2 | live 790 (via 819/827 light, 3479 gestures); lower 3790 | right hand | right hand | all of ours assume right-handed | KEEP-NIL | no |
| hands_type | 3 | 1 | live 939-945 (grip callback, timer); lower 4014 + create callback 779 | no hand part: the pack hangs NO gun and NO flashlight on a hand | gun (and flashlight) hung on our IK arm (ik.getCurrentMesh -> the plugin's mesh) | hands.cpp reads the file itself (forearms only if 2); ik.cpp the arms; nothing of ours hangs the gun | KEEP-SAVED; PORT later: the gun's attach in C++, so this stops mattering | no |
| light_type | 1 (bridge sets 1/2 live) | 1 | live 810-824 (first flashlight find), 932 (grip callback); bridge setValue; lower onUpdate 4086 re-attaches | no pack placement; torch.cpp places the light anyway; model not hung on the hand | 1 head / 2 left hand, the pack sets the light's controller state | torch.cpp (also sets the same light's controller state, lines 49-69), holsters.cpp | KEEP (wired in b055); PORT later: torch.cpp already holds the code to do the placing alone | no |
| use_snap_turn | false | false | live 1021, 1069 (every pad poll); lower 3808 | smooth branch: right stick X past 4000 swallowed and stored; the turn is applied ONLY in the lower post-engine tick (180 deg/s) | identical to nil | buttons.cpp leaves stick X to the pack; nothing of ours turns | ASK TEFA (snap or smooth); PORT the turn with the head hand-over (note 18c row 3) | no |
| snap_turn_angle | 30 | 30 | live 1042/1048, only with snap on | never read | never read | none | KEEP-NIL (goes with use_snap_turn) | no |
| hide_head | true | false | live 766 via on_cutscene_change; lower create callback 775, level change 4015 | neck bone UNhidden | neck bone hidden in play, shown in cutscenes | shadows.cpp hides the head by material and UNHIDES `neck_02_bn` whenever it finds it hidden (shadows.cpp ~144) | KEEP-NIL: set false, ours does it; today two writers fight over that bone `[inferred-static]` | no |
| offhand_grip_weapon | true | true | live 935 (grip callback); lower 4020, 4092 | pack's off-hand gun grip (accessories) OFF | ON unless the flashlight is in hand | twohand.cpp, frontgrip.cpp (two hands on long guns) | ASK TEFA / check: two systems for the left hand on the gun; likely KEEP-NIL (false) | no |
| enable_raytracing | **TRUE** (repo false) | false | lower create callback 4062 -> applyRaytracingMode; fixRaytrace 4003 | never touched | writes Raytracing=On into the player profile and GameUserSettings + SaveSettings; RendererSettings RT on; sets r.RayTracing, r.Lumen.HardwareRayTracing, r.Lumen.Reflections.HardwareRayTracing, r.LumenScene.Radiosity.HardwareRayTracing, r.Lumen.RadianceCache.HardwareRayTracing to 1 | tuning.cpp / devcvars put back only the first two Lumen ones (log 17:47:45 "1 -> 0") | **MUST be false** (Tefa's rule); nothing to port | **YES** |
| fix_no_raytracing_visual_glitches | false (repo true) | true | lower create callback 4070, timer 4053, fixRaytrace 4003, 10 s after every level | nothing | true: RT on for 0.5 s at create, after each level and every N s | none | must be **false** whenever RT is false (true = RT flips on every 10-20 s) | **YES** |
| fix_visual_glitch_seconds | 10 | 20 | lower timer 4050 | 20 s | 10 s | none | KEEP-NIL (moot with the row above false) | YES |
| fix_orbit_camera_offset | true | false | lower level change 4017 -> centerOrbitCamera (SpringArm SetCustomCameraData "CopilotCenteredOrbit") | the game's own over-shoulder arm | arm centred behind James after each level | firstperson.cpp, realcam.cpp, traversalview.cpp | ASK / check live what the arm does to the eye point before deciding | no |
| camera_relative_rotation | 0.0 | 0 | live 1015 (pre-engine tick, every tick) | 0 | 0 | firstperson.cpp | KEEP-NIL (identical) | no |

### Interaction

| setting | saved | default | read where | nil does | saved does | C++ | verdict | RT |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| interaction_control_mode | 2 | 1 | live 3478, 3621 (pad callback); lower create callback 4081 | NEITHER block runs: no pump/bolt/empty-gun trigger block, no RB turn | the advanced block; with the button layer ported only the pump/bolt/empty-gun right-trigger block acts | buttons.cpp owns every button; the plugin's lowered trigger already waits on the bridge's gate | KEEP-SAVED for now; PORT the trigger block into buttons.cpp (it already has the gate), then nil is fine | no |
| interaction_sprint_mode | 2 | 2 | live 3483 (inside the block above, unused when ported); lower create callback 4077 -> setSprintToggleEnabled writes the game's player profile SprintToggleable=true and saves it | nothing | sprint made a toggle in the game's own profile at every start | buttons.cpp presses the sprint | ASK TEFA (toggle or hold); PORT = one profile write | no |
| always_aim | false | true | live 3584 (inside the block; result unused when buttons are ported) | changeless | changeless | buttons.cpp never asks for the aim stance; fire.cpp fires lowered | KEEP-NIL | no |

### Manual reload: pistol (all behind the C++ port: `SH2VR_PORTED.reload`)

| setting | saved | default | read where | nil / saved | C++ | verdict |
| --- | --- | --- | --- | --- | --- | --- |
| pistol_manual_reload | true | true | live 3661 every tick (an idle eject-clone tick); 2866, 3105, 3450, 3549 behind the port | the same both ways | reload.cpp, rack.cpp | KEEP-NIL |
| pistol_rack_thumbrest | true | true | 3341, 3397, 3406, behind the port | never reached | rack.cpp | KEEP-NIL |
| pistol_reload_mag_dist / _hip_dist / _slide_dist / _slide_travel | 18 / 18 / 22 / 12 | same | 3163-3166, behind the port | never reached | reload.cpp, rack.cpp (settings.h) | KEEP-NIL |
| pistol_hand_mag_x,y,z,pitch,yaw,roll | -2.5, -2.3, 5.0, -15, 25, 0 | 4, 1.5, -2, -15, 90, 0 | 1870-1875, behind the port | never reached | reload.cpp has its own | KEEP-NIL (Tefa-tuned numbers live only in this file; copy them if reload.cpp ever wants them) |
| pistol_slide_hand_x,y,z,pitch,yaw,roll | -7.4, 1.6, 4.0, 100, 0, 1 | 0, 0, 0, 0, 0, 90 | 2286-2293, behind the port | never reached | rack.cpp | KEEP-NIL (same note) |

### Manual reload: shotgun and rifle (the pack's Lua scripts, LIVE in every case)

| setting | saved | default | read where | nil does | saved does | C++ | verdict | RT |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| shotgun_manual_pump | true | true | shotgun_pump.lua 154, 1160 | on | on | the bridge's gate to the plugin's trigger | KEEP-NIL | no |
| shotgun_pump_grab_dist | **6.0** | 10.0 | shotgun_pump.lua 908 | the marker's distance, else 13.3 cm | 6 cm grab zone | none | ASK TEFA (6 cm is tight; a tuning or a slip?) | no |
| shotgun_manual_reload | true | true | shotgun_reload.lua 70, 762 (main 2872, 3560 unused) | on | on | none | KEEP-NIL | no |
| shotgun_reload_hip_dist | 18 | 18 | shotgun_reload.lua 659 | 18 | 18 | none | KEEP-NIL | no |
| shotgun_reload_dock_dist | 18 | 16 | shotgun_reload.lua 660 | 16 | 18 | none | KEEP either | no |
| rifle_manual_bolt | true | true | rifle_bolt.lua 143, 1121 | on | on | rhbolt.cpp unlocks the pack's bolt | KEEP-NIL | no |
| rifle_bolt_thumbrest | false | false | rifle_bolt.lua 1059 | off | off | none | KEEP-NIL | no |
| rifle_reload_bolt_dist | 15 | 16 | rifle_bolt.lua 823 | marker, else 16 | 15 | none | KEEP either | no |
| rifle_reload_bolt_travel | **7** | 10 | rifle_bolt.lua 878 | 10 cm pull | 7 cm pull | none | ASK TEFA (feel of the bolt) | no |
| rifle_bolt_hand_x,y,z,pitch,yaw,roll | 8.5, -0.2, -4.4, 0, 0, 90 | 0, 0, 0, 0, 0, 90 | rifle_bolt.lua 714-724, 1142 | hand on the bolt socket with no offset | the tuned palm-on-bolt offset | rhbolt.cpp (right hand) | KEEP-SAVED (someone tuned it) | no |
| rifle_manual_reload | true | true | rifle_reload.lua 81, 812 | on | on | none | KEEP-NIL | no |
| rifle_reload_hip_dist / _dock_dist | 18 / 18 | 18 / 18 | rifle_reload.lua 707-708 | 18 / 18 | 18 / 18 | none | KEEP-NIL | no |

### UI and reticle (the libraries' widgets inside main.lua's panel)

| setting | saved | default (library) | read where | nil (no panel) does | saved does | C++ | verdict | RT |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| uevr_ui_headLockedUI | **true** | false | ui.lua via ui_config's create callbacks | the game's 2D UI NOT head-locked | the 2D UI follows the head ("head-stuck") | fadepanel.cpp, cutscreen.cpp (our own screens) | ASK TEFA: his rule is "head-stuck things should become room screens" -> likely false, or PORT a room screen | no |
| uevr_ui_headLockedUIType / Position / Size / Shape | 1 / (0,0,2) / 2.0 / 1 | 1 / (0,0,2) / 2.0 / flat | same | same values | same values | | KEEP-NIL (only matter when locked) | no |
| uevr_ui_reduceMotionSickness | false | false | ui.lua | off | off | | KEEP-NIL | no |
| uevr_reticule_hide | **true** | false | reticule.lua | the pack's reticle (the game's crosshair widget, reticule_parameters.json) drawn | hidden | crosshair.cpp hides the game's crosshair for good | KEEP-SAVED (matches Tefa: no crosshair) | no |
| uevr_reticule_update_distance / update_scale / eye_dominance / eye_dominance_offset | 200 / 1.0 / 3 / 62.0 | 200 / 1.0 / 1 / 63 (menu), 0 (library) | reticule.lua | library values | saved values | | KEEP-NIL (moot while hidden) | no |

## 4. The 33 leftover keys (in the file, not in today's menu)

- `enable_spring_arm_lag`, `enable_spring_arm_rotationlag` (both false): read by the lower 0.2 s timer (3875-3876),
  written to the arm's lag flags; nil would write nil (no lag either way) `[inferred-static]`. KEEP-NIL.
- `rifle_shell_hand_x,y,z,pitch,yaw,roll` (4, 1.5, -2, 0, 90, 0): read by rifle_reload.lua 498-503 once the file is
  loaded; nil = the script's own 4, 1.5, -2, **-15**, 90, 0 (only the pitch differs). KEEP either.
- `light_shaft_location`, `light_shaft_rotation`: only in a commented-out line (main.lua 860). Inert.
- `bUseControllerRotationYaw`, `idle_animation`, `light_location`, `light_rotation`, `manual_rifle_*` (10), `root_offset`,
  `update_controller`, `update_pawn_root`, `update_spring_arm`, `use_move_hmd_to_pawn`, `uevr_input_config_*` (4): read by
  nothing that loads `[read: grep over scripts/]`. Inert.

Also read but defined nowhere and saved nowhere (so always the scripts' own constants): `shotgun_reload_hip_right/up/forward`,
`shotgun_reload_dock_down/back`, `shotgun_shell_hand_*`, `shotgun_shell_scale`, `rifle_reload_hip_right/up/forward`,
`rifle_reload_dock_down/back`, `rifle_shell_scale`.

## 5. The five that matter most for how it feels in VR

1. **enable_raytracing + fix_no_raytracing_visual_glitches**: installed TRUE/false. If the section runs (section 0), the
   pack switches ray tracing ON in the game's own settings at every start; ours turns back only two of five switches.
   Frame time and Tefa's rule. Set both false in the installed file (game closed, backed up) is the cheapest fix; ours
   needs nothing else. RT: yes.
2. **hands_type** (3): the gun (and the flashlight model) is in the hand only because of it; nil = no gun in the hand.
3. **use_snap_turn / movement_type**: the stick turn is the pack's, applied only in the disputed lower tick together
   with a `recenter_view` every tick: the whole turning model (18c row 3). Snap or smooth is Tefa's call.
4. **uevr_ui_headLockedUI** (true): menus and the 2D UI stuck to the head, against Tefa's room-screen rule.
5. **hide_head** (true) against shadows.cpp: two writers on the neck bone every tick; set false (ours does the head).
   Close runner-up: **interaction_control_mode** 2 (the shotgun pump / rifle bolt trigger block lives only there) and
   the shotgun's 6 cm pump grab.

## 6. Not done / open

- Whether main.lua runs to its end today is inferred from file dates and code, not seen: the one read in section 0.4
  settles it. If it runs, note 2026-12-18c section 2 and the "dead section" lines in 2026-12-20c section 2 need a
  correction note, and b127's doorpush.cpp pushes beside the pack's own door push.
- What stopped the 2026-12-18 marker copy is not found (b092's top-level `os.getenv` is the first suspect).
- Nothing changed anywhere; the installed `sh2_config.json` still has `enable_raytracing` true.
