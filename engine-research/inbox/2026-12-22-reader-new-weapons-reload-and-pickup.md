# Reader: the rifle's hand reload, a pickup at coordinates, the ammo-count map [SH2-107, part 2]

2026-12-22, background reader, second round. Static only: nothing launched, attached, built, deployed or committed.
`[measured]` = read in a file; `[inferred-static]` = deduced. Paths: `L/` = `mod/UnrealVRMod/SHProto-Win64-Shipping/scripts/`,
`S/` = `dev-archive/native/src/`. Game files: names and numbers only.

Correction to the first reader file (`...-class-lists-and-pistol-values.md`): the gun blueprints' own variable
counts are **9 / 15 / 9** (pistol / shotgun / rifle), not 10 / 16 / 10. Slot 0 is the blueprint's graph frame (an empty
struct, two bytes), which I had read as two one-byte values. No decoded game value changes. `[measured]`

## 1. How the rifle reloads by hand today

**It is the pack's Lua, not our C++.** Our C++ has only the pistol's magazine (`S/reload.cpp`) and slide
(`S/rack.cpp`). The rifle and shotgun shells are `L/rifle_reload.lua` and `L/shotgun_reload.lua`; the bolt and pump
are `L/rifle_bolt.lua`, `L/shotgun_pump.lua`. `[measured]`

### The rifle's gesture, step by step (`L/rifle_reload.lua`, `[measured]`)

| # | What the player does | Needs | What the script does | Lines |
| --- | --- | --- | --- | --- |
| 0 | has the rifle out | weapon's full name contains "WeaponRifle"; read through pawn `Mesh.AnimScriptInstance.WeaponManageCmbSubcomp.EquippedWeapon` | everything below runs only then | 134-159 |
| 0b | (gun empty) | `HasAnyAmmoInClip()` false | stops the game's own reload montage (`SHAnimMontagePlayer` named "RangedReload": `StopRequest(0)`), posts the stop-reload sound event, zeroes BOTH triggers on the pad | 286-337, 672-688 |
| 1 | left hand to the left hip | within 18 cm of a point from the headset: right -20, up -35, forward 10 (leaves the zone at 28 cm) | marks "in the hip zone" | 37-41, 349-368, 717-727 |
| 2 | presses the LEFT GRIP there | a fresh press; the real grip from the plugin (`SH2VR_GRIP_L`, sent by `sh2vr_grips`), not the pad; room in the gun; ammo carried; the bolt not held | a shell mesh (`SniperRifle_Shell_01_A`) appears on the left controller; 0.45 s before the hip works again | 21-26, 703, 729-741, 514-541 |
| 3 | carries it, grip HELD | – | shell follows the hand | 713-715 |
| 4 | LETS GO of the grip at the loading port | within 18 cm of socket `FX_Chamber` (fallbacks `bone_shell`, `bone_root`, `FX_muzzle`), moved 4 down and 2 back | one round goes in (below) | 389-434, 743-759 |
| 4b | lets go anywhere else | – | shell vanishes, nothing spent | 760-765 |
| 5 | repeats 1-4 per round | – | one round per hip grab | – |

**How one round is added** (`insertShell`, 543-611): read the int at weapon **+0xBB4**, write +1 (capped at
`WeaponClipSize`) at 556-562; confirm with `HasAnyAmmoInClip()`; then **`RemoveItem(ammo row, 1, false)`** on the pawn's
`Items` component (572; helper 231-252; count via `GetItemCount`, 216-229); either failing rolls the write back
(567, 574). Then `SetOutOfAmmo(false)` on the gun mesh's anim instance (579-584), the bolt is told a chambering is
owed if the gun was empty (594-596), a buzz and the rattle sound (600-601).
**Where the carried ammo comes from**: the weapon's own `WeaponAmmoItem.RowName` (fallback "RifleAmmo"), 195-214.

The shotgun is the same shape: zone and grip identical, dock = socket `bone_forearm` within 16 cm
(`L/shotgun_reload.lua:27`, `:33`), press `:685`, release `:695`, write `:541`, `RemoveItem` `:223`.

### Our C++ pistol, for comparison (`[measured]`)

- Quest B drops the magazine: `S/reload.cpp:279` → `drop` `:167-175` (rounds remembered, gun set to 0).
- Left grip pressed in the hip spot takes a magazine: `:282`; the spot is `holsters::left_hand_to_spot_cm`
  (`S/holsters.cpp:413-419`) with `HIP_RIGHT/UP/FORWARD_CM` -20 / -35 / 10, enter 18, leave 28
  (`S/settings.h:758-759`; test at `S/reload.cpp:270-272`); 0.5 s between grabs (`S/settings.h:772`).
