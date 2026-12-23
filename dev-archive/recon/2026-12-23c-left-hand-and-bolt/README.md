# The left hand on our guns and the tommy gun's bolt: the robot's steps for the first run (SH2-107)

Written 2026-12-23 with no game running: **none of these files has been played yet** and the hand places are worked out
from part 4's runs, not measured. For the first build after b177, on the pretend headset with VR Bench.

1. Install and start with part 4's `cycle.sh "<title>" "SH2-107" "<note>" sim` (it builds, installs and saves the next
   numbered build), after `install-tommy.sh` there: the tommy gun's parts file has six new `set hand_...` lines.
2. First part 4's own files, because this build also carries the newgun.cpp split: `tommy-all.txt`,
   `sawnoff-lever-shells.txt`, `sawnoff-shells.txt`, `real-shotgun-pump.txt`, `shoulder-short-long.txt`, and part 3's
   `hip-short-long.txt`. They must do what note 2026-12-23b says they did.
3. Then these, with `ng.sh "<command>"` first where the file's top line says so, played by `dev-archive/tools/sim/robot.py`.

| File | Good | Bad, and what it means |
| --- | --- | --- |
| `tommy-front.txt` | `TWO HANDS`; picture: the left hand round the foregrip; both hands up tilts nothing, the gun follows; then `the long gun back in the right hand alone` | `not on the gun's front`: read its cm and degrees, move the step's L. Hand beside the grip: tune the `hand_` lines, then `tommy look`. Hand far off the gun: `handspot.h` is wrong |
| `tommy-bolt.txt` | `the bolt is OWED`; no shot; `let go at N % ... not worked`; no shot; `the bolt is fully back`; `BOLT WORKED`; a burst; picture: the knob slides back and the hand is on it | `closed N cm from it`: the step's L is off. Knob slides forward: the barrel axis' sign. A shot while owed: `fire.cpp` does not ask `tommy::blocks_fire` |
| `tommy-not-dry.txt` | no `OWED` line, it fires at once | `OWED`: the dry check looks at the wrong moment |
| `sawnoff-front.txt` | fore-end: `TWO HANDS` and no `left grip on the lever`; with LT the drawn hand stays put while the controller goes back; the flick; at the lever: `left grip on the lever` and `the lever's / the bolt's grip` | both lines for one grip: the nearer-part rule fails |

The ammo counter: `ammo counter: ... its own numbers N | M shown` at each draw, and a picture of the read-out against the
`status` line's numbers. `could NOT be shown` comes with a `refused` line that says which step failed.
