# Three new weapons (revolver, tommy gun, sawn-off): can it be done? Part 1, no game running [SH2-107]

2026-12-22, /pd, Build PC, installed build b166 (nothing installed or changed by this note).

Tefa: "a revolver, tommy gun and a sawn off shotgun"; the models "ready to use in unreal and unity, and all moving
parts are separate"; "right now i just need to know if we can add them"; "their own ammo ... 20 gauge for sawn off and
12 gauge for the normal one".

## The short answer

**Very likely yes** `[inferred-static 2026-12-22]`. Not proven: nothing was run. The game describes every item and
every weapon in tables and classes that a mod can add to, and it ships the parts needed to draw a mesh of our own at
run time. The first live test (part 2) is what turns this into a yes or a no.

## How the game makes up a weapon (read from the game's class map, a .usmap dumped 2026-12-21; `[inferred-static]`)

The class map was turned into text with a small script of ours (48,407 lines; 1,846 enums, 9,673 types). What it shows:

| Piece | Type | What it holds |
| --- | --- | --- |
| The item | row of `SHItemDataStruct` in the **Items table**, key = the row name ("Pistol", "HandgunAmmo") | `Type` (`ESHItemTypeEnum`: MeleeWeapon 2, RangedWeapon 3, Ammunition 4 ...), `IsStackable`, `Mesh` + `MeshWorldScale` (the pickup's and the inventory's model), `InventoryTexture`, `DisplayName`, `Description`, the look-at-it (investigation) settings |
| The weapon | row of `SHItemWeaponDataStruct` in the **Weapons table**, same key | `CustomClass` (the gun's own class), the `Animations` maps, `HitReactionMaps`, `CrosshairWidgetClass` |
| Where the tables are named | `SHItemsSettings` (settings object) | `ItemsDataTable`, `WeaponsDataTable`, `EquipmentDataTable`, `UseablesDataTable`, `MapsDataTable`, `CombineItemsRecipesDataTable` |
| The order of the guns | `SHWeaponManageCmbSubcompSettings` (data asset) | `MeleeWeaponsOrder`, `RangedWeaponsOrder`: lists of row names |
| The gun in the hand | a class from `SHItemWeaponRanged` (`WeaponPistol_BP_C` ...) | `WeaponAmmoItem` (row of its ammo), `WeaponClipSize`, `ReloadAmmoAddedPerNotify`, the damage class and falloff, the spreads, `NumberOfTracesPerShoot` (pellets), `MaxShootDistance`, recoil curves, fire / reload animations, `MeshAsset`, `EquipAttachSocket` |
| What James carries | `SHCharacterPlayItemsComponent.CollectedItems` | a list of (`ItemRowName`, `Quantity`): by NAME, so a save holds names, not numbers |
| A pickup in the world | `SHItem` actor: `ItemData` (row) + `Quantity`; or `SHItemSpawner`: `ItemToSpawnData` (row + quantity) | so a pickup is "an actor that names a row": it can be spawned at coordinates |
| Equipping | `SHWeaponManageCmbSubcomp.RequestEquipWeapon(row, instant)` | by row name; our holsters already call it (`holsters.cpp`) |

Hard-wired to three guns: the input actions `SwitchWeaponPistol / Shotgun / Rifle` (flat-screen keys). Our mod does not
use them: holsters and the wheel equip by row name.

Also in the game: `ProceduralMeshComponent` + `KismetProceduralMeshLibrary`, and the Geometry Script libraries. A mesh
can be built from numbers at run time, one component per rigid part (slide, cylinder, magazine, trigger), with no cooked
file at all. Our wire stand-ins already spawn and place mesh components at run time (`wirestandin.cpp`).

## What other people's mods prove (web, 2026-12-22; `[reported]`)

- Weapon replacers with wholly new models exist on Nexus Mods (the "banana gun", a Samurai Edge handgun), installed in
  the `~mods` folder beside the game's packed files: a new cooked mesh loads in this game.
- Weapon balance mods change damage and magazine size: the guns' numbers can be overridden from a mod file.
- Nobody was found who ADDED a fourth gun as a new item (searched; not found is not proof of absence).

## The three routes

**(a) A real new weapon in the game's own tables (a packed mod).** A new Items row and Weapons row per gun, a row per
new ammo kind, a gun class copied from the pistol / shotgun with its own numbers, the cooked mesh, and the three rows
added to `RangedWeaponsOrder`.
- Needs: the game's tables unpacked (a small tool, retoc, to read the game's .utoc / .ucas), an editor for unpacked
  assets (UAssetGUI, with our class map), and for the bought models the Unreal editor 5.1 to cook them (free, large).
- Gives: the gun in the inventory with name and picture, its own ammo counted and saved by the game, pickups by the
  game's own actors, damage through the game's own shot.
- Can go wrong: packing for this engine version is reported as "varying results"; a whole-table replacement clashes
  with any other mod that replaces the same table; a save made with the new rows names rows the plain game does not
  know (test saves only; what the plain game does with such a save is unknown).

