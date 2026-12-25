# 2026-12-25: the gun that came by itself was "danger", the list of rounds, and the game behind another window (b180 to b189)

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

## The dodge crash (SH2-127, F-597; b188)

- 03:33:47, b187, pretend headset: our revolver in hand, right stick pressed in, the game was gone 35 ms later (reading 0x98 at exe+2A99A7B).
- The dodge looks the held weapon's NAME up in a table and never asks whether it was found. A gun we spawn has no name. All three of ours
  (revolver, sawn-off, tommy gun) read "None".
- Lent by hand: with the name "Pistol" the dodge worked, with "NoWeapon" (what the game calls the empty hand) too. Built in with "NoWeapon": the
  pistol's name would have mixed our rounds up with the real pistol's.
- b188: 7 kinds of hit and 2 dodges with each of the three guns: all passed. The name taken away again (dev command `names 0`): the first dodge
  ended the game, same place. Three kinds of hit without the name did nothing bad: my guess that a hit crashes it as well was not borne out.
- Looked at for harm: shots and the count (6, 5, 4), the real pistol stays at 10, put-away and draw by the holster, the hand stays empty for 9 s,
  a save at the save point (the game puts our gun away first by itself).

## The invisible gun: the cause (SH2-114, F-555; b189)

After the save menu the revolver came out invisible, and once a second the log said "7 of 7 pieces switched off by somebody else". When the GAME
empties the hand (here the save menu) it destroys the gun in its slot, which is ours. A destroyed gun stays in memory for a while and still
answers, so we kept it "for the next draw". b189 asks the engine (`IsActorBeingDestroyed`) and makes a new one.

b189 did NOT cure it: a destroyed object runs no function any more, its own `IsActorBeingDestroyed` came back "no" every time (3 of 3, `inhand.py`).
b190 asks from outside, `KismetSystemLibrary.IsValid(gun)`: right for a living gun, a dead gun and James. Seen on the pretend headset: save menu with
the revolver and the sawn-off in hand, "the game destroyed it: a new one is made", no "switched off by somebody else" line any more.

## Our gun comes back after the save menu (SH2-129; b190)

After the save menu the game gives back "the pistol" that stood behind ours, not the revolver James held. Only in danger, though: in peace the hand
stays empty. b190 puts our gun back in its place, unless the player gripped at a holster within a second of it going. Seen: danger forced while the menu
was open, the revolver came back by itself, visible, 4 | 18, no flat counter (n=1). In peace the hand stays empty after the menu, as the game does it
with its own pistol too.

## Real blows (SH2-127; b191)

The engine's own `ApplyDamage` says "taken" and never reaches James (health stayed 100): the 21 "hits" of b188 were none. `devhit.cpp` now
uses the enemies' road, `Combat.ReceiveDamage`. With it: 6 of 7 kinds take health (100 to 95; KnockDown takes none), with the revolver, the sawn-off
and the tommy gun: 21 blows and 6 dodges, no crash (b191). With the name taken away the same 7 kinds did not crash either, so the crash belongs to the dodge
alone. An automatic save asked for with a living gun of ours in hand holds no "NoWeapon" (n=2).

## Dying with a gun of ours in hand (b191 to b193)

Two deadly blows (the game leaves him 1 health at the first): "You died" reads well in the headset, A loads the save made with the revolver in hand,
hands and guns are back, nothing named "NoWeapon" in the file. Two things turned up:

- **The counter on the gun stayed away and the flat one came back (F-599; cured in b192).** At a death the game unloads its classes and loads them again.
  Our lookup (`find_class`) asked only "does anything live at the old address?", and something else had moved in there. `ue::Held` now knows a thing by
  address AND name. 5 of 5 deaths right since; in one of them the log says "ANOTHER thing stands at the old address", the exact case.
- **The arms hang sideways until the first step (SH2-104, known).** James is loaded with his shoulders turned 90 degrees from the view; the right hand
  is 23 cm from its controller instead of 9. A step cures it. With `headanchor 22 8 0.2` in `sh2vr_arms.txt` it is right at once (0 degrees,
  9 cm; n=1 each way). One more reason for Tefa to wear that switch. `bodyturn.py` measures it.

## The buttons, finished (SH2-037, SH2-131; b193)

- **Running: every click counts now.** The game's own run option is "toggle" (Tefa's choice; the pack writes it at every start) and the game ends a run
  when James stops. We held the run button down as a second toggle on top: after a stop the next click did nothing, the one after that ran.
  Now a click is one press of the game's button. `sprintwatch.py`: on, stop, on again with one click, off while running; up to 285 cm/s
  against 108 to 130 walking. Clicked while standing still it does nothing, as in the game itself.
- **A menu open, the hands asleep.** With the inventory open and the right hand resting at the hip the page-turning grip also drew the revolver, and B
  opened its cylinder. Now every button reads "let go" for the hand modules while a menu has the controls (not for the map held in the hand), and
  a grip still held when the menu closes draws nothing. The map: out, pages by RT / LT, put back, closed with X: as before.
- X and B do nothing in play, A is "use", Y the inventory, the right stick's click the dodge.

## A case at the rifle's draw (SH2-103, small, left)

The rifle drawn with its bolt still owed throws out a case 0.56 s later (3 of 3), the same 0.56 s as after a shot, so by the game's own clock and not by our
message to the scripts (sent at 0.3 s). The shotgun does not. Whether it also happens with nothing owed was not checked.

## Two ammo counters (SH2-128, F-598; b189)

The simulator's own picture shows the flat panel, which our picture tool never does: the game's flat "10 | 42" hangs in the view beside the counter
on the gun, for as long as a gun is in hand. It is the game's menu option (ammo display: Off, On, Dynamic), and it stands on On in Tefa's profile since some
time between 2026-11-19 and 2026-12-04. With a gun of ours it shows the pistol's numbers: taken away meanwhile (seen gone in the headset picture with the revolver and the sawn-off, b190 and b192). For the game's own guns it
is left as it is: a question for Tefa.

## The faint hum (SH2-126): found, not curable from here

The game makes rumble out of its sound. The tail of a menu's sound keeps the motors at 0.0001 to 0.003 of full for up to 10 s, and the injector sends a
buzz to both hands for every one of those calls. b187 made everything under 0.01 nothing: 206 buzzes against 193 before, so no effect; the injector sends
before a plugin is asked. Taken out again in b188, the recorder stays (`rumblelog.cpp`). Whether it can be felt: Tefa, in the headset.

## Other checks, pretend headset

- SH2-036, the red edge: health 100, 60, 15, 0: both eyes clean (b186).
- SH2-041, the ammo counter: follows every shot (6, 5, 4 | 18), readable in both eyes, right numbers for all three of ours and the pistol (b188).
  Its place (Tefa's words of 2026-12-04) lived only in a file in the profile; built in as the default since b189.

## My own mistakes tonight

I overwrote and deleted the counter's settings file to test something without looking whether one was there. It was, with Tefa's numbers; put back
from the start log and the note of 2026-12-04, letter for letter.
