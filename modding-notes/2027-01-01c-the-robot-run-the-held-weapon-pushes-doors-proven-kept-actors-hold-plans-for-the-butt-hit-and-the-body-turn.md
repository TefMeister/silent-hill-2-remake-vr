# 2027-01-01c: the robot run: the held weapon pushes doors (proven), kept actors hold over a load; plans for the butt hit and the body turn

The third unattended `/lm` window of the night (Tefa: "headset needs rest ... pc is all yours"), pretend headset with VR
Bench's robot hands, 05:40 to about 06:05. One start of b253 (05:42 to 05:53, 650 s), save
`mannequin-killed-gun-and-drink-taken` through `saveswap.py`; Tefa's 14 saves put back by hash; closed by the game's own quit.
Nothing here has been worn by a person. **b253 stays installed; no new build.** The run's own log lines:
`dev-archive/recon/2027-01-01c-weapon-door/log-lines-b253.txt`.

## 1. SH2-233, the held weapon pushes doors: PROVEN on the pretend headset `[verified-live 2027-01-01, n=1 run, robot hands]`

**The test door stands side-on, not face-on.** `SingleDoor_Mist_BP_C_0`: the leaf's hinge is at -11902 39461, its handles at
-11997 39461: the leaf runs along world X, its faces look along world Y. The spot the second window wrote down (-11992 39462,
"90 cm in front of it") stands IN the leaf's line at its handle end: nothing can be pushed from there, and James standing
there blocks the swing (a force of -10 x 25 through the connector moved nothing, +10 x 25 swung it to 90). `[measured]`
The right spots: **-11950 39391 113** (70 cm south of the leaf's middle) or **-11950 39531 113** (north). James faces world +X
there, the room's +x (right) is world +Y: the hand pushes SIDEWAYS. The door swings both ways (to -43 from the south, +24 from
the north), and from about 20 to 40 degrees it sometimes stays open, sometimes falls shut by itself.

**What was done and read** (steps files in `recon/2027-01-01c-weapon-door/`, played by `tools/sim/robot.py`; the door's angle
read five times a second by the new `tools/sim/doorangle.py`):

| What | Hand | Result |
| --- | --- | --- |
| revolver drawn, from the south, the hand glides 50 cm right in 2.5 s (20 cm/s) through the leaf | goes through | "right hand on", "the weapon's middle on" (5 ticks, force sum -34.5), "the weapon's tip on" (10 ticks, -30.5): the door 0 -> -43 degrees, then shut again |
| plank drawn, from the south, the hand glides 40 cm in 2 s and STOPS 30 cm short of the leaf | never reaches it | "the weapon's tip on ... left after 9 tick(s): door angle 23.7 -> 19.3, force sum -61.3"; the door went on to 3 degrees: the tip alone pushed it |
| the plank the same way in 0.1 s (400 cm/s) | never reaches it | no push line, the door stayed at 3.0 degrees; the game's melee ran instead (4 more of its sounds refused by `meleesound`) |

