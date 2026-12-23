# Reader: class lists, the pistol's real values, and which of our modules see a second pistol [SH2-107, part 2]

2026-12-22, background reader for the live session. Static only: nothing launched, attached, deployed or built.
Tags: `[measured]` = read in a file; `[inferred-static]` = deduced. Nothing here is from a running game.

Sources: the class map (`SHProto.usmap`, dumped 2026-12-21, kept on this PC only), its text form made by the part-1
script, the unpacked game files (on this PC only, never in a repo: names and numbers only below), our plugin source.

## 0. What the class map can and cannot give

- `[measured]` It holds property names and types only. **No functions and no byte offsets.**
- `[measured]` Its map types are broken: every map shows the NEXT property's type plus an "unknown" (0xFF) marker
  (e.g. `ReloadAnimsData` shows `SHCameraDataFull`, which is the type of the property after it). Map key/value types
  below were worked out from the bytes of the unpacked files instead.
- `[measured]` Blueprint classes (`WeaponPistol_BP_C` ...) are not in it; only the C++ classes.
- Reading the unpacked files with it works: schema index order is **derived class first, then each parent**
  `[measured: the weapon-order asset, three gun classes and both tables parse to the last byte but 4]`.

## 1. Fields (class map, `[measured]`)

**SHWeaponManageCmbSubcomp : SHCombatSubcomponentBase** — `Object EquippedWeapon`, `Name LastUsedWeapon`,
`Name LastUsedMeleeWeapon`, `Name LastUsedRangedWeapon`. Base: `Object OwnerCharacter`, `Object OwnerComponent`.

**SHRangedCmbSubcomp : SHCombatSubcomponentBase** — four multicast delegates (`OnRangedAimPointingActorChanged`,
`OnRangedFireSuccess`, `OnRangedFireOutOfAmmo`, `OnRangedReload`), `Map WeaponsAmmoCounts`,
`Map SingleActionWeaponReadySaves` (key/value types not readable).

**SHCharacterPlayCombatComponent : ActorComponent** — `ReceiveDamageEvent`, `CombatInputModeChangedEvent`,
`Byte ProjectileCollisionChannel`, `Object WeaponManageSettings`, `EnemiesManageSettings`, `DefenceSettings`,
`StruggleSettings`, `RangedAutoAimSettings`, `StressSettings`, `OwnerCharacter`, `Set OwnedSubcomponents`.

**SHCharacterPlayItemsComponent : ActorComponent** — `Object DefaultItemClass`, `NotesExecutiveClass`,
`ItemInvestigationExeClass`, `ReadableItemInvestigationExeClass`, `MapItemInvestigationExeClass`, two delegates
(`OnCollectedItemInvestigatedBlueprintEvent`, `OnEquipmentItemSpawnedBlueprintEvent`), `OwnerCharacter`, `ItemUseExe`,
`ItemExecutive`, `Array<Object> EquipmentActors`, `Array<SHCollectedItemData> CollectedItems`
(`Name ItemRowName`, `Int Quantity`), `Array<Name> SkipInvestigationItems`, `Map EquipmentStateValues`,
`Array<Name> NewCollectedItems`.

**SHItemEquipable : Actor** — `Object Mesh`, `SoftObject MeshAsset`, `Name EquipAttachSocket`,
`Vector EquipRelativeLocation`, `Vector EquipRelativeRotation`, `Object OwnerCharacter`.
(`SHItemEquipment : SHItemEquipable` adds nothing.)

**SHItemWeapon : SHItemEquipable** — `Object WeaponItemAudioComponent`, `Vector2D DamageRange`,
`Float AutoUnequipTime`, `Float AutoUnequipTimeInWater`, `SoftObject MeshAnimClass`,
`Float TargetingMinViewDotProduct`, `Object TargetingAngleScoreCurve`, `Object TargetingDistanceScoreCurve`,
`Bool bUseWeaponMovementSet`, `SHWeaponMovementSet WeaponMovementSet`, `Name AlternativeEquipAttachSocket`,
`Vector AlternativeEquipRelativeLocation`, `Vector AlternativeEquipRelativeRotation`, `SoftObject TraceHitFXMappings`,
`SoftObject TraceHitFXSpawnerClass`, `SoftObject HitFXSpawnerAkAudioEvent`, `SHMakeNoiseConfig HitNoiseConfig`.

