# Reader's note: grip zones from the game's own sockets (EVP step 4, row SH2-105)

2026-12-22, written by the session's background reader. Nothing was run, built or launched. Line numbers are the b162
source and the app as they stood on disk this afternoon.

Tags: `[read from code]`, `[measured in a note: <note>]`, `[reported]` (someone else's number, not ours), `[inferred]`.

Paths: plugin = `dev-archive/native/src/`, pack = `mod/UnrealVRMod/SHProto-Win64-Shipping/`, app =
`~/github-backups/enhanced-vr-presence/app/`, Village's game half =
`~/github-backups/visceral-re8-vr/dev-archive/rebuild2/native/src/`.

## The four things that decide how this is built

1. **The app shows a row only for six fixed ids**: `mag`, `mag-hc`, `well`, `part`, `slide-left`, `grip`
   (`TabZones.cs:17` `ZONE_ROWS`; the rows are looked up by id at `:170` and `:289`). A zone sent under any other id
   ("pump", "bolt", "port") is read, can be picked with the mouse, but never gets a row or tuners. So the pump and the
   bolt go out as `part`, the loading port as `well`, the front hold as `grip`.
2. **The row `part` is written into zones.json under the key `slide`** for every game but The Darkness
   (`Zones.cs:19` `FileKey`). Silent Hill 2's reader must look for `slide` when it wants the tuned numbers of `part`,
   or the sliders will seem dead. The row's title is also fixed: `part` reads "slide, right" (`Zones.cs:26`), on the
   shotgun and rifle too, until the app gets a Silent Hill 2 line there.
3. **A zone's place must be in the same space as `cam_w`**, and `evplink.cpp` writes `cam_w` in the ROOM (metres,
   +Y up). The sockets are in the game's world (cm, +Z up). The plugin already owns the conversion:
   `ghosthand.cpp:95-116` `update_map` / `world_to_room` (world to room through the two controllers, known in both
   spaces). It is private to ghosthand.cpp today: it has to move to a shared place (a small `roommap.h`) before zones
   can be written. It assumes 1 game cm = 1 room cm (`* 0.01`, `ghosthand.cpp:110`) and needs the hands at least
   15 cm apart once (`GHOST_MAP_MIN_CM`, `settings.h:786`).
4. **Silent Hill 2's long guns have no "zone" for the front hand today.** `twohand.cpp:216-224` takes the gun's front
   when the left hand is 12 to 90 cm from the right hand and within 50 degrees of the barrel: a cone, not a ball. The
   hand is then put on the socket `Holder_L` wherever it was. A `grip` zone at `Holder_L` can be SHOWN and tuned, but it
   only starts to matter if `twohand.cpp` is changed to ask it. Say so in the tab's first build: `grip` on the long
   guns is a picture of where the hand will sit, not the rule that takes it. `[read from code]`

## Per gun: what the plugin and the pack already use

Gun numbers are the link's own (`evplink.cpp` `gun_number`, `settings_evp.h` `EVP_GUN_WORDS`): 1 pistol, 2 shotgun,
3 rifle, found by a word in the weapon's class name.

### Gun 1, the pistol: class `WeaponPistol_BP_C` (`settings.h:742` `PISTOL_CLASS`; `gun.cpp:29-32`)

