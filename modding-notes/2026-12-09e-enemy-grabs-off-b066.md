# 2026-12-09e: enemy grabs off for the ordinary enemies (b066; /lm, Fable, the pretend headset)

Row `[ID SH2-043]`. Tefa 2026-12-05: *"can we completely disable enemy grabs in this game, they are very janky in VR"*;
2026-12-09: ordinary enemies only, the bosses untouched ("all yours" to the recommendation). Tefa was at the PC for part
of it and loaded the save "EASTERN SOUTH VALE / First Encounter" (the top one in LOAD GAME): *"if you load into this
save here, the enemy will just come and grab you"*; *"that last one just now, that was enemy grab"* (the grab recorder
logged the same grab).

b066 is installed (`sh2vr.dll` 1619d1d6...). Back to b065: `bash dev-archive/native/tools/build.sh --undo
"/d/SH2 builds/_backup-2026-12-09-2141-before-sh2vr-deploy"`.

## 1. How the game holds a grab `[verified-live 2026-12-09, the connector]`

- Each enemy has an attack part (`MaiAttackerComponent`) and its attacks are objects under it (`Class /Script/Mai.MaiAttack`
  children; the Lying Figure has 34, built from the table `LyingFigure_FW_Attacks`, in EASY_ / plain / HARD_ versions).
- A grab on James is an attack whose class is the blueprint `AISynchroAttack_C` or a child (`LF_RunningGrab_
  FixedDodgeRange_C`): 8 of the Lying Figure's 34 (RunningStruggle x3, SkitteringStruggle x3,
  RunningStruggle_FirstEncounter, CityOW_Dinner_SkitteringGrabPuke_Custom). Its `SyncAction` is the enemy's struggle
  action (`LF_Struggle_Action_C`). Two more grab MARIA (`AISynchroAttack_Maria_C`): left alone.
- The enemy's attack tree (`LyingFigure_Combos_FW`) asks every candidate "Check Attack" (range, cone) before a random
  pick; ONE branch does not: "First Encounter", gated by the enemy's gameplay tag `ai.anim.Attack.FirstEncounter`
  (`MaiCharacter._TagContainer`, offset 1840), priority 100, the running grab with range 150..1000.
- The game's file list names the same thing per enemy `[inferred-static, the pak index]`: `LF_Struggle_Action`,
  `MQ_Struggle_Action` (Mannequin), `Nurse_Struggle_Action`, `FL_Struggle_Action` (Flesh Lip), `MB_Struggle_Action` and
  `MaryBoss_Phase3_Struggle_Action` (the final boss), a general `Grab_Action` (Abstract Daddy, Pyramid Head and Eddie
  by their animation names), and the Maria ones. Only the Lying Figure was seen live.

## 2. What was tried `[measured 2026-12-09, the First Encounter save, the scripted Lying Figure]`

| try | result |
| --- | --- |
| nothing changed (3 lives, one of them Tefa's) | the grab every time: as the opening move, or 13.6 s in |
| the grab attacks' range emptied (`SetAttackRange`), alone | the enemy stands for ever: its opening grab is already picked and waits for a range that never comes |
| a block on `AISynchroAttack_C.StartSyncAction` (the connector's hook) | never called (0 calls), the grab happened: `[disproved]` as a lever |
| impact range and angle 0 on the grab attacks | the running grab connects anyway: `[disproved]` |
| + the first-encounter tag off (the tag list's count lowered) | still picks the opening grab when it was picked before the tag went (it is picked while the level loads) |
| + `CleanUpAttack()` with no name | nothing |
| + `ForceNextAttack(StandingShortPuke)` once | freed: it attacks, then goes on picking ordinary attacks by itself |
| the whole recipe by hand, two lives | 11 attacks, 0 grabs |

Two false starts, mine: the game sat in the pause menu through two "it does nothing" runs (the watcher now unpauses
and says so), and `SHDebug_Character_Health_GodMode` is a toggle I switched off once (James died; the watcher now
heals with `SHDebug_Character_Health_FakeHeal`, which is not enough against three vomit hits in a row).

## 3. b066: `grabsoff.cpp` `[verified-live 2026-12-09, n=1 life + the start of a second, the build alone]`

For enemy kinds whose class name holds `LyingFigure`, `Mannequin` or `Nurse` (settings `GRABS_OFF_ENEMIES`), four
times a second: (1) each grab attack gets the range "nothing" through its own `SetAttackRange`, the old range kept
and the new one read back; (2) the first-encounter tag is taken off the enemy; (3) an enemy whose next attack is a
grab gets one of its own ordinary attacks forced instead: the first that is not a grab, not a special-moment attack
(`GRABS_OFF_NOT_AS_SUBSTITUTE`), and whose range holds the distance to James (`FindBestAttack` is no help: it answers
with the grab it already holds). `sh2vr_grabs.txt` in the profile gives the game's grabs back (A/B).

The run: the log's 8 "range ... -> nothing" lines and the tag line at load; "a grab picked ... no ordinary attack
reaches James from 670 cm: waiting", the enemy walked in, "StandingLongPuke forced instead at 477 cm"; then **11
attacks in 60 s (6 long, 5 short vomit), no grab, no `grabwatch:` line**; James died of the vomit at 61 s and the next
life began the same way. Cost: the plugin's own time 0.45 ms a frame (0.38 before; the screen-effects bucket 0.03 ->
0.05), the frame 11.1 ms as before. Kept: `dev-archive/recon/2026-12-09e-grabs-off/` (watch.py, grabsoff.py, fresh.py,
encounter.py = the whole test in one go, the log's lines).

Also seen: `firstperson.cpp`'s hand-back ran for the first time, on the death camera ("the game's camera animation
took the view ... handed back to James ... it held", 3 of 3) `[verified-live 2026-12-09, n=3]`: SH2-008's piece 1
works on that camera; a vault, a squeeze and a memory spot are still unrun.

## 4. NOT established

- Mannequin and Nurse: in the list by name only; their attack classes were not seen live (if a grab class of theirs
  is not an `AISynchroAttack` child, the log names no grab class for them and the grab recorder will show the grab).
- An ordinary (not scripted) Lying Figure with the build: only the scripted one ran. By hand, the town's spawned one
  made 8 attacks with no grab in 32 s UNCHANGED, so its grab is a rarer pick and a longer run is needed to show "never".
- Whether the Lying Figure feels right with vomit and headbutt only (Tefa, worn), and the Dinner scripted grab
  (`CityOW_Dinner_SkitteringGrabPuke_Custom`): its range is emptied too; if a script forces it, step 3 swaps it.
- Bosses, finishers, grabs on Maria: untouched on purpose.
- The tag swap for a tag that is not the last in the list: compiled, not seen (it was the last one every time).
