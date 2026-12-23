# Three new weapons (SH2-107): the left hand on our own guns, the tommy gun's bolt, the ammo counter: built, NOT run

2026-12-23, /pd. **The game was not launched and nothing here has run in it.** The code compiles and its pure numbers
pass their tests; everything about how it looks or feels is open. Not installed: **b177 stays in the game**, because
Tefa's saved wear test expects b177.

## Found while reading the code `[inferred-static]`

1. The sawn-off's left-hand spot (the game's own pump hold, 26.14 cm up the barrel) is about 1 cm PAST the end of our
   short fore-end (25.15 cm). The numbers test repeats it: 0.99 cm past `[verified-numerically 2026-12-23]`.
2. The fore-end is 13.5 cm from the lever, inside the lever's 16 cm reach: one left grip there took the lever AND
   started the two-handed hold.
3. With the left trigger held (the lever flick's own hold) the left hand slid back as on the game's pump, because the
   gun stands on the shotgun's class.

## What was built `[compile-verified 2026-12-23]`

- **Left hand on the front handle** (`handspot.h`, `newgun_hold.cpp`, `frontgrip::spot`): the game's own pump hold
  carried over to our gun's front part (`foreend` or `foregrip`), with `set hand_fwd/right/up/pitch/yaw/roll` lines
  in the gun's parts file on top. F2 (capture) refuses while a gun of ours is in hand.
- **Two hands on the tommy gun** although it stands on the pistol's class; the cone check uses its own barrel.
- **One grip, one thing:** the nearer part wins (lever or fore-end; bolt or foregrip). No pump slide on our guns.
- **The tommy gun's bolt** (`pullback.h`, `tommy.cpp`): owed only after a magazine goes into a gun that ran dry. A
  fresh left grip near the knob takes it, pull back about 8 cm, forward again or let go; the trigger waits until then.
  No extra round in the chamber: the game's pistol has none here either.
- **The ammo counter** shows our gun's own two numbers, written over the read-out's text fields
  (`NotificationText_CurrentAmmo`, `NotificationText_InventoryAmmo`) after the game's own refresh.
- `tests/run.sh` builds and runs the tests side by side (6 at a time); a test with no verdict counts as failed.

Checks: the plugin builds, both exports present; 14 test programs, all passed `[verified-numerically 2026-12-23]`.

## Not established

- `[hypothesis]` the tommy gun's hand numbers (-6.5 / -0.7 / -2.1 cm, 40.3 / -23.1 / 26.3 degrees): worked out for a
  handle that hangs down, a rough start for Tefa's own pose. If the hand sits right but is turned wrongly, those lines
  need tuning; if it is off the gun altogether, the working-out in `handspot.h` is wrong.
- `[hypothesis]` that the counter's text can be carried as raw bytes from `Conv_IntToText` to `SetText`. The log line
  "its own numbers ... shown / could NOT be shown" answers it.
- Whether the drawn hand rides the bolt's knob well.

## For the bought models

- The game's own pistol material takes pictures by the names `Albedo0` and `Normalmap0` (its parent is the shared
  `Simple/Standard` material), and the names of the engine's load-a-picture-from-a-file functions are in the exe
  `[inferred-static]`. Whether they work in this game is untested `[hypothesis]`.
- A search on model shop licences did not settle whether the raw files may be shipped in a mod. Until the licence of
  the exact model has been read: bought models never go to GitHub.

## Self-review, same day

- A left grip that missed the owed bolt said nothing in the log: now it says how far off it was.
- The trigger waits as long as the hand is ON the bolt, also after the bolt is home; the log line said "it fires again"
  too early. The words were put right, the behaviour kept.
- The bolt needs its own robot run with the gun put away while the bolt is owed: by reading, it stays owed.

## Next

The robot's step files are written, unplayed: `dev-archive/recon/2026-12-23c-left-hand-and-bolt/` (its README has the order
and what each outcome means). The list for the bought models: note 2026-12-23d. Desk: a gun's own pictures on its parts
(note 2026-12-23d, last section). Waiting for Tefa: WHERE in the game world each new gun and its ammo should lie; the
lying gun and the ammo boxes themselves have worked since b173, one place per gun.
