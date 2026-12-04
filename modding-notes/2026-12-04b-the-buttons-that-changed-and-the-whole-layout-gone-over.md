# 2026-12-04, late morning: "the button layout kept changing"; the melee and medicine spots swapped; the whole layout gone over (b054)

Session: the same window as the morning's fog note (claimed as /lm), Fable, the pretend headset, Tefa at work.
Build **b054**, installed, unworn.

## What Tefa said (his words)

- "for whatever reason, ysterday the button layout kept changing from pressing X to go back or skip cutscenes to
  right thumb click, also run button changed from left thumb click to LG and back"
- "can you look at the button fault on your own too? and one thing, can you place the melee weapon in the back right
  spot, to be taken out with RG tap, and move the med drink and syrenge to left hip - tap RG to take it out, Hold RG
  and drag the hand out of the activation zone to get the syrenge, after it's in right hand can let go of RG and it
  will stay equipped. RT to use both drink and syringe. please go over all the button mappings we set originally,
  the long list of them, things got shifted somewhere along the way"

## The button fault: read from the code, NOT reproduced `[inferred-static]`

No log of his real play was left: the injector writes a fresh log.txt at every start, the Collector made no card for
these runs (FAULTS.md 2026-12-03), and my own simulator starts of the morning overwrote the 09:22 log. **My mistake.**
The simulator cannot press the layer either (`0 polls`: no controller feed there). So this is the code's own logic:

`buttons.cpp` splits every poll into MENU or PLAY (four widget checks on the game thread), and the two halves gave the
same job to different buttons:

| job | in MENU | in PLAY |
| --- | --- | --- |
| the game's B (back, cancel, SKIP) | Quest X | only the right stick's click (the dodge) |
| the game's LB (Sprint; previous item) | the LEFT GRIP, passed through | the run toggle (left stick click) |

- A cutscene is PLAY to the split (a pawn, no menu widget): Quest X was dead there and the stick's click skipped.
  The same for any screen of the game's that the four widget checks do not know.
- Whenever the split said MENU while the game was in play (which check was wrong is NOT known: no log), the left
  grip was the game's Sprint and the stick click did nothing.
- The press lines stop after 80 a run (`BUTTONS_LOG_MAX`), the MENU / PLAY lines among them: a long run's later
  switches were never logged.

**b054:**
- In play, Quest X is the game's B while the game says the player is in a cutscene
  (`SHCharacterStatics::IsCharacterInCutscene`) or the controller's movement input is off (`IsMoveInputIgnored`,
  the engine's own; `[hypothesis]` that this game sets it on its puzzle and reading screens; read live in play, the
  inventory, pause and map states on the simulator it answered false every time, but those key presses did not open
  the menus, so that says nothing). Where neither is true Quest X is nothing, as Tefa's table says, and the stick's
  click is still the game's B.
- In MENU the grips reach LB / RB only where the gameplay menu has the focus (examine: previous / next item) and for
  the held map's pages. Everywhere else they reach nothing: the left grip can never be the run again.
- The run toggle is the left stick's click in every state.
- The MENU / PLAY lines and "Quest X is back / skip now (why)" have their own count (600 a run).
- **The launcher keeps the last run's log** before every start: `<profile>\logs-kept\log-<date-time>.txt`, 40 kept
  (`launcher/src/main.cpp`, `keep_last_log`; seen working: `logs-kept/log-2026-12-04-113129.txt`). Only when the game
  is started by SH2VR.exe.

Not checked: any of it on a real controller. **If the buttons change again tonight, the log now says which check
flipped and when.**

## The spots swapped (b054, settings.h `HOLSTER_SPOTS`, holsters.cpp)

- **Right back** (22 cm right, 35 down, 30 behind the headset; the old medicine spot): right grip tap = the melee
  weapon; again = put back. (It was at the left hip since 2026-10-29.)
- **Left hip**, the right hand: right grip tap = the health drink, it stays in the hand without the grip. The grip
  HELD and the hand dragged out of the spot = the syringe (`HEAL_SYRINGE_BY_DRAG`; the 0.5 s hold of 2026-11-16 is
  the setting's other value); it stays after the grip is let go. RT uses either. Right grip at the left hip again =
  put back unused. The left hip is still the LEFT hand's ammo pouch: the hand that reaches decides.
- ⚠️ Unchanged and not Tefa-checked: RT presses the game's one healing action, and the GAME picks which item it uses;
  the model in the hand is ours. Whether the syringe in the hand makes the game use the syringe was never proven.
- Simulator: the build starts and plays, no crash (n=1). The spots themselves could not be tried: the simulator's
  hands are fixed to its head (30 cm from the nearest spot at every head pose).

## The whole layout, as the code has it on b054, against the settled list of 2026-10-25

Letters are QUEST letters. "moved" = on Tefa's later word, with its date.

| control | 2026-10-25 list | b054 | |
| --- | --- | --- | --- |
| left stick click | run on / off | the same, now in every state | fixed today |
| A | interact, vault, flip an item | the same | as set |
| B | the pistol's magazine out | the same | as set |
| X | back in examine, inventory, notes; nothing else | the same, plus skip in cutscenes and back where the player cannot move | fixed today |
| Y | the inventory | the same | as set |
| menu button | (not on the list) | the game's pause. Tap = inventory / hold = pause was built 2026-11-15 and is OFF: the hold never arrives from the injector | open |
| dodge | left stick + right stick DOWN | left stick + right stick CLICK | moved 2026-11-15 (the shared layout) |
| right stick up | quick turn, a setting, off | the same | as set |
| right stick down | (the dodge) | nothing (no crouch in this game) | moved 2026-11-15 |
| left grip + left trigger | rack the slide / pump | the same | as set |
| left trigger alone | flashlight on / off ONLY with it in the hand or the hand at the left shoulder | flashlight on / off anywhere | differs since 2026-10-29: the flashlight in the hand was never built |
| right grip | hold a weapon; let go = back to its holster | a tap draws, the weapon stays; a tap at its spot puts it back | moved 2026-10-31 |
| right grip held, gun out, away from the spots | (not on the list) | "show the ammo" (a log line only: no counter on screen yet) | open |
| right trigger | fire | fire; with medicine in the hand: use it | as set |

| spot | left grip, list | left grip, b054 | right grip, list | right grip, b054 |
| --- | --- | --- | --- | --- |
| left shoulder | flashlight take / put back | NOT BUILT (LT switches it) | rifle | rifle |
| right shoulder | medicine (press drink, hold 2 s syringe) | nothing | shotgun | shotgun |
| left hip | ammo pouch | ammo pouch | melee | **medicine** (today) |
| right hip | map, held | nothing | handgun | handgun |
| left back | - | **map** (moved 2026-11-15; the right hand can grip it too) | - | nothing |
| right back | - | nothing | - | **melee** (today; medicine 2026-10-31 to today) |

**What had shifted without a word of Tefa's:** only the two faults fixed today (X and the run changing with the
menu-or-play split). Every other difference from the list has a dated word of his, except three things that were
never finished: the flashlight taken in the hand (left shoulder, left grip), the menu button's tap / hold, and the
ammo counter for the held right grip.
