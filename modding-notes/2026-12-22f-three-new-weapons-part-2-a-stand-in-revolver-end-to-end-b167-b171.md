# Three new weapons, part 2: a stand-in revolver, end to end on the pretend headset (b167 - b171) [SH2-107]

2026-12-22, /lm, Build PC, Fable. Pretend headset (OpenXR Simulator + VR Bench). Installed at the end: **b171**.
Part 1 (no game running) is `2026-12-22e-three-new-weapons-can-it-be-done-part-1-no-game-running.md`.

## The answer

**Yes, a weapon can be added.** `[verified-live 2026-12-22, n=1 session, pretend headset]` for each of the five steps
below; nothing was worn, so how it looks and feels in the real headset is not known. The route is part 1's route (b):
a second gun of the pistol's class, made by the plugin at run time. No packed mod, nothing new installed, no game file
changed.

| Step | What was asked | Result | Build |
| --- | --- | --- | --- |
| 1 | The game accepts a second gun of the pistol's class as the weapon in hand, with our own mesh parts | yes | b167, b168 |
| 2 | It fires and hurts an enemy | yes: 180 -> 130 -> 80, twice (b169 and b171) | b169 |
| 3 | It reloads by hand, rounds into the cylinder one by one | yes: 4 -> 5 -> 6, carried 30 -> 28 | b169 |
| 4 | It sits in a holster spot | yes: an own spot at the chest, draw / put back / draw | b171 |
| 5 | It lies in the world as a pickup at coordinates | yes: taken by a right grip at the place given in a file | b170, b171 |

## How it works (the code: `dev-archive/native/src/newgun.cpp`, `revolver.cpp`)

