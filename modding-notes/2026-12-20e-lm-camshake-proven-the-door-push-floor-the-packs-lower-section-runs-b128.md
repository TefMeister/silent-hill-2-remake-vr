# 2026-12-20e (/lm, Opus, pretend headset + VR Bench): camera shake off proven, the door's push floor, the pad run, and the pack's "dead" section RUNS; b128

Recon: `dev-archive/recon/2026-12-20d-b127-pad-door/` (doors.py, leaf.py, hand.py, sweep.py, force.py, padrun.py and its
output). Game started on the pretend headset with VR Bench, `town-start-big-map`, closed by its console quit; saves put back
by hash; VR Bench off. Reader files: `engine-research/inbox/2026-12-20-reader-pack-settings.md`,
`...-reader-live-section-clashes.md`.

## 1. Camera shake off [SH2-067] `[verified-live 2026-12-20, n=1 per camera manager]`
`camshake: ... CameraModifier_CameraShake ... disabled: before ON, after off` for the menu's and the play camera manager.
No shaking event was produced to look at; the lever is in place.

## 2. The door push [SH2-085]
- b127 live: `leaves: 0 near James (of 4 door movement parts; 0 without a leaf found)`: ManagedDoorMesh pairs every part
  with its leaf `[verified-live]`; GetLocalBounds answers (96 x 12 x 228 cm).
- The robot's right hand swept 50 cm through the flower shop's right leaf: `right hand on ...RightDoor (moved by
  ...RightDoorMovement)`, 20 ticks, force sum 139: **the touched leaf, found right; the door did not move** (angle 0 -> 0).
- Why, by calling the door's own `AddPhysicForce` through the connector `[measured, n=1 each]`: 2 and 5 a call move nothing;
  6 x 20 swung a closed leaf to 57 degrees, 10 x 30 to 88 in 0.2 s; negative closes it. The pack's 0.1 x hand speed stays
  under that floor for any normal push.
- **b128**: force = 6 + 0.03 per cm/s along the swing, at most 12; a hand slower than 15 cm/s along the swing pushes
  nothing; `sh2vr_doorpush.txt` ("min per_cm_s max") retunes it live. Not run.

## 3. The pad box run [SH2-062] `[measured, n=1 run]`
32 connector stick commands over 32 minutes (the first 7 minutes were with the game still paused after the load: my
unpause step failed silently, so about 25 minutes count): **no box, and no `padhold` line: the slot never answered
"not connected", so the hold never had to act**. On 2026-12-11 (b087) the same commands raised the box about once each.
So the box stayed away for a reason that is not ours (VR Bench was on this time; the pack's live code; something else):
not proof of the cure. Next: a run without VR Bench, and a lapse forced on purpose if one can be made.

## 4. The pack's lower section RUNS today: corrections `[verified-live 2026-12-20, n=1: its F2 key moved James 100 cm]`
- The 2026-12-18b finding (main.lua stops at `reticule.registerCustomTargetCallback`) was true for THAT night's copy only;
  `libs/reticule.lua` has the function (line 1002) and today's main.lua runs to the end (the reader, read; F2 live).
  **So note 2026-12-18c section 2 and note 2026-12-20c sections 2-3 ("dead section", "never ran") are WRONG for current
  builds**, and the dossier correction of 2026-12-20 ("the shake hooks have never been installed") is wrong too: they
  are installed. F-479 / SH2-067's premise is gone.
- Live consequences: the pack's own door push ran beside ours (b128 stands it down: `SH2VR_PORTED.doorpush`); Praydog's
  shake hooks run (camshake.cpp does the same job; their forced-native flag stays a `[hypothesis]` crash risk); the pack
  applies its config menu, whose installed copy had **`enable_raytracing` TRUE** (the repo's copy false): live
  `r.RayTracing 1`, `r.LumenScene.Radiosity.HardwareRayTracing 1`, `r.Lumen.RadianceCache.HardwareRayTracing 1` (with
  `r.Lumen.HardwareRayTracing 0`). That is also who wrote `Raytracing=On` into the game's settings at every exit (KNOWN.md
  2026-11-22 blamed the game). **Set false in the installed file** (Tefa's RT-off rule; backup on D:). Next start: all five
  should read 0 (r.RayTracing perhaps only at the start after).
- The reader's ranked clashes (the inbox file): the pack's every-tick recentre + control rotation is the turning model and a
  strong new suspect for SH2-008's stray vault frame; the vault counted as a cutscene hides our VR arms in vaults (ask
  Tefa); `hide_head` fights shadows.cpp; F2 should go.
- b128 adds one line to main.lua's tick that says, once, whether `SH2VR_PORTED` and `os` reach the pack's callbacks
  (`lua: main.lua sees PORTED.buttons=...`).

## 5. The flat-shot flash at a cutscene's end [SH2-078], b128
The injector's panel is shrunk to a dot (UI_Size 0.05) before the flat screen goes off, its place restored, and its size
given back 150 ms later. Not run.

## 6. Also this session
Tefa's mirror report (left eye warped) added to SH2-010. The Oblivion Remastered performance fix read: note 2026-12-20d.
