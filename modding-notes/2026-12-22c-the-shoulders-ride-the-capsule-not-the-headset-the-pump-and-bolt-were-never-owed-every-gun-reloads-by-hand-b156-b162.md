# The shoulders ride the capsule, not the headset; the pump and the bolt were never owed; every gun reloads by hand (2026-12-22c, Build PC, /lm, Fable, the pretend headset with VR Bench, b156 to b162)

Tefa, 2026-12-22: *"can you go over the stiffness of hands, the cuffs and hands coming through the sleeves and see if
you can get every gun to reload manually and the hand to sit firmly on the weapon"*. Rows SH2-080, SH2-063, SH2-102,
SH2-103, SH2-104. Nobody wore anything here: every result is the robot's (VR Bench) on the OpenXR Simulator, from
the save `prison-armory-all-weapons`. **Installed at the end: b162.**

## 1. What changed for everyone (on by default)

| What | Where | Proof |
| --- | --- | --- |
| **The pump and the bolt are owed after every shot again.** The mod's own trigger fires the gun past the pack's after-shot hook, so the pack never learned of a shot: two pulls gave two shots, shotgun and rifle `[verified-live 2026-12-22, simulator, n=1 each, b160]`. Now `fire.cpp` tells the pack of each long-gun shot at the next tick (Lua event `sh2vr_shot`), and `shotgun_pump.lua` / `rifle_bolt.lua` have `lockFromPlugin`. | `fire.cpp`, `sh2vr_bridge.lua`, `shotgun_pump.lua`, `rifle_bolt.lua` | b161: shot, then "trigger refused: the shotgun needs its pump / bolt first" `[verified-live, simulator, n=3]` |
| **The pump counts whenever the mod holds the shotgun in two hands.** The pack asked for the REAL controller within 6 cm of the pump bone (`shotgun_pump_grab_dist` 6.0) while `twohand.cpp` puts the drawn hand on the pump from anywhere 12 to 90 cm up the barrel: a pump could look held and not count. The grips message now carries `TH=1` and the pump takes it as "on the pump". | `bridge.cpp`, `sh2vr_bridge.lua`, `shotgun_pump.lua` | b162: fire, refused, pump (LG on the front, LT, 16 cm back and forward), fire: 3 of 3 `[verified-live, simulator, n=3]`; b161 without it: 0 of 1 |

The way out if a pump or bolt will not work for a real hand: a file `sh2vr_noshotgate.txt` in the profile (the pack is
then not told of shots, as before b161).

## 2. The robot's reload round, gun by gun (b162) `[verified-live 2026-12-22, simulator, n=1 round each]`

- **Pistol** (C++, `reload.cpp` / `rack.cpp`): drawn at the right hip, 10 shots, B = magazine out, left grip at the
  ammo spot = a magazine in the hand, to the seat = in (10 rounds, 42 -> 32 carried), "slide NEEDED", left grip 4 cm
  from the slide = hand on, 12 cm back, forward = "it fires again". Passed first time, no change needed.
