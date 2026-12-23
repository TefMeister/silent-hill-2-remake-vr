# The fix build: three faults from the deep check (SH2-108, SH2-109, SH2-110): built, NOT run

2026-12-23, /pd, on Tefa's word ("please do the fix build as pd work"). **The game was not launched and nothing here
has run in it.** Not installed: **b177 stays in the game**. The build also carries part 6 of the new weapons (note
2026-12-23c), which has not run either: see "Two untried things in one build".

## The three

1. **The held trigger (SH2-108, DC-003).** A pull that had to wait (the sawn-off's lever, a slide, a magazine, the
   tommy gun's bolt) was given up by `fire.cpp`; still held when the wait ended, it went to the game itself. Now a
   pull that waited is used up: kept from the game until it is let go, and it fires nothing. The rule is its own small
   file, `triggerhold.h`, and `tests/triggerhold_test.cpp` runs that very file: with the old rule 5 of its 8 cases
   failed, with the new one none `[verified-numerically 2026-12-23]`.
   A choice made here: the tommy gun does NOT start by itself when its bolt goes home with the trigger still held; it
   wants a fresh pull.
2. **One of our guns drawn over another (SH2-109, DC-004).** `newgun.cpp` draw() stopped when another of ours was in
   hand. Now that one steps aside first: its rounds kept, the game's own gun behind it back in the slot (still hidden),
   then the ordinary draw. Two of ours on the same class (revolver, tommy gun) share the game's pistol behind them, so
   nothing is asked of the game; across classes the game is asked for its other gun, the way it changes its own
   (`drew the Pistol (had: Rifle)` in the b177 log). A draw still waiting for another gun of ours is dropped: the last
   one asked for comes. If our gun cannot be made at all, the game's gun in the slot is shown, never left invisible.
   `[compile-verified 2026-12-23]`
3. **Hand steadying for our guns (SH2-110, DC-005).** The weapon manager calls a gun of ours "None", and `smooth.cpp`
   read that as empty hands. It now asks `newgun` first: a gun of ours is a gun. `[compile-verified 2026-12-23]`

Read before writing 2: the pack hangs up whatever the slot holds, five times a second, and takes the old mesh off the arm and
back onto its own actor first (`libs/attachments.lua` attachToMesh -> detachGripAttachments), so a direct change with
no empty hand in between is ordinary to it `[inferred-static 2026-12-23]`. The game had its gun in the slot 0 to 43 ms
after it was asked, twice in the b177 log `[measured 2026-12-23, n=2]`.

Checks: the plugin builds, both exports present (sha256 7c4810b7...); the compiler's deep analysis says nothing in the
changed files; 15 test programs, all passed `[verified-numerically 2026-12-23]`.

## Two untried things in one build

The deep check's own rule is to fix only after the waiting build has run, so two untried changes cannot hide each
other. Tefa asked for the fixes now, so the two are kept apart another way: part 6's steps are played first, the fixes
have step files and log lines of their own, and part 6 ALONE is the source at commit `f055294` (its `build.sh` builds
it from a separate checkout) if something shows that could be either's.

## Not established

- `[hypothesis]` that the game does nothing odd in the moment between our gun stepping aside and the next one's draw
  (0 to 43 ms with the game's own gun hidden in the slot). It would show as a flash of the game's gun, or as
  `newgun: the game took the slot back by itself` right after a `steps aside` line.
- What the game did with the leaked trigger is still the old comment's word (it swaps to melee), never seen.
- How the steadying feels on the new guns: the same strength as the game's guns (4.0); Tefa's hand says.

## Next

The robot's run: `dev-archive/recon/2026-12-23e-fix-build/README.md` (three step files, what each outcome means), after
part 6's own files.