| Socket / bone | Used for | Where | Numbers |
|---|---|---|---|
| `slide_joint` | the slide: where the left hand takes it, and the start of the barrel line | `settings.h:743`; `rack.cpp:43`, `:96-131`, `:164-175` | take within 22 cm (`SLIDE_GRAB_CM`, `settings.h:749`); a full pull 12 cm (`SLIDE_TRAVEL_CM`, `:750`). Both `[reported]` (LukasBlaster7's numbers, design note 2026-10-24b section 2) and since `[measured in a note: 2026-12-22c section 2]`: the robot took the slide from 4 cm and pulled 12 cm, it fired again, n=1 |
| `FX_muzzle` | the far end of the barrel line (slide to muzzle) | `settings.h:745`; `rack.cpp:44` | none |
| `magazine_joint` | the magazine's seat: a magazine brought this close goes in; the hand stays on it while LG is held | `settings.h:744`; `reload.cpp:194`, `:208`, `:295-298` | within 18 cm (`MAG_DOCK_CM`, `settings.h:757`) `[reported]`, and `[measured in a note: 2026-12-22c section 2]` one robot round, n=1 |
| `magazine_joint`, `magazine_socket_joint` | bones hidden while the magazine is out; the hand magazine is a copy of the pistol with only these kept | `settings.h:746`, `:768-770`; `reload.cpp:53-61`, `:79-133` | none |
| `Holder`, `offset_joint` | ancestors of the magazine bone, kept unhidden in the hand copy | `settings.h:770` | none |

The hand's fit on the slide is "in the slide socket's frame": place 0 0 0, roll 90 (`settings.h:754-755`); the pack's
own sliders are different numbers (`data/sh2_config.json:62-67`: -7.4 / 1.6 / 4.0 cm, pitch 100). `[read from code]`
Not there: a "take the magazine out of the gun by hand" zone. B drops the magazine (`reload.cpp`), so `mag` has no job
on the pistol today.

### Gun 2, the shotgun: class `WeaponShotgun_Alt_D_BP_C` (`settings.h:736` `RELOAD_GUN_CLASSES`)

Its mesh's bones, read live: Holder, bone_root, bone_trigger, FX_muzzle, Holder_L, FX_Chamber, bone_forearm,
bone_chamber, bone_magazine, bone_shell_02, bone_shell_01 `[measured in a note: 2026-11-05b, "Found"]`.

| Socket / bone | Used for | Where | Numbers |
|---|---|---|---|
| `Holder_L` | the game's own left-hand spot; our drawn left hand bone is put exactly there while two-handed, read live each view, so it rides the pump | `settings.h:467` `FRONT_GRIP_SOCKET`; `frontgrip.cpp:159-166`, `:191-206`; `twohand.cpp:356`, `:367` | sits 5.7 / 26.1 / -1.4 cm from the gun's frame; the game's own hand bone 5.8 / 26.2 / -1.5 `[measured in a note: 2026-11-05b, n=2]`. On the pump the drawn hand was mean 5 cm, most 8.7 cm from this spot while the robot pumped `[measured in a note: 2026-12-22c section 5]` |
| `bone_forearm` | the pump handle: the pack's pump (`shotgun_pump.lua:50`) and the anchor of its loading port (`shotgun_reload.lua:27`, `:375`) | the pack | pump: take within 13.3 cm by the script (`shotgun_pump.lua:38`), 6.0 cm by the pack's setting (`data/sh2_config.json:94`; note 2026-12-22c section 1 says the 6 cm was what really applied); a pull of 8 cm (`shotgun_pump.lua:39`). Since b162 the pump also counts whenever our two-handed hold is on (`TH=1`) `[measured in a note: 2026-12-22c section 1, n=3]` |
| loading port = `bone_forearm` moved 8 cm down and 4 cm back | a shell let go this close goes in | `shotgun_reload.lua:33-35`, `:375-388`, `:660` | within 16 cm by the script, 18 cm by the pack's setting (`data/sh2_config.json:95`); the robot's shells went in "within 16 cm" `[measured in a note: 2026-12-22c section 2]` |
| the barrel = the mesh's own +Y | the two-handed aim, the hand's slide with the pump | `settings.h:436` `TWO_HAND_BARREL_AXIS` | the hand slides back up to 10 cm (`TWO_HAND_PUMP_SLIDE_CM`, `settings.h:448`) `[read from code]` |

### Gun 3, the rifle: class `WeaponRifle_BP_C` (`settings.h:736`; `rhbolt.cpp:61`)

Its mesh's bones: Holder, bone_root, bone_shell, bone_bullet, bone_lock, bone_safety, bone_trigger, FX_muzzle,
Holder_L, FX_Chamber `[reported]` (listed in the pack's `rifle_bolt.lua:15-16` as read with the connector; not in a
note of ours).

| Socket / bone | Used for | Where | Numbers |
|---|---|---|---|
| `Holder_L` | as on the shotgun: the left hand's spot on the fore-end; the hand stays put there (no slide) | `settings.h:467`; `frontgrip.cpp`; `rhbolt.cpp:274-280` | no measured place for the rifle in any note |
| `bone_lock` | the bolt. Right hand: with the rifle locked in the left hand (LT), RG puts the right hand on it and works it (`rhbolt.cpp:140-160`, `:246-251`, `:288-289`). Left hand: the pack's bolt (`rifle_bolt.lua:52`) | `settings.h:782` `RH_BOLT_SOCKET` | right hand: a stroke of 8 cm (`RH_BOLT_TRAVEL_CM`, `settings.h:779`); NO reach number: RG takes the bolt from anywhere once locked. Left hand: take within 16 cm by the script (`rifle_bolt.lua:44`), 15 cm by the pack's setting (`data/sh2_config.json:77`); travel 10 by the script (`:45`), 7 by the setting (`:78`). The robot worked the left-hand bolt with a 20 cm pull, 4 times `[measured in a note: 2026-12-22c section 2]`; the right-hand bolt was NOT run there |
| `FX_Chamber` (then `bone_shell`, the root, the muzzle), moved down and back by the pack's two numbers | the loading port: a round let go this close goes in. It overlaps the bolt (`rifle_bolt.lua:85`) | `rifle_reload.lua:34`, `:389-410`, `:708` | within 18 cm (`rifle_reload.lua:42`; `data/sh2_config.json:79`) `[reported]`; 3 rounds in by the robot `[measured in a note: 2026-12-22c section 2]` |

For all three guns the body-side numbers (the ammo spot at the hip: 20 cm left, 35 down, 10 forward of the head, in
within 18, out past 28: `settings.h:758-759`) belong to the Holsters tab, not to grip zones.

## The proposed zone list

Sizes are the plugin's or the pack's own reach numbers, so the first sphere drawn is exactly today's rule. `r` is
written in METRES in the state file.

| Gun | id (the app's row) | Anchor | Radius | Is it today's rule? |
|---|---|---|---|---|
| 1 pistol | `part` | `slide_joint` | 22 cm (`SLIDE_GRAB_CM`) | yes: `rack.cpp:109-110` measures the left controller to this point |
| 1 pistol | `well` | `magazine_joint` | 18 cm (`MAG_DOCK_CM`) | yes: `reload.cpp:295-298` |
| 2 shotgun | `grip` | `Holder_L` | 10 cm (no number of ours; Village's long-gun grip is 10 cm, `leftgrip.cpp:40` `GRIP_ZONE_M`) | no: a picture of where the hand sits (point 4 above) |
| 2 shotgun | `part` | `bone_forearm` | 6 cm (the pack's setting) | half: the pack's own take; since b162 the two-handed hold counts instead |
| 2 shotgun | `well` | `bone_forearm` + 8 cm down + 4 cm back | 18 cm (the pack's setting; 16 in the script) | yes, but the rule lives in the pack's Lua |
| 3 rifle | `grip` | `Holder_L` | 10 cm (as the shotgun) | no: a picture |
| 3 rifle | `part` | `bone_lock` | 15 cm (the pack's setting; 16 in the script) | yes for the LEFT-hand bolt (the pack); the right-hand bolt has no reach |
| 3 rifle | `well` | `FX_Chamber` (+ the pack's down / back) | 18 cm | yes, in the pack's Lua |

Left out on purpose: `mag`, `mag-hc`, `slide-left` (nothing in Silent Hill 2 does those jobs today).

Two honest limits:
- The pack's numbers (shotgun and rifle `part` and `well`) live in the pack's settings file and its Lua. A slider in
  the app can only move them if the plugin hands the tuned number to the pack (a Lua event, like `sh2vr_grips`) or the
  rule is moved into C++. Until then those four rows SHOW the rule and do not change it. Only the pistol's two rows can
  be made live by reading zones.json in `rack.cpp` / `reload.cpp`.
- The app's place sliders are "millimetres right, up, forward in the gun's own axes" (`Zones.cs:78-83`, x is LEFT in
  the file). For a socket-anchored zone the offset should be laid along the gun: forward = toward `FX_muzzle` (the
  pistol's line, `rack.cpp:44`) or the mesh's +Y (the long guns, `settings.h:436`); which mesh axis is "up" and which
  is "left" is not written down anywhere `[inferred]`: one run with a +20 mm step on each slider settles it.

## The exact shapes the app reads and writes

### A zone entry in `evp_state.json` (the game writes, the app reads)

```json
"zones": [ {"id": "part", "w": [0.1234, 1.2345, -0.2345], "r": 0.2200, "fitted": true} ]
```

| Field | Meaning | Read at | If missing |
|---|---|---|---|
| the list `zones` | every zone of the gun in hand | `Link.cs:336` | no zones; the tab says "This gun has no grip zones." (`TabZones.cs:182`) |
| `id` (text) | the row's name; must be one of the six in point 1 to get a row | `Link.cs:342-343` | the entry is skipped |
| `w` (3 numbers or more) | the zone's middle, metres, in the same space as `cam_w` / `gun_w` (for Silent Hill 2: the room) | `Link.cs:341-343` | the entry is skipped |
| `r` (number) | its size (radius), metres | `Link.cs:344` | 0.1 |
| `fitted` (true / false) | false greys the row out ("not fitted", `TabZones.cs:176`, `:293`) | `Link.cs:344` | true |

The class it lands in: `ZoneSeen` (`Link.cs:23-28`). Village's writer, for the exact text: `puppet.cpp:389-396`
(`{"id":"%s","w":[%.5f,%.5f,%.5f],"r":%.4f,"fitted":%s}`), fed by `leftgrip.cpp:480-486` (`zones_now`: the slide goes
out as "part", the reload's well as "well").

Read beside it, for the tab to work fully:
- `gun` (number): the zones.json group the sliders write to (`TabZones.cs:236` `ZoneGroup`; 0 = "default").
  `Link.cs:262`.
- `zone` (text): the zone the app's held hand is on; `dock` (number, not 0 = "holds it as in play"); `puppet`, `lg`.
  `Link.cs:263-268`; shown at `TabZones.cs:324`. `evplink.cpp` sends `"zone":""`, `puppet` false, no `dock` today, so the
  tab will say "the hand is on its way" if HAND ON is pressed.
- `tabs` must name `"zones"` for the tab's page to show (`Link.cs:273-274`; PORTING.md step 2).

### `zones.json` (the app writes, the game reads)

```json
{
  "default": { "well": {"x": 0.0, "y": -0.114, "z": -0.02, "r": 0.16} },
  "1": {
    "slide": {"x": 0.0, "y": 0.01, "z": 0.0, "r": 0.2, "len": 0.05, "axis": "z"},
    "well":  {"r": 0.15}
  },
  "aim": { }
}
```

| Part | Meaning | Written at |
|---|---|---|
| top key = the gun's number as text (`"1"`, `"2"`, `"3"`) or `"default"` | the gun's own numbers win over `default` | `TabZones.cs:236`; resolved at `Zones.cs:68-76` |
| second key = the row's file key: `slide` for the row `part`, else the row's own name | see point 2 | `Zones.cs:19` |
| `x`, `y`, `z` | the zone's offset from its anchor, METRES, in the gun's own axes; **+x points LEFT** (the app shows "right" as -x). All three are written together once any is set, rounded to 0.1 mm | `Zones.cs:122-124` |
| `r` | size, metres, kept between 0.010 and 0.400 | `Zones.cs:117-120` |
| `len` | length of a stretched zone, metres, 0 = a ball, at most 0.300 | `Zones.cs:113-115`, `:92` |
| `axis` | `"x"`, `"y"` or `"z"` (along the barrel, the default): which way a stretched zone lies | `Zones.cs:106` |
| `on` | read by Village's game half only (`leftgrip.cpp:249`); the app never writes it | none |
| `aim` (top level) | the Weapon tab's seven numbers per gun (PORTING.md step 7); not part of the zones | another tab |

The file is replaced whole through a side file `zones.json.evp-new` (`Zones.cs:46-56`), so a reader never sees half
of it; Village looks at its write time every 50 ms (`leftgrip.cpp:35`, `:210-218`) and reads the gun's own numbers over
`default` (`leftgrip.cpp:243-251`).

Beside it: `zones_open.json` = `{ "key": "<row or empty>", "t": <unix seconds> }` (`Zones.cs:157-164`), rewritten at
every pick and about once a second while a row is open (`TabZones.cs:205`, `:297`); Village drops the sphere after
3 s without a rewrite (`leftgrip.cpp:203-208`). Silent Hill 2 draws no spheres, so this file can be ignored at first.

And in `evp.json` (the app's beat file, `Link.cs:205-208`) HAND ON writes `"puppet": true, "lg": true,
"zone": "<row>"` (`TabZones.cs:221`); HAND FREE and closing the row clear all three (`:193`, `:229`).

## HAND ON in Silent Hill 2: what stands in the way

PORTING.md's rule (step 9): a held hand is a swap of the hand's SOURCE in front of the game part's own hand code.
In sh2vr there is no single source: the controllers' places are read through `controllers::find` in `ik.cpp:468`,
`twohand.cpp:112`, `rhbolt.cpp:59`, `gun.cpp:47-50`, `doorpush.cpp:186` and more, and the pack's pump, bolt and
loading read the real controller in Lua. The left grip is read in `rack.cpp:101`, `reload.cpp:274`,
`holsters.cpp:326`, `:420`. `[read from code]`

Two ways, cheapest first:
1. **From outside, no plugin change:** the robot's left controller (VR Bench) is moved to the zone's `w` (already room
   metres) and its grip pressed. Every rule of the plugin and the pack then runs as in play. `[inferred]`
2. **Inside:** `ik::override_left(true, place, turn)` (`ik.cpp:808`) puts the drawn hand anywhere, but `rack.cpp` and
   `twohand.cpp` write the same override each tick, and the gestures themselves would not start (they read the
   controller, not the drawn hand). Only good for "show the hand at the zone's middle".

## What I could not find

- Any measured place of `slide_joint`, `magazine_joint`, `bone_forearm`, `bone_lock` or `FX_Chamber` in a gun's own
  frame. Only `Holder_L` on the shotgun has numbers (note 2026-11-05b). The zones do not need them (sockets are read
  live), but a test that checks "the zone sits on the part" has nothing to compare against yet.
- The pistol's bone list in a note of ours (the names in `settings.h:743-770` are LukasBlaster7's `[reported]`; they
  work in play, so they exist).
- Where the pump's reach really comes from at run time (script 13.3, setting 6.0, or a marker's own
  `activation_distance`, `shotgun_pump.lua:918-922`): the note says 6 cm applied; I did not see it in a log.
- A Silent Hill 2 branch in the app for the row titles (`Zones.cs:21-34`) or the gun's name in the tab's info line
  (`TabZones.cs:322` says "gun 1"): not there today.
- engine-research holds nothing on sockets beyond `ENGINE-DOSSIER.md:40-41` and `:133-135` (the same names, the gun
  mesh being a child of our arm copy's `hand_r_bn`).