- Grip held; within 18 cm (`MAG_DOCK_CM`, `S/settings.h:757`) of socket `magazine_joint` it goes in: `S/reload.cpp:298`
  → `insert` `:217-234`: `ammo::take_carried` (`S/ammo.cpp:78-88`: `GetItemCount` / `RemoveItem` on the pawn's `Items`,
  row from the weapon's `WeaponAmmoItem`, `S/ammo.cpp:56-68`), `ammo::fill` (`S/ammo.cpp:96-100` → `set_rounds`
  `:44-48`, the int at +0xBB4, `S/settings.h:735`). Letting go early drops it: `S/reload.cpp:285-291`.
- An empty gun then owes a slide rack: `S/reload.cpp:230` → `rack::need` `S/rack.cpp:73-76`; the trigger waits:
  `S/fire.cpp:233`.

### A revolver version beside reload.cpp (`[inferred-static]`)

1. New `revolver.cpp`, ticked right after `reload::tick` / `rack::tick` (`S/plugin.cpp:146-147`); it runs only while
   `newgun::in_hand()`.
2. Hip spot and grip exactly as the pistol: `holsters::left_hand_to_spot_cm(HIP_*)`, `input::grip_pressed(false)`,
   `input::grip(false)`. The gesture is the rifle's: grip at the hip = one round in the hand, let go (or come
   within reach) at the cylinder = +1.
3. One round in: `ammo::set_rounds(newgun::actor(), n + 1)` then `ammo::out_of_ammo_visual(w, false)` (or
   `ammo::fill`), capped by `ammo::clip_size(w)` (6: `S/newgun.cpp:220`). `ammo::known_gun` accepts it (pistol class).
4. Carried ammo: `ammo::take_carried(w, 1)` works today but spends **HandgunAmmo** (our actor inherits the pistol's
   `WeaponAmmoItem`). Own revolver rounds need either a counter kept by the plugin (like `g_rounds`,
   `S/newgun.cpp:51`) or a real Items row; a row name that is not in the table makes `GetItemCount` fail.
5. Dock point: the pistol's mesh has no cylinder socket. Use the cylinder part's own component
   (`K2_GetComponentLocation` of that entry in the parts list, `S/newgun.cpp:123-159`), reach about 18 cm.
