# 2026-12-29, reader: what a save keeps of an enemy spawner, and where "this one was killed" can live [SH2-149 step 7]

From: the /lm session's one background reader. Desk work on COPIES of save files, the exe on disk and the mappings file. Nothing
launched, no connector, no save or game folder written. Scripts: `dev-archive/recon/2026-12-29d-save-reading/`.
Not mine, but used: the live session's dumps `dev-archive/recon/2026-12-29d-wakes-gun-saves/dumps/` and its save
`sh2-149-killed-marks` (PL-001 killed asleep, twelve test marks written, saved, loaded again).

**Short answer.** The save format is fully readable. A run-time spawner comes back with every field the game marks for saving and
nothing else. Two proven marks fit: `_OverridenMaxNumber` on its `MaiReincarnation` part (a byte nothing reads while
`_OverridenParams` is off) and `Spawn Death Type` on the spawner (a whole number). The game also stores the dead FIGURE itself, but
only when the spawner had a real `Guid` when it was registered; ours has none in the session that makes it.

## 1. The format

- Slot file = a clear header (`VASb`, class name, label, checkpoint, playthrough id, date, played time), one zlib stream, inside it
  an ordinary UE 5.1 save: records with named fields `[measured, 13 files]`. `unpack.py`, `header.py`.
- **The played time IS in the header**: the 8-byte number right after the second `AD DE`, in steps of 100 ns. Car park 0:06:21, town
  start 0:11:22, `mannequin-room-door` 0:19:52, `sh2-149-killed-marks` (made from it) 0:22:05, prison 16:18:39 `[measured, n=13]`.
  The reflected name is `SaveSlotInfo.PlayTime`. The note 2026-12-29c has it as "not found"; it was looked for in the statistics part.

## 2. What the save holds of a spawner: three separate records

**a. The spawner's own record** (`spawner_records.py`): guid, place, its save-marked fields, then its parts' save-marked fields.
All spawners alike `[measured]`; the native ones carry the SaveGame flag in the exe's own field table `[inferred-static]`:

| On | Stored |
| --- | --- |
| spawner | `MonsterLethargic`, `Dead On Spawn`, `Spawn Death Type` (int), `_AutoSpawn`, `_Enabled`, `_Spawned` (int8), `bCanBeDamaged`; `Start Crawling` on Lying Figures |
| its `MaiReincarnation` part | `_OverridenParams`, `_OverridenData`, `_OverridenMaxNumber` (byte), `_ReviveCounter` (byte), `_EnterCounter` (int), `_CalcEntrance` |

Not stored: `AutoRespawn`, `AutoRespawnDelay`, the figure and controller classes, `_UniqueTag`, `_LastGroundName`, `Tags`.

**b. The spawner manager's row** (`SaiSpawnerManager`, `spawners.py`): the actor's `Guid` as the key, then `_Active`, `_AutoSpawn`,
`_Spawned`, a tag, the level and object path `[measured; field names from MaiSpawnerData]`. At a load the row is written back over
the spawner's three fields (exe+1584844 to exe+158486A) `[inferred-static]`.

**c. The figure and its controller** (`figures.py`, `killed_or_alive.py`): class, guid, place, `MaiHealth._Health`, blackboard.

## 3. Killed against alive, on the game's own spawners

Prison save, 530 rows `[measured; the three prison saves are ONE playthrough, so n=1 playthrough]`:

| `_Spawned` | rows | stored figure alive | stored figure dead (`_Health` <= 0) |
| --- | --- | --- | --- |
| 0 | 350 | 18 | 0 |
| 1 | 23 | 6 | **5** |
| 2 | 157 | 0 | **14** |

One more dead figure is stored whose spawner has no row.

- `_Spawned = 2` never sits on a living stored figure. But it is not "killed" in the code: `UpdateAutoSpawn` (exe+15905D0) runs only
  with `_Enabled` AND `_AutoSpawn` on, and when James is out of range turns 1 into 0 (figure put away) or 2 (could not be put away)
  `[inferred-static]`.
- **So it does not help us:** our `_AutoSpawn` is off. Killed live, ours stayed at 1 `[measured: dumps killed.json, and the row in
  the save]`, like the game's own first Lying Figure, still 1 in the prison save.
- Of the 157 rows at 2, 143 have no stored figure that I could find. What keeps those from coming back I did not establish. So a dead
  figure's record may not live for ever: do not rest "killed" on the figure alone `[hypothesis]`.

## 4. How a run-time actor is recorded

