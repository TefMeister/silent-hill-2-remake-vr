# 2026-12-05b — overnight /pd: enemy grabs, the game's camera, the puddles, health items, the dark corners

/pd on the Build PC, Opus, Tefa asleep, nothing launched (no game, no headset, no simulator). Five jobs in his words
of 2026-12-05 (worn on b059) and 2026-12-04, one after another. Every fact below is from the exe on disk, the plugin's
source or earlier live notes; nothing here has run yet.

Offline helper scripts used tonight (ours, no game bytes): `dev-archive/recon/2026-12-05b-overnight/`
(`names.py` identifiers in the exe by pattern; `functable.py` a class's native UFunction table from one name;
`near.py` the reflection names that sit next to a word; `callers.py` who calls a class's StaticClass).

## 1. [ID SH2-043] Enemy grabs off completely

Tefa: *"can we completely disable enemy grabs in this game, they are very janky in VR and if can be disabled somehow,
would be far less work than fixing the actual being grabbed by the enemy"*.

What the exe says `[inferred-static 2026-12-05]`:
- The game's word for a grab is **Struggle**. Enemy side: the AI action class `USHAIAction_Struggle` (fields
  `_DecayPerSecond`, `_PointsPerClick`, `_PointsPerHoldSecond`, `_LoopsToDo`, `_StruggleSubcomp`, `_Escaped`,
  `_IsInLoop`), beside `USHAIAction_Sync` (paired moves: `_HideWeapon`, `_ReleaseOtherOnFinish`, `_ChangeCamera`,
  `_CameraChangeSettings`, `_CustomCameraName`, `_CustomCameraData`, `_LookOperationZOffset`,
  `_LookOperationDuration`, `_BlendCameraFOV` ...) and `USHAIAction_Finisher` (`_RequiredTags`, `_SlayerAnimTag`,
  `_VictimAnimTag`, `_SyncAction`, `_CameraAnimationData`). Player side: `USHStruggleCmbSubcomp` with its settings
  asset (`StruggleSettings` on the combat component), the input action `Struggling`, the widget
  `GameplayStruggleWidget`, the options `bStruggleHoldMode` / `StruggleInputSize` / `StruggleInputVisibility`.
- The player's combat input mode list (ESHCombatInputModeEnum) counts **SynchedAction = 16, Struggle = 17**
  (cross-checked against two live facts: aim 12 -> fire 13, and the aim-allowed set).
