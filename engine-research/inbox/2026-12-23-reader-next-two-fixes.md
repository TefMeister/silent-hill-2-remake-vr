# Reader: the next two fixes (SH2-111, SH2-112) and the log lines for DC-002 and DC-012

2026-12-23, a background reader, no game touched. Read at commit 31fd5af. Nothing here is installed or run in the game.
Patches, the new test and two robot step files: `~/github-backups/staging/silent-hill-2-remake-vr/2026-12-23-next-fixes/`.

## First: what the findings turned out to be

- **DC-009 (SH2-111) is true, and an old log already shows it** `[measured 2026-12-23, kept log of b137, 2026-12-20, n=2 of 2]`:
  23:51:42 and 23:53:56, grip at the healing spot with the plank in hand, no "put away first" line, the drink comes
  0.15 s later. After the first take the next status line still says `equipped=WoodenPlank`.
- **The second half of DC-009 ("the hands begin empty" misses a melee weapon) has another cause.** That check runs once, on
  the player's first tick, and the weapon is not in the hand yet then: in the two starts followed closely the game reports
  "None" first and the plank about 10 s later (the status line comes every 5 s). The check's own "start:" line is in none of the 91 kept runs that reached
  play; in 20 of them a weapon was in the hand within 25 s of play with no grip logged before it, 3 of those the shotgun,
  so it misses ranged weapons too `[measured 2026-12-23]`. Patch 1 does not touch this. It needs its own row.
- **DC-010 (SH2-112) is true by reading** `[inferred-static 2026-12-23]`; no kept log shows it happening.
- **DC-002, half (b) (other pad slots) is nearly cleared for steady play:** 1.00 pad reads per frame over all four slots
  together, in seven runs of b131 to b137 `[measured 2026-12-23]`. So one slot is asked, once a frame. A short round of the
  other slots when a pad comes or goes is still possible. Half (a), which thread, is not in any log.
- **DC-012 is small when the model is found:** 1 to 4 ms from "in the hand" to "model in the right hand", 31 takes
  `[measured 2026-12-23, log times, whole milliseconds]`. "Not loaded" is in no kept log, so the miss is unmeasured.

## 1. SH2-111: the melee weapon put away before the drink

`1-SH2-111-melee-put-away-before-the-drink.patch` (holsters.cpp only, 7 lines in, 2 out).

- The path: right grip pressed in the healing spot, then the "something in the hand?" question (holsters.cpp:552), then the
  drink when the grip is let go. The question asks `gun::equipped()`, which knows ranged weapons only.
- The function to put a melee weapon away exists already: `unequip()`, used by the right-back spot. It works on the plank
  `[measured 2026-12-23, b137 23:54:08: "put back the WoodenPlank", next status equipped=None]`.
- The fix asks both questions: a gun (ours too), or any name from the game's weapon manager. The log line now names it.
- Timing: unchanged. The put-away is asked at the press, the drink comes at the let-go.
- To hand back afterwards: nothing. As with a gun, the player draws it again; the plank came out again at the right back
  later in that same run.
- Could still be wrong: if the game refuses the put-away (mid-swing, say), the drink still comes, as with a gun today
  `[hypothesis]`. `unequip()` says only that the game was asked, not that the hand is empty: the next status line does.
- Seen on the way, cause unknown: the one drink used with the plank in hand read "health 82 -> 82: NOT used (or health was
  full)". Look at that line again in the live test.

## 2. SH2-112: the owed rack survives a put-away

`2-SH2-112-owed-rack-survives-a-put-away.patch` (rack.cpp, new owedrack.h, new tests/owedrack_test.cpp).

- The game makes a new pistol actor at every draw, and rack.cpp forgot everything on a new actor. Now the hand gesture is
  still forgotten, the debt is not.
- **Forgotten when:** the slide is racked; the player changes (a load, a death, another save); the game's own reload fills
  the pistol in the hand (more rounds while our magazine never left).
- **Kept when:** put away and drawn, another gun in between, the magazine out and in again.
- A trap avoided: the trigger check asks the rack **whatever gun is in hand**. Simply not resetting would have blocked the
  shotgun, the rifle and the melee swing. So it now blocks only with the pistol in hand and the headset on.