- **Shotgun** (the pack's Lua): 3 shells from the ammo spot to the port, 3 of 3 in (let go within 16 cm of the port);
  fire / pump as in section 1.
- **Rifle** (the pack's Lua): fire, the second pull gives no shot, the bolt by the LEFT hand (grip at the bolt, 20 cm
  back), fire again, 4 times; empty; 3 rounds from the ammo spot to the chamber, bolt, fire (the count read 2 after
  that shot). NOT run: the bolt by the right hand with the rifle locked (`rhbolt.cpp`).
- The steps files are in `dev-archive/recon/2026-12-22c-hands-and-reloads/` and play with `dev-archive/tools/sim/robot.py`.

Open: a holster draw is sometimes refused by the game ("input mode 14"), three times in a row here (with a pump owed,
right after a pump, and from an empty hand right after putting the shotgun back), then fine four times. Probably a
draw asked while the game is still busy with the last weapon move `[hypothesis]`. A retry for a second or two in
`holsters.cpp` is the likely cure; not built.

## 3. The shoulders: the biggest find `[measured 2026-12-22, simulator, b159/b160]`

The arm copy hangs on James's capsule. A new measuring line (`sh2vr_arms.txt`, `probe <seconds>`), with a follower
component on the headset (the game's camera is NOT the headset: it read 167 cm off), says on the pretend headset:

- the shoulders' middle sat **80 cm below the headset**, and the shoulder line was **turned 90 degrees** from it;
- each arm is 58.0 cm long (shoulder bone to hand bone);
- with both hands held mirrored, 45 cm ahead at chest height, the left arm was asked to reach 61 cm and the right
  82 cm: the right hand stopped 24 cm short of its controller, the left 3 cm.

Whether Tefa's real headset reads the same is NOT known: the 90 degrees may be the simulator's (James's body does not
turn with its head there), the 80 cm depends on how the headset's height maps onto James. But a shoulder far below
and off the headset is exactly Tefa's *"it stops short, way too short, I can probably extend my real arm another 50
cm"* and *"the elbow is too short and turned down too much"*. **One wear with `probe 5` in the file gives his numbers.**

Built behind keys in `sh2vr_arms.txt`, all off without the file:

| Key | What | Proof on the robot |
| --- | --- | --- |
| `headanchor <down> <back> <follow>` | the shoulders hang under the headset: the arm copy is turned and moved each tick (`armanchor.cpp`) | `headanchor 22 8 0.2`: the line reads 0 right, -8 ahead, -22 above, 0 degrees; the mirrored hands ask 45.6 and 47.9 cm, both in reach |
| `stretch <cm>` | the arm lengthens to the controller when it is out of reach (`ikstretch.cpp`; SH2-063) | `stretch 30`: the hand bone off its target 0.00 cm wherever the miss was under 30 (before: 14.8 and 29.9 cm) |
| `jacket <bend> <roll> <back cm>` | the bone `<side>_jacket_sleeve` takes a share of the hand's bend and roll | almost nothing to see: see section 4 |
| `wristzero 1` | the wrist counted from the rest pose | not needed: at rest the old count reads 12 and 2 degrees `[disproved]` the idea that the two bone frames are not lined up |
| `shoulder x y z`, `elbow 0..1` | the copy's place on the capsule and the elbow's steer, live | not run |

`ik.cpp` is at 826 lines (soft limit 800): the next change there starts with the split planned in the 2026-11-19 note.

## 4. The cuffs `[measured from pictures, simulator, left hand, n=1 sheet each]`

Sheet `d-left-asis.jpg` (the left wrist eight ways, b156, shoulders on the capsule): fine flat, up 45, up 80 and rolled
+90; **bent down 60 and bent in 60 the hand comes out through the SIDE of the green cuff; rolled -90 the sleeve
swallows the hand.** `f-sheet.jpg`: the green cuff is skinned to `l_wrist_Offset` / `l_sleeve_master` and its four
children (the old sleeve rule at full share swings the whole cuff), NOT to `l_jacket_sleeve` (driving that one to the
full barely moves anything). The whole bone list is `bones.txt` there (388 bones).

The mod's log reads the left wrist's bend at 111 to 144 degrees for those robot poses with the shoulders on the
capsule: no real wrist bends that far. With `headanchor` on (`h-small.jpg`) the arm comes from a real shoulder and
the same eight poses look far better; bent in is fine, bent down the hand leaves the cuff cleanly; rolled -90 the
hand is still half under the sleeve. So most of "the hands come through the sleeves" on the robot is the low,
turned shoulder forcing absurd wrist bends `[inferred from the two sheets]`. What is left (the roll) is the cuff's
own shares: the next step is the sleeve rule's numbers (`sh2vr_sleeve.txt`) judged WITH the head anchor on.

## 5. The firm hand `[measured, simulator]`

- The gun is a child of the arm copy's right hand bone: the right hand and a one-handed gun cannot part. What parts
  is the hand from the CONTROLLER when the arm is out of reach (section 3): `stretch` and `headanchor` are the cures.
- The left hand on the shotgun's pump while the robot pumps: `twohand.cpp`'s own line reads **mean 5 cm, most 8.7 cm**
  between the drawn hand and the drawn gun's grip spot, and 8 / 16 cm to its last target. Not worked on yet; the
  robot's pump is quicker than a hand's. Next: the same line with `headanchor` on, then the gun drawn at the hand.

## 6. Builds

b156 the arms file (probe, stretch, shoulder, elbow) · b157 + jacket · b158 + wristzero and the rest-pose line · b159
+ the headset follower in the probe · b160 + headanchor · b161 + the shot told to the pack · **b162** + the pump by
the two-handed hold (installed). None hung or crashed. The pictures not kept in the repo are in the local build
folder on D: (`recon-raw/2026-12-22c-hands-and-reloads`).

## 7. Seen in the last log, not looked into

- `params: sh2vr_front_grips.json not found` once per start: the saved front grips (frontgrip.cpp) are not in the profile's data folder, so the left hand on a long gun uses the gun's live `Holder_L` socket only and the saved finger pose may be missing. To check with SH2-104.
- Ghost Hand, the last run (353 s): the right hand wanders 0.3 cm from the controller, the LEFT 8.1 cm with 10 jumps (the pump and bolt rides by the robot).