**The numbers judged** (the row asked): "the ball around it": revolver (the game's pistol behind it) 11 cm, sawn-off 37 cm,
plank 35 cm. Sane: no blown-up ball, `weaponline.h`'s `reach_of_radius` 0.9 and the 110 cm cap stay as they are. `[measured]`

**One wrong number, in the log line only:** "its middle N cm from the right hand" read 69, 98, 53 and 29 cm. It is taken in
the first frame of the draw, when the weapon has not yet been carried to the hand (the hand is at the holster spot, the pack
puts the gun on the arm about 110 to 210 ms later: `newgun: ... shown 112 ms after the draw`). A few seconds later the
connector read the held pistol's mesh 26 cm from James's middle, at the hand. The points themselves are worked out every
frame and were right (the touches above). Left as a small `[PD]` note on the row: say that line half a second after the draw.
The first frames after a draw also count as "a swing" (the points jump): 13 and 22 "frame(s) of a swing" in the put-away
lines of slow glides are that, not a fault.

**Not seen, left for Tefa** (the row is `[VR USER]` now): how it feels; a long gun's butt point (the sawn-off showed "middle
and tip" only: held near its middle, no butt 12 cm behind the hand); a double door; a locked door.

## 2. SH2-204 (F-796), kept actors by name: HOLDS over a load `[verified-live 2027-01-01, n=1 run]`

In the same run: the revolver drawn and put away, the sawn-off drawn and put away, the plank drawn and put away, the revolver
drawn again; then the game saved and loaded itself with the revolver in hand (`ReloadGame` on the game instance, the 8-second
load of KNOWN.md; load screen 10.4 s, the light refreshed 2.8 s later). After it: the arm rig is a NEW actor
(`Actor_2147437206`, before `Actor_2147474870`), the revolver and the sawn-off were each drawn and put away again ("the actor
kept from before, the parts kept", 0.2 ms), the plank too. `grep -a "modewatch: \(THE\|REFUSED\)"`: 0 lines; `tickguard:`
0 lines; the game stayed up to its own quit. F-796 is marked fixed; the row is off the board.
Not covered: a death, a cutscene after a load, more than one load in a row. Tefa's own play answers those.

## 3. SH2-234, the stock or butt hits too: read, NOT built `[verified-live for the class facts; the plan is a hypothesis]`

- The game's melee hit is the native notify `AnimNotify_MeleeAttackCheck` (`/Script/SHProto`, parent `AnimNotify`, NO
  reflected fields: 56 bytes, nothing to set). What it traces is decided inside the game's own code from the equipped
  MELEE weapon: the pack (`melee.lua` 252 to 375) only calls it when `GetEquippedWeapon()` is a `SHItemWeaponMelee`, after
  writing the damage type into that weapon at a fixed offset (0x6D8, a field only a melee weapon has).
- `SHItemWeaponMelee` has no trace shape to read either: its own fields are two attack tables
  (`WoodenPlankMeleeAttacks_DT_v2`, 16 rows; a row holds only slide and camera data: `DesiredDistanceFromEnemy 100`,
  `MaxSlideDistance 500`, durations), `GroundAttackMaxViewPitch`, `LightEffect`. The shape lives in native code.
- Both weapon kinds share, from `SHItemWeapon`: `DamageRange`, `TraceHitFXMappings`, `TraceHitFXSpawnerClass`,
  `HitFXSpawnerAkAudioEvent`, `HitNoiseConfig`: the impact picture and sound of a hit are a weapon's own data, a gun has them too.
- **So the game's melee check cannot be run with a gun in hand** (it would read a melee field a gun does not have). The way
  that is left is a trace of our own:
  1. `weaponline.h` already gives the butt point of a long gun (and `doorpush.cpp` its speed each frame). A butt hit = the
     gun is held in two hands (`twohand`), the butt point moves faster than 2.5 m/s (the pack's own swing speed), with a
     0.4 s pause between hits.
  2. A sphere sweep of our own from the butt's last place to its new one (`KismetSystemLibrary.SphereTraceSingle`, about 6 cm).
  3. On a hit: the game's own damage through `GameplayStatics.ApplyPointDamage` with the pipe's damage type
     (`IronPipeDamage_C`: the pack found it breaks walls and glass) for the world, the plank's combo type for an enemy; the
     impact through the gun's own `TraceHitFXSpawnerClass` / `HitFXSpawnerAkAudioEvent`, or the plank's when the gun's is
     a bullet hole.
  4. To read first, with the game up: what `TraceHitFXMappings` holds for the shotgun against the plank; whether
     `ApplyPointDamage` from a gun staggers an enemy or needs the melee weapon as the damage causer.
  A rule header with a test (`butthit_rule.h`), an off file `sh2vr_nobutthit.txt`. Not a small build: its own window.

## 4. SH2-223, the body turns like Ethan's: read by the reader, a plan, NOT built

The whole read with line numbers is beside this note:
`2027-01-01c-reader-plan-the-body-turns-like-ethans-sh2-223.md` `[inferred-static; second-hand: check each line before building]`.
What matters:
- **Two writers snap James to the head today, not one:** `applyFaceAwayFromCamera` (main.lua 1020 to 1033, the game's
  `RotationSnapAbsoluteStatic`) and the pack's input library (`pawnRotationMode 4` = locked, `libs/input.lua`
  `updateBodyYaw`, which writes again at view time: the last writer of every frame). Taking out the first alone changes nothing.
- Nothing of ours reads James's facing in a way a lagging body breaks: the walk by the head, the wall fade, the door push,
  the holster spots (measured from the headset) and the guns all go by the head or the controllers.
- Not known without the game: the walk's direction with the body off the head (the game walks by root motion), the aim
  stance, vault and interaction starts (a vault wants him square), the jacket in view when looking down.
- **Village does NOT turn the body while walking** (its dead zone holds, the stick is turned by head minus body). The row's
  "walking follows the head" means the walk's DIRECTION. One line for Tefa on the row.
- The plan: `turnrule.h` (25 degrees free, 0.18 s lag, settle 1 degree) with a test, `bodyturn.cpp` after `roomscale::tick`,
  the pack standing down on a word from the plugin (`sh2vr_bodyturn`), the off file `sh2vr_nobodyturn.txt`; stage 1 keeps
  "stick pushed = body on the head at once" (today's behaviour while walking), stage 2 after Tefa wore stage 1.
- KNOWN.md says both that the pretend head turns James and that it does not: take a baseline before the build.

## 5. Not reached in this window

SH2-208 (one mannequin and one Lying Figure across a good vault) and what is left of SH2-227: untouched, their rows stand
as they were. The window stopped here because it had grown long (the chain's rule); the chain goes on to Village.

## 6. Tools

- `startsim.sh`: `BENCH=1` switches VR Bench on before the start and clears the last run's hand file; `quit.sh` switches it off.
- `tools/sim/draw.py`: the spot `right back` (the melee weapon) and the word `short` (a 0.15 s press: the pistol, the
  shotgun; the plain 0.4 s press is the mod's LONG press: the revolver, the sawn-off).
- `tools/sim/doorangle.py <door> [seconds]`: a door's angle, its leaf and handle places, James's place.

## 7. From the run's cost lines (Gold Digger, the same morning) `[measured, n=1 run]`

- The first draw of a new gun in a run stopped the game once for 18.8 ms ("longest at once: holsters 18.8 ms", 05:44:14, the
  revolver's first draw); later draws took 0.2 ms ("the actor kept from before"). One more single stop for SH2-227's list.
- At the moment play began: "longest at once: places 32.1 ms" (05:43:40), once.
- In play with a weapon out: ours 0.63 to 0.82 ms a frame; the longest single job steadylight 1.0 to 1.5 ms, as before.
