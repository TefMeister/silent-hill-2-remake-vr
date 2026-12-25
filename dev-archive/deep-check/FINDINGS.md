# Deep check: findings

One list, worst first: crash or lost save, wrong in play, slow, leftover. Written by `/dc`, which only reads: nothing
here was seen in a run unless its line says so. A line leaves the open list only as **fixed in build N**,
**cleared: why**, or **kept on purpose: whose words**. Owner: the game's next `/pd` or `/lm`.

CERTAIN = every step was read in the code. SUSPECTED = one step is not proven; the cheapest test that decides it is named.

## Open

### Crash

- **DC-001 · SUSPECTED · crash** `[inferred-static 2026-12-23]`
  What the player would see: the game closes at a load screen (a death, loading a save) that begins while the left
  grip holds the shotgun or the rifle in two hands.
  Where: `twohand.cpp` on_view, the `K2_SetRelativeTransform` call on `g_gun_mesh` (line 308). It is the one use of the
  kept gun mesh that does not ask "is it still alive" first; every other use in the file does, and `rhbolt.cpp` on_view does.
  Trigger: the level goes away in the engine's tick, after our own tick (where the gone gun would be noticed) and before
  that frame's view call.
  Not proven: that a view call still comes in the frame that unloads the level.
  Test: on the pretend headset, two hands on the shotgun, the left grip kept held, load a save; 5 times. Or simply put
  the alive check in front (one line) and skip the test.
  **GUARDED IN BUILD 179**: the alive check stands in front of the call (`twohand.cpp` on_view), as the test above allowed.
  The crash itself was never seen, so nothing says it was real `[compile-verified 2026-12-23]`; the build ran 20 minutes with it.