- Two choices of mine: the first 0.5 s after a draw is not judged as a reload (the game may fill in the rounds a moment
  later), and the open slide is shown once more after that 0.5 s (the game may set the pose after the draw). Both guard
  against something I have not seen `[hypothesis]`.
- Could still be wrong: a load is recognised by the player object changing (seen at 2 of 2 mid-run loads in kept logs
  `[measured 2026-12-23]`); a new player at the very same address would be missed. If the player object ever drops out for a
  moment (a cutscene), the debt is forgiven. DC-008 (do hand-loaded rounds survive a put-away?) is still open: if they do
  not, the redrawn pistol is empty as well as owed.

## 3. DC-002: who reads the pad, and which slots

`3-DC-002-pad-thread-and-slots-log.patch` (padhold.cpp, three numbers in settings_play.h). Changes nothing in play.
Counted at the very top of the pad callback, said by the tick. One line 60 s after the first pad read; after that only when
something new shows (a second thread, a new cut hold), at least 10 s apart, 6 lines a run at most:

`padwatch: the pad is read on thread A, our tick runs on B: THE SAME|DIFFERENT; N poll(s) on other threads; T tick(s) since
the first poll, polls by slot a b c d, of them 'not connected' a b c d, the slot in use is S; a held button read as let go K
time(s)`

| What it says | What it means |
| --- | --- |
| THE SAME, 0 on other threads | half (a) cleared: no race |
| DIFFERENT, or more than 0 on other threads | the race is real: the game calls and maps in fingers.cpp and fire.cpp must be queued to the tick |
| polls only on the slot in use, K = 0 | half (b) cleared for that run |
| K more than 0, other slots polled | another slot's empty answer cuts a held button: ignore every slot but the one in use at the top of `on_xinput_get_state` |
| K more than 0, only the slot in use polled | a lapse of the pretend pad lets the button go: a padhold matter, not DC-002 |

A run with no pad coming or going cannot clear (b) for that moment; K stays the thing to watch in later runs.

## 4. DC-012: how long the healing model's search takes

`4-DC-012-healing-model-time-log.patch` (holsters.cpp). No new line: the time goes into the two lines that exist.

- Found: `... model in the right hand: <name> (the search X ms, all of it Y ms)`, once per take.
- Not found: `... not loaded (N static meshes looked at in X ms)`, now at most 6 a run (it was every 10 s without end).

| What it says | What it means |
| --- | --- |
| search under about 1 ms | cleared |
| search 1 ms or more | keep the found model and check it is still alive, instead of looking again at every take |
| "not loaded", many ms | it repeats every 10 s while the item is held: stop after a few misses until the next load |

The 1 ms line is my own yardstick, about a tenth of a frame at 90 a second.

## What was checked

- Each patch alone and all four together build, with the same warnings as the untouched code and no new ones
  `[compile-verified 2026-12-23]`. All four apply to the repo as it stood at 15:1x, alone and together. Use `git apply`; it
  warns about "trailing whitespace", which is only the Windows line ends.
- All 16 test programs pass on the copy with all four patches, the new one included (13 checks). With the old rule put back,
  6 of those 13 fail, the SH2-112 one among them `[verified-numerically 2026-12-23]`.
- The tests cover the rule in owedrack.h, not the game: nothing here has run in it. Patches 1, 3 and 4 have no test program.

## Per job

| Job | State | Patch | The one live test |
| --- | --- | --- | --- |
| SH2-111 / DC-009 | written and built, not run | `1-SH2-111-melee-put-away-before-the-drink.patch` | `robot/melee-then-drink.txt`: plank in hand, grip at the left hip. The log must say "put away the WoodenPlank first", then the drink, then a status line with `equipped=None` |
| SH2-112 / DC-010 | written, built, rule tested, not run | `2-SH2-112-owed-rack-survives-a-put-away.patch` | Pistol shot empty, then `robot/owed-rack-put-away.txt`: magazine in, not racked, to the hip and out: no shot; racked: it shoots. By hand as well: the shotgun fires while the pistol owes; after loading a save nothing is owed |
| DC-002 | lines written and built, question open | `3-DC-002-pad-thread-and-slots-log.patch` | any run of over a minute in play with some trigger holding: read the `padwatch` line |
| DC-012 | lines written and built, question open | `4-DC-012-healing-model-time-log.patch` | the drink taken twice in that same run: read the two times |

The step files use the places of earlier working step files and have not been played.
