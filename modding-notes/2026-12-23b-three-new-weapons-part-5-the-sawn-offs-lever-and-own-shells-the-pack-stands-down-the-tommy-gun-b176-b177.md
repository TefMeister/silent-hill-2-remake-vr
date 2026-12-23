# Three new weapons, part 5: the sawn-off's lever and own shells, the pack stands down, the tommy gun (b176, b177) [SH2-107]

2026-12-23 10:25 - 10:50, /lm, Build PC, Fable. Two starts on the pretend headset (OpenXR Simulator + VR Bench), save
`prison-armory-all-weapons`; one start meant for the REAL headset ran flat (the headset had gone to sleep: nothing
tested there). Installed at the end: **b177** (= b176 + one log line put right). Nothing was worn.

Tefa's answers, 2026-12-23, word for word: *"12 4 shells 13 left hand LG on the lever, also LG+LT on the front handle
to hold the weapon in left hand, then RG to flick the lever with right hand 14 please do the tommy gun too, then save
a prompt for tests."*

Every line is `[verified-live 2026-12-23, n=1 session, pretend headset]` unless it carries another tag.
Tools, step files and pictures: `dev-archive/recon/2026-12-23-new-weapons-part-4/`.

## 1. The sawn-off (`sawnoff.cpp`, new)

- **4 shells** (the table's clip and the parts file's `set clip 4`).
- **The lever is owed after every shot**; the trigger waits (a dry click). Two ways to work it, both ran:
  - the LEFT hand: a left grip within 16 cm of the lever part, the hand 9 cm away and back (or let go after the full
    pull): `left grip on the lever (8 cm from it)`, `LEVER WORKED (the left hand, out and back)`, the next shot fired;
  - the RIGHT hand: the left hand on the front with LG + LT (the two-handed hold), a right grip press:
    `right grip with the left hand holding the front: the lever flicks` (0.3 s by itself), `LEVER WORKED`, the next
    shot fired. While LG + LT hold the front the right grip is the lever's (`claims_rg`), not a holster's.
  The lever part swings with the hand `[compile-verified]`: it was NOT seen (it is under the hand in the side picture
  `b176-sawnoff-lever-down.jpg`, taken with the dev command `sawnoff part lever 60`).
- **Its own shells**: left hip + left grip = a shell in the hand; let go within 18 cm of the part `gate`: `SHELL IN at
  8.6 cm: 1 -> 2 of 4; carried 12 -> 11`, twice. The game's `ShotgunAmmo` read 51 before and after every sawn-off run.
- **The pack stands down for it**: the reader's edits of `shotgun_pump.lua`, `shotgun_reload.lua`, `sh2vr_bridge.lua`
  are in `mod/` and installed; `sawnoff.cpp` sends the event `sh2vr_newgun` with the gun's name on a change and once a
  second (`the pack is told: the sawn-off is in hand, its shotgun scripts stand down`). With it: no `trigger refused:
  the shotgun needs its pump` for ours any more, no 12 gauge spent, the pack's shell script silent.
  **The game's own shotgun afterwards, same run**: a short press draws it, a shot, `trigger refused ... pump`, the pump
  gesture opens the gate, the next shot: as before the edits.
- **The reader's worry, the game's own after-shot "prepare" turning James**: James's actor rotation read 0 / 0 / 0
  before and after a shot `[measured, weak: it read 0 at every moment, so it may not be the value that would move]`.
  Nothing odd in the log or the pictures. **Tefa's wear decides** (does a sawn-off shot turn or jerk the body).
- A blocked trigger plays the game's dry click and its log line says "is empty": wording only.

## 2. The tommy gun (`tommy.cpp`, new; a third row of the table, on the PISTOL's class)

Why the pistol's class: a magazine gun that one hand can hold, and the pistol-class road is the proven one (the
revolver). The cost: to `twohand.cpp` and the pack it is a one-handed gun (no two-handed hold yet).

- **The left shoulder** (`HOLSTER_SHORT_GUN`, new): a short press = the tommy gun, a press held 0.4 s = the game's
  rifle with the long buzz, a press with either in hand = back. All four ran. While the tommy gun is not owned the
  spot draws the rifle at the press, as before `[compile-verified]`.
- Tefa, 2026-12-23, while this was written up: *"tommy gun is the only one in the game that needs auto fire"*. That is
  how it is built: `fire.cpp` asks `tommy::auto_fire()` alone; every other gun fires once per pull.
- **A held trigger keeps firing**: 9 shots in a 1.0 s hold, 4 in 0.4 s (`TOMMY_INTERVAL_S` 0.09). 30 -> 21 rounds.
- **The magazine by hand**: B = out (`the magazine out with 21 round(s) in it: back to the carried count (111 now)`),
  the trigger then only clicks; left hip + left grip = a magazine in the hand; let go within 18 cm of the part `mag`:
  `MAGAZINE IN at 10.0 cm: 30 round(s) in it of 30; carried 111 -> 81`. The pistol's `HandgunAmmo` 42 before and after.
- **The look**: the reader's Blender stand-in by script (`tools/blender/tommy_standin.py`; 8 OBJ parts, 1,784
  triangles, 79 cm, a straight 30-round magazine, a finned barrel), in the pistol's frame, no turn. Picture
  `b176-tommy-side.jpg`: in James's right hand, stock back, foregrip and magazine down, the right way round.
- Not built: the bolt's slide (`set bolt_cm`), a rack after a new magazine, the left hand on the foregrip, a sound, a
  muzzle flash of its own (the pistol's is used), damage and spread of its own (the pistol's).

## 3. Other changes

- When the game takes the slot back by itself, ours is now KEPT hidden like at a put-away (it was destroyed).
- `ammo.cpp`: the empty pose is asked only of a pistol-class gun (no refusal line per sawn-off draw).
- All three guns are made ready at the level's start (71.7 / 35.7 / 8.5 ms), each draw 0.2 - 0.3 ms, shown 99 - 174 ms
  after the draw.
- b177: after a lever cycle finished while the grip was still held, letting go logged "not worked" and a fail event
  for Ghost Hand; now a plain "the lever let go".
- `newgun.cpp` is at 796 lines (the soft limit is 800): the split is the next no-game job, before anything is added.

## 4. Ghost Hand's report of the b176 run

Quality good; "the game's left hand wanders up to 11.4 cm from its usual place": the left hand docked on the front,
the lever and the pouch steps of the robot, expected. Right hand 0.5 cm.

## 5. Not done, and not judged

- The REAL headset: the last start found it asleep (`XR_ERROR_FORM_FACTOR_UNAVAILABLE`); b176 / b177 ran only on the
  pretend headset. b175's real-headset results (note 2026-12-23a) stand for the draws.
- Damage to an enemy with the sawn-off and the tommy gun (the armory save has none).
- A save without the game's pistol / shotgun for the new guns (the ALONE road ran for the revolver only).
- The reader's hazards 5 (the left hand goes to the hidden shotgun mesh's `Holder_L`, 26 cm up, and the two-handed
  hold slides it as on a pump) and 7 are open.
- Everything a hand and an eye must judge: the list in `claude-memory/next/silent-hill-2-remake-vr.md`, prompt AQ.

## The reader (one background helper, static only)

Job C (the stand-down edits): applied and run, section 1. Job D (the tommy gun's stand-in): used, section 2. Nothing
static is queued for it now: what is left needs hands in a headset.
