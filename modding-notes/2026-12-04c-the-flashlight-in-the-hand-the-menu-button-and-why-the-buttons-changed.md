# 2026-12-04, early afternoon: the flashlight taken in the hand, the menu button's tap / hold, and the real cause of "the buttons kept changing" (b055)

Session: the same window as the morning's two notes (claimed as /lm), Fable, the pretend headset (OpenXR Simulator)
with VR Bench playing the hands and buttons, Tefa at work. Build **b055**, installed, unworn.

## What Tefa said (his words)

To the three unfinished things of the 2026-10-25 list (note 2026-12-04b): "please leave the RG shows ammo counter
out, do the 2 others". The two others: the flashlight taken in the hand at the left shoulder, and the menu button's
tap = inventory / hold = pause. **The ammo counter for the held right grip is NOT wanted** (left as it is: a log
line, nothing on screen).

## 1. Why the buttons changed: two faults in the pause menu's check, both seen live `[verified-live 2026-12-04, simulator + VR Bench, n=1 before, n=3 after]`

Note 2026-12-04b read the fault from the code and could not say which check was wrong. Testing the menu button with
the robot showed it:

**(a) After the first pause of a run, the pause menu was never seen again.** `ue::find_class` kept a class's address
for the whole run. The pause menu's widget class is loaded on demand: the game unloads it when its last widget is
cleaned up and loads it at ANOTHER address at the next pause. From then on the menu was looked for under a dead class.
Seen: "MENU buttons (the pause menu is up)" at the run's first pause, nothing at the next while the menu stood on
screen and the connector found its widget by the same class name. The button layer stayed on its PLAY rules inside
the pause menu: Quest X did nothing there and the right stick's click was the game's back (Tefa: "from pressing X to
go back or skip cutscenes to right thumb click").

**(b) After the pause menu closed, the layer stayed on its MENU rules in play.** "The pause menu is open" was "its
widget exists". The widget is not destroyed when the menu closes: it lingers until the engine's next clean-up. Seen:
closed with X at 13:53:35, "PLAY buttons" only at 13:54:32, a whole minute later (10 s another time). All that time,
in play: no dodge, no flashlight, and before b054 the left grip was the game's Sprint and the stick click was not
(Tefa: "run button changed from left thumb click to LG and back").

**b055:**
- `find_class`: the game's own native classes (`/Script/`) are kept as before; every other class is looked up again
  at most every 250 ms, and a moved one is logged (`ue: the class ... was unloaded and loaded again`). Log of the
  fixed run: `... InGameMenuWidget_BP_C is unloaded (it was at ..., now 0)`, and the next pause was seen.
- The pause menu is open when its widget exists AND answers `IsInViewport()` true (lingering: false; on screen:
  true, both read live through the connector).
- After: three pauses in a row, each "MENU buttons (the pause menu is up)" within 0.2 s of opening and "PLAY
  buttons" within 0.9 s of Quest X closing it.
- b054's changes stay (Quest X as back / skip in cutscenes and where the player cannot move; the grips never LB / RB
  outside the gameplay menu; the run on the stick's click in every state): they are right by themselves, but they
  were not the cause.

Not checked: a real controller; the save point's menu and the map (their widgets live on: other checks).

## 2. The menu button: tap = the inventory, held 0.3 s = the pause menu (ON again)

Built 2026-11-15, switched off the same day: a 0.6 s hold arrived as a short press. The robot shows why
`[verified-live 2026-12-04, simulator + VR Bench]`: **the injector passes the menu button to the pad as one 16 ms
START pulse when the button is LET GO** (after a 125 ms press), and as nothing at all after a 0.6 s press (its own
long press). The injector's own action (`/actions/default/in/SystemButton`) is down for as long as the button is:
125 ms, 594 ms, 610 ms read for presses of 0.12 s and 0.6 s.

b055 reads the action:
- the tap / hold takes a press over only after the action has been seen pressed in this run; a runtime that never
  reports it leaves the pad's START as the game's pause (b028 to b054's behaviour);
- while a press is ours, and 400 ms after it is let go, the pad's own START is kept from the game (the release pulse
  would open the pause menu after a tap);
- a press that begins in a menu passes as the pad has it;
- every press is logged with its length, for the action and for the pad's START (40 lines a run).

Seen: tap -> "menu button tapped -> the inventory" and the gameplay menu took the focus; hold -> "menu button held ->
the pause menu" and the pause menu came up; Quest X closed both. Not checked: the Quest's real menu button through
Virtual Desktop (the log's "was down N ms" lines will say on the first press).

## 3. The flashlight taken in the left hand (the settled list's left shoulder, left grip)

- **Left grip at the left shoulder** (15 cm left, 10 down, 10 behind the headset: the rifle's spot for the RIGHT
  hand; the hand that reaches decides): the flashlight is in the left hand. It stays without the grip. The left grip
  there again puts it back; its light is at the head again, as it has been all along (Tefa, b052: "fine").
- **LT switches it only with it in the hand, or with the left hand at the left shoulder** (the list's two rows;
  `TORCH_LT_ONLY_IN_HAND_OR_AT_SPOT`, false = anywhere, as b028 to b054). A change to what Tefa had used; asked, and decided the same day: "hand or shoulder spot please".
- **With it in the hand no long gun is taken in two hands** (the list: "With it in the hand, no two-handed weapons").
- How: the pack already has a "Light Location: OffHand" (jbusfield's own head-grab gesture, which our button layer
  had switched off). `sh2vr_bridge.lua` sets it on the plugin's word ("sh2vr_light", "hand" / "head"): that puts the
  flashlight's MODEL on the left hand. Its own call did NOT move the light when set from our side (the beam stayed;
  why is not known), so `torch.cpp` puts the light (and the very-close light) on the left controller itself, by the
  injector's attachment, with the pack's own numbers (`TORCH_HAND_LOC`, `TORCH_HAND_ROT`). Put back: the main light at
  the head by the same attachment (hand 2, no offsets: what the pack's "Head" does), the very-close light released.
- **`sh2vr_torchhand.txt`** in the profile: `x y z pitch yaw roll` (cm, radians), read every 2 s, to turn the beam
  while the game runs. No file = the pack's numbers.
- Seen on the robot `[verified-live 2026-12-04, simulator + VR Bench, n=1 each]`: the grab and the put back logged;
  the model's parent is our arm mesh; with the hand turned 35 degrees left the lit patch left the middle window (the
  picture's middle cell 31 -> 15), straight ahead it lit the wall left of the middle (15 -> 30); put back, the middle
  again (the second run's put back was read from the log, not from a picture); LT in
  the hand switched it off and on; LT with the hand away and the flashlight put back: "nothing".
- ⚠️ NOT known: whether the beam leaves the flashlight's front in a real hand. The pack's numbers are for a real
  controller's grip; the robot's hand has no such tilt, so the direction could not be judged. Tefa's look.
- Not built: the light "from where it sits" on the shoulder (the list's wording). Put away it is at the head.
- Open: the left hip's magazine (left hand) with the flashlight in that hand: both in one hand, nothing stops it.

## 4. b054's spots, on the robot (they could not be tried in the morning) `[verified-live 2026-12-04, simulator + VR Bench, n=1 each]`

- right back + right grip: "drew the IronPipe (had: Shotgun)"; again: "put back the IronPipe";
- left hip + right grip tap: the drink (its model in the hand); again: back unused;
- left hip + right grip held, the hand moved out: "the drink swapped for the syringe", its model shown; RT: "the
  syringe used (the game's healing action)". Whether the GAME used the syringe and not the drink: still not known.

## Tools and how the test was driven

- `dev-archive/recon/2026-12-04b-flashlight-menu/bench.py`: the robot's hands by the mod's own spot numbers (cm right,
  up, forward of the head), with grip, trigger, the buttons, the menu button for a given time, and the hand's turn.
- VR Bench is what makes the simulator feed the plugin's button layer at all (`0 polls` without it), and its hands can
  reach the spots: the morning's "the simulator cannot press the layer / cannot reach a spot" was only true without it.
- ⚠️ With the robot, move the hand into a spot FIRST and press the grip in a second step: both in one step and the
  press is seen a frame before the hand arrives (the grab is missed).
- The prison save (slot 3, `saveswap.py start 3`) has the flashlight; the town start does not (its equipment list
  holds the radio only).
- Reading the light's place through the connector says nothing: the attachment is applied for the picture and taken
  back after, so a read always shows the chest. Judge by the picture.
