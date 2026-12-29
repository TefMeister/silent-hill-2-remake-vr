# 2026-12-29b: the mannequin behind the table, the design [SH2-149, with SH2-151's gun; the first case of SH2-185]

/pd, Fable, no game running. **Nothing here was built or run.** A design for Tefa's yes; Opus builds it after.
Read for it: board rows SH2-146, 148, 149, 151, 185; `recon/2026-12-25-pictures-and-empty-hand/realenemy.py`; note
2026-12-03 point 1; dossier 38; `native/src/newgun.h`; note 2026-12-27b section 9. Nothing else was opened (little
Fable usage), so everything about the mannequin's own inner workings below is marked as a guess until step 1 looks.

The scene, Tefa 2026-12-29: the room right after the first enemy and the squeeze through the gap, with the med box on
the table. A gun lies on that table to draw the player in; the mannequin hides behind it. The player comes closer to
the gun: it jumps out. The player spots it first: it does what the game's mannequin does when looked at for some time,
and attacks anyway. Only in The Twisted Nightmare; Vanilla stays as the game is.

## Part 1. The mannequin

What is read:
- A real enemy can be made by the game's own spawner and put on a spot: `Spawn()` on a loaded `/Script/Mai.MaiSpawner`,
  `GetSpawnedActor`, then on the figure show / tick / collision on, `K2_SetActorLocation`, `EnableActor()`, and
  `EnableBehaviorTree()` on its controller `[verified-live 2026-12-03, n=1 session; lying figure]`. `realenemy.py put`
  does the same with the nearest `Mannequin_SP_FW` spawner `[the script exists and was used 2026-12-25; its result was
  not read today]`.
- A spawner cannot be moved; `Despawn` did not remove the figure; the lying figure woken this way walked its patrol and
  did NOT attack in ten tries `[verified-live 2026-12-03]`.
- The plugin can make an actor of a class by itself (`BeginDeferredActorSpawnFromClass` + `FinishSpawningActor`) and
  load a class that is not in memory (`MakeSoftClassPath` -> `Conv_SoftClassPathToSoftClassRef` ->
  `LoadClassAsset_Blocking`) `[verified-live 2026-12-22, guns only]`.

