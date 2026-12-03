# 2026-12-03: an enemy on demand in the fog, a measure for the warp's made-up pictures, and where the hurt red lives (b047, nothing new installed)

/fullauto on the Build PC, Fable, 16:10 to about 17:00, pretend headset (OpenXR Simulator), nobody at the PC. Row
`[ID SH2-001]`: Tefa, b045, worn: "enemies and other moving things do have that shimmer around them, so i could see
the enemy outline throught the fog before i saw the enemy"; "sometimes the hand also flickers like gets dark".
Work files (clips, sheets, the run's UEVR log): logs folder `2026-12-03-fullauto-enemy-in-fog/`. Scripts and two
sheets kept in `dev-archive/recon/2026-12-03-enemy-in-fog/`. The reader's note is dossier section 24.

## What is new and works

1. **An enemy on demand** `[verified-live 2026-12-03, simulator, n=1 session]`. The town start has no enemies, but
   their spawners are loaded (12 objects of class `/Script/Mai.MaiSpawner`: six `LyingFigure_SP_FW_C`, six
   `Creeper_SP_C`). `Spawn()` on a spawner makes its figure at the spawner's own place (far away), hidden and asleep.
   Then, on the figure: `SetActorHiddenInGame(false)`, `SetActorTickEnabled(true)`, `SetActorEnableCollision(true)`,
   `K2_SetActorLocation` to where it is wanted (z about the pawn's), `EnableActor()`, and on its controller
   (`GetController`) `EnableBehaviorTree()`. It then walks its patrol ("Graph Patrol") at about 1.1 m/s. It did not
   attack James in ten tries standing 1.3 m in front of him. `enemy.py new x y z` does all of it.
   The spawner itself cannot be moved (static); `Despawn` did not remove the figure; `MoveToLocation` on its
   controller answered "successful" and moved nothing (its walk is animation-driven).
2. **God mode for unattended runs** `[verified-live, n=1: the call answers; James was not hit, so the effect itself is
   unproven]`: `SHDebug_Character_Health_GodMode` on the pawn's `Health` component (a toggle). The console's `god`
   does nothing in this game (KNOWN.md, 2026-11-21).
3. **A paused game looks like a broken test.** The "controller disconnected" box came up again after head turns on
   the simulator; while it is up nothing walks and every recorded frame is the same. A plain Enter IN PLAY pauses
   too, with no pause-menu object to close. `GameplayStatics.IsGamePaused(pawn)` tells; `ReturnToGame()` on the pause
   menu closes that one; `SetGamePaused(pawn, false)` is the last resort and worked `[verified-live, n=2]`.
   `unpause.py` does it in that order and never presses Enter when the game is not paused.
4. **Which frames are made up: a mark.** One line at the top of our after-the-warp program paints a small magenta
   block (`marker.txt`); only made-up pictures carry it, because our pass never runs on a drawn eye. A lossless screen
   recording of the simulator window (120 a second asked; the window shows about 90 pictures a second and the
   recording catches 80 to 91 of them) then splits cleanly: 41 to 47 made-up pictures of 82 to 91 a clip
   `[measured, n=12 clips]`. `rec.py` records, `score.py` scores.
5. **The measure, "odd" pixels:** for every run of real / made-up / real pictures, a pixel of the made-up one counts
   by how far it is from BOTH real ones beyond their own difference (brightness, a floor of 1 level). A made-up
   picture that sits between its neighbours scores 0. Reported for a box around the enemy and for the rest of the
   strip (hands, grass, fog).

## What the measure says `[measured 2026-12-03, simulator, 1280 x 1400 an eye, about 90 a second]`

| what | enemy box, mean odd | rest of the strip |
| --- | --- | --- |
| enemy walking 6 to 7 m away (n=1 clip, 29 runs) | 0.011 | 0.015 |
| enemy 2 to 4 m away, b047 as built (n=4 clips) | 0.082, 0.083, 0.109, 0.045 | 0.012 to 0.021 |
| the same, `VR_AFW_IgnoreMotionThreshold` 8 (n=2) | 0.052, 0.052 | 0.015, 0.022 |
| the same, edge smoothing on made-up pictures, strong (n=2) | 0.077, 0.042 | 0.120, 0.085 |
| the same, edge smoothing, finer bar (n=1; a second clip stalled) | 0.060 | 0.068 |

Read:
- **At 6 to 7 m a walking enemy is clean on the simulator**: no more odd than the fog beside it. At 2 to 4 m it is
  4 to 9 times the quiet level. That fits the reader's bar (dossier 24): "moving" starts at a sideways speed of about
  0.2 x the distance in m/s at 72 a second, more at the simulator's 90, so a 1.1 m/s walker only crosses it within
  about 4 to 5 m. ⚠️ Tefa saw the outline BEFORE the enemy, in dense fog, at 72 a second and 2688 wide: the
  simulator at 7 m did not reproduce that, so what he saw at a distance is not explained by these clips
  `[hypothesis: the lower rate and a faster enemy put it over the bar further out; or it is the 8-bit fog steps
  around a cut-out, which a 1-level floor on a stretched 1280 picture cannot show]`.
- **The raised bar (8) did not separate from the baseline**: 0.052 twice against 0.045 to 0.109. The baseline's own
  spread is larger than the difference; the enemy takes a different line each run. Not a result either way.
- **What the made-up pictures look like close up** (`sheet_near1.jpg`: real, made-up, real, the odd map): the
  enemy's outline and the edges of James's fingers are staircases in the made-up picture and smooth in the real
  ones. The warp throws pixels one to one, unfiltered (dossier 22), so every edge alternates hard and soft.
- **Edge smoothing of the made-up pictures (an FXAA-style pass on the warp's result, both mode only) is
  `[disproved 2026-12-03, n=3 clips]` as a cure here**: no clear gain at the enemy, and the rest of the picture
  got 4 to 8 times MORE odd (it softens grass and skin that the real pictures show sharp). The program is kept as
  `disproved-edge-smoothing.hlsl`; nothing of it is in the build.

## The hurt red at the picture's edge: found, not switched off yet `[inferred-static from the live objects]`

James's `Health` component (class `SHCharacterPlayHealthComponent`) owns a dynamic material whose parent is
`/Game/Game/UI/Resources/Damage/PostprocessingDamage_Heavy`: a post-process material, driven through the
component's `HealthMaterialPropertyControlsHandlers` (a list, every entry pointing at that one material) and
`DynamicPostProcessHandlers` (empty at full health). The inventory's border has its own health-based set
(`SHHealthBasedBorder`, `SHHealthBasedRetainerBox`, curves named `...HealthBased_FCurve`: vignette, fringe, radial
blur, fish-eye): that is the menu, not the red in play. The component also has
`SHDebug_Character_Health_DisableReceiveDamageEffects`, not tried on a hurt James (he was never hit:
`SHDebug_Character_Health_FakeDamage` with one number changed nothing, `GetHealthState` stayed 0).
Next: hurt James for real (a save with an aggressive enemy, god mode off), read `DynamicPostProcessHandlers`, then
try in this order: the debug switch; the material's weight in the camera's blendables set to 0; its parameters
held at their healthy values from `screenfx.cpp`.

## The start fix of b047 (row SH2-032) `[verified-live 2026-12-03, simulator, n=2 starts]`

Both starts logged `startsafe: config.txt was already safe`, and after a run with the warp in both mode and the
ghosting fix on, closed by the console's quit, config.txt again held `VR_GhostingFix=false`, `VR_RenderingMethod=0`.
The real headset's start is not checked.

## The reader (dossier 24), and what was done with each finding

- The bar for "moving" is one number, 3.1 px a tick at 2688, the same at every distance beyond 0.5 m: used to read
  the table above.
- **The lever it proposes: hand the warp our own "what moves" picture** (motion-vector type 2, "object only"), so far
  things can be still and hands moving. Not built; it is the next FABLE job. First step is small: prove the warp
  obeys a type-2 picture at all (hand it "nothing moves" and see the debug tint lose its green).
- The dark hand: no gain or exposure exists in the warp's programs; the suspect is the velocity picture being
  re-packed in place when it disagrees with the motion vectors, sending the colour look-up 100 to 200 px away.
  Not tested: the hand's brightness per picture over a long swing, with the diagnostic view, would show it.

## Tools that fell short, fixed or noted
- `saveswap.py start 0` silently loaded slot 3 (it only understood `slot=0`): fixed, a bare number works and an
  unknown word stops it. One start was lost to it.
- The live checker only arms on a NEW process: armed after the launcher had started the game it gave up after 60 s
  twice (FAULTS). Arm it before the launch.
- ffmpeg's screen grab into a pipe with `-t` never ended; with `-frames:v` or into a file it is fine.
- The simulator's window showed one eye stretched to the window ("Left Eye - Fill"), not two eyes side by side as on
  2026-11-22: the earlier scripts' eye boxes do not fit this view.

## Later the same day, 16:50 to 17:00: b048, THE WARP OBEYS OUR OWN "WHAT MOVES" PICTURE

Tefa, mid-run: "if you got more stuff you can do on your own. please keep going". So the reader's lever was built
and run. b048 (installed; with both new numbers at 0 it is b047): `ownmask.cpp` paints a two-number picture right
before the warp's call in its both mode, copies it over the motion-vector picture the call carries (the injector's
private 16-bit copy, 1280 x 1400 on the simulator) and the stand-in makes the call with motion-vector type 2.
`sh2vr_warpscale.txt`: 10th number 0 off / 1 nothing moves / 2 everything moves / 3 moving = nearer than 1.5 m AND
drawn by the game as a moving object; 11th number 1 = the magenta mark on made-up pictures (no shader file needed
any more). Which step runs last: DLSS has read the game's own motion vectors earlier in the frame; ours is written
on the injector's open list immediately before the warp records its passes on that list.

Same rig, enemy 2 to 4 m, mean "odd" (enemy box / rest of the strip) `[measured 2026-12-03, simulator]`:

| 10th number | enemy box | rest of the strip | n |
| --- | --- | --- | --- |
| 0, the warp's own rule (this start) | 0.108, 0.042, 0.065 | 0.009 to 0.017 | 3 |
| 1, nothing moves | 0.010 | 0.014 | 1 |
| 2, everything moves | 11.8 | 40.9 | 1 |
| 3, near and drawn as moving | 0.031, 0.020 | 0.045, 0.042 | 2 |

- **The warp takes our picture as its mask `[verified-live 2026-12-03, simulator, n=1 each way]`**: "everything
  moves" wrecks every made-up picture (a hundred times the baseline, the whole strip), "nothing moves" makes the
  enemy as clean as the fog beside it. Both directions, so it is not a broken call that happens to look calm.
  893 calls in 10 s went through it; four minutes of play, mode switched nine times live, no crash, no hang.
- **Mode 3 at 2 to 4 m: 0.020 to 0.031 against 0.042 to 0.108** for the warp's own rule: lower in both clips, but
  n=2 against 3 and the spread is what it is. Promising, not proven. The rest of the strip reads higher with mode 3
  (0.04 against 0.01): the strip holds James's hands, which are the "moving" things there; not looked at closer.
- **The near case is NOT good yet:** two more mode 3 clips caught the enemy right in James's face (it was attacking
  him): 0.225 and 0.891, black dots and patches all over it on the made-up pictures (`sheet_m3_3.jpg` in the logs
  folder). Nearer than 1.5 m it is "moving" for the warp, and that is the warp's own unfiltered look-up class
  (dossier 22, 24). There is no clip of the warp's own rule at that distance to compare with.
- The series meant to settle it (six checked pairs, `series.py`) ran on a dead James and then on a minimised
  window: nothing of it counts. Not repeated: the screen was in use.

**Corrections to the section above:** the enemy DOES attack. Left alone after a clip it walked up to James and
killed him (about 4 minutes in). `SHDebug_Character_Health_GodMode` called once did NOT protect him
`[verified-live, n=1]`: whether it needs an argument, or is a no-op in this build, is not known. The scripts now
park the enemy 40 m off between clips. The death screen ("YOU DIED, press any button to play") passes on a VR
trigger pull, not on Enter; the reload puts James 1.8 m from his old spot.

**For the next run:** fix the enemy's distance per clip and take at least four clips a setting at 2, 4 and 7 m and
one "in the face" pair; look at the hands under mode 3 (a swing, the strip's rise); then the mask as a graded bar
(moving near, still far, in between by the game's own motion against a bar that grows with distance) instead of a
hard 1.5 m line. The screen recording needs the simulator's window on top for a minute at a time: ask before
taking the screen when someone is at the PC.
