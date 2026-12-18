# Vaults, squeezes, crawls, memory spots, cutscenes: the game's own names, and where the saves stand (2026-12-09, the /lm reader)

From: the static reader of today's /lm session. Files only: the notes, the mod's source, the game's program file and
pak index on disk (names only, nothing unpacked or kept), the save slots (read only, copies not even made), the
plugin's kept logs. Nothing launched, nothing attached, no connector call. Row `[ID SH2-008]`.

Tags: "read in" = it stands in that file; "my inference" = I put two things together.

## 1. Class names

There is **no SDK / reflection dump, usmap or object dump in the repo** (looked in engine-research/, dev-archive/recon/**,
modding-notes/, external-research/, the staging repo, the cross-engine library, the toolkit). The names below come from
the program file (`dev-archive/recon/2026-12-05b-overnight/names.py`, `near.py`, `functable.py`) and the pak index.
Native classes: the C++ name without its first letter is the reflected name (`ASHTraversalObstacle` =
`Class /Script/SHProto.SHTraversalObstacle`; that rule is read in `dev-archive/recon/2026-12-09c-load-screen/classnames.py`).
Blueprint paths: the pak folder `SHProto/Content/Game/...` is `/Game/Game/...` in the engine (agrees with the live
`/Game/Game/AI/Attacks/AISynchroAttack.AISynchroAttack_C` in `2026-12-09e-grabs-off/grabsoff.py`). All `[inferred-static 2026-12-09]`
until seen live.

### Traversals (vault, squeeze, crawl, climb, ladder)

| what | name |
| --- | --- |
| actors (native) | `Class /Script/SHProto.SHTraversalBase`, `.SHTraversalObstacle`, `.SHTraversalCustomObstacle`, `.SHTraversalObstacleExtended`, `.SHTraversalLadder`, `.SHPushNClimbDesiredSpot` |
| components (native) | `.SHTraversalBaseComponent`, `.SHTraversalObstacleComponent`, `.SHTraversalObstacleExtendedComponent`, `.SHTraversalClimbComponent` |
| on James | `.SHCharacterPlayTraversalComponent` = the pawn's `Traversal` field; its fields `CurrentlyPlayingTraversal`, `ManagedTraversalComponents` |
| the kind | `ESHTraversalType`: Undefined 0, Crawl 1, Squeeze 2, Vault 3, Climb 4 (order in the program file; the same numbers are in praydog-profile `mod/.../scripts/main.lua` line 66, which reads `pawn.Traversal.CurrentlyPlayingTraversal.Type`) |
| blueprint bases | `/Game/Game/Gameplay/Interactions/Traversal/Obstacles/Obstacle_Base_Vault_BP.Obstacle_Base_Vault_BP_C`, `Obstacle_Base_Vault_Left_BP`, `Obstacle_Base_Vault_BP_NarrowLink`, `Obstacle_Base_Squeeze_BP`, `Obstacle_Base_Crawl_BP`, `Obstacle_Base_Jump_ForwardEnd_BP` / `_LeftEnd_BP` / `_RightEnd_BP` (same folder, same `X.X_C` pattern) |
| window vaults and other one-offs | `/Game/Game/Gameplay/Interactions/Traversal/CustomObstacles/`: `CustomObstacle_Vault_Shared_BP`, `CustomObstacle_WindowWall_01_A_BP`, `CustomObstacle_WindowWall_02_A_BP`, `CustomObstacle_WindowX150Z225_02_A_Trav_BP`, `CustomObstacle_WindowX230Z140_01_A_Trav_BP`, `CustomObstacle_WindowX290Z225_01_A_Trav_BP`, `CustomObstacle_Crawl_GarageDoor_WC_BP`, `CustomObstacle_HP_Wall_X300_Window_01_B_X068_BP` ... |
| climbs, ladders | `.../Traversal/Climbable/ClimbableObstacle_BP`, `.../Traversal/Ladders/Ladder_100_BP` (600, 800, 850) |
| each traversal's camera | `.../Traversal/Obstacles/CameraWork/Obstacle_Base_Vault_CameraAnim`, `_Squeeze_CameraAnim`, `_Crawl_CameraAnim`, `_Jump_LeftEnd_CameraAnim`, `_Jump_RightEnd_CameraAnim` (so a VAULT and a CRAWL have a camera animation too, not only the squeeze: my inference from the asset names) |

Fields stored beside the obstacle actor's names (useful to find and read one): `InteractionGenericAbove` / `Below`,
`InteractionProximitySphereAbove` / `Below`, `InteractionIconAbove` / `Below`, `CameraAnimationAbove` / `Below`,
`TraversalSecureArea`, `DefaultAnimationSet`, `InDangerAnimationSet`, `bUseStaticCameraAnimAnchor`, `PreTraversalStarted`,
`OnCameraAnimExeCreated`, `TraversalStartedEvent`, `TraversalFinishedEvent`.
Functions seen in the same tables: `IsUnavailable`, `SetUnavailable` (beside `ESHTraversalType`), `CanBeginTraversal`,
`IsTraversalPathBlocked`, `IsTraversalSpotBlocked`, `ProcessInteract`, `OnTraversalStarted`, `OnTraversalFinished`,
`BroadcastEndOfTraversal`, `IsOnLowerFloor`, `ComputeStepWorldTransformClosestTo`; on James's component
`ProcessTraversalStartedEvent`, `ProcessTraversalEndedEvent`, `SHDebug_Character_Traversal_ObstacleDrawDebug`,
`SHDebug_Character_Traversal_ClimbDrawDebug`. Which class owns which function and their arguments: NOT read (the
tables carry no class name).
- Where one is: the actor's `K2_GetActorLocation` (for a component, `GetOwner` first). My inference; standard engine calls.
- Is James in one: `pawn.Traversal.CurrentlyPlayingTraversal` not null (+ its `.Type`), and
  `pawn.CharacterMovement.MovementMode` = 6 (`MOVE_Custom`; walking is 1). Read in `modding-notes/2026-11-13c-...md` §9.
- Trigger: the game's own interact (pad A: "interact, vault", read in `dev-archive/native/src/buttons.cpp` line 22) at the
  obstacle's above / below side. No call that starts one was ever tried in a note.

### Memory spots

The game's own name is **"Glimpses from the past"** (the save's statistics hold a counter `GlimpsesOfPast`; read from
save slot 5's body). They are FOCUSABLE objects: my inference that Tefa's "memory spots" are these (the 2026-11-13
note does not name a class). The other "look at this" objects are the same family.
| what | name |
| --- | --- |
| native | `Class /Script/SHProto.SHFocusableComponent` (the save names the component `SHFocusable`, field `bIsCompleted`), `.SHGameplayMapFocusableComponent`, `ESHFocusableTypeEnum` (None, Input, SingleItem), `.SHCharacterPlayLookAtLogicComponent`, `.SHCharacterPlayViewComponent` |
| blueprint base | `/Game/Game/Gameplay/Interactions/Focusable/FocusObject_BP.FocusObject_BP_C` |
| the glimpses | `/Game/Game/Gameplay/Interactions/Focusable/GlimpsesFromThePast/`: East City `EC_1_PastGlimp_ReadableFocus_BP`, `EC_2_PastGlimp_Focus_BP`, `EC_3_PastGlimp_Focus_BP`, `EC_Spray_GlimpseReadFocusable_BP`; `BCA_1_`, `BCA_2_PastGlimp_Focus_BP`, `WSA_1_`, `WC_1_PastGlimp_Focus_BP`, `Prison_1_GlimpseFocusable_BP`, `Prison_GluttonusPig_` / `_Oppressor_` / `_Seductress_GlimpseFocusable_BP`, `HospitalFW_1..5_`, `HosOW_1_`, `HotOW_1..3_`, `HotelFW_1_`, `Lab_1_`, `CityOW_1_`, `Bowling_Pizza_GlimpseFocusable_BP` |
| other focus objects in East City | `/Game/Game/Maps/EastCity/Blueprints/`: `VomitFocusable_BP`, `LaundryShopFocus_BP`, `EastCity_Swamp_Monument_Focusable` |
| the camera that takes the view | `Class /Script/SHProto.SHCameraAnimationExecutive` (seen live: object `SHCameraAnimationExecutive_<n>` in `/Game/Game/Maps/Main/Main.main.PersistentLevel`; read in the plugin's kept logs, 9 lines). It is made from a `SHCameraAnimationData` (`CameraAnimationExeClass`, `CameraAnimationAsset`, `CameraAnimationBlending`); functions `SetActorToAttachTo`, `SetLockCharacterAttachment`, `OnSequenceStopped` |
Focusable fields beside its names: `FocusableType`, `bTeleportPlayerOnInteraction`, `bTeleportPlayerOnSolved`,
`bHideCharacterPlayWhileInteraction`, `bUnequipCharacterPlayWeaponOnInteraction`, `bAllowCameraRotation`, `FocusCamera`,
`TeleportPlayerCapsuleComponents`, `bIsCompleted`; events `OnFocusableShown`, `OnFocusableSolved`.
- Is James in one: the controller's `GetViewTarget` is not the pawn / the pawn's `bIsLocalViewTarget` false
  (`[verified-live 2026-11-13]`, the note's §9). With `firstperson.cpp` in the build that lasts one check only
  (it hands the view back); the log line `firstperson: the game's camera animation took the view` is the proof.

### Cutscenes

| what | name |
| --- | --- |
| native | `Class /Script/Cutscenes.CutscenePlayer` (module `Cutscenes` is in the program file), `Class /Script/SHProto.SHCutscenePlayer`, `/Script/Cutscenes.CutsceneCharacterProxy`, `.CutsceneCachedCharacter`, `.CutsceneCharacterManager`, `.CutscenePlayerSettings`, `.CutsceneSkipWidget` |
| player's fields | `bPlayOnlyOnce`, `bPlayedOnce`, `bTeleportPlayerAfterCutscene`, `PlayAsNextCutcene` (the game's spelling), `PropagateSkipToNextCutscene`, `SkipSettings`; SH side `TeleportTarget`, `bHideMariaDuringCutscene`, `bResetCameraToDefaultRotation` |
| player's events | `OnCutscenePreStart`, `OnCutscenePlay`, `OnCutsceneStop`, `OnCutscenePause`, `OnCutscenePreFinished`, `OnCutsceneFinished`, `OnCameraCut` |
| triggers (blueprints) | `/Game/Game/Gameplay/Triggers/TriggerCutscene_BP`, `TriggerWalkBeforeCutscene_BP`, `TriggerCutsceneHideActors_BP`, `/Game/Game/Gameplay/Interactions/Simple/SimpleInteraction_PlayCutscene_BP`, `/Game/Game/Maps/EastCity/Blueprints/EastCity_GC20_TiggerCutscene_BP`, `MapCutsceneController_BP`, `MartinStreetEncounter_BP` |
| sequences | `/Game/Game/Cinematics/<name>/<name with _MS_>`: `C001_MS_Parking_Toilet` (the opening), `C003_MS_Angela_Cementary`, `GSC001_James_Find_Map`, `GSC002_Radio_Monster_Wooden_Plank` (the first encounter), `GC020_MS_Lying_Figure_In_The_Fog`, `C005_MS_James_Pickup_Phone` ... 83 in all; traversal-like ones exist as cutscenes: `C019_MS_Squeeze_To_Theater`, `GC012_MS_Fogstorm_WestCity_Squeeze`, `GC001_MS_James_Projector_Room_Squeeze`, `GC025_MS_Jump_Between_Buildings` |
| sub-levels | `Lv_*_Cine` (e.g. `Lv_MartinStreetEncounter_Cine`, `Lv_EastCity_05_Cine`; read from the save's level list) |
Function names of the player beyond the events (Play, Skip ...) were NOT found by name; `IsCutscenePlaying` exists but
on another class (beside `CanBeUsed`, `IsBlocked`, `OnRotateInPlaceStartNative`).

### "Who steers James" answers
- `Class /Script/SHProto.SHCharacterStatics` (default object): `IsCharacterInCutscene(pawn)`, `IsCharacterInSyncAction(pawn)`,
  `IsCharacterKnockedDown`, `IsCharacterOnGround`, `IsCharacterDead`, `GetCharacterPlay`, `CanCharacterBeFinished`,
  `SwitchCharacterPlay` (read in ENGINE-DOSSIER.md §27; the first two are called by `firstperson.cpp`).
- The pawn (`SHCharacterPlay_BP_C`, `/Game/Game/Core/Character/SHCharacterPlay_BP`): `GetGameplayInputMode()` /
  `SetGameplayInputMode`; `ESHGameplayInputModeEnum` in file order Default, Disabled, Combat, AnimAction, GameMenu
  (0..4 my inference; main.lua line 3722 treats 1 as "cutscene"). `pawn.Combat.GetCombatInputMode()`:
  `ESHCombatInputModeEnum` SynchedAction 16, Struggle 17 (dossier §27). `pawn.Movement.PushableComponent` not null = pushing
  (main.lua line 3729). Controller: `IsMoveInputIgnored`, `GetViewTarget`, `SetViewTargetWithBlend`.
- `EMovementMode`: Walking 1, Falling 3, Custom 6 (`settings.h` line 59).
- Debug calls on the pawn that may help a run: `SHDebug_Character_Health_GodMode` (on `Health`, used before),
  `SHDebug_World_DumpAllActors` (never tried), `SHDebug_Character_Traversal_ObstacleDrawDebug` (never tried).

## 2. Where such spots are

**No note holds a coordinate of a vault, a squeeze, a crawl or a memory spot, and no recon script ever listed such
actors.** What exists:

The 2026-11-13 measurement, `modding-notes/2026-11-13c-the-warp-works-on-the-real-headset.md` §9 (lines 184-192):
> in the crawl and the sideways squeeze the head pushed him through the wall. [...] Signals, measured with the connector
> (watchers `sampler3.py`, `fieldwatch.py`, kept in the scratch folder, to go into the toolkit): cutscene =
> `IsCharacterInCutscene` (also the vault through the window: the game calls it a cutscene); load-in =
> `IsMoveInputIgnored`; memory spots and squeezes = James not the view target (`bIsLocalViewTarget` false, the camera on
> `SHCameraAnimationExecutive`); squeezes = `CharacterMovement.MovementMode` 1 -> 6 custom and
> `Traversal.CurrentlyPlayingTraversal` set, 9 of 9. `IsPlayingRootMotion` is true while walking: no signal.

`sampler3.py` and `fieldwatch.py` are GONE (not in the repo, the toolkit or any scratch folder still on disk).
That run was Tefa's walk from the town start to the room after the garage: the town-start autosave and the
room-after-garage save were written four minutes apart that day (12:06 and 12:10 by the saves' own clocks, read in
`engine-research/2026-11-21-reader-save-slot-labels.md`), so the crawl, the squeeze and the window vault all lie on a
four-minute walk between those two spots (my inference from the times and the note's heading).

The saves now on disk (read 2026-12-09 from the files; position in cm as the save stores it; newest file first):
| slot | header | James at (x, y, z) | traversal tutorials already shown |
| --- | --- | --- | --- |
| 0 | Autosave `EastCity_FirstEncounter_A` (written 2026-12-05) | -9229.6, 31099.0, 102.0 | vault, crawl, squeeze |
| 7, 8 | SavePoint `EastCity_MartinsStreet_M` (2026-12-04; NEW, in no note) | -9492.1, 37059.3, 101.2 | vault, crawl, squeeze |
| 2 | Autosave `EastCity_FirstEncounter_A` | -9229.6, 31099.0, 102.0 | vault, crawl, squeeze |
| 1 | Autosave `EastCity_Start_A` (the town start) | 3243.3, 47233.4, 107.2 | vault only |
| 5 | SavePoint `EastCity_RoomAfterGarage_M` | -8466.5, 30859.4, 102.2 | vault, crawl, squeeze |
| 3, 4, 6 | SavePoint `PrisonGunRoom` | -54356.1, 40897.3, -18145.3 | (not listed the same way) |
Slot 0 is no longer the town start of the 2026-11-21 reader note (`engine-research/2026-11-21-reader-save-slot-labels.md`):
it was overwritten on 2026-12-05. The town start is slot 1 only.
- Reading: the town-start save has the vault tutorial but not crawl / squeeze, the room-after-garage save has all
  three: **the first crawl and the first squeeze are between (3243, 47233) and (-8466, 30859)**, a vault was already
  met before the town start (my inference from `RegisteredTutorialActions`).
- A real cutscene next to a save: slot 5 stands 8.0 m from the first-encounter spot (`GSC002_Radio_Monster_Wooden_Plank`,
  `Lv_MartinStreetEncounter_Cine`; the 8 m is in the 2026-11-21 note, the cutscene's name my inference). Surest real
  cutscene: NEW GAME, the opening starts at once and runs 3 min 40 s, and does not replace the Continue save
  (KNOWN.md lines 212-215, 225; `[verified-live]` several times).
- Whether the way back from slot 5 to the garage is open is unknown (`CollapsingGarageGate_BP`, `CloseGarage_Trigger_BP`
  and a map obstacle `MartinEnc_BlockedPath` exist: it may be shut behind James).
- LOAD GAME by keys: main menu, Down twice, Enter, Enter on the top save = "EASTERN SOUTH VALE / First Encounter"
  (`dev-archive/recon/2026-12-09e-grabs-off/encounter.py`; the note 2026-12-09e line 5). Other rows of that list were
  never driven. That save has the scripted Lying Figure that grabs at once.
- Moving James: `ue.py setloc` (`K2_SetActorLocation`, no sweep, teleport) in `dev-archive/recon/2026-12-03b-graded-bar/ue.py`.
  KNOWN.md: a guessed offset lands him inside walls, line-trace first (line 453); a jump of 60 m or more leaves one eye lit
  differently until the plugin's refresh runs (lines 494-499); 100 m along +X from the town start leaves the map (line 537).
- Scripts that list actors by class (enemies only): `2026-12-09e-grabs-off/fresh.py` `enemies()` and `grabsoff.py`
  `grabs()` (the connector's `/api/explorer/objects_by_class?className=...&limit=`).

## 3. Starting, reaching a save, unpausing, the connector from Python

All through `dev-archive/recon/2026-12-03b-graded-bar/ue.py` (HTTP, port 8899): `get`, `post`, `call(addr, name, args)`,
`field(addr, name)`, `loc(addr)`, `setloc(addr, x, y, z)`, `pawn()`; command line `ue.py loc|setloc|call|field ...`.
- Start on the pretend headset: `dev-archive/launcher/build/Release/SH2VR.exe play --sim --no-install` (Steam running;
  KNOWN.md line 156). `tools/saveswap.py start N` / `end` (game closed) chooses what CONTINUE loads; it must write the
  slot over every slot (KNOWN.md lines 490-492).
- `2026-12-03b-graded-bar/toplay.py`: from a fresh start to play: Enter at the warning until the main menu widget exists,
  `ContinueGame` on it, waits for the `SHCharacterPlay` pawn, Enter at the press screen, then `unpause.py`. Exit 1 after 6 min.
- `2026-12-03b-graded-bar/unpause.py`: if `IsGamePaused`, `ReturnToGame` on `InGameMenuWidget_BP_C` (Enter first if there is
  none), last resort `SetGamePaused(false)`; never presses Enter when not paused. Importable: `unpause.paused()`.
- `2026-12-03b-graded-bar/set.py key=value` (injector settings; `cvar:name=value` for engine values), `simtop.ps1` (the
  simulator's window on top at a size).

`2026-12-09e-grabs-off/`:
- `encounter.py [launch] SECONDS`: the whole run: optional launch, main menu, LOAD GAME, the top save, through the press
  screen (Enter until the log says `load screen went away after`), then `watch.py` for SECONDS.
- `watch.py ENEMY SECONDS [keep_m]`: every 0.2 s the enemy's current attack; heals James under 95 (`SHDebug_Character_Health_FakeHeal`),
  unpauses, prints the log's `grabwatch:` lines at the end.
- `fresh.py OLD_ENEMY_ADDRESS`: from the death screen one Enter, waits for a new enemy, takes its first-encounter tag off,
  runs `grabsoff.py off`. Its `enemies()` is the objects-by-class pattern to copy.
- `grabsoff.py show|off|on`: every live `AISynchroAttack_C` object: its range shown, emptied, put back.
- `lf_btattacks.json`, `log-b066-grabsoff-lines.txt`: results.

`2026-12-09d-b065-load-screen/`:
- `pressrun.py launch|reload WAIT_S [tag]`: one load with a wait on the press screen, one Enter, pictures, the eyes compared.
  Its helpers are what `encounter.py` imports: `LAUNCHER`, `LOG`, `key(k, wait)` (the connector's `/api/input/key`),
  `pawn()`, `menu_up()`, `until(cond, limit, step)`, `log_len()`, `log_from(pos)`, `shot(name)`, `running(name)`.
- `log-run.txt`, three pictures: results.

Also `2026-12-09b-shared-map-live/reload.py` (from play to the main menu and CONTINUE again by keys) and
`2026-11-12-real-flat-cutscenes/cutcompare.py` + `waitcut.py` (NEW GAME route with stills; dossier §12).

## Not found
- Any coordinate or object name of a vault, squeeze, crawl or memory spot in a note, log or script.
- Which class owns `CanBeginTraversal`, `IsTraversalPathBlocked`, `ProcessInteract`, and their arguments.
- A function that starts a cutscene or a traversal by a call.
- Whether the map's save rows in LOAD GAME follow the file times.
