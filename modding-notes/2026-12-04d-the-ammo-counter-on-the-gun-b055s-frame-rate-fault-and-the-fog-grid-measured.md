# 2026-12-04, afternoon: the ammo counter on the gun, b055's own frame-rate fault, the fog's grid measured alone (b056)

Session: the same window as the day's three notes (claimed as /lm), Fable, the pretend headset (OpenXR Simulator, VR
Bench for the hands), Tefa at work. Build **b056**, installed, unworn. b055 must not be worn: see 2.

## What Tefa said (his words)

"Lukasblaster7 also had the ammo counter on the right side of the gun, can you do that too, and earlier you said there
is work to be done on the fog still, not it's thickness but how its calculated - can you work on that on your own?"

(The earlier "leave the RG shows ammo counter out" stands: that was the counter shown while the right grip is held.
This one is there whenever a gun is in the hand.)

## 1. The ammo counter on the right side of the gun (`ammocounter.cpp`) `[verified-live 2026-12-04, simulator + VR Bench, n=1]`

LukasBlaster7's own counter is not in the copy of his scripts we hold (no ammo display in them): built from scratch.

- The game has its own read-out: `RangedWeaponDetails_Widget_C` (native parent `SHGameplayRangedWeaponDetailsWidget`),
  a part of its HUD, "rounds in the gun | rounds carried" in the game's own lettering. The game shows it only in its
  aim stance, which the mod never asks for, so it has never been seen in VR.
- A second copy of that widget is made by the game's own widget library (`WidgetBlueprintLibrary.Create`) and put in
  the world by a `WidgetComponent` on the right controller. The engine's 3D-widget materials are in the game.
- A copy made this way is nobody's: its `OwnerCharacterPlay` is empty and it draws nothing. With the owner written
  in and the game's own event called (`ProcessEquippedWeaponModifiedEvent(the weapon manager)`) it showed "10 | 42".
  It hides itself 2 s after each change (`NotificationTime`): raised, it stays.
- It is not bound to the game's events (the HUD binds its own one), so the plugin calls that event whenever the gun,
  its rounds or the carried rounds change, and once a second. One shot: "10|42" became "9|42".
- Drawn unlit it is a dark grey against a wall the flashlight lights; a brightness of 8 makes it a light grey.
- Shown with a gun in the hand, not in a menu, not while the pack hides the hands (cutscenes).
- **`sh2vr_ammocounter.txt`** in the profile, read every 2 s: `on forward right up pitch yaw roll size brightness`
  (cm on the right controller, degrees). The start: `1 4 6 3 0 180 0 0.05 8`.
- Cost: nothing readable (the plugin's own line: holsters 0.03 ms with it showing).
- ⚠️ Not known: where it sits against a real hand's gun (the robot's hand has no grip tilt), whether it is readable
  in the headset at that size, whether it is too bright in the dark. On the controller, not on the gun's model: a long
  gun turned by the left hand leaves it where the right hand is. The shotgun and the rifle were not looked at.
- ⚠️ An empty `WidgetComponent` added to the pawn by the connector, and the connector's `inspect` of a widget (2,000
  lines back), are best not repeated: nothing broke, but the second is useless and long.

## 2. b055's own fault: 95 ms a frame after the first pause `[verified-live 2026-12-04, n=1 before, n=1 after]`

b055's cure for the stale class address (note 2026-12-04c) looked a class up by name again every 250 ms, and on every
call while the class was unloaded. A lookup by name that fails walks every object the game has: about 85 ms. From the
moment the pause menu's class was unloaded (some seconds after the first pause closed) every frame took 95 ms; the
plugin's own cost line said it: `buttons 85.61`. Not seen during b055's tests because nobody looked at the frame time
after the pauses. **My mistake, caught before Tefa wore it.**

b056:
- the pause menu is found through its NATIVE parent class, `SHInGameMenuWidget`, which never unloads (the engine's
  object list gives a parent class the instances of its children: asked for `SHFlashlight`, got the `Flashlight_BP_C`);
