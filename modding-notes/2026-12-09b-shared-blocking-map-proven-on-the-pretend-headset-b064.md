# 2026-12-09b: the shared blocking map proven on the pretend headset; b064 (/lm, Opus, the OpenXR Simulator)

Board row SH2-035. The test list was section 4 of `2026-12-09-one-blocking-map-for-both-eyes-the-engines-own-sharing-route.md`.
Started from b063, Tefa's preset (DLSS on, ray tracing off, fog slices 96, the bounce light on everywhere, the warp
parked: `VR_RenderingMethod` 0, `VR_GhostingFix` false), Continue = the town start's map board.
Scripts: `dev-archive/recon/2026-12-09b-shared-map-live/` (copied there from the session's scratch folder).

## 1. What was measured

**Step 1, sharing off, lightfresh off** `[measured 2026-12-09, n=1 start]`: two eye records, two different map
objects at record + 0x25A0 (use count 1 each). The eyes AGREED at the start (eyematch 1.00, twice): the 2026-12-05
"eyes apart after every start" (3 of 3) did not show on b063.

**Step 2, sharing on** `[measured 2026-12-09, n=1]`: the log line `lightshare: both eyes now read ONE blocking map`
came within 1 s of the switch. Both records then point at the left eye's object, use count 2. **The shared map is
brought up to date exactly once a frame**: its update counter stepped 30 in 30 frames and 29 in 29 (two eyes
each updating would step 2 a frame). A store refresh, then eyematch 0.99, 0.98; by eye both pictures the same. The
right eye is NOT handed an empty map. The reader confirmed the reason in the program file (inbox file
`2026-12-09-reader-shared-map-frame-number.md`): the "done this frame" mark is written at the END of the first
view's update (0x1433AE95F..982), the views are updated in one loop per family, and the skipping view still takes
counted copies of the map's textures.

**Step 3, jumps and a walk, sharing on, NO refresh** `[measured 2026-12-09]`:
- the 240 m jump and back, 3 times: 0.99, 0.99, 0.99 (sharing off, once: 0.97);
- 2 x 80 m out and back in 8 m steps at a run's pace (320 m of travel): 1.00, 0.97, 1.01 at home, 1.00 at the far ends.
  (A first try in 100 m steps left the map into the void, and a "controller disconnected" box covered a second try:
  both thrown away.)
- **But after every jump BOTH eyes come back far too bright together** (62 against 44 after a refresh, sharing on
  and off alike), and stay so for at least 20 s. **The store refresh alone cures it** (62 -> 48; the map refresh
  after it: 48 -> 47). So the fault left after sharing is the far-light store (Lumen's radiance cache), the same in
  both eyes, not the map and not one eye.

**Loads** (pause, MAIN MENU, YES, CONTINUE) `[measured 2026-12-09, 4 loads + 2 trips to the main menu]`:
- the records stayed the same addresses through every load and menu trip: no "starting over", the share held;
- **after every load both eyes' stores are stale-DARK** (the board and the bench pitch black: brightness 14 to 19
  against 49 after a refresh). Eyes level in 3 of 4 loads (sharing off 1.04; on 1.00; on 0.73 once, the right eye
  darker, n=1); **the store refresh alone levelled and brightened both every time** (to 1.00 / 1.01, 49); the map
  refresh after it changed nothing (49 -> 49).
- the way back (switch 1 -> 0) live: each eye's own map put back, counts 1 / 1, eyes 1.01, no crash.

**Step 4, cost** `[measured 2026-12-09, town spot, r.ScreenPercentage 150 so the card is the limit]`: share
0/1/0/1/0 and 1/0/1/0/1, 24 s each: 20.3 / 19.9 / 19.4 / 18.9 / 18.8 and 19.3 / 19.0 / 19.0 / 18.9 / 18.8 ms. No
difference to see (the numbers only drift with warm-up). At the normal 58 % the pretend headset holds its 11.1 ms cap
either way. The hope that sharing halves the bounce light's cost was wrong `[disproved]`: the map's steady update is
small.

**Step 5, starts**: see section 3.

## 2. What b064 is `[compile-verified 2026-12-09]`

b064 = b063 +
- **sharing ON in the build** (`LIGHTSHARE_ON` true; `sh2vr_lightshare.txt` 0 still switches it off live);
- **while both eyes share one map, lightfresh refreshes the store only** (`LIGHTFRESH_STORE_ONLY_WHEN_SHARED`): no
  more 2 x 10 ms map rebuild after loads and jumps; the log says `..., the store only (one shared map)`;
- the reader's fix to lightshare.cpp: a look that finds no pair (a load, the menu) decides nothing, so the share can
  no longer get stuck shared with no way back; the way back rebuilds the map whole in any lightfresh mode;
  "starting over" on truly new records forgets the old pair. Giving the right eye's old map back to the engine is
  written but OFF (`LIGHTSHARE_FREE_ORPHAN` false: never ran; a small leak instead of an untried call into the game).
  Records never changed in today's 4 loads, so that path is unrun.

## 3. Starts on b064 `[measured 2026-12-09, n=10]`

b064 installed (`sh2vr.dll` 91e47dd0...), the switch files moved aside (`*.bak-2026-12-09-test`) so the build's own
defaults ran. `starts.py 10`: launch, Enter through the warning, the log's share line, both pointers, console quit.
**10 of 10: shared by itself 13 s after the injection, 2 records, ONE map, use count 2; no crash, no crash folder.**
(A first try of the script reported "game gone" 7 times: `tasklist`'s table form cuts the exe's name at 25 letters;
fixed with `/FO CSV`. No game had died.)

Then one Continue on b064: the log said `lightfresh: ... (after a load), the store only (one shared map)`, then
`(the world settled after a load)` and `(a part of the world loaded)`, all store-only. **But play then began with both
eyes dark (15 against 48; level, 1.01) and one store refresh by hand fixed it.** All three refreshes had run while
the PRESS ANY BUTTON TO PLAY screen was still up (about 40 s on it here; the pawn already exists behind that screen,
which is what lightfresh waits for). **A timing fault of lightfresh, as old as b059, not of sharing**: the after-load
refresh must come once that screen is gone (or again at the first moment of real play). A quick press probably lands
inside the 2 s / 10 s refreshes, which may be why it has not been seen in the headset. NEXT /pd: find what marks the
end of that screen (its widget, or the game's own "play started" event) and fire the refresh from it.

An earlier "stuck on the loading screen" (Tefa saw it) was this same screen: the words blink, the footprints run,
and three Enter presses sent a few seconds apart were not taken; after a clean console quit and a new start one Enter
passed it. Not explained.

The game's ordinary run: closed by its console `quit` each time; no force-kill.

## 4. NOT established

- Which of the two brightnesses is the game's own: by eye the refreshed one is right (the map board readable, the bench
  lit); the post-load one is pitch black. Not compared with the flat game.
- Whether sharing does anything Tefa can see: today the eyes rarely disagreed with it off. Its gain in b064 is the
  cheaper refresh (no map rebuild while shared).
- A cutscene with sharing on (not run).
- The "starting over" path (new eye records) and the reader's give-back of the old map: never ran; records kept their
  addresses through every load and menu trip today.
- The double picture (SH2-045) in the main menu restroom: not looked at (needs Tefa's eyes).