- **DC-002 · SUSPECTED · crash or dropped presses** `[inferred-static 2026-12-23]`
  What the player would see: nothing most of the time; a rare crash with no pattern, or a hold that lets go for one
  moment (the rifle's lock, a held trigger).
  Where: `plugin.cpp` on_xinput_get_state (116-125). Two open questions in one place:
  (a) which thread calls it. `padhold.cpp`, `buttons.cpp` and `holsters.cpp` treat it as another thread (atomics, "no
  logging inside the poll"); `fingers.cpp` on_input changes its maps there, and `fire.cpp` on_input calls the game's
  own functions and writes log lines there. Both cannot be right.
  (b) which pad slot. Only `padhold.cpp` looks at the slot number; `input`, `fingers`, `buttons` and `fire` take every
  slot the game asks about, and a slot that answers "nothing" (another slot, or a lapse that `padhold` turns into an
  empty pad) reads as every button and trigger let go.
  Test: one log line, once a run: the thread id of the pad call against the tick's, and how many calls came per slot.
  (b) is nearly cleared for steady play: 1.00 pad reads a frame over all four slots together in seven kept runs
  `[measured 2026-12-23]`, and in the b177 run each blocked pull gave exactly one click line, so no other slot broke a
  held trigger. Not covered: the moment a pad comes or goes.
  **(a) ANSWERED on b180** `[verified-live 2026-12-25, real headset, one run, 2250 ticks]`: the pad is read on the same thread
  our tick runs on, 0 polls from any other thread, slot 0 only, 0 answers "not connected". So the game calls and the log lines
  in the pad hook are safe, and the atomics are only caution. Read in one steady run; a pad that comes or goes is still open.

### Wrong in play

- **DC-003 · CERTAIN · the held trigger reaches the game** `[inferred-static 2026-12-23]`
  What the player would see: shoot the sawn-off, keep the trigger squeezed, work the lever: the moment the lever is done
  the game itself gets a trigger press with the gun lowered (by `fire.cpp`'s own header: the game then swaps to the
  melee weapon). The same after a slide rack, a magazine, the revolver's cylinder or the tommy gun's bolt, whenever the
  trigger stays held through it.
  Where: `fire.cpp` on_input, line 238: while something blocks the shot the trigger is kept from the game, but
  `g_eating_rt` is set to FALSE; when the block ends the still-held trigger is no longer ours and passes through. The
  healing item's line just above sets it to true, which is the right pattern.
  What the game does with that press is the comment's word, not seen in this check `[reported]`.
  Proof: sawn-off, one shot, trigger held, the right hand's lever flick: the log shows the slot taken back by the game
  or a melee draw. On the board as SH2-108 (F-529).
  **FIXED IN BUILD 178** `[verified-live 2026-12-23, robot, n=1 each: the sawn-off's lever, the tommy gun's bolt]`: still held = kept from the
  game (log: "the trigger was still held when the wait ... ended"), no iron pipe, a fresh pull fires. `recon/2026-12-23f-b178-robot/` run-15, run-16.

- **DC-004 · CERTAIN · one of our guns cannot be swapped for another of ours** `[inferred-static 2026-12-23]`
  What the player would see: the revolver in hand, a held grip at the right shoulder for the sawn-off (or a short grip
  at the left shoulder for the tommy gun): the long buzz comes, the log says "drawn", and the revolver is still in the
  hand. Any pair of the three new guns.
  Where: `newgun.cpp` draw(), line 388: with another of ours out it writes "it goes away first" and returns; nothing
  puts the first one away. `holsters.cpp` draw_long / draw_short then mark the new spot as the one held.
  The last run's log never has that line: the robot always put a gun back before drawing the next. On the board as SH2-109 (F-530).
  **FIXED IN BUILD 178** `[verified-live 2026-12-23, robot, 4 changes of 4]`: revolver, sawn-off, tommy gun, revolver: each "steps aside"
  and the next is in the hand (pictures; the sawn-off's was unseen for another reason, F-555). `recon/2026-12-23f-b178-robot/` run-17.

- **DC-005 · CERTAIN · the three new guns get no hand smoothing** `[measured 2026-12-23, the b177 run's own log, n=1 run]`
  What the player would see: the revolver, the sawn-off and the tommy gun shake with the hand like a melee weapon
  would not even be allowed to; the game's own guns are steadied.
  Where: `smooth.cpp` look_up(): it asks the weapon manager for the name of what is in hand; for a gun of ours that
  name is "None" (the log: "its name for it: None", 5 of 5), and "None" means raw.
  The log: "gun in hand, strength 4.0" for the game's shotgun, then "raw in hand, strength 0.0" the moment the
  sawn-off is drawn, and raw all through the tommy gun. On the board as SH2-110 (F-531).
  **FIXED IN BUILD 178** `[measured 2026-12-23, robot, the sawn-off, two 10 s lines]`: a tremble of 0.126 / 0.121 degrees a frame is
  drawn as 0.030 / 0.029; all three guns log "gun in hand, strength 4.0". `recon/2026-12-23f-b178-robot/` run-27.

- **DC-006 · CERTAIN · the rifle left crooked in the right hand** `[verified-live 2026-12-23, robot, b178, n=3 of 3]`
  What the player would see: the rifle locked in the left hand (left grip + left trigger), then the left GRIP let go:
  the rifle stays at the angle it trailed at instead of going back to its place in the right hand, until it is put away.
  Where: `rhbolt.cpp` on_view, the HANDOVER blend (255-260): it eases from the trail toward "where the gun is now",
  and with two hands ended that is its own last write, so it never arrives. With only the trigger let go, `twohand.cpp`
  re-places the gun every view and the blend works.
  Not proven: that nothing else re-places the gun each frame (`twohand.cpp`'s own note of 2026-10-31 says nothing does).
  Test: robot, lock the rifle, let go of the left grip, one picture a second later.
  **Seen in b178** (`recon/2026-12-23f-b178-robot/` run-25, run-29, run-30, pictures rifle-lock-*): crooked and too high. Two things
  the reading missed: the trigger let go first does it too when the grip follows within the 0.3 s hand-over, and it ADDS UP:
  the next hold takes the crooked place for the gun's own (bolt to right hand 18 cm at one lock, 30 cm at the next). F-558.
  **FIXED IN BUILD 179** `[verified-live 2026-12-23, robot, n=3: both orders of letting go]`: the gun's place in the hand is put back
  before the blend and once more at its end; bolt to right hand 18 cm at all three locks, pictures before = after. `recon/2026-12-23g-b179-robot/` run-34.

- **DC-007 · CERTAIN · the trigger fires in the inventory** `[verified-live 2026-12-23, robot, b178, two pulls, two rounds: 10 to 8]`
  What the player would see: a gun in hand, the inventory or the pause menu open, the right trigger pressed: a real
  round is spent.
  Where: `fire.cpp` on_input has no "a menu is open" check (`buttons.cpp` passes the trigger in menus, except with the
  map held); the queued shot is fired by `fire::tick` whatever is on screen.
  Not proven: whether the weapon's own fire does anything while the game is paused.
  Test: pistol in hand, open the inventory, pull the trigger, read the rounds.
  **Seen in b178** (`recon/2026-12-23f-b178-robot/` run-28): both pulls fired. F-559.
  **FIXED IN BUILD 179** `[verified-live 2026-12-23, robot, n=3 pulls]`: two pulls in the inventory, 10 rounds stay 10; a pull held
  while the inventory closes: no shot, no iron pipe, and the next ordinary pull fires. `recon/2026-12-23g-b179-robot/` run-35.

- **DC-008 · CLEARED for the magazine, WRONG for fresh rounds (see 2026-12-25 below) · the magazine out, then the pistol put away** `[verified-live 2026-12-23, robot, b178, n=1]`
  What the player would see: Quest B drops the magazine, the pistol goes back to the hip, and at the next draw the
  rounds that were in that magazine are gone.
  Where: `reload.cpp` drop() writes 0 rounds into the gun; `holsters.cpp` asks the game to put the gun away earlier in
  the same tick than `reload.cpp` reset() writes the rounds back, and by then it writes them into the actor the game
  has let go of.
  Not proven: when the game notes a gun's rounds for the next draw.
  Test: 7 rounds in the pistol, Quest B, put it away, draw it, read the rounds. The same test tells whether rounds
  loaded by hand survive a put-away at all.
  **Run on b178** with 10 rounds: 0 with the magazine out, "magazine put back as it was: 10 round(s)", 10 at the next draw.
  **2026-12-25: the test's last question has the other answer.** The magazine that goes back holds what the game's own list
  already said, so nothing could be lost. Rounds loaded BY HAND were lost by a put-away before the next shot: pistol 10 -> 0,
  shotgun 5 -> 4 `[verified-live 2026-12-25, b181, n=1 each]`. The game writes its list of rounds only at a shot. F-594 /
  SH2-124, cured in b182 (`src/loadedrounds.h`): pistol 10 -> 10, shotgun 5 -> 5 `[verified-live 2026-12-25, n=1 each]`.

- **DC-009 · CERTAIN · the drink and the melee weapon in one hand** `[inferred-static 2026-12-23]`
  What the player would see: with the pipe or the plank in hand, a grip at the healing spot brings the drink into the
  same hand; the melee weapon is not put away first.
  Where: `holsters.cpp` tick, the healing branch (551-556): "is something in hand" is `gun::equipped()`, which knows
  ranged weapons only (the file's own status comment says so). The same question is asked the same way for "the hands
  begin empty" after a load. On the board as SH2-111 (F-532).
  Seen in an old log too (b137, 2 of 2). A fix is written and waits for the build after 179 (`engine-research/inbox/2026-12-23-reader-next-two-fixes.md`).
  **FIXED IN BUILD 180/181** `[verified-live 2026-12-25, robot, real headset, n=1]`: the iron pipe drawn, "put away the IronPipe
  first", the drink alone in the hand, put back, the pipe drawn again; pictures looked at.
  Its second half is another matter: "the hands begin empty" looks on the first tick, the weapon comes about 10 s later; the
  start line is in none of 91 kept runs `[measured 2026-12-23]`: its own board row.

- **DC-010 · CERTAIN · an owed slide rack is forgiven by putting the pistol away** `[inferred-static 2026-12-23]`
  What the player would see: a fresh magazine into an empty pistol, no rack, hip and out again: it fires.
  Where: `rack.cpp` tick (92-93): no pistol in hand, or another pistol actor (the game makes a fresh one at every
  draw), resets everything, the owed rack included. The sawn-off's lever and the tommy gun's bolt stay owed across a
  put-away, so the guns disagree. On the board as SH2-112 (F-533).
  True by a second reading; a fix with its own test is written and waits for the build after 179 (`engine-research/inbox/2026-12-23-reader-next-two-fixes.md`).
  **FIXED IN BUILD 180, seen whole on b182** `[verified-live 2026-12-25, robot, real headset, n=1]`: put away with the slide
  owed, drawn again: still owed, the trigger gives no shot, the slide pulled and let go, 10 rounds, the next pull fires.

- **DC-011 · CERTAIN, small · the revolver's cylinder after the headset was off** `[inferred-static 2026-12-23]`
  What the player would see: the cylinder swung out, the headset taken off and on: the cylinder is still drawn open,
  but the gun fires and the drum does not turn, until B is pressed twice.
  Where: `revolver.cpp` tick (55): "not in hand or no headset" sets the state to shut without telling `newgun.cpp`.

### Slow

- **DC-012 · SUSPECTED · a hitch when the drink or the syringe comes to the hand** `[inferred-static 2026-12-23]`
  Where: `holsters.cpp` find_static_mesh (215-235), called at every take: it walks every static mesh in memory and
  builds each one's full name until the right one turns up. When the model is not loaded (no syringe on this save) it
  walks them all twice, writes a log line, and does it again every 10 s for as long as the item is in the hand.
  Not measured.
  Test: time the call in the log once (as the new guns' draw was timed); if over a millisecond, keep the found model.
  **Timed on b181** `[verified-live 2026-12-25, n=1]`: the search 1.89 ms, taking the drink as a whole 2.45 ms, once per take: under a
  fifth of a frame, not felt as a hitch. Over the one millisecond of the test, so keeping the found model stays worth doing (small).

### Leftover

- **DC-013 · CERTAIN · test keys are live in the build** `[inferred-static 2026-12-23]`
  F2 (grip capture), F3 (fires the gun in hand), F4 / F5 / F6 (pretend hand place, left grip, right grip: each a
  toggle that STAYS on), F7 (pretend trigger), F9, F11 (answers "ready to fire" for the game). `fire.cpp`,
  `holsters.cpp`, `frontgrip.cpp`, the keys in `settings.h`. No switch file guards them. The robot's step files use
  some of them, so they cannot simply go: a dev file in the profile should arm them. Also: `fire.cpp`'s header and its
  start-up log line still say F8 for the key that has been F3 since 2026-10-31.

- **DC-014 · CERTAIN · names nobody uses, lines nobody caps** `[inferred-static 2026-12-23]`
  `newgun_impl.h` Motion / `Def::motion` (set, never read); `reload::on_racked` (empty, still called);
  `ghosthand::shutdown` (never called: a recording's end line is written only when the headset goes off);
  `buttons.cpp` widget_alive (unused since b055). Four log lines for every shot with no limit (`fire.cpp` shot hooks,
  `ammo::check` twice, the shell line): about 45 lines a second with the tommy gun. The empty click's log line says
  "is empty" when the gun only waits for its lever or rack.

## Looked at and not a fault

- `ik.cpp` tick: the arm copy's height adds the profile's offset twice. The pack's `ik.lua` does the same and the
  profile's numbers are tuned against it. **Kept on purpose: the pack's own formula.**
- Our own cost per frame: 0.82 to 0.88 ms in the last run's log (ik 0.30, screen effects 0.22, the rest under 0.1).
  The many lookups by name in the hand files are inside that; nothing to chase.
- The compiler's deep analysis in this area: one warning in `hands.cpp` (line 105) and it cannot happen (the name is
  only filled when the pointer exists).

## Closed

(none yet)