**SHItemWeaponRanged : SHItemWeapon** (property count 56 in the class map, in order) — `RequiredCameraBlendAlpha`, `WeaponAmmoItem`
(DataTableRowHandle), `Int WeaponClipSize`, `Int ReloadAmmoAddedPerNotify`, `Bool bUseCustomInitalAmmoInWeapon`,
`Int CustomInitalAmmoInWeapon`, `Object damageClass`, `Object DamageFalloffCurve`, `FocusGainSpeed`,
`WeaponFocusAfterShoot`, `bResetFocusOnViewRotation`, `ViewRotationToResetFocus`, `bBlockGainFocusOnViewRotation`,
`ViewRotationToBlockGainFocus`, `bResetFocusOnMovement`, `MovementValueToResetFocus`, `bBlockGainFocusOnMovement`,
`MovementValueToBlockGainFocus`, `bLoseFocusOnMovement`, `MovementValueToLoseFocus`, `MovementLoseFocusSpeed`,
`Array<Object> RecoilCurves`, `SpreadUnfocusedMax/Min`, `SpreadFocusedMax/Min` (Vector2D), `Int NumberOfTracesPerShoot`,
`Bool bUseCircleUniformSpread`, `Float TraceRadius`, `Float MaxShootDistance`, `SoftObject FireWeaponAnim`,
`FireNoAmmoWeaponAnim`, `ReloadWeaponAnim`, `Float AutoAimMaxRange`, `Object AutoAimRangeToStrengthMappingCurve`,
`CharacterRotationInputScale`, `CharacterControlRotationInterpSpeed`, `AimMovementData`, `bUseReloadMovementData`,
`ReloadMovementData`, `FireAnimData`, `FireNoAmmoAnimData` (PlayAnimationData), `Map ReloadAnimsData`
(key = a name such as `ESHCombatPoseType::Normal`, value = PlayAnimationData `[measured in the pistol file]`),
`DefaultAimCameraData`, `Map PosesAimCameraData`, `AimCameraFOVData`, `AimCameraPostProcessConfig`, `AimCameraShake`,
`FireCameraShake`, `ForceFeedbackOnFire`, `ForceFeedbackOnOutOfAmmo`, `EffectHandle LightEffect`,
`PlayingAimCameraShake`, `PlayingFireCameraShake`, `RecoilCurveToUse`, `Object RegisteredFirePoint`.