**(b) A copy at run time (plugin only, no packed mod).** The plugin spawns a second gun of an existing class (pistol for
the revolver, shotgun for the sawn-off), hides its mesh, hangs our own mesh parts on it, and sets its numbers
(clip size, pellets, spread, damage range) on that one object. Ammo counted by the plugin, or by rows added to the
tables in memory.
- Needs: nothing new installed for a stand-in; the model's parts as plain mesh files the plugin reads.
- Gives: in the hand, fires, hurts, reloads by hand, on day one of part 2.
- Can go wrong: the game equips by row name, and a second gun of the same row may not be "the equipped weapon" to the
  game (aim, fire gates); adding rows to a table in memory is not offered by the engine in a shipped game and is the
  risky part; no inventory picture.

**(c) A weapon wholly ours.** Our mesh on our own hand, the plugin's own shot through the game's damage call, ammo and
pickups kept by the plugin (its own file, its own pickup that the hand grabs).
- Needs: the damage call found and proven (the game's shot at the weapon's slot 0x750 belongs to a weapon object, so a
  hidden pistol may still have to stand behind it).
- Gives: full freedom (automatic fire, break-open); never touches the game's tables or saves.
- Can go wrong: enemies' hit reactions, sound, noise for enemies, the HUD, the inventory: each rebuilt by hand.

## Which first, and why

**(b) for the first proof, then (a) for the real thing.** (b) answers Tefa's question soonest and with nothing new
installed: one stand-in revolver in the hand that fires and hurts. If the game refuses a second gun of the pistol's row,
that is learned in one run. (a) is the route the finished guns should live on (inventory, saves, own ammo), and it needs
the game's real tables read first.

Per gun `[hypothesis]`:
- **Revolver:** nearest to the pistol; no magazine, rounds into the cylinder one by one (the rifle's reload shape).
- **Sawn-off:** the shotgun's class with two shells and wider spread; breaks open, no pump; 20 gauge = a new ammo row.
- **Tommy gun:** the game has no automatic gun. The plugin repeats the weapon's own fire while the trigger is held
  (the direct-fire door in `fire.cpp` already calls it once); the hardest of the three.

VR makes this lighter than it would be flat: James's own gun animations are not needed, since the mod draws the arms
and docks the hands itself.

## Added the same day, after Tefa's yes to the unpacking tool: the game's real tables, read

retoc v0.1.5 (checksum matched its release file) kept in `D:\Tools-sh2\retoc`; the game's weapon, item and table files
unpacked to `D:\Tools-sh2\sh2-unpacked` (about 8 GB, the game's own files: never to GitHub). 4,504 files converted,
0 failed `[measured 2026-12-22]`. What they show `[inferred-static]`, names read from the files, values not yet decoded:

- `/Game/Game/Gameplay/Data/Items/Items_DT`: the Items table (150 KB). Per gun and per ammo kind: a mesh
  (`Handgun_01_A`, `shotgun_05_A`, `Sniper_Rifle_01_Skeletal`, `HandgunAmmoClosed_01_A`, `ShotgunAmmo_01_B`,
  `SniperRifleAmmo_01_A`), an inventory picture (`Pistol_Inv_TB`, `HandgunAmmo_Inv_TB` ...), a sound switch
  (`Item_Type-Pistol`, `Item_Type-Ammo_Pistol` ...), and James's look-at-it animations.
- `/Game/Game/Gameplay/Data/Items/WeaponItems_DT`: the Weapons table (13 KB). Six rows: Chainsaw, IronPipe, Pistol,
  Rifle, Shotgun, WoodenPlank. Each names its class (`WeaponPistol_BP`, `WeaponShotgun_Alt_D_BP`, `WeaponRifle_BP` ...),
  James's animation sets per pose (Normal, Injured, InDanger, InWater), dodges, and a crosshair widget.
- `/Game/Game/Gameplay/Data/Character/Combat/WeaponManagementSettings_DA`: the order of the guns, about 1 KB, a plain
  list of row names (it also names `LabOW_GreatKnife`).
- The gun classes are small: `WeaponPistol_BP` is 23 KB + 16 KB.
- Also there: `CombineItemsRecipes_DT`, `EquipmentItems_DT`, `MapItems_DT`, `Useables_DT`.

What this changes: route (a) is firmer. The three files a new gun must be added to are small and now on disk, and the
Chainsaw is a weapon that sits in the same tables beside the launch guns. A new row can borrow the pistol's animation
sets, crosshair and sound switch by name, so a first row needs no new animation or sound. Still to prove: that a
changed table packed back for this engine version loads in the game.

## Not done, and why

- The tables' VALUES are not decoded yet (the gun classes' numbers, each row's fields): that needs an asset editor
  (UAssetGUI with our class map), not yet on this PC.
- Nothing was run. Every line above is from the class map, our own code and the web.

## For Tefa's models (first list; part 3 finishes it)

FBX (or glTF) with textures as PNG; every moving part its own object with its pivot on the hinge or slide line
(cylinder, crane, hammer, trigger, magazine, bolt, barrels, latch); real-world scale; one material per gun if possible.
Bought models never go to GitHub.