**The gun.** The engine's deferred spawn (`GameplayStatics.BeginDeferredActorSpawnFromClass` + `FinishSpawningActor`)
makes a second `WeaponPistol_BP_C`, owner the pawn, `OwnerCharacter` set before BeginPlay. It is hung where the game's
pistol hangs (the pawn's `CharacterMesh0`, socket `hand_r_socket`) and written into the one place the game keeps "the
weapon in hand": `SHWeaponManageCmbSubcomp.EquippedWeapon` (offset 56). From then on `[verified-live]`:
- the ranged part's `GetEquippedRangedWeapon` returns it, so every module of ours follows it (`gun::equipped()`);
- the weapon's own fire (virtual slot 0x750) shoots it; the headset's right trigger fires it through `fire.cpp`; the
  game's `OnFirePerformed` and shell events run;
- its rounds (the int at +0xBB4) and its `WeaponClipSize` (set to 6) are its own object's: the real pistol's are untouched.
- The game's name for it (`GetItemDataRowName`, `GetEquippedWeaponName`) is **None**: the row name is not a reflected
  field. Nothing needed it so far.

**Draw and away.** Draw: the game is asked for its own Pistol first (`RequestEquipWeapon("Pistol", instant)`), then
ours takes the slot and the game's actor waits, hidden. Away: the game's actor goes back into the slot BEFORE the game's
unequip, ours is destroyed, its rounds are kept by the plugin (`sh2vr_newgun_state.txt`: owned, rounds). When the game
takes the slot back by itself (another weapon drawn at a holster), ours and the hidden one are cleared away and the
rounds kept `[verified-live, n=2]`.
- What the game does at its own unequip with ours in the slot `[measured, b167]`: it only detaches it; the next equip
  spawns a FRESH pistol with the game's own stored rounds (10, not ours). So the two guns' rounds never mix.

**The look.** The pistol's own mesh is hidden (`SetMeshHidden`); ten parts from the engine's basic shapes (barrel,
drum, straps, grip, hammer, trigger, sight), one component per part, hang on the hidden mesh in its own frame and so
ride with the VR hand like the pistol does. They come from a text file read at run time (`sh2vr_newgun_parts.txt`; the
copy is `dev-archive/recon/2026-12-22f-new-weapons/revolver-parts.txt`), so a part can be moved with the game running.
The pistol mesh's frame `[measured]`: x forward, z up; muzzle 17.1 / 0 / 4.2 cm, slide 11.6 / 0 / 4.2, trigger
5.1 / 0 / 0.95, magazine -0.2 / 0.1 / -2.9 (tilted 14 degrees). Picture: `recon/2026-12-22f-new-weapons/b168-revolver-in-hand.jpg`.

**The reload (`revolver.cpp`).** B (right, upper) swings the drum out and the trigger waits; the left hand at the ammo
spot (left hip) + a fresh left grip takes one round; the grip let go within 18 cm of the drum puts it in (never past
six), let go elsewhere spends nothing; B shuts it. One round = the gun's rounds + 1 and one round off the carried
ammo through the game's own `RemoveItem`. The pistol's magazine (`reload.cpp`) and slide (`rack.cpp`) stand down for
our gun; the game's own reload button is kept out. Robot run: 8.2 cm from the drum, both rounds in `[verified-live, n=2 rounds]`.

**The holster spot.** An own spot apart from the table (like the map's): the middle of the chest, 0 / -15 / 18 cm from
the headset. A right grip there draws it, again puts it back. The first place tried (0 / -25 / 15) lay inside the right
hip's 26 cm leave ring and the hip took the press `[measured, b170]`.

**The pickup.** The same parts lying on their side at the world place in `sh2vr_newgun_pickup.txt` (x y z yaw), on an
unattached component of the pawn (made again after a load). The right hand within 30 cm + a fresh right grip: owned,
state saved, into the hand. The holsters ignore that grip (b171; in b170 the hip drew the pistol on the same press).

## What is NOT done, said plainly

- **Its own ammo.** The revolver spends the pistol's rounds (`HandgunAmmo`, the inherited ammo row). Tefa wants an own
  ammo kind per gun: either a counter kept by the plugin with its own pickups, or real rows (route a).
- **It needs the game's pistol.** The draw goes through the game's Pistol, and the pistol's class is only loaded once
  James owns one (on the first-encounter save `RequestEquipWeapon` said no and the class was not in memory). A revolver
  found before the pistol needs the class loaded by us (or real rows).
- **No inventory entry, no name, no picture, not in the game's saves**: owned and rounds live in our own file, one
  state for all saves.
- **A model from a file.** The parts are engine shapes. A bought model needs its parts read from mesh files: the
  engine's ProceduralMeshComponent takes arrays, which our call helper (`ue.cpp`) does not pass yet. Next build.
- **No moving parts but the drum's swing; no sounds of its own; the pistol's damage (50 a hit), spread and range.**
- **Not seen in the real headset.** The pictures on the pretend headset show the gun low in the view for the pistol
  too (the robot's arm), so the look was judged from one frame only.
- The chest spot is my stand-in's place: Tefa decides where it goes (or the wheel).

## Things learned on the way (each `[measured 2026-12-22]` unless tagged)

- **Giving items:** `SHCharacterPlayItemsComponent.CollectItem(row, quantity, flag)` adds an item by row name ("Pistol",
  "HandgunAmmo"); the same component has `SHDebug_Character_Items_GiveAllWeapons()`, `..._GiveAllItems()`,
  `..._Give(text)`, `..._UnlimitedAmmo()`. A pistol given this way arrives EMPTY. (The unlock-everything route: the
  debug calls were not run this session.)
- **An enemy's health:** `healthComponent` (class `MaiHealth`): `_Health` (a Lying Figure: 180), `SetHealth`, `Kill`,
  `IsDead`; `LastHitBy` on the enemy names who hit it. A pistol hit is 50.
- **Keeping James alive unattended on a save with enemies:** `CustomTimeDilation` 0.03 on the enemy: it nearly stands
  still, still takes hits, and its body follows a move. At 0 its body does not follow a move and shots miss.
  `recon/2026-12-22f-new-weapons/prep.py` does it the moment the level is up (the first-encounter save killed James in
  40 s without it).
- **A lowered gun's shot is not along the "perfect" line:** `GetRandomEndTraceLoc` ended about 15 degrees off
  `GetPerfectShootVector` with the focus at 0. At 1.5 m three of three shots missed, at 0.6 m they hit (the game's own
  pistol the same). `[hypothesis]` the unfocused spread; whether the real headset's aim narrows it was not looked at.
- `OnFirePerformed`'s parameter read as 0 / 0 / 0 for every shot, hits included: the "shot line" log line added in b169
  tells nothing and should come out.
- A Lying Figure at 30 of 180 takes no more hits from either gun (its downed state): compare guns on a fresh enemy.
- **On the street save the game has its Pistol in hand again right after ANY unequip**, the plain pistol's own
  included, enemy alive or removed. At the armory the hands stayed empty at the moment of the put-away (not watched for
  longer). `[hypothesis]` the game's danger state; to watch at the armory.
- The connector cannot spawn an actor properly (its call cannot fill a class parameter) and cannot load a class that is
  not in memory; the plugin's own call helper can do the first.
- The live checker cried RIDER FAIL / COLLECTOR FAIL in two starts and took it back 15 - 30 s later (both were working).

## The reader (one background helper, static only)

Two reports, both in `engine-research/inbox/`: `2026-12-22-reader-new-weapons-class-lists-and-pistol-values.md`
(the classes' fields, the three guns' decoded numbers, which of our modules find the gun how) and
`2026-12-22-reader-new-weapons-reload-and-pickup.md` (the rifle's reload step by step, the game's own pickup class
`ItemBase_BP_C`). Used: the stand-down points for the pistol's slide and magazine, the fire.cpp lines for the reload
button, the hip spot numbers, the one-round recipe. Not used yet: the game's own pickup actor (route a).

## Tools made

`recon/2026-12-22f-new-weapons/`: `ng.sh` (one command to the probe, its log lines back), `hurt.py` (the enemy onto the
gun's line, shots, its health), `prep.py`, `again.sh` (the same build once more with prep), the robot's step files
(`revolver-reload.txt`, `pickup-then-holster.txt`), the three patch scripts of b169 - b171.

## Next

1. A model from files: arrays in `ue.cpp`'s call, ProceduralMeshComponent, a stand-in revolver made in Blender with its
   parts apart (never Meshy), the hammer and trigger moving.
2. Its own ammo kind (a plugin counter + an ammo pickup), and the draw without the game's pistol.
3. The sawn-off on the shotgun's class (two shells, break open), then the tommy gun (held trigger).
4. Route (a), real rows in a packed mod, for the inventory, the saves and the game's own pickups.
5. Tefa wears it once: b171 has the stand-in at the chest spot on every save where James has the pistol.