- `SHCharacterStatics` has `IsCharacterInSyncAction` and `CanCharacterBeFinished` (the game's own answers).
- **No native code ever asks for the grab action's class** (`USHAIAction_Struggle::StaticClass` has no caller in the
  exe; the Finisher's has three). So the grab is started from the game's DATA: an enemy's attack set-up or behaviour
  tree names the Struggle action. Nothing in the exe is a "grabs off" switch, and no debug switch has Struggle or
  Grab in its name (the full `SHDebug_Character_*` list was read).

Verdict: **no clean switch can be found with the game closed.** The source is in the enemies' attack data, which only
the connector can read in a running game. `MODEL: FABLE from here` for the switch itself (engine behaviour nobody
wrote down). Not shipped: anything that cuts a grab short after it started (auto-escape by writing `_Escaped` or
`_LoopsToDo`): that is the "key press" Tefa did not ask for, and it still plays the grab.

Built tonight, so the next run names the source: **the grab recorder** (in `firstperson.cpp`, `grabwatch:` lines):
when the player's combat mode goes into 16 or 17 the log gets the game's own "in a paired move" answer, the view's
holder and every live Struggle / Sync / Finisher action object by full name (its outer names the enemy and the asset).

The one command that settles it (a `[FLAT]` row): in a run with a Lying Figure or a Mannequin near, the connector:
`uevr_objects_by_class SHAIAction_Struggle`, then `uevr_inspect_object` on its outer (the enemy) and on the enemy's
`MaiAttackerComponent` (its list of `UMaiAttack`s): the grab attack is the one whose action is the Struggle.
Outcomes: (a) the grab is one attack among several in a list: take it out of the list (or zero its weight) for each
enemy as it spawns: the enemy keeps its other attacks; (b) the grab is the only attack of an enemy (the Lying
Figure's leap?) or is chosen by the hit itself: then any switch stops its ordinary attack too, and the choice is
Tefa's, NOT shipped.

## 2. [ID SH2-008] The game never takes the camera in VR; vaults, squeezes, crawls in first person

Tefa 2026-12-05: *"game can't take control of camera in VR, in this game it is particularily bad when that happens"*;
*"vaulting needs to be in first person, squeezing through gaps and crawling through openings as well"*.

Where the game moves or turns the view in play (exe names + the live measurements of 2026-11-13):
| moment | how the game does it | tag |
| --- | --- | --- |
| memory spots, squeezes | the view target becomes the camera-animation actor `ASHCameraAnimationExecutive` (James not the view target) | `[verified-live 2026-11-13]` |
| the vault through the window | the game's cutscene flag is on; our cutscreen put it on the flat screen, third person | `[verified-live 2026-11-13]` |
| crawls | custom movement mode 6 like squeezes; its camera holder not yet seen | `[hypothesis]` |
| "look at this" turns | the view component `USHCharacterPlayViewComponent`: `LookAtLocationAbsolute`, `LookAtRotationAbsolute`, `LookOperationComp/Loc/Rot` (turn the control rotation: in VR the world swings); no "finished" signal exists for them | `[inferred-static 2026-12-05]` |
| grabs and paired moves | `USHAIAction_Sync` carries `_ChangeCamera`, a custom camera, a look turn and an FOV blend, run by the game's C++ | `[inferred-static 2026-12-05]` |
| knockdowns | `EKnockDownState`, the player falls: the camera follows the head down | `[hypothesis]`, not touched |

Built (`firstperson.cpp`, new; `cutscreen.cpp` and `roomscale.cpp` ask it), all `[compile-verified 2026-12-05]`:
1. When the camera-animation actor holds the view in play, it is handed straight back to James
   (`PlayerController.SetViewTargetWithBlend(pawn, 0)`), re-measured at the next look and logged ("it held" / "the
   game took it again"); more than 6 hand-backs in one go = left to the game for that go, said in the log.
   Which step runs last: the game sets the view target in its tick, we set it back in ours before the engine's camera
   update, every 50 ms.
2. Only a REAL cutscene's camera (anything holding the view that is neither James nor the camera-animation actor)
   puts the picture on the flat screen. The vault, which the game calls a cutscene, stays first person. Once flat,
   flat to the cutscene's end, as before. `[hypothesis]`: a real cutscene's camera is a level sequence's camera actor.
3. The five "look at this" turns are refused in play when called through the game's scripts (a hook on each, logged).
4. roomscale still steps aside through such a move (it used "James not the view target" for memory spots, which the
   hand-back removes; it now also asks firstperson).
A file `sh2vr_gamecam.txt` in the profile switches 1 to 3 off for an A/B in the headset.

Risks to watch in the first run: James's own camera during a vault may be where praydog's profile puts it in a
cutscene (not his head): the log says who holds the view; a memory spot shown from James's eyes may show less of the
memory; a real cutscene whose camera is the camera-animation actor would stay first person (the log line "the game
says cutscene, but no cutscene camera holds the view").

## 3. [ID SH2-035] The puddles: the same duller reflection in both eyes, in the build

Tefa 2026-12-05: *"you said you can make the reflections all the same dark one that doesn't have all the detail on
them, i would like that please"*. `r.Lumen.Reflections.ScreenTraces 0` is now a row of the plugin's own values
(`tuning.cpp`, put back every 5 s when the game resets it; `sh2vr_notune.txt` keeps the game's own, as for every row),
so it holds without this PC's `sh2vr_devcvars.txt` (where it stays, harmless: the same value). Cost from the existing
measurement, no game tonight: the pretend-headset sweep of 2026-12-03 in the yard save,
`dev-archive/recon/2026-12-03c-no-warp-72/sweep_yard.tsv`: -0.04 ms of 15.15 ms, the picture inside its own noise
`[measured 2026-12-03, n=1]`: free. Still owed: his eyes on the look, worn.
