# 2026-12-29c: the mannequin behind the table: the look, the list, and it stands hidden [SH2-149 steps 1 to 3; SH2-151, SH2-185]

/lm, pretend headset, nobody in it. Plan and design: note `2026-12-29b`. Scripts and pictures of the look:
`dev-archive/recon/2026-12-29c-mannequin-look/` (pictures in the local work folder, not in the repo).

## 1. The look in the running game (step 1, throwaway; b212, from `first-encounter-autosave-a`)

**The room.** The med box (`ItemsContainer_FirstAidKit_BP_C`, a Syringe in it) stands on a desk at -10038 30717 93, 9 m from where
the save starts, just north of the squeeze gap `Obstacle_Base_Squeeze_BP_C_1` (-9955 30320). The room, measured with rays from
above: floor at z 14; west wall at x -10085; south wall at y 30340 with the gap at x -9980 to -9955; the desk against the WEST
WALL, x -10085 to -10025, y 30630 to 30770, its top at z 90. The level part: `/Game/Game/Maps/EastCity/Interiors/
Lv_MartinStreetEncounter_Logic` `[measured 2026-12-29]`.
- So "behind the table" cannot be between table and wall. The spot taken: the table's far end seen from the gap, against the wall,
  in the shadow beside a cabinet: **-10055 30815** (the figure's middle at z 106), facing the gap (yaw -90). The gun's spot on the
  table top, beside the med box: **-10050 30670 91**. Both are numbers in the list for Tefa to move.

**a. Spawners loaded there** (15 `MaiSpawner`): Lying Figures, Creepers, one `MysteriousFigure_SP_C`. **No mannequin spawner**
`[verified-live, n=1 start]`. But in memory there: the mannequin's figure class `Mannequin_CH_C`, its controller `Mannequin_AI_C`
(both `/Game/Game/AI/Characters/Mannequin/`), the general spawner class `Monster_SP_C` (`/Game/Game/AI/Characters/Monster/`),
and the game's whole ambush kit (below). `Mannequin_SP_FW` is not loaded.

**b. The mannequin's own hiding.** The game HAS one, by name:
- figure `Mannequin_CH_C`: `StartAmbushState(Ambush Crouch)`, `StopAmbushState()`, `IsRdyForAmbush`, `StartAmbushMaterial`,
  `CanBeLookedAt`, a part called `Aimed At Counting`, `Teleport Monster(New Location, New Rotation)`, `Kill Monster`, `MaiHealth`
  (`_Health` 200), `Died`, `OnKilled`;
- controller `Mannequin_AI_C`: `GotoAmbush(Ambush)`, `SetWantAmbush`, `AbortAmbush`, `SearchNewAmbushPoint`, `CanGotoAmbush`,
  `Ambush:DistToShoot`; from its parents `SetForcedEnemy`, `SetArchEnemy`, `ForceChase(enemy, clearWhenPerceived)`,
  `SetIgnoreAll` / `ClearIgnoreAll`, `EnableBehaviorTree(Reason)` / `DisableBehaviorTree(Reason)`, `TopBehaviorName()`;
- ambush points `SHAmbushPoint_C` / `SMQ_AmbushPoint_C` (work: the behaviour tree `MQ_Ambush`; poses in
  `/Game/Game/Characters/Monsters/Mannequin/Animations/Ambush/`: `MQ_Ambush_UnderDesk_01..04`, `BackToWall_01..04`,
  `Between_01..04`), `TryAmbush_State`, `AmbushMod`, the sound `Play_Chrc_Mannequin_Ambush_Out`.
- Tried: `StartAmbushState` (crouch and not) on the sleeping figure: no change of pose in three pictures. An ambush point moved to
  the spot + `SetWantAmbush` + `GotoAmbush`: it taunted, lost track and walked "Back to SP"; with `SetIgnoreAll` it patrolled and
  walked back again `[verified-live, n=2 tries]`. **The game's own hiding was not reached by these calls**: the tree decides.

**c. One made and woken.** How it was made in the look: the opening cutscene's used-up Lying Figure spawner, its two class
pointers written to the mannequin's, switched on, `SpawnSingle()` (`put.py`; the connector cannot hand a class over).
- Asleep (`DisableBehaviorTree`), shown: it **stands dead still** in its idle pose `[verified-live, n=2, minutes]`.
- Woken (`EnableBehaviorTree`) with James 2 m away: `Taunt`, `Scream`, then `Attack` again and again, **by itself**; its enemy was
  James without anybody telling it `[verified-live, n=1]`. Its hits took 20 to 25 each: **James was dead in 18 s.** Woken with James
  8 m away in the next room: taunt, scream, "Lost Track", then it walks **back to its spawner**.
- The game's `IsInDanger` stayed false through the whole fight (`HasAnyEnemyAggro` true) `[n=1]`.
- The radio: I cannot hear it and found no readable level. The game has its own switch for it: `SHRadio.SetEnemyIgnored`
  (its parameters not read yet).

**d. The handgun.** Its row is `Pistol`. `GetItemCount('Pistol')` was 0 on this save; `CollectItem('Pistol', 1)` twice: the count
is 1 both times, nothing else changes `[verified-live, n=1]`: **owning it twice does nothing.** The game's pickups are all one class,
`ItemBase_BP_C`, with `ItemData` (table + `RowName`), `Quantity`, `bWasCollected`: the Syringe in the med box is one. So the game's
own pickup for the gun (the design's Rung A) would be an `ItemBase_BP_C` with the row `Pistol` `[hypothesis: not made yet]`.
Where the game itself gives its handgun was not looked at (SH2-189).

**e. Played time and saves.** The save folder: `%LOCALAPPDATA%/SilentHill2/Saved/SaveGames/<id>/`, `SaveGameData_<slot>.sav`;
`PersistentData.sav` was written when James died. **The played-time number was NOT found**: the statistics part
(`SHCharacterPlayStatisticsComponent`) has `SHDebug_Character_Statistics_SetPlaytime(InHours)` but no readable field, and nothing in
it or its five helpers grew by one a second (two memory probes). Open for step 7. An idea worth a look there: the game's own
inventory follows saves exactly (it is how the gun's "gone" works), so a record could ride on it.

**f.** Places above; pictures `gap_*.jpg` (from the gap: the figure is a dark upright shape at the table's far end), `man1_*`,
`sheet-poses.jpg`.

**The ladders, one line each**
- Mannequin: **Rung B** (we hold it still: its mind off), source **2** (a spawner of ours at the spot; proven on a borrowed one).
- Gun: **Rung A looks open** (an `ItemBase_BP_C` with the row `Pistol`), to be tried in its step; Rung B stays the fall-back.
- Saves: **played time not found**: the fall-back, or the inventory idea, to be settled with Tefa before step 7.

**My own miss.** I trusted `SHDebug_Character_Health_GodMode` after a test that proved nothing (the damage call I tested with does
not hurt him either way) and the woken mannequin killed James. None of the three SHDebug health switches is proven to do anything.
What works: `guard.py` writes his health back to 100 five times a second (proven by lowering it by hand first).

## 2. The list and its reader (step 2)

`native/src/places.h` (pure: the reader and the dev commands), `places.cpp` (live), `tests/places_test.cpp` (54 checks; all 41
test programs pass). The shipped list is `mod/.../data/sh2vr_places.txt` (installed by `build.sh --deploy`); a file of the same
name beside the log wins. Read at the start and again within a second of a change. Lines `PL-001` (the mannequin) and `PL-002`
(the gun; carried, not placed yet). Refused by name, each with its reason: no id, an id used twice, an id that is not `PL-<number>`,
an unknown word, kind, pose or wake word, no place, a wake that names a thing the list does not have.
- `map=` holds the level's package path (`/Game/Game/Maps/EastCity/Interiors/Lv_MartinStreetEncounter_Logic`): the thing is only
  made while that part of the world is loaded AND James is within 80 m of its place.
- Dev commands, one word per write of `sh2vr_placecmd.txt` beside the log: `here` (James's place as a ready `where= facing=` pair),
  `hand` (the right hand: for a table top), `status`, `reset`, `wake PL-001`. A command left from an earlier run is not run.
- Seen in the running game `[verified-live 2026-12-29, n=1 each]`: `here` and `hand` print their pair; `status` one line per thing;
  a place changed in the profile's own file moved the sleeping figure within 3 s; a doubled id and a line with no id were refused by
  name in the log while the good lines stayed; taking the file away again brought the shipped list back.
- In Vanilla (`sh2vr_profile.txt` = vanilla, one start): **no line of this part in the log**, a `status` command did nothing, no
  mannequin in the world `[verified-live, n=1 start]`.

## 3. The mannequin stands hidden (step 3)

`native/src/places_enemy.cpp`. For an `enemy` line whose part of the world is loaded and James within 80 m, once he has been in play
3 s with no load screen and no cutscene: a spawner of the game's general class is made ON the place (so the game's own "back to my
spawner" is "back to my hiding place"), its two class pointers set to the mannequin's figure and controller, its own respawning and
automatic spawning off; `SpawnSingle()`; the controller's `DisableBehaviorTree` (the reason is a name: accepted first try); the
figure put with its own `Teleport Monster`. From then it is looked at twice a second: gone = made again; mind on = off again; over
30 cm from its place = put back; each with a log line.
- First start: **made by our own spawner at the first try**, asleep, on its place `[verified-live, n=4 makes over 3 starts]`.
- **Two minutes without moving:** `status` at 124 s and 140 s asleep: 0.0 cm from its place, never put back, its mind never found on.
- Pictures (the pretend headset's own capture; the connector's picture of the flat window was black in this start, the headset's
  was not): from the gap it is a dark upright shape at the table's far end against the wall; from the gun's side it stands in plain
  view 1.5 m away. Whether that is hidden ENOUGH is Tefa's call in the headset.
- `wake PL-001` with James beside the table: taunt, scream, attack within 4 s, hits of 15 to 30 `[verified-live, n=2]`. `reset`: the
  woken one goes, a fresh one sleeps on the place 0.5 s later; the removed actors were gone from the world a minute later.
- **After a death** (the woken one killed James in 29 s, no guard): while the game sat at its load screen and its "press any button"
  nothing was made; 2.9 s after that screen went it stood asleep on its place again, one figure, one spawner `[verified-live, n=1]`.
- **The game SAVES our spawner** `[verified-live, n=1]`: the save `mannequin-room-door`, taken with PL-001 asleep, came back (in
  Vanilla) with a `Monster_SP_C` on the place, automatic spawning and respawning off as we set them, its figure class back at the
  game's default, no figure, and it made nothing. Two things follow:
  - a save made in The Twisted Nightmare carries one switched-off, empty spawner per placed enemy into Vanilla. Seen harmless, once.
  - the mod now TAKES OVER a general spawner standing within 5 cm of a line's place instead of making a second one (third build of
    the day; seen: "the one the save kept on this place, taken over", still one spawner after a load and after a death). Not covered:
    a line whose place is changed AFTER a save leaves the old spawner behind in that save.
  - a lead for step 7: the game keeps a spawner's state with the SAVE. If it also keeps "its figure was killed", that is the
    "killed stays dead" record for free, and the played-time number is not needed. To read first thing in that step.
- The radio: not judged (I cannot hear it). `SHRadio.SetEnemyIgnored` is the game's own switch if it hisses.
- The pose: `hide` and `stand` both stand in the game's idle for now.

## 4. What is NOT established

- Whether it is hidden well enough, and whether the radio gives it away: Tefa in the headset (step 8), or a sound reading before.
- The game's own ambush pose (crouch, back to wall, under the desk): not reached; a named animation on the sleeping figure is the
  next thing to try if the idle pose looks wrong.
- Whether a placed enemy counts for the game's own lists (danger state stayed off in the fight; the end-of-game kill counters).
- The played-time number; what the saved spawner remembers of a kill.
- What the leftover spawner does in a Vanilla game played on for hours (seen only standing there for a minute).
- Everything of steps 4 to 7: near the gun, looked at, hurt, too close; the gun; saves.

## 5. Left as it is

Installed: b213 of the build history (= b212 + this; the three builds of today were the first, the settle time after a load screen,
the taken-over spawner). The shipped list is in the profile's data folder. No test file left in the profile; the saves put back
(14 files the same by hash). New named save: `mannequin-room-door`. Tools of the look: `recon/2026-12-29c-mannequin-look/`
(`mq.py`, `dump.py`, `rays.py`, `look.py`, `sheet.py`, `put.py`, `watch.py`, `guard.py`).
