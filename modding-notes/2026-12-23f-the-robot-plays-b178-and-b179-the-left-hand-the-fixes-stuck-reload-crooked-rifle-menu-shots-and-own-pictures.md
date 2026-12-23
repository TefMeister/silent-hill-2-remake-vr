# The robot plays b178 and b179: the new guns' left hand, seven cures, and a gun with a picture of its own

2026-12-23, 14:46 to 15:38, /lm, pretend headset with VR Bench, save `prison-armory-all-weapons` (swapped in, all saves put
back after, same by hash). Asked by Tefa: "can you test on the pretend headset all the stuff that has been built ?".
Steps, logs and pictures: `dev-archive/recon/2026-12-23f-b178-robot/` (run-01 to run-30) and
`dev-archive/recon/2026-12-23g-b179-robot/` (run-31 to run-47). **Installed now: b179.**

Everything here was seen by the robot, not worn: how the steadying and the hand places FEEL is Tefa's to judge.

## b178: what had been built and never run

| What | Result `[verified-live 2026-12-23]` |
| --- | --- |
| Part 6 (note 2026-12-23c): the left hand on the tommy gun's front handle, its bolt by hand, a magazine into a gun that is not dry, the hand on the sawn-off's fore-end | pass, n=1 each; drawn hand 1.3 cm from its spot (most 1.5); half a pull of the bolt is not enough, a full one frees it; an owed lever survives a put-away |
| SH2-108 the held trigger | pass: sawn-off's lever, tommy gun's bolt: kept from the game until let go, no iron pipe |
| SH2-109 one of our guns for another | pass, 4 changes of 4 |
| SH2-110 steadying of our guns | pass: a tremble of 0.126 degrees a frame drawn as 0.030 |

The run also found four faults and settled three of the deep check's questions (`dev-archive/deep-check/FINDINGS.md`).

## b179: the cures, and how each was tried

1. **The game stuck in "reloading" (F-554), the cause of SH2-103's draws "refused now and then".** After a shot with the
   game's own shotgun or rifle the pack stops the game's after-shot move and blocks the call that ends it; the combat
   state stays on 14 (RangedReload) and every draw is refused. `stuckreload.cpp`: state 14 with no animation on James's
   body for 0.6 s and it calls the game's `InteruptCombat()` (the game's spelling).
   Seven shots (six with the shotgun, one with the rifle), seven times "14 -> 0"; the pump stays owed, pumping and the next shot work; shells and magazines by hand
   are not disturbed. A draw asked while the game is busy is asked again for 1.5 s: it came 0.2 s late, by itself (n=1).
2. **The rifle left crooked (DC-006, F-558).** Worse than read: it added up, each hold taking the crooked place for the
   gun's own (18 cm at one lock, 30 at the next). Now 18 cm at every lock, both orders of letting go, pictures before = after (n=3).
3. **Shots inside the inventory (DC-007, F-559).** Two pulls: 10 rounds stay 10 (b178: 8). Held while the inventory closes:
   no shot, no pipe, the next pull fires.
4. **A gun of ours unseen (F-555).** Its pieces are looked at once a second and switched on again. It did not happen by
   itself on b179; switched off by hand, put away and in hand, all 8 pieces were back in 0.5 s. **The cause is not found.**
   A lead: the guns are made at the level's start WHILE the arms are hidden (15:19:50, arms hidden 15:19:47 to 15:19:56),
   and hiding the arms hides all that hangs on them `[hypothesis]`. The log now says so whenever either happens.
5. **DC-001:** an alive check in front of the one call that had none. The crash was never seen; nothing says it was real.

Our own cost: middle value 1.31 ms a frame (b178 1.54, not the same steps).

## Found, not cured: the game draws its pistol by itself (F-560)

After the full change revolver, sawn-off, tommy gun, revolver, away, the game's pistol came into the hand by itself 2 times
of 9 (0.2 and 0.8 s later), with the game's own draw move (state 2, EquipWeapon). Clean: 15 shorter tries (a shot, an empty
pull, two of our guns, three put-aways in a row) and the last 6 full ones, those with the call recorder on. On b178 the same steps
were clean 2 of 2: too few to say it is new. None of b179's new code had logged anything at those moments.
Next: play `swap-short.txt` with the recorder until it happens again; `tools/sim/rarecalls.py` writes the rare calls.

## A gun can wear its own picture file

`[verified-live 2026-12-23, robot, n=3 pictures]` On the running game, through the connector (`picture-on-part.py`):
`KismetRenderingLibrary.ImportFileAsTexture2D` reads a PNG, `CreateDynamicMaterialInstance` with the pistol's
`Handgun_02_A_MI` makes a changeable copy on our mesh part, `SetTextureParameterValue("Albedo0", picture)` puts it on. All
green, all red and a pattern of squares are seen on the tommy gun, lit by the room. The stand-in's files hold no picture layout
(`vt` lines), so the pattern needed one (`give-layout.py`); the plugin already reads `vt`. **A bought model can keep its own
look.** Not tried: the bumps (`Normalmap0`), the shine, how many pictures a gun may carry before it costs frame time, and
the same from our plugin instead of the connector.

## Not established

- Anything about feel; anything on the real headset.
- Why the iron pipe came once on b178 at a shotgun shot (not seen again in two clean repeats).
- F-560's and F-555's causes.

## Next

The reader wrote four more fixes (healing drink over a melee weapon SH2-111, the forgiven slide rack SH2-112, two measuring
lines): `engine-research/inbox/2026-12-23-reader-next-two-fixes.md`, patches in the private staging repo. They build and pass their tests and
wait for the build after b179.
