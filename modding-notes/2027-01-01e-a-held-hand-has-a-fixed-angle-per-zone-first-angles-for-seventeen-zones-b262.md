# Silent Hill 2: a held hand has a fixed angle per zone; first angles for all seventeen zones (b262, SH2-105 step 1)

2027-01-01, midday. The EVP developer window, the PC to itself, the OpenXR Simulator with VR Bench's robot hands. Nobody wore anything.

## Why

Until b261 a hand held on a row (the app's HAND ON, or LG held in a zone) kept whatever turn the controller had when the hold
began (`evphand.cpp`, `h.rel`). A pose tuned on top of that meant nothing the next time. Tefa's February work is poses per gun and
zone; the hand has to sit at the same angle every time first.

## What changed

- `evphand.cpp` `held_turn_ws`: the held hand's turn is built from the GUN: the controller's frame laid on the gun's axes (its
  forward along the barrel, its up the gun's up), then the row's built-in turn (`settings_evp.h` `EVP_ROWS`, three new numbers a
  row, `gun_row_turn`), then the app's (`Hold::turnDeg`: zones.json `tx ty tz` plus a move's key). The hold has a turn always now.
- `turn_ws`: the shared half's sense is the right-hand rule in the gun's axes (+x left, y up, z forward: +tx the top tips forward,
  +ty the front swings to the gun's left, +tz the top rolls to the right). The engine's world is left-handed, so each angle goes in
  with the other sign. `[measured 2027-01-01, n=3 turns]`: with the plain signs all three went the other way.
- `evphand.cpp` `hand_axes`, and the state's `lhand_fingers` / `lhand_palm`: the drawn left hand in the gun's axes, from the bones
  (wrist to the middle finger's root; fingers x the index-to-pinky line). Four bone reads, only when the state is written (the app there).
- Enhanced VR Presence: three sliders on a Grip zones row (`hand: tip / swing / roll`), `tools/live_turn.py` (holds each row and
  says where the fingers point and the palm faces; `--turn tx ty tz` tries numbers and puts zones.json back), two new lines in
  `tools/live_test.py` (held twice = the same angle; tz 30 rolls the hand 30 degrees).

## Measured `[verified-live 2027-01-01, simulator, n=1 per row; the handgun n=3]`

With 0 0 0 (the pistol's support grip, the revolver's grip and cylinder): fingers 0.80 forward + 0.58 to the gun's right (36 degrees;
the hand bone sits turned in from the controller's forward), 0.16 down; the palm 0.81 right + 0.58 back. A support hand cupping the
gun from the left.

The four first kinds (numbers solved from that base on a 5 degree grid, then read back from the bones in the game):

| kind | tx ty tz | read back | rows |
| --- | --- | --- | --- |
| over the top, fingers across, palm down | -90, 0, 55 | fingers right 0.99, palm down 1.00 | handgun slide; rifle port; sawn-off lever; tommy gun bolt |
| under, palm up, fingers right and forward | 40, 25, -65 | fingers forward 0.71 + right 0.71, palm up 1.00 | shotgun pump and port; rifle front; sawn-off fore-end |
| under, palm up, fingers right | 70, 10, -55 | fingers right 0.97, palm up 1.00 | handgun magazine |
| a fist from the left, fingers forward | -10, 35, 0 | fingers forward 1.00, palm right 1.00 | sawn-off loading gate; tommy gun foregrip and magazine |

Every held hand 0.0 cm from its hold. The rifle's bolt is the right hand's row: still not placed (the rifle hangs on that hand).
`live_test.py silent-hill-2 --app`: 29 of 29 on the handgun. `evp_grab.py grip` and `slide` (LG in play): 6 of 6 each.

## Not proven

How any of these LOOK: no picture was taken (the armory save is dark), and nobody wore it. The four kinds are reasoned starting
points for Tefa's sliders, not tuned holds. In play the game's own docks still win on the slide, the magazine and the long guns'
front (rack.cpp, reload.cpp, twohand.cpp): there the built-in angle only shows under the app's HAND ON.

## Next

Timings (`UseShotClock`, `KickNow`, `Half::Shot` from fire.cpp's shot event), then the rifle's bolt from the app.
