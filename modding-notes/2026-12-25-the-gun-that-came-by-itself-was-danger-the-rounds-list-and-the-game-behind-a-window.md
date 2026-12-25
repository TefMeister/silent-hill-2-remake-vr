# 2026-12-25: the gun that came by itself was "danger", the list of rounds, and the game behind another window (b180 to b185)

`/lm`, Opus, the real headset awake on the desk, VR Bench's robot hands, throwaway save `prison-armory-all-weapons`. Tefa: *"please keep
going with every test you can do on the monitor please for everything we have done so far on our mod build, but have not yet
tested"*; *"can you run sh2 on the background?"*. The how is in dossier section 39; tools and steps in
`dev-archive/recon/2026-12-25-pictures-and-empty-hand/`.

## What passed

| ID | What | Result |
| --- | --- | --- |
| SH2-117 / F-560 | a gun put away comes back by itself | **cause found and cured, b184**: 8 of 8 put-aways clean with James in danger each time (5 shotgun, 3 full swap rounds of our own guns); before: 4 draws in 5 s |
| SH2-118 / F-561 | the hands begin empty after a load | pass on b185: danger forced on from the load, the hand left alone 2 min 54 s: nothing came (before: the shotgun after 65 s) |
| SH2-111 / F-532 | drink with a melee weapon in hand | pass on b181, pictures looked at: pipe put away first, drink alone, pipe drawn again |
| SH2-112 / F-533 | an owed slide rack survives a put-away | pass on b182: still owed, no shot; racked, 10 rounds, the next pull fires |
| SH2-124 / F-594 (new) | rounds loaded by hand lost by a put-away before the next shot | found on b181 (pistol 10 -> 0, shotgun 5 -> 4), cured in b182 (10 -> 10, 5 -> 5), n=1 each; the rifle 3 -> 4 stays 4 (b184) |
| SH2-125 / F-595 (new) | a pump or bolt owed after a shot is forgiven by putting the gun away | found on b184 (rifle and shotgun, n=1 each), cured in b185: 0 shots after away and out, 1 after the bolt / pump; `owedlong.h`, 13 tests |
| SH2-038 | the torch in the left hand | pass on b185, five pictures looked at: taken at the shoulder, off, on, put back, off and on there |
| SH2-039 | the menu button | pass on b185: 5 taps = the inventory 5 times, 5 holds = the pause menu 5 times, X closed all 10 |
| SH2-107 | a gun's own picture from our plugin | the picture shows on the tommy gun after several put-aways and draws (b182); read in 7.6 ms once at the start. b185: bumps, bare metal and shine too: the stand-in wears our own steel and wood (`steel_and_wood.py`) |

## How the cause was found

The combat pose was 5 (InDanger) at every self-draw in the log, 1 otherwise. Forcing "danger" on brought the gun every time; "never" kept it
away. First cure (b182): the five numbers of the settings while the hand is meant to be empty. It failed for a danger already running, which
is the usual case: 10 self-draws in ten swap rounds. Second (b183): the game's own switch, thrown a frame after the put-away: one draw every time.
Third (b184): the switch thrown just before the put-away: none.

A real mannequin fetched 1.6 m in front of James (`realenemy.py put`) stood behind a barred window and did not raise the danger state, so the
runs above use the game's own danger state brought on by its settings (`danger.py on`), not a live enemy walking up. **Left:** once with an
enemy that really comes for him.

## Side effect looked for

With an empty hand James is "not in danger" to the game even beside an enemy. The dodge still works (6 of 6). Not checked: whether music or James's
way of standing hang on it.

## Dead ends

- `RefreshInDangerInstant` adds nothing: the switch acts at once without it.
- Four tries of "put it back" (emptywatch.h) cannot win while the danger lasts; the watch stays only as a net.

## Working beside Tefa

`sh2vr_behind.txt` in the profile (test runs only, `tools/sim/frontback.py`, `off` takes it out) lets the game run on behind other windows; `tools/sim/quietkey.py` sends
its keys without the front; `cycle.sh ... robot` starts it all on the real headset with the robot's hands.

## The bumps: my mistake first

I called them "not working": wrong. My test part had no `picture` line, so the code gave it a plain colour. With a plain grey picture the studs
stand out. Then the fourth channels: metal in the colour picture, roughness in the bumps picture (dossier 39).

## The robot's X and Y did nothing

Ten "holds" of the menu button tested nothing at first, because the inventory was still open: the robot's X never reached the game (its left buttons
were asked for under other names). Cured in `tools/sim/robot.py`; for VR Bench itself on the Lanes fault list. Everything before today that
"pressed" X or Y with the robot on the real headset pressed nothing.
