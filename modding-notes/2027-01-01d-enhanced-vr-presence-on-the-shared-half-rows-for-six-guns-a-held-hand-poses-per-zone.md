# 2027-01-01d: Enhanced VR Presence on the shared game half: rows for six guns, a held hand, a pose per gun and zone (SH2-105)

Build PC, the EVP developer window, 08:14 to about 09:10, the PC to itself (the night's chain had ended: no claim, no game).
Pretend headset (OpenXR Simulator) with VR Bench's robot hands. **Nobody wore anything.** Builds b254 to b261, **b261 is
installed.** Save used: `prison-armory-all-weapons`.

Tefa, 2027-01-01: EVP working on Village, The Darkness and Silent Hill 2 by 21 January, in this order: grip zones for all
guns, a hand pose per gun and per zone ("even in no zone is a zone on it's own"), animations and timings, collision last;
"you can make all the choices for design and tell me how things work later".

## 1. What changed

Silent Hill 2's half of the app was its own small copy (the link, the Game and Holsters tabs, the fly hold). It is now the
**shared game half** of `enhanced-vr-presence` (`gamehalf/`, copied unchanged into `dev-archive/native/src/evphalf/`), and
the plugin only fills in the class the half asks:

| File | What it is |
|---|---|
| `evplink.cpp` | the half and its `Game` class; the map from the game's world to the half's room; two calls a frame |
| `evpgun.cpp` | the gun in hand: number, name, its own axes, its rows, its moving parts, the game's own docks |
| `evphand.cpp` | a hand held on the gun or shifted (into `ik.cpp`), the finger joints read and written |
| `evpgame.h` | what the three share; the axes, said once |
| `settings_evp.h` | the guns, every gun's rows, the finger names |
| `ik.cpp` | `override_evp` (the last word on a hand's place), `nudge_evp`, `natural` (the hand from the controller alone) |

**Frame order** (which step runs last): `rack::tick` -> `evplink::tick` (the half: what each hand is doing; a hold is set)
-> `ik::tick` (the arm solve reads the hold, over rack / twohand / frontgrip / rhbolt) -> `fingers::tick` ->
`frontgrip::tick` -> `evplink::late` (a pose file's joints are written last).

## 2. Facts read from the running game `[measured 2027-01-01, b254 / b255, n=1 each gun]`

- **The handgun's barrel is its mesh's own +X; the long guns' is +Y.** b254 assumed +Y for all and had the pistol's axes
  turned (its muzzle read "17 cm to the left"). The barrel is now read per gun from the muzzle socket (`FX_muzzle`);
  a gun of ours answers through `newgun::barrel_axis()`.
- Sockets, in the gun's own axes (cm: left / up / forward from the mesh's origin):
  - Handgun (and the pistol-class mesh under the revolver and the tommy gun): `slide_joint` 0.0 / 4.2 / 11.6,
    `magazine_joint` -0.1 / -2.9 / -0.2, `FX_muzzle` 0.0 / 4.2 / 17.1, `Holder_L` 9.8 / -8.9 / -1.0.
  - Shotgun (and under the sawn-off): `FX_muzzle` 0 / 5.4 / 60.4, `Holder_L` 5.7 / -1.4 / 26.1, `bone_forearm`
    0 / 1.3 / 23.3, `FX_Chamber` -1.5 / 5.3 / 12.1, `bone_trigger` 0 / 0.7 / 1.1.
  - Hunting rifle: `FX_muzzle` 0 / 5.9 / 53.3, `Holder_L` 7.0 / 8.2 / 13.3, `bone_lock` 0 / 5.8 / -21.2, `bone_shell`
    0 / 0.7 / -32.5, `FX_Chamber` -0.3 / 6.2 / -10.5, `bone_trigger` 0 / 1.0 / -20.3.
  - `FX_shell` is on none of them.
- The drawn hand (the arm's hand bone) sits -9.9 / 4.1 / 7.7 cm (room x / y / z) from the robot's left controller.

## 3. The rows (the app's Grip zones tab), each riding a socket or a named part

| Gun (its number) | Rows: key (spot word, what it rides) |
|---|---|
| Handgun (1) | `grip` (support grip, `Holder_L`), `slide` (slide, `slide_joint`; move `slide-rack`), `mag` (magazine, `magazine_joint`; move `mag-pull`) |
| Shotgun (2) | `front` (pump, `Holder_L`; move `pump-rack`), `port` (loading port, `FX_Chamber`) |
| Hunting Rifle (3) | `front` (front grip, `Holder_L`), `bolt` (bolt, `bone_lock`, the RIGHT hand; move `bolt-rack`), `port` (loading port, `FX_Chamber`) |
| Revolver (4) | `grip` (support grip, `Holder_L`), `drum` (cylinder, its part `drum`; move `drum-swing`) |
| Sawn-off (5) | `front` (fore-end, part `foreend`), `lever` (lever, part `lever`; move `lever-rack`), `port` (loading gate, part `gate`) |
| Tommy Gun (6) | `front` (foregrip, part `foregrip`), `bolt` (bolt, part `bolt`; move `bolt-rack`), `mag` (magazine, part `mag`; move `mag-pull`) |

A row's first place is its socket (0 / 0 / 0 from it); the app's sliders lay Tefa's over it (`zones.json`). Pose files are
named by the gun's name and the spot word: `Handgun @ slide`, `Handgun @ free`, `Handgun` (the gun hand).

## 4. How it behaves

- **The app's HAND ON** puts the drawn left hand on the open row and keeps it there; its turn is the turn the hand had
  against the gun when the hold began, plus the row's own turn (`zones.json` `tx` `ty` `tz`, no slider in the app yet).
- **LG held inside a row's zone** holds the hand on the row until LG is let go, wherever the controller goes (the half's
  own dock). Where the game already has hand code, that wins and the half only names the spot: the slide while a rack is
  owed (`rack.cpp`), the seated magazine (`reload.cpp`), the long guns' front (`twohand.cpp` + `frontgrip.cpp`), the
  rifle's bolt with the rifle locked (`rhbolt.cpp`).
- **A hand coming in** has the spot `ready at <spot>` and a depth from 0 at the zone's edge to 1 at its middle; the
  move `near-<row>` and the `ready at` pose files are played by it (none made yet: nothing moves).
- **In no zone** the left hand's spot is `free`: a zone of its own, with its own pose file.
- **The right hand is never held on its own gun** (b257): the gun hangs on that hand, so the hold chased itself (the
  rifle's bolt, 17.4 cm off for ever on b256). The state says `right_not_placed`; the spot and the pose file still count.
- The game names itself to the app (`%LOCALAPPDATA%\EnhancedVRPresence\games\silent-hill-2.json`).

## 5. Proof `[verified-live 2027-01-01, the pretend headset]`

- `enhanced-vr-presence/tools/live_test.py silent-hill-2` (the app's words spoken by the test, the state read back, a
  pose file written per row and read back FROM THE BONES): Handgun 21 of 21, Shotgun 17 of 17, Tommy Gun 21 of 21,
  Revolver 17 of 17, Sawn-off 21 of 21 `[n=1 each, b256]`; Hunting Rifle 20 of 21 on b256 (the bolt, see above) and 21 of 21 on b260.
  Handgun again on b258, b260 and b261: 21 of 21. Every held hand: 0.0 cm from its hold after the arm
  solve (`held_off_cm`); every pose: worst joint 0.0 degrees from the file.
- The same with `--app` (the REAL window through its test hook): it names "Silent Hill 2" and "Handgun", lists Support
  grip / Slide / Magazine, HAND ON holds the hand: 27 of 27 `[b257 and b260, n=2]`.
- `dev-archive/tools/sim/evp_grab.py <row>` (the robot's left hand comes in, grips with LG, is pulled 15 cm away,
  lets go): `grip`, `slide`, `mag` on the handgun 6 of 6 each; `front`, `port` on the shotgun 5 of 5 each (the game's
  own two-hand hold takes both: see open points) `[b257; slide again on b260]`.
- Two pictures of both eyes, the hand held on the slide and free: the hand is on the gun in the first and not in the
  second (the armory is dark; not a judgement of how it looks).

## 6. The cost, and what was done about it `[measured, the plugin's own cost line and the half's new meter]`

| Build | The app away | The app there (avg a frame) | Longest at once |
|---|---|---|---|
| b257 | 0.04 ms | 0.62 ms | 2.8 ms |
| b258 (joints read in 20 questions a hand, not 90) | | 0.25 ms | 2.5 ms (6.5 once) |
| b259 (the state written off the game's thread) | | 0.18 ms | 1.9 ms |
| b260 (every file read off the game's thread too) | | **0.06 ms** | **0.6 ms** (the joints' read, four times a second) |

And in ordinary play, the app closed, with two pose files in use (`Handgun @ free` and `Handgun`, 30 joints):

| Build | A frame |
|---|---|
| b260 (the joints written every frame) | 0.35 ms |
| b261 (written only when the pose's numbers change, when another writer turned a bone, and once a second) | **0.05 ms** |

The arm mesh keeps each joint in its parent's frame, so a pose once written stays on the hand as it moves: the right
hand moved 25 cm and turned 30 / 20 / 10 degrees, its joints still read the file's numbers with no joint written in
between `[verified-live 2027-01-01, b261, n=1]`. The turn maths (angles to a turn and back) is the engine's own formula
written out in the plugin, checked by the live test reading the bones back: 0.0 degrees off.

The half's meter on b259 named the cause: reading the app's `evp.json` inside the frame took up to 1.55 ms (the app
rewrites it in place three times a second). So the shared half got `UseFileThread`: a thread of its own looks at the
files, the frame only reads what that thread last saw. Every game on the half gets this.

## 7. Open points

1. **How the held hand LOOKS is not judged**: its wrist is at the socket, its turn is the controller's. Tefa's eye, and
   his numbers per row (the app needs three sliders for `tx` `ty` `tz`; first turns per row could be built in).
2. **The app's hold on the rifle's bolt** needs the rifle locked in the left hand first (`rhbolt.cpp` does that in play).
3. On the long guns a left grip anywhere in the two-hand cone is taken by `twohand.cpp`: the `port` row is never the
   half's own dock there (spot `pump` / `front grip`).
4. **Timings** (the shot clock and the kick) and the app's **pull of a part** (only the pistol's slide open / shut and
   our own guns' parts) are not built or not tried.
5. The tommy gun's bolt and the sawn-off's lever have hand code of their own that the half is not told about (`Docked`).
6. `ik.cpp` is 863 lines (it was 836; the soft budget is 800): fix later, with the next split of the arm code.
7. While a finger lerp of the pack's runs (the trigger or a grip going down or up) both hands' pose joints are written
   again every frame of it; not measured on its own.