- `find_class`: a native class is found once; any other is kept while the engine still knows the object at that
  address, and otherwise looked up by name at most once every 3 s (a class that is missing costs one 85 ms hitch
  every 3 s at worst, only while something asks for it);
- after: three pauses, one of them 75 s after the others, `MENU` / `PLAY` each time, 11.3 to 11.4 ms a frame
  throughout, `buttons 0.04`.

## 3. The fog's grid, measured alone `[measured 2026-12-04, simulator 4096 x 2240, r.ScreenPercentage 75, n=1 A/B/A each]`

The question was not the fog's thickness (it buys nothing: the morning's note) but how finely it is worked out:
slices in depth (`r.VolumetricFog.GridSizeZ`, the game's 148) and the size of its cells on screen
(`r.VolumetricFog.GridPixelSize`, the game's 8). `dev-archive/recon/2026-12-04c-fog-grid/`.

| where | setting | frame time saved | still picture against its own noise |
| --- | --- | --- | --- |
| street, 16.3 ms | slices 96 + cells 10 | **2.30 ms** | 1.2 x |
| street | slices 64 + cells 10 | **2.85 ms** | 1.4 x |
| street | slices 48 + cells 10 | 3.07 ms | 1.6 x |
| street | (the morning) the whole volumetric fog off | 3.43 ms | 5.3 x |
| street | slices 64 + cells 10 + history weight 0.95 | 2.72 ms | 1.2 x |
| street | depth distribution 64 (was 32) | 0.32 ms | 0.9 x |
| street | history weight 0.95; upsample jitter 1 | nothing | - |
| prison gun room, flashlight on, 13.1 ms | the whole volumetric fog off | 1.00 ms | 2.0 x |
| prison | slices 96 / slices 64 / cells 10 | 0.30 / 0.53 / 0.28 ms | 1.0 / 1.1 / 0.9 x |
| prison | slices 64 + cells 10 | 0.58 ms | 0.9 x |

- In the street the two together save more than the morning's single steps added up (1.36 + 0.94 = 2.30; 1.98 + 0.94
  = 2.92 against 2.85): they add. Slices 64 with cells 10 takes away five sixths of what the fog costs there.
- Indoors the fog costs a third of the street's and the same settings save in proportion.
- The first prison run's rows 2 to 7 are void: the game's "Your controller has been disconnected" box came up in the
  middle (VR Bench was on) and paused it; the run was repeated with VR Bench off.
- **After a head turn** (`fogtrail.py`: the head turned 12 degrees, a picture 0.2 s later against the settled one,
  8 turns each): the game's own 1.78 and 1.75 levels; slices 96 + cells 10: 1.76; slices 64 + cells 10: 1.81; with
  history 0.95: 1.83 (spread 0.1 each; the picture's own noise standing still: 0.7). No difference outside the
  spread. ⚠️ A proxy: one turn, one place, a flat picture of one eye; it cannot see what Tefa called "swam" at cells
  12 (not measured here), and it says nothing about the fog's far end. (The script's first version took its picture
  before the turn had reached it and measured the difference between two views, 17 levels: those rows are void.)
- **Not switched on.** The morning's TEST block left the fog's grid out on Tefa's word (cells 8 fine, 12 swam). The
  two pairs are in `sh2vr_devcvars.txt` as lines with a `#` in front: taking it off one pair is the whole test, live.
  The first try: slices 96 + cells 10.

## Tools

- `dev-archive/recon/2026-12-04c-fog-grid/fogtrail.py`, the `.tsv` files beside it; `sweep2.py` (2026-12-03c) for
  the costs; `vb_sim` (Lanes' VR Bench) turns the pretend head and takes its pictures from a script.
- For cost sweeps keep VR Bench OFF (the disconnect box); read the frame time after EVERY change to the button
  layer's checks, not only its log lines.
