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