Class path, level (`main`), `Guid`, place, save-marked fields, parts `[measured]`. **No name** (`..._2147459163` came back as
`..._2147475121`), **no tags** (`Actor.Tags` has no SaveGame flag). The game does it for its own things too (`BloodPuddle_BP_C`).

The twelve marks of `sh2-149-killed-marks`, read in the file AND in the live dump after the load:

| Came back | Lost |
| --- | --- |
| `Spawn Death Type` 2, `MonsterLethargic` on, `_ReviveCounter` 7, `_EnterCounter` 7, `_OverridenMaxNumber` 7 | `AutoRespawnDelay`, `LookAtActorRange`, `LookAtActorPriority`, `LookAtComponentTag`, `_UniqueTag`, `bUseCustomWeaponClass`; `_LastGroundName` (the write did not take) |

`[measured, n=1 save and load]`

**Best fields for our mark**
1. `MaiReincarnation._OverridenMaxNumber` (0 to 255). Both native readers I read (exe+156FCD0, exe+157FFD0) take it only when
   `_OverridenParams` is on `[inferred-static]`; 0 on all 134 of the game's own in the prison save `[measured]`.
2. `Spawn Death Type` (int). 0 on all 99 there `[measured]`; by its name it only matters with `Dead On Spawn`, which 26 of the game's
   spawners use `[hypothesis: its reader is a Blueprint, not read]`.
3. Avoid: `_ReviveCounter`, `_EnterCounter` (the game counts in them), `_Spawned`, `_Enabled`, `_AutoSpawn` (the manager's row is
   written over them), `MonsterLethargic` (changes the enemy).

## 5. The `Guid` matters

`Actor.Guid` (+0x180) is the manager's key `[inferred-static: exe+1590810, exe+1576AD0; measured: the row's guid]`.

| | first save (`mannequin-room-door`) | second save (`sh2-149-killed-marks`, made after loading the first) |
| --- | --- | --- |
| guid in the manager's row | **all zeros** | `80c6b558...` |
| guid in the spawner's own record | `80c6b558...` | `80c6b558...`, the same |
| figure stored | **no**, no "Mannequin" in the file | **yes**: `Mannequin_CH_C`, `_Health` 0.0, and its controller |

`[measured, n=1 each]`. After loading the second save the spawner held a `Mannequin_CH_C` while its class pointers read the general
default `[measured: loaded.json]`: so the GAME brought the figure back, not us `[hypothesis]`. I did not see its health live.
- **Two enemies placed in one session would both have guid zero**, and the look-up would hand the second the first one's row
  `[inferred-static]`.
- Writing our own fixed `Guid` (made from the PL number) before the spawn is finished should give each its own row, make the game store
  the figure from the first save, and let the mod know its spawner by guid even after its place in the list was changed
  `[hypothesis: not tried; that the guid survives save and load is measured]`.
- **Risk for Vanilla:** a save from any session AFTER the first load can hold the living, sleeping mannequin and its controller. The
  game may bring it back in Vanilla, and awake `[hypothesis]`. The harmless Vanilla load in note 2026-12-29c was of a FIRST save.
- The zero row of the old spawner stays in the later save as a leftover `[measured]`.

## 6. Other per-save stores

| Store | What it is | For us |
| --- | --- | --- |
| `SHCharacterPlayItemsComponent` `CollectedItems` | row name + amount | `CollectItem`, `GetItemCount`, `HasItem`, `RemoveItem` are native functions `[inferred-static]`. A row nothing uses was not looked for; it might show in the inventory `[hypothesis]` |
| same part, `SkipInvestigationItems` | list of names (items already looked at) | stored `[measured]`; no function sets it, it would be a raw array write. Unknown names: not tried |
| same part, `EquipmentStateValues`; combat's `WeaponsAmmoCounts` | name to on/off; name to number | stored `[measured]`; same remark |
| `MapsObjectsData` | per map: object name, type, number | stored `[measured]`; it is the paper map, so it may draw something |
| `GlobalProperties*` (bools, ints, floats by name) | the engine's general flag store | the classes exist, but no such name stands in any of the 12 named saves `[measured]` (data stored without its name would be missed) |
| the played time (section 1) | stamp for a record file of ours | the plan of note 2026-12-29b Part 4 is possible again |

## 7. Not established

- Whether a guid WE write is kept, and whether the game restores a LIVING placed figure, in Vanilla too.
- Whether the restored dead mannequin stays dead over several saves and loads.
- The Blueprint side of `Monster_SP_C` (its graph was not read): who reads `Spawn Death Type`.
- What clears old figures from the save.
