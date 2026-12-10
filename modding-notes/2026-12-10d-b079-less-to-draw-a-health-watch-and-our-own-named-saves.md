# 2026-12-10d: b079 (less to draw), a health watch for measuring runs, our own named saves (/lm, Fable, the pretend headset)

Tefa, 2026-12-10 late morning, on the write-up of `2026-12-10c`: "please do these" (the two savings), "actually keep
an eye on James health or there has to be some indicator that tells you when player dies, otherwise a lot of time and
usage gets wasted", "that wasn't the town start, town start is a different save where James is looking at the big
map, the one where James died is further from it", and during the run: "idea - please create your own save files you
know". The still-world warp (SH2-001): "save the idea for another time please".

## 1. b079 = b078 + less to draw `[compile-verified; measured 2026-12-10, simulator, armory, n=1]`

- `tuning.cpp`, a second small table `DRAW_ROWS` with its own switch file `sh2vr_lessdraw.txt` in the profile (one
  number, read at the tuning check every 5 s; no file = the build's level 2):
  - **0** the game's own values;
  - **1** `r.Shadow.CachedShadowsCastFromMovablePrimitives` 0: fixed lamps no longer redraw, every frame, the shadows
    of things that move; the still world's stored shadows stay;
  - **2** adds `r.Shadow.RadiusThreshold` 0.1 (game 0.04), `r.Shadow.PerObject` 0, `r.Nanite.MaterialVisibility` 1.
  Unlike the older table these are put BACK to the game's values when the level drops, so the file flips them live.
- The log at the start: `tuning: less to draw, level 2 (...), 4 value(s) put`.
- Measured through the file: level 0 against the build's 2: **13.95 against 12.67 / 12.60 ms (1.3 ms)**, A/B/A. The
  two readings after it (level 1, level 0 again) are NOT usable: `measure.py` waited 7 s after writing the file, and
  the plugin's 5 s check plus the settle time was not always through (A2 read 13.97 once, the old level still in).
  To fix in the script: wait for the log's `less to draw, level N` line instead of a fixed time.
- What it costs the picture, for Tefa's eyes (unworn): hands, gun, enemies and doors cast no shadow from FIXED
  lamps; small props lose their shadows a little sooner; James's shadow from some lamps; a surface could be black
  for a frame on a fast turn. A still picture of the armory showed no change in the room (the note of the morning).
  `sh2vr_lessdraw.txt` with `1` or `0` takes them back, live.

## 2. The lamp distance stays at 3 `[measured 2026-12-10, simulator, armory, on b079, n=1 each, 2 twice]`

`r.LightMaxDrawDistanceScale` against our 3 (the lamp-pop cure, this PC's devcvars file): 2: -0.22 and -0.12 ms;
1.5: -0.28; 1: -0.50. On b078 this morning 0.7 had saved 1.0 ms; most of that was the far lamps' moving-thing shadow
passes, which b079 has already dropped. **A middle value is worth 0.1 to 0.3 ms now: not worth risking lamps popping
in. Left at 3; nothing changed.**

## 3. The health watch `[ran 2026-12-10, one armory run; no health line came]`

- `dev-archive/recon/2026-12-10d-less-to-draw/measure.py`: A/B/A like cheap.py and aba.py, but before and after
  every reading it reads the log stretch: a `watch: health N (was M)` with N < M, or no `alive: ... pawn yes` line at
  all (the game gone, paused, loading, the death screen), ends the run at once with exit code 2 and
  `STOP: JAMES IS BEING HURT ...`. It also takes `file:<switch file>=<number>` tests.
- During the run a Monitor tailed the same log for `watch: health` beside the live checker, so a hit shows in the
  session the second it is logged. Use both in every run that measures for longer than a minute.
- NOT done: State-o-matiC and the live checker themselves still cannot say "died" (FAULTS.md, 2026-12-10); that is a
  Lanes change and waits for its own plan.
- cheap.py and aba.py are unchanged (old recon files); use measure.py from now on.

## 4. Our own named saves (SH2-050) `[ran 2026-12-10: keep, list, and start + end by name with the game closed]`

- `dev-archive/tools/saveswap.py`: `keep <slot> <name> "<what>"`, `list`, `start <name>`. The library is
  `Saved/sh2vr-named-saves/<name>/` beside the game's saves (save.sav + about.json with the note, the date, the hash),
  never in the repo. `keep` takes the REAL slot from the copy when a swap is in force and never overwrites a name.
- Kept so far: `prison-armory-all-weapons` (slot 3; loaded and measured three times today) and
  `town-further-on-james-is-killed` (slot 0).
- **Correction (Tefa): slot 0 is NOT the town start.** The town start is another save, where James looks at the big
  map; slot 0 is further on. KNOWN.md's "slots 0 and 1 the town start" (2026-11-22) is out of date: the slots moved
  as Tefa played. The morning's note and board row said "town start" for the place James died: wrong place name, the
  rest stands.
- `start prison-armory-all-weapons` then `end` with the game closed: 14 files the same by hash. A RUN from a named
  save has not been made yet.
- Still to do: load every other slot once, see where James stands (the big map first), and `keep` it under a name;
  fresh saves at chosen spots need a walk to a save point.

## 5. The run

One start (armory), about 9 minutes, closed by the window's own close; the live checker booked "crashed" again
(the known false alarm at exit); saves back the same by hash. No health line during the run.
