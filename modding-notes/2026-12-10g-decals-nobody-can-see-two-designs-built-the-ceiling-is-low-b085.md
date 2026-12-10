# 2026-12-10g: decals nobody can see: two designs built and measured, the ceiling is low (b085)

/lm, Fable, the pretend headset, the prison armory (`prison-armory-all-weapons`), prompt C of the same evening
(row SH2-049). Ten starts, all closed by the window's own close; saves put back, 14 files the same by hash. Tefa was at
the PC for part of it and pointed out the "Your controller has been disconnected" box (section 6).

**In one line:** the hidden-decal test works and is safe as far as it could be tested, but it wins only 0.15 ms,
because most hidden decals were never being drawn in the first place. Decals are still 2,000 draws a frame, but most of
those are decals that can be seen. The next lever on decals is the second pass, not hiding.

## 1. The clean base (job 1) `[measured 2026-12-10, simulator, armory, quiet PC, n=2]`

b084 against the game's own drawing (`sh2vr_lessdraw.txt` 0): 11.95 / 11.70 ms against 13.57 / 13.60 ms. b084's
savings together are about 1.7 ms at the armory (the decal mask step and b079's). The first reading of a run (13.47)
was the game still settling after the load: throw the first one away. Later in the session the base sat at 12.5 ms
(the PC busier); the A/B/A comparisons below are against that.

## 2. Facts about the game's decals `[measured live 2026-12-10]`

- 2,588 decal objects in memory at the armory; **107 are templates** (class defaults, effect assets, in no level) and
  must never be touched; 2,481 stand in six levels.
- **Every one is marked Movable and every one has FadeScreenSize 0.01.** So the mobility flag says nothing, and the
  fade size is a lever nobody else uses.
- **The lever:** `SetFadeScreenSize(1000)` on a decal takes it out of both passes; the old value puts it back. All
  2,506 out: 4,950 -> 2,942 draws a frame (the 3-target pass 995 -> 6, the 1-target pass 1,428 -> 410); put back:
  4,936 `[measured n=1]`. The engine's fade test on the render thread is the step that runs last.
- **Sizes:** most decals are big: half diagonal 1 to 4 m (656 between 1 and 2 m, 749 between 2 and 4 m).
- **The engine's stamps:** a mesh component keeps "last drawn" at +0x33C and "last drawn ON SCREEN" at +0x340
  (floats, world seconds, -1000 = never), found by reading 1,500 meshes twice 3 s apart. `WasRecentlyRendered` reads
  the first, which also counts shadow passes (half of all surfaces read "drawn"); only the second means "not hidden".
  Checked against the engine's function on 300 surfaces every run: 0 disagree `[verified-live n=6 starts]`.
- **Levels far from James have no collision loaded:** lines through the world find no surface for 532 of the 947
  decals ahead of the eye. Mesh boxes (`GetComponentBounds`, 14,708 meshes) find one for all but 86.
- **Big shared meshes spoil the per-mesh verdict:** a floor slab or an instanced mesh is ONE object to the engine, "on
  screen" when any part of it is. About 440 decals in the middle of the view lie on a hidden wall but touch such a mesh.

## 3. Design 1, the keeper: the engine's verdict on the decal's surfaces (`decalhide.cpp`, b085)

A decal goes out only while: its whole box is inside the middle of the view (42 degrees to the sides, 38 up and down,
well inside the picture), it is more than 6 m from the eye, it has been there 0.25 s, and none of its surfaces (the one
under its middle and the ones past its four edges, or every mesh its box touches) has been on screen for 1 s. Anything
else is drawn as the game made it. Off by default: `sh2vr_decalhide.txt` (no file = asleep, `0` = count only, `1` = on).

- **Count:** 112 decals out at the armory, **432 fewer draws a frame** (4,922 -> 4,490: the two decal passes 212 and
  211 each), and back to 4,911 when switched off `[measured, exact, n=3]`.
- **Time:** **0.15 to 0.18 ms won** after its own cost, against the module asleep (n=5 A/B/A); count-only costs 0.08.
  Its own game-thread cost: 0.17 to 0.27 ms (the plugin's cost line).
- **Head turns:** the pretend head swept +-60 degrees at 0.5 Hz and +-80 degrees at 1 Hz (up to 503 degrees a
  second), 15 to 20 s each, three runs: 19,408 decals put back, **0 late** `[measured]`.
- **A walk:** 3.6 m toward the barred windows in steps, a picture with it on, with everything drawn, and with
  everything drawn again (the noise) at 9 spots, compared in 16 x 16 blocks: **no block beyond the noise at any spot**
  (`dev-archive/recon/2026-12-10g-decal-hide/walk-*.png`: spots 0, 2 and 4 kept, on and everything drawn). The module's own tally on that walk: 66 put back, 49 because
  they left the middle of the view or came near, 11 because a neighbour was seen first, **6 flagged late** (their own
  surface already on screen). The flag overcounts (a big mesh is "on screen" long before the decal's spot is), but it
  is not zero, so "no decal ever shows after its wall" is NOT proven for walking `[measured n=1 walk]`.
- **Not known:** how it looks worn; any other place than the armory; doors opening.

## 4. Design 2, disproved: an invisible test box per decal

A mesh component with every drawing pass switched off still gets hide-tested by the engine and stamped (in the open
the stamp runs, 4 m under the floor it stops, 0 draws more) `[verified-live n=1]`. So each decal got its own box, 1 m
wider than the decal, with a canary box in front of the eye as the proof that the mechanism is alive.

- It judged every decal: 538 of the 681 in the middle of the view went out.
- **But only 516 draws went** (the engine was already skipping about 400 of them for being tiny on screen), **and the
  2,481 boxes cost 1,830 hide-test draws a frame.** On: **0.45 ms slower** than the module asleep; count only: 1.2 ms
  slower (n=2, n=1).
- Kept as `dev-archive/recon/2026-12-10g-decal-hide/decalhide-v2-test-boxes.cpp.txt`. Do not rebuild it for speed.
  The trick itself (a zero-draw, hide-tested box) is worth remembering for other jobs.

## 5. What this changes in the list

- **"Decals nobody can see" is not the big one.** About 30 % of the decal draws at the armory are hidden decals in the
  middle of the view (about 140 an eye); design 1 already takes 106 an eye. The ceiling is about 0.3 ms.
- **The second decal pass is now the biggest decal lever:** about 1,000 draws a frame, one for every decal the first
  pass draws. What it is was not found (job 3 not done): the game has no console setting for it (`r.Decal.*` has only
  the fade, the mask step and the normal reprojection; `r.DecalGrid`, `r.DecalGridData`, `r.DecalsBuffer` are names in
  the program file but not console settings).
- Jobs 3 and 4 of prompt C were not started.

## 6. The "controller disconnected" box skews every timing

Tefa: "that pops up sometimes, another thing for state o matic if this skews the fps numbers". It does: with the box
up the game sits at a flat 90 pictures a second (11.1 ms) whatever is switched; a timing run read 11.10 on nine lines
in a row. It came up four times in two hours on the pretend headset; why the pad drops is not known. It is
`LostPadWidget_BP_C` (`/Script/GameBase.LostPadWidget`), `IsVisible` true while it shows; Enter dismisses it.
`measure.py` now looks for it before and after every reading, dismisses it and takes the reading again; `onoff.py`
stops on it. In the game's KNOWN.md (hazards, and a State-o-matiC rule as a tool idea).

## 7. Tools (in `dev-archive/recon/2026-12-10g-decal-hide/`)

`start.py [save]` (named save, launch, Continue, into play, the command counter on), `onoff.py` (draws per stage:
count only / on / count only), `turn.py` (head sweep with the late tally), `walk.py` (steps with picture triples and
the tally), `typeq.py` (a game class's fields and functions by word).

## 8. Left

1. The second decal pass: what its target is (a capture, or the command counter learning the target's format), then
   whether the decal materials need it.
2. Design 1 worn, only if 0.15 ms is wanted: the walk's late flags are the open point.
3. Why the pad drops (the box), and the State-o-matiC rule.
4. Barriers and the 73 command lists (prompt C job 4), untouched.