**SHItemWeaponRangedSingleAction : SHItemWeaponRanged** (the rifle's and shotgun's parent, NOT the pistol's) —
`SoftObject SingleActionPrepareWeaponAnim`, `PlayAnimationData SingleActionPrepareAnimData`.

**SHItemWeaponMelee : SHItemWeapon** — `MeleeAttacksDataTable`, `MeleeSecondaryAttacksDataTable`,
`GroundAttackMaxViewPitch`, `StandingBehindRequiredDotProduct`, `ForceFeedbackOnDamage`, `LightEffect`, `CameraAnimExe`.

**SHItemBase : Actor** — `Object Mesh`, `Object AudioComponent`, `DataTableRowHandle ItemData`,
`OnExecutiveInitEvent`, `Object InteractingCharacter`.
**SHItem : SHItemBase** (the pickup) — `InteractionGeneric`, `InteractionProximitySphere`, `InteractionIcon`,
`InteractionDetectable`, `InteractionDetectableShape`, `InteractionManager`, `GameplayMapObject`, `EmissiveDataHelper`,
`Bool bCollectDifferentItems`, `Int Quantity`, `Array<SHItemAndQuantityHandle> DifferentItemsToCollect`,
`Bool ForceGrabOnly`, `Bool bWasCollected`.
**SHItemSpawner : Actor** — `DebugMeshPreview`, `DebugInteractionDetectableShapePreview`,
`Bool bAutoRespawnOnStreaming`, `SHItemAndQuantityHandle ItemToSpawnData` (`DataRowHandle` + `Int Quantity`),
`RuntimeItemSpawnedEvent`, `RuntimeItemCollectedEvent`, `Bool bShouldRespawnItem`, `Object SpawnedItemPtr`.
**SHItemExecutiveBase : Actor** — `OnFinished`, `OwnerCharacter`, `ItemContext`.

**SHItemsSettings : DeveloperSettings** — soft references `ItemsDataTable`, `WeaponsDataTable`, `EquipmentDataTable`,
`UseablesDataTable`, `MapsDataTable`, `CombineItemsRecipesDataTable`.
**SHWeaponManageCmbSubcompSettings : DataAsset** — `MeleeWeaponsOrder`, `RangedWeaponsOrder` (arrays of row handles).
**SHItemDataStruct** (Items row, 33 fields) and **SHItemWeaponDataStruct** (Weapons row: `CustomClass`,
`HitReactionMaps`, `Animations`, `DodgesMapping`, `ItemQuickGrabMapping`, `CrosshairWidgetClass`): as in part 1.
Other classes by name: `SHItemWeaponExtensionComponent` (no fields; `SHItemWeaponChainsawAnimsExtensionComponent`),
`SHAkItemWeaponRangedAudioComponent`, `SHRangedWeaponFXComponent`, `SHWeaponAnimInstance`, `SHInventoryRenderer`
(`Object Widget`), `SHGameplayRangedWeaponDetailsWidget`, `SHMiniInventoryWidget`. No class with "Pickup" in its name;
no item class with "Ammo" in its name (ammo is only an Items row of `Type` Ammunition = 4).

### Function names (the class map has none)

- `[measured, our source, called live in earlier sessions]` `SHWeaponManageCmbSubcomp`: `RequestEquipWeapon(Name, bool)`,
  `RequestUnequipWeapon(bool)`, `GetEquippedWeaponName`, `GetLastUsedMeleeWeapon`. `SHRangedCmbSubcomp`:
  `GetEquippedRangedWeapon`, `RequestManualFire(weapon)`, `IsInRangedAim`. Combat component: `FindSubcomponentByClass`,
  `GetCombatInputMode`, `GetCombatPose`. Weapon: `HasAnyAmmoInClip`, `IsFireReady`. Items component: `GetItemCount(Name)`,
  `RemoveItem(Name, int, bool)`. Weapon anim instance: `SetOutOfAmmo(bool)`.
- `[measured, the pistol blueprint's name table and export list]` on the weapon: `GetOwnerCharacter`, `GetFocusValue`,
  `RegisterFirePoint`, `GetSpreadShootVector`, `GetStartTraceLoc`; blueprint events the gun classes override:
  `OnFirePerformed`, `OnShellEjected`, `DrawAimDetailedDebug`, and (shotgun only) `OnFireSpreadPerformed`; the
  blueprint's own: `GetSpreadMax`, `GetSpreadMin`, `HeatWeapon`, `SpawnTrail`, `DrawDebugPreview`.
- `[measured, other unpacked blueprints]` events: `SHItemEquipable.BlueprintAfterEquip`, `BlueprintBeforeUnequip`;
  `SHItem.BlueprintImplementableCollected`.
- Not found statically: any "add item / collect item / spawn item / set ammo" function name. Ask the live game
  (the class's function list) for those.

## 2. The weapon in hand, and how it most likely gets there

- `[measured]` The only field typed for it: `SHWeaponManageCmbSubcomp.EquippedWeapon` (Object). No offset is known
  statically; read it by name.
- `[inferred-static]` `RequestEquipWeapon(row)` looks the row up in the Weapons table, loads `CustomClass`, spawns
  that actor, sets `OwnerCharacter`, loads `MeshAsset` into `Mesh`, attaches at `EquipAttachSocket` with
  `EquipRelativeLocation/Rotation`, stores it in `EquippedWeapon`, and updates the `LastUsed...` names.
- `[inferred-static]` `SHRangedCmbSubcomp.WeaponsAmmoCounts` exists to keep each gun's loaded rounds while its actor
  is gone, so the actor is probably made per draw and destroyed on put-away, and its rounds are restored from that
  map (keyed by class or by row: unknown). A second actor of the pistol's class may therefore share, or overwrite,
  the pistol's saved rounds.
- `[inferred-static]` `GetEquippedRangedWeapon` most likely returns `EquippedWeapon` cast to the ranged class; if so,
  writing our actor into `EquippedWeapon` is enough for every module of ours (section 4). What the game's own
  put-away then does with an actor it did not spawn is the open risk.

## 3. Values decoded from the unpacked files (`[measured]`; own small parser + the class map, nothing installed)

**WeaponManagementSettings_DA**: `MeleeWeaponsOrder` = WoodenPlank, IronPipe, Chainsaw, LabOW_GreatKnife;
`RangedWeaponsOrder` = Pistol, Shotgun, Rifle. All handles point at `WeaponItems_DT`.

**WeaponItems_DT**: 7 rows (first one is `NoWeapon`, then the six). `Animations` is a map keyed by pose name
(`ESHCombatPoseType::Normal / Injured / InDanger / InWater`) to `SHWeaponPoseAnimations`. Row values past the first
map were not decoded (the dodge map needs more types). Names in the file that belong to the pistol
`[inferred-static pairing]`: class `WeaponPistol_BP_C`, `James_Handgun_HitReactionMap`, `James_Pistol_Animations`,
`James_Pistol_Injured_Animations`, `James_Handgun_Equip_DM`, `James_Handgun_UnEquip_DM`, `James_PoseMask_Handgun`,
`SHCrosshairWidget_Pistol_C`.

**Items_DT**: 338 rows, all parsed. Row `Pistol`: `Type` RangedWeapon, `IsCollectable` true, `IsStackable` false,
`BlockInventoryInvestigation` true, `Mesh` `Handgun_01_A`, `MeshWorldScale` 1.0, `InteractionIconOffset` (0, 11, 0),
audio switch `Item_Type-Pistol`, picture `Pistol_Inv_TB`, display name "Handgun", attach slot `hand_r_socket`,
quick-take slots RightHand -> `hand_r_socket`, LeftHand -> `hand_l_socket`.
Row `HandgunAmmo`: `Type` Ammunition, `IsStackable` true, `Mesh` `HandgunAmmoClosed_01_A`, icon offset (0, 0, 12),
audio switch `Item_Type-Ammo_Pistol`, picture `HandgunAmmo_Inv_TB`, display name "Handgun Ammo".
Row order starts: PhotoOfMary, LetterFromMary (x4), Radio, Flashlight, WoodenPlank, IronPipe, Pistol, HandgunAmmo,
Shotgun, ShotgunAmmo, Rifle, RifleAmmo, HealthDrink, Syringe, Chainsaw ...

**The three gun classes' defaults** (only values that differ from the C++ parent are stored in the file):

| | Pistol | Shotgun | Rifle |
| --- | --- | --- | --- |
| parent class | SHItemWeaponRanged | SHItemWeaponRangedSingleAction | SHItemWeaponRangedSingleAction |
| WeaponAmmoItem (Items_DT) | HandgunAmmo | ShotgunAmmo | RifleAmmo |
| WeaponClipSize | 10 | 6 | 4 |
| ReloadAmmoAddedPerNotify | not stored (parent's value) | 1 | 1 |
| bUseCustomInitalAmmoInWeapon | true | true | true |
| CustomInitalAmmoInWeapon | not stored | not stored | not stored |
| DamageRange | (50, 50) | (35, 35) | (150, 150) |
| damageClass | PistolDamage_C | ShotgunDamage_C | RifleDamage_C |
| NumberOfTracesPerShoot | not stored | 6 | not stored |
| TraceRadius | 1.0 | 1.0 | 1.0 |
| MaxShootDistance | 5500 | 3500 | 9500 |
| SpreadUnfocusedMax / Min | (1.0, 0.5) / (0.4, 0.4) | (3, 4) / (0.5, 0.5) | (3, 3) / (0.5, 0.5) |
| SpreadFocusedMax / Min | (0.5, 0.5) / (0.4, 0.4) | (3, 4) / (0.5, 0.5) | (0.1, 0.1) / zero |
| MeshAsset | Handgun_02_A_Rig | shotgun_05_A_rig | Sniper_Rifle_01_Skeletal |
| EquipAttachSocket | hand_r_socket | hand_r_socket | hand_r_socket |
| AlternativeEquipAttachSocket | hand_l_socket | hand_l_socket | hand_l_socket |
| blueprint's own variable count | 9 | 15 | 9 |

Pistol only, also stored: `EquipRelativeLocation` (-5, 0, 0), `AlternativeEquipRelativeLocation` (-5, 0, 0),
`MeshAnimClass` `Pistol_AnimBP_C`, `DamageFalloffCurve` `PistolDamageFalloff_01`, three recoil curves
(`Pistol_Recoil_Curve_Vector_1..3`), `AutoAimMaxRange` 2500, `RequiredCameraBlendAlpha` 0.823, `FocusGainSpeed` 1.0,
aim field of view 70, `LightEffect.UniqueID` `AttackPistol`, hit noise: aggro 2.0, range 150, max range 150,
`FireWeaponAnim` `Pistol_Combat_Handgun_Recoil`, `ReloadWeaponAnim` `Pistol_Combat_Handgun_Reload`; the `FirePoint`
component sits at (16.78, 0, 4.15) from the root. `PistolDamage_C` (parent `SHFirearmBaseDamage`) stores no values.
`EquipRelativeRotation` is not stored (parent's value, most likely zero).

What the table means for the revolver `[inferred-static]`: the shot's damage is `DamageRange` scaled by
`DamageFalloffCurve`; all of clip size, ammo row, damage range, spread, range and trace count are plain fields on the
actor, so they can be set on our one spawned object. The rifle and shotgun load one round per reload notify
(`ReloadAmmoAddedPerNotify` 1), the pistol does not store the field.

## 4. Our plugin: who finds "the gun", and how (`dev-archive/native/src`, `[measured]`)

One door for nearly everything: `gun::equipped()` (`gun.cpp:22-27`) = `SHRangedCmbSubcomp.GetEquippedRangedWeapon`.
Nothing in our source reads `EquippedWeapon` directly, compares against a row name, or keeps a table of gun actors.

| Module | Where | How it picks the gun | A second actor of `WeaponPistol_BP_C` |
| --- | --- | --- | --- |
| holsters: draw | `holsters.cpp:136-142` (manager), `:153-162` (equip; `RequestEquipWeapon` at `:161`), rows in `settings.h:323-325` | by ROW NAME ("Pistol", "Shotgun", "Rifle") | never drawn: a new spot needs its own code path, not a row |
| holsters: put away / state | `holsters.cpp:164-169` (`RequestUnequipWeapon`), `:172-175` (`GetEquippedWeaponName`), `:456`, `:485`, `:535`, `:612-616` | the game's own answers | follows whatever the game says is equipped |
| fire: find | `fire.cpp:134-143` (`GetEquippedRangedWeapon` at `:139`) | the game's answer | fired only if the game returns it |
| fire: the direct door | `fire.cpp:170-177`; virtual slot 0x750 at `:174`; self-check `:119-131` | the object's own virtual table | works on any ranged-class object handed to it (same class = same table) |
| fire: shot hooks | `fire.cpp:86-96` | per CLASS, once | already hooked (same class as the pistol) |
| fire: pacing, pump gate | `fire.cpp:181-184`, `:244`, `:76` | `gun::is_pistol` (class name), else "Rifle"/"Shotgun" in the name | treated as the pistol: 0.15 s pace, no pump owed |
| ammo: rounds | `ammo.cpp:16-22` (`known_gun`), `:24-29`, `:44-48`; `settings.h:735-736` (offset 0xBB4, three class names) | class name in a fixed list | accepted (pistol's class) |
| ammo: clip size, carried | `ammo.cpp:50-53`, `:60-68`, `:71-91` | the actor's own `WeaponClipSize` and `WeaponAmmoItem` | reads OUR object's fields: set them and it follows; a row that is not in Items makes `GetItemCount` fail (-1) |
| rack (slide) | `rack.cpp:88-91`; socket `slide_joint` at `:43`, `:167` | `gun::equipped()` + `is_pistol` | runs the PISTOL slide logic; needs `slide_joint` on the mesh, else "no slide socket" and hand off |
| reload (magazine) | `reload.cpp:258-262`; socket `magazine_joint` at `:194`, `:208`, `:295` | same | runs the PISTOL magazine reload: wrong for a cylinder; must be told apart per object, not per class |
| ammo counter | `ammocounter.cpp:123`, `:140-141` | `gun::equipped()` | shows it |
| evp link | `evplink.cpp:158-161`; `settings_evp.h:18` | "Pistol" in the class name | reported as gun 1 (the pistol) |
| two-hand, front grip, bolt | `twohand.cpp:166-170`, `frontgrip.cpp:183-188`, `rhbolt.cpp:61` | "Shotgun"/"Rifle" in the class name | ignored (not a long gun) |
| smoothing | `smooth.cpp:40` | `gun::equipped() != nullptr` | smoothed as a gun |
| shadows | `shadows.cpp:89-97` | `gun::mesh(gun::equipped())` | the hidden pistol mesh gets the channel; our own mesh parts do not |

So: no module ignores a second pistol actor once the game reports it as equipped; the trouble is the opposite. Every
module that asks "is it a pistol?" answers yes by class name, so the stand-in gets the pistol's slide rack and
magazine reload until the code tells the two apart by object (pointer) or by a mark of ours.
If the game never reports our actor (step 1 refused), every module above simply never sees it.