6. Stand-downs (each is a one-line change; treat the revolver as "no pistol in hand"):
   - `S/reload.cpp:261`: `!gun::is_pistol(w)` → also when `newgun::in_hand()` (else Quest B drops a "magazine").
   - `S/rack.cpp:90`: the same (else an empty cylinder parks a slide rack and the trigger waits for it).
   - `S/fire.cpp:228`: the game's own reload button is kept out only while `reload::managed()`; once reload.cpp
     stands down that is false, so add `|| newgun::in_hand()` or the game's pistol reload can start on our gun.
   - `S/fire.cpp:233`: add the revolver's own "busy" (round in the hand / cylinder open) beside `rack::needed()`.
   - `S/fire.cpp:242` (empty → click, never the weapon's fire) already does the right thing.
7. Nothing to change in the pack: the rifle / shotgun scripts match "WeaponRifle" / "WeaponShotgun" only; the
   pack's own pistol reload already stands down for the plugin (`L/main.lua:3103`); `L/main.lua:878` only picks a
   reticle offset by "WeaponPistol".
8. `S/evplink.cpp:158-161` will still call it gun 1 (the pistol) until it is told otherwise.

## 2. A pickup in the world at coordinates

**The class** `[measured]`: `ItemBase_BP_C`
(`BlueprintGeneratedClass /Game/Game/Gameplay/Interactions/Items/ItemBase_BP.ItemBase_BP_C`), parent `SHItem`. It is
the only blueprint child of `SHItem` in the unpacked set. No level files are in the unpacked set, so which class each
placed pickup uses was not read directly; `[inferred-static]` this generic one serves every row (there is no
per-item pickup blueprint, e.g. none for HandgunAmmo), each placed copy differing only in `ItemData.RowName` and
`Quantity`. `SHCharacterPlayItemsComponent.DefaultItemClass` and `SHItemSpawner` (which has no class field of its own)
most likely point at it `[inferred-static]`.

**What the class already carries** `[measured, its defaults]`:
- `ItemData.DataTable` = `Items_DT` (already set); `ItemData.RowName` = None; `Quantity` not stored (the C++
  default, most likely 1).
- Parts, all made by the C++ parent: `Mesh` (StaticMeshComponent, on the root, no mesh assigned),
  `InteractionGeneric` (on the root), `InteractionProximitySphere` (radius 200, profile `NP_OverlapOnlyPawn`, its
  overlaps bound to `ProcessProximityBeginOverlap` / `ProcessProximityEndOverlap`), `InteractionDetectable` +
  `InteractionDetectableShape` (box 45 x 45 x 60, profile `Detectable`), `InteractionIcon`, `InteractionManager`,
  `GameplayMapObject`, `EmissiveDataHelper`, `AudioComponent` (grab sound `Play_Item_PickUp`).
- Its construction script is 57 bytes and its BeginPlay graph 151 bytes: debug text only. `[inferred-static]` So the
  mesh comes from the row (`Mesh`, `MeshWorldScale`) in the C++ parent, at construction or BeginPlay.

**What to set on a deferred spawn** `[inferred-static]`, before `FinishSpawningActor`:
- `ItemData`: struct of 16 bytes: table pointer (8) then row name (8), the layout `S/ammo.cpp:60-65` already uses
  for `WeaponAmmoItem`. Leave the table (the class default is Items_DT; check it is not null), write the row name
  ("HandgunAmmo", "Pistol" ...).
- `Quantity` (int).
- Leave `bWasCollected` false, `bCollectDifferentItems` false, `ForceGrabOnly` false.
- If the mesh does not show: the row was read at construction, before our write. Then set the row on the class
  default object for the length of the spawn, or call the engine's `RerunConstructionScripts`, or set the mesh by
  hand (`SetStaticMesh` on `Mesh`). Rows whose `Mesh` is a skeletal mesh (the Rifle row: `Sniper_Rifle_01_Skeletal`)
  will not fit a static mesh component; ammo rows and the Pistol row (`Handgun_01_A`) are plain.
- Unknown: whether a pickup that no level knows is written into the save (collected state is likely kept per
  placed actor). A run-time pickup may come back after a load.

**Collecting: the names found** `[measured, name tables / export lists]`:
- On the pickup: event `BlueprintImplementableCollected` (the C++ parent calls it), delegate `OnCollected`
  (the blueprint's own dispatcher), names `ItemCollected`, `Interact`, `Hover`, `ProcessProximityBeginOverlap`,
  `ProcessProximityEndOverlap`.
- On the grab part (`SHInteractionGenericComponent`): delegates `OnGrabbedByCharacterBP`, `OnReleasedByCharacterBP`,
  `OnHeldByCharacterBP`, `OnProcessInput`.
- On a spawner: `RuntimeItemSpawnedEvent`, `RuntimeItemCollectedEvent`, `SpawnedItemPtr`, `bShouldRespawnItem`.
- On the player's items part: `CollectedItems`, `NewCollectedItems`, `OnEquipmentItemSpawnedBlueprintEvent`;
  functions known from our source: `GetItemCount`, `RemoveItem`. A weapon answers `GetItemDataRowName`
  (`S/newgun.cpp:76`).
- **No "AddItem / CollectItem / Collect" function name is in any unpacked name table** (the blueprints never call
  one; the C++ does it). Get it from the live class's function list (`SHCharacterPlayItemsComponent`, `SHItem`).
- Other item actors seen: `SHItemsContainer` (first-aid kit, casket, hollow book: a lid, then attached `SHItem`s
  through `SetupAttachedItems` / `RefreshAttachedItems`), `FakeItem_BP_C` (an "investigate only" stand-in with
  `ItemsToCollect`), `SHBossfightItemsManager`.

## 3. `SHRangedCmbSubcomp.WeaponsAmmoCounts`: keyed by class or by row?

**Not answerable from the files.** `[measured]` The class map's map types are broken (see the first file); the
unpacked blueprints never name the map; the only earlier line on it (`modding-notes/2026-10-24b`, `[reported]`) says
it "mirrors" the int at +0xBB4 and that writing the map alone does not change `HasAnyAmmoInClip`.
`[inferred-static]` Leaning row name: the game's saves hold names (`CollectedItems` is name + quantity), and the
manager's `LastUsed...` fields are names. Our gun's row reads None, so a put-away with ours in the slot would
at worst write a "None" entry.
Cheapest live answer: ask the running game for the property's key type (the connector's type / inspect read of
`SHRangedCmbSubcomp`), or read the map once after putting the real pistol away.
