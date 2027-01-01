# Silent Hill 2: the Timings tab: a shot's kick on the gun hand, FIRE held on a frame (b263, SH2-105 step 2)

2027-01-01, early afternoon. The EVP developer window, the PC to itself, the OpenXR Simulator with VR Bench's robot hands. Nobody wore anything.

## Why

The guns had no recoil at all in VR: the gun hangs on our own arm's hand bone, so the game's firing clip on the hidden body is never
seen. Tefa's order of work: grip zones, poses, then "animations and timings is 100% needed".

## What changed

- `fire.cpp` `shots_performed()`: the count kept by the hook on the weapon class's own `OnFirePerformed` (every real shot; the guns of
  ours are `WeaponPistol_BP_C` too, so the same hook). `evplink.cpp` tick: a new count = `Half::Shot(now)`.
- `evplink.cpp`: `CapTimings` always; `UseShotClock(true)`; `KickNow` -> `evpgame::gun_kick`.
- `evphand.cpp` `gun_kick`: the kick of this frame (cm back, cm up, degrees muzzle up) laid on the RIGHT hand's arm target:
  back along the gun's forward, up along its up, the turn about its left (`turn_ws` with minus the pitch). `ik.cpp` `kick_evp`: applied
  AFTER `smooth::apply` (a kick must not be smoothed away), last in the hand's target, before the solve. The gun follows: it hangs on
  the hand bone. `[which step runs last]` the kick is step 5 of 5 on the right hand's target (controller, two-hand turn, the rifle's
  lock, smoothing, kick); the arm solve reads it the same tick.
- The state's `rhand_off_cm`: the drawn gun hand from where its controller alone has it, left / up / forward cm in the gun's axes.
- `ik.cpp` is 872 lines now (soft budget 800, the board's "fix later" row stands: the next split of the arm code).
- Enhanced VR Presence: `tools/live_shot.py <game id> --shoot "<command>"`.

## Measured `[verified-live 2027-01-01, simulator, the handgun, n=2 runs]`

`live_shot.py silent-hill-2 --shoot "python dev-archive/tools/sim/press.py rt 0.2"`: 11 of 11.
- FIRE armed, the next shot HELD on frame 2: the words say 2.5 cm back, 0.6 up, 7.0 degrees; the drawn gun hand read from the arm:
  0.0 left / 0.6 up / -2.5 forward cm; the gun's forward in the room rose 7.0 degrees.
- The slider to frame 6: 1.25 cm back, the hand with it. LET GO: idle, the hand at its controller.
- An ordinary shot: the kick seen running (15 looks), the hand back 1.4 cm at the most in those looks, ended by itself.
- PLAY SLOW at 10 %: the frames ran at 0.11 of their pace.
`live_test.py silent-hill-2 --app`: 29 of 29 (the tabs now: zones, poses, holsters, timings, freeze, game).

## Not proven

- The revolver and the tommy gun: both empty in the armory save (the log: "click ... is empty"), so no shot came. Same hook, same code
  path; not fired. The shotgun, rifle and sawn-off: not tried (each needs its pump / bolt / lever between the test's shots).
- How the kick FEELS and looks: the built-in is Village's pistol kick; a key set per gun is Tefa's, in the app's Timings tab
  (`kick.json` in the game's `evp` folder, by gun number 1 to 6).
- While the left hand is on the gun (two-handed) the kick moves the right hand only; the left stays on its hold, which rides the gun.
- `SetSlideFrames` is not told: the shot's length is the keys' own (20 frames at the least).

## Next

The app's hold on the rifle's bolt (lock the rifle in the left hand first, as rhbolt.cpp does); the app's pull of a part; the tommy
gun's bolt and the sawn-off's lever told to the half as the game's own docks; a way to load a gun of ours in the armory save for tests.