What is guessed:
- The game's own mannequin has a hiding state (it stands frozen behind things and ambushes; watched for a while it gives
  up hiding and attacks) `[reported: recalled from the game as played, and Tefa's own words; NOT read in the game's
  files]`. Where that state lives (the figure, its controller, its behaviour tree, or the spawner's settings) is unknown.

The design is a ladder; step 1 of the plan says which rung holds, the builder takes the highest one that does:
- **Rung A, the game's own hiding.** The figure is put in its own hiding state through whatever the game exposes: a
  function or a setting on the mannequin class, its controller or its spawner with a word like Ambush / Hide / Statue /
  Freeze / Pose / Stealth in it. Then the game does the standing still, the jump and the "looked at for some time"
  by itself and Part 2 only has to add "near the GUN" (the game's own trigger is near the MANNEQUIN).
- **Rung B, we hold it still.** The figure is made, shown, put on its spot facing the table, and its mind is simply not
  switched on (no `EnableBehaviorTree`) `[the asleep figure standing still while shown: hypothesis]`. Its pose is then
  whatever an idle mannequin stands in; a hiding pose is a named animation of the game's played and stopped on one frame
  `[hypothesis; the pose word in the list line, Part 5]`. Waking = the mind on, plus telling it who to attack (the
  12-03 lesson: a woken enemy may just patrol). How to hand it a target is not known: step 1 reads what the mannequin
  of 12-25 did, and the controller's functions.
- **Where the figure comes from**, in this order: (1) a `Mannequin_SP_FW` spawner already loaded in that part of the
  map, borrowed (proven road; it takes that mannequin away from wherever the game wanted it, so only one the player has
  already passed or one far off the path); (2) a spawner of that class made by us at the spot, then its own `Spawn()`
  (keeps the game's bookkeeping: radio, danger mode) `[hypothesis]`; (3) the mannequin's class loaded and the figure made
  directly, with a controller asked for (`SpawnDefaultController`) `[hypothesis; may be unknown to the game's enemy
  list]`. If no mannequin class is in memory in that room at all, (2) and (3) need the class's path: step 1 writes it down
  from a place where one is loaded.
- **When it is made:** once the level is up, no load screen, no cutscene, not in the tick of a camera cut (the
  SH2-142 lesson), and while the player is still on the far side of the gap (the room is out of sight from there), so
  nothing pops in.
- Not stronger, not faster: the game's own mannequin, untouched (SH2-148's rule).

## Part 2. What sets it off

Each one is a word on the mannequin's list line (Part 5); the first to happen wakes it, once.
- **near the gun:** the player's head or either hand within 150 cm of the gun on the table (the gun's line, not the
  mannequin's). 150 is a first number for Tefa to tune in the list.
- **looked at:** Rung A: the game's own. Rung B: the view's middle within 15 degrees of the mannequin's chest, nothing in
  between (a line check), 2.5 seconds added up (looking away does not reset it, it only stops counting).
- **hurt:** shot or hit before it woke: it attacks at once `[my proposal; Tefa did not say]`. Read from its health
  dropping.
- **too close to it:** within 100 cm of the mannequin itself, so walking round the table cannot make a fool of it
  `[my addition]`.
- Leaving the room without any of these: it stays hidden, for as long as the gun lies `[my proposal]`.
- "Jumps out" is the game's own ambush move on Rung A. On Rung B it is only the game's ordinary attack after waking;
  if that looks tame, a named animation at the wake is a later line, not part of the first build.
- The radio: the game's hiding mannequins are said not to set it off `[reported, recalled]`; if ours does, that gives
  the trap away and belongs to SH2-153 (static only once an enemy attacks). Step 3 listens for it.

## Part 3. The gun on the table (SH2-151)

What is read: `CollectItem(row, quantity, flag)` gives an item by its row name, a gun given so is empty;
`GetItemCount(row)` is 0 for a weapon James does not own; our own lying guns are taken by a right grip within reach
(`newgun::pickup_in_reach`).
- **What lies there:** the game's own handgun, as an item of the game.
- **Rung A, the game's own pickup:** the class of the game's handgun pickup (the one it lays out later), loaded and made
  on the table: the game's own prompt, pick-up move and "item taken" screen `[hypothesis: the pickup's class and whether
  one made at run time works are unknown]`.
- **Rung B, ours:** the handgun's model lying on the table the way our revolver lies, taken by a right grip in reach,
  then `CollectItem(<handgun row>, 1)` and one magazine's worth of rounds, so it is not an empty gun in an ambush.
- **Gone when:** James owns the handgun (`GetItemCount` of its row is 1 or more). This is asked of the GAME, so it
  follows saves and loads by itself: no record of ours for the gun.
- **When the game later gives its own handgun:** proposal: leave the game's own pickup alone in the first build and
  read in step 1 what collecting an owned weapon does (most likely the count goes up and nothing else `[hypothesis]`;
  the game's own pickup may be part of a short scene `[recalled, not checked]`). If it does harm, the later one is
  turned into handgun ammo in The Twisted Nightmare: its own small job, after the scene works.
- The mark on the map (SH2-151's other half) is not in this plan: how James's map marks are made is unread.

## Part 4. Saves

Tefa's rule: after dying it hides again; once killed it stays dead, and a taken gun stays taken, after a save and a load.
- **The gun** needs nothing of ours: it lies exactly while James does not own the handgun (Part 3).
- **Dying, or any load:** everything we placed is gone with the level, so after every load screen the list is gone
  through afresh and each thing is put back in its starting state, unless its record says otherwise.
- **Killed stays dead** needs one record of ours per placed enemy (`killed`), and that record has to belong to the SAVE,
  not to the PC: kill it, do not save, die, and it must be back. Design `[all of it hypothesis until step 1 reads two
  things: the game's played-time number, and where its save files lie]`:
  - while playing, the plugin keeps the live records in memory (`PL-001 killed`);
  - when the game writes a save file (seen by the file's time changing in the save folder), the live records are written
    beside it as a small file of ours, stamped with the game's own played time at that moment;
  - after a load, the plugin reads the game's played time and takes the record file whose stamp matches (the newest on a
    tie; none found = nothing killed yet). No hook into the game's loading is needed, only one readable number.
  - A save taken with the mod and loaded in Vanilla: Vanilla places nothing, the record file is ignored. A save from
    before the mod: no record file, the trap is armed, as it should be.
- If the played time cannot be read: fall-back, said plainly as weaker: one record file for the whole profile, the
  mannequin counted as dead once killed even if that kill was never saved. Tefa is asked before this is taken.
- The mannequin killed is read from its health at zero or the figure being destroyed, whichever the look shows the game does.

## Part 5. Lines in a list (the first piece of the placing app, SH2-185)

One text file, `sh2vr_places.txt`, shipped with the mod; a file of the same name in the profile folder wins (for
trying things out). One line per placed thing, `word=value` pairs, `#` starts a remark. Read once at the start and
again whenever the file changes (so a number can be tuned with the game up). Only in The Twisted Nightmare.

```
# the room after the first enemy and the gap (SH2-149, SH2-151)
id=PL-001 what=enemy  kind=mannequin where=0,0,0 facing=0 pose=hide  wake=near:PL-002:150,look:2.5,hurt,close:100 keep=killed map=<level name> job=SH2-149
id=PL-002 what=item   kind=handgun   where=0,0,0 facing=0 pose=lying rounds=10 gone=owned:handgun               map=<level name> job=SH2-151
```

- `id`: its own series, **PL-001 upward** (placed things), a number never used twice. A line without an id, or an id
  used twice, is refused with a log line naming it (a desk test), so nothing sits in the list unnamed. Taking one out:
  the line goes and a remark stays (`# PL-003 removed 2026-12-30: <why>`); its record files forget it at the next save.
- `what` / `kind`: enemy (mannequin now; the other enemies are words in a small table in the code, like the guns'
  table) or item (handgun now; the game's items by row name and our own guns later).
- `where` / `facing`: the game's own map numbers in cm and degrees; `map` names the level so a line sleeps elsewhere.
- `pose`: a word from a small table (`hide`, `stand`, `lying` now); each word is the game's own state or animation.
- `wake`: any of `near:<id or me>:<cm>`, `look:<seconds>`, `hurt`, `close:<cm>`. Reserved, not built now: `door:<name>`
  (Tefa's "wake up after player has closed door x") and `taken:<id>`.
- `keep`: what is remembered in the save (`killed`); `gone`: when it is not placed at all (`owned:<item>`).
- Dev commands (one per write of `sh2vr_placecmd.txt`, like the guns'): `here` writes James's place and facing to the
  log as a ready `where= facing=` pair, `hand` the same for the right hand (a table top); `wake PL-001`; `reset`
  (everything back to its start); `status`. `here` and `hand` are how the numbers above get filled in: the seed of
  the placing app.
- Code shape: `places.h/.cpp` (the list, the records, the tick), `places_enemy.cpp`, `places_item.cpp`,
  `tests/places_test.cpp`; every number with a name in one settings table; all of it behind `gameprofile` nightmare.
- Which step runs last: the placing runs after the load screen is down and before the wake checks; the wake checks only
  read. Nothing of ours writes to the figure after it woke: from then on it is the game's.

## Part 6. The plan, for Tefa's yes

Each step: built by Opus, then checked on the pretend headset before the next. Step 1 is a look, nothing is kept.
1. **A look in the running game (throwaway).** A named save right in front of that room (from
   `first-encounter-autosave-a`, James made unhurtable for the look). Written down: which enemy spawners are loaded
   there and whether a mannequin's is; the mannequin's own hiding state, if the game has one we can reach; what a woken
   mannequin does (attacks or just walks); the handgun's item name and the game's pickup for it; what taking a gun
   James already owns does; the game's played-time number and its save folder; the table's and the hiding spot's map
   numbers; a picture of the room. Ends with one line per ladder: "Rung A" or "Rung B".
2. **The list and its reader.** The file, the refusals, the `here` / `hand` / `status` commands. Nothing appears in
   the game yet. Check: desk tests; `here` prints a line; Vanilla log has no places lines.
3. **The mannequin stands hidden.** From its line: made, behind the table, facing it, still. Check: pictures from the
   doorway and from the gun's side; two minutes without it moving; the radio quiet or not; nothing in Vanilla.
4. **Near the gun: it comes.** Check: the robot walks to the table, the log names the wake, James gets attacked
   (health watch on; from our named save).
5. **Looked at, hurt, too close.** Each alone, from the same save.
6. **The gun on the table.** Lies there, is taken, has rounds, shoots; gone once owned, still gone after a save and load.
7. **Saves.** Die: it hides again. Kill, save, load: it stays dead. Kill, no save, load: it is back.
8. **Tefa wears it** (one short list, each line with its ID) and tunes the numbers in the list file.
Later, each its own small job, not in this plan: the map mark (SH2-151), the game's later handgun, a jump animation
if Rung B looks tame, `door:` wakes, the app with windows (SH2-185).

## What is NOT established

Everything under "guessed" in Part 1; whether an enemy we place counts for the game (radio, danger mode, the kill
counters at the end); whether a pickup made at run time works; the played-time number. What would show the DESIGN is
wrong and not a number: step 1 finding no way to make a mannequin in that room at all (no spawner, the class not
loadable); then the scene needs an enemy the room does have, or waits for SH2-148's read of how the game places enemies.

## Tefa's answers, 2026-12-29 11:1x

"13 yes 14 yes 15 it, and the app, needs to be able to have a proximity radius, where the enemy attacks 16 yes 17 gets
swapped for the revolver". So:
- The eight-step plan: approved.
- Hurt before it wakes: it attacks at once (Part 2, as proposed).
- Every placed enemy has its own attack radius: a number on its list line (`close:<cm>`, Part 5) and a field in the
  placing app later. Inside it the enemy attacks, outside it stays hidden; leaving the room leaves it hidden.
- Standing next to it wakes it: yes, that is this same radius (100 cm to start with, Tefa tunes it).
- The game's later handgun is swapped for the revolver (Part 3's proposal "left alone" is withdrawn): its own job,
  SH2-189, after this scene works. Step 1 only notes where and how the game gives its handgun.
