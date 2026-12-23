# Reader's note: a cold read of the EVP game half (steps 1 to 3, row SH2-105)

2026-12-22, the session's background reader. Read only: nothing built, nothing run. Files read in
`dev-archive/native/src/`: evplink.h/.cpp, gamevalues.h/.cpp, keyfile.h/.cpp, keyfile_text.h, holsterfile.h/.cpp,
settings_evp.h, gamebridge/bridge.c and bridge.h, arms.cpp (the arms file's reader), and the diffs of holsters.cpp,
plugin.cpp and CMakeLists.txt. App side checked where it matters: `~/github-backups/enhanced-vr-presence/app/`
Link.cs, TabGame.cs, TabHolsters.cs.

Every finding is `[read from code]` unless it says otherwise. Nothing here was seen in a run.

## Verdict in one paragraph

No defect found that changes play for someone with no app and no switch files. No thread fault found that can crash
or write game state from the wrong thread. Six real defects, none of them a blocker for steps 1 to 3; the first one
MUST be fixed before step 4 (the fly camera) acts on `fly`.

## Findings, most serious first

### 1. `fly` (and nothing else) drops to off for one look whenever the app's file is caught half-written

- Where: `evplink.cpp:131` (`const bool fly_now = app && find_bool(text, "fly", f) && f;`), with `read_said`
  `evplink.cpp:66-82`.
- Why it is wrong: the app rewrites evp.json IN PLACE, not through a side file (`Link.cs:215`, `FileMode.Create`: the
  file is emptied, then filled), every 30 ms while something changes. A look that lands between the two reads an empty
  or cut text, `find_bool` finds no `"fly"`, and `g_fly` goes false for 50 ms. The app's own comment says the mod must
  read a half file as "not yet" (`Link.cs:193-194`).
- Today: harmless (`fly` is only reported). In step 4 it would drop the kept head and switch roomscale back on for a
  tick, in the middle of a flight.
- Smallest fix: keep the last value when the file is fresh but the key was not found:
  `bool f = g_fly; if (app) find_bool(text, "fly", f); const bool fly_now = app && f;`

### 2. A failed read of a switch file, followed by a set, replaces the whole file with one line

- Where: `keyfile.cpp:16-25` (`slurp` returns "" both for "no file" and "could not open it") and `keyfile.cpp:36-44`
  (`write` builds the new file from that text).
- Why it is wrong: if sh2vr_arms.txt exists but cannot be opened at that moment (an editor saving it, a virus scanner,
  a sync tool), `keyfile_text::write("")` yields only the one key's line, and the move then replaces Tefa's file: every
  other key and note is gone, silently, and the keys switch off at arms.cpp's next look.
- Smallest fix: `slurp` returns `bool` (false when `_wfopen_s` fails AND `exists()` is true); `write` returns false
  then. `read` can keep returning the fallback.
- Related, smaller: `read` in a getter then shows the mod's defaults for one list. Same fix covers it.

### 3. A pose that is not a finite number makes evp_state.json invalid, and the app then says the game is gone

- Where: `evplink.cpp:139-150` `pose_of` (sets `ok = true` whatever came back) and `evplink.cpp:97-101` `seven`
  (`%.4f` prints `nan` / `inf`).
- Why: `nan` is not JSON. The app's `Json.Parse` throws, `Link.Read` catches it before `s.Alive = true`
  (`Link.cs:258-261`, `:346`), so the status line falls back to "not in play" although everything else is fine.
  Whether UEVR ever hands out a non-finite pose is not known `[inferred]`; a lost-tracking frame is the likely moment.
- Smallest fix: at the end of `pose_of`: `out.ok = all seven std::isfinite`.

### 4. The getters can disagree with what arms.cpp really took, and a set can then switch the head anchor ON

- Where: `gamevalues.cpp:114-120` `get_value`, `:122-133` `set_value`; reader `arms.cpp:55-59`.
- Why: arms.cpp turns `headanchor` on only when all three numbers are there and in range (`arms.cpp:58`). The bridge
  says "on" for ANY line that starts `headanchor` (`f.there && !f.off`), also `headanchor 22` or a line with a follow
  of 0. Setting another number of that key then writes a complete, valid ON line (missing numbers come from the
  fallback 22 / 8 / 0.2, and only the ONE number being set is clamped): the anchor comes on although nobody asked for
  it. Only reachable from a hand-written, incomplete or out-of-range line.
- Second form of the same: with two lines of one key in the file, `keyfile_text::read` takes the FIRST
  (`keyfile_text.h:56-73`), arms.cpp the LAST (each later line overwrites, `arms.cpp:48-70`); the first set then drops
  the second line and the game's value jumps to the first line's numbers.
- Smallest fix: in `line_of`, treat a line with fewer than `v.count` numbers, or any number outside its value's own
  ends, as OFF (`f.off = true`), and clamp all numbers of the line before writing; in `keyfile_text::read` let the
  LAST matching ON line win (drop the `break`, keep reading).

### 5. `holster.leave` can show a number the game does not use

- Where: `gamevalues.cpp:74-81` against `holsterfile.cpp:43-46`.
- Why: the reader lifts `leave` to at least `enter + 2` cm. The bridge's getter clamps `leave` only to its fixed ends
  (7..42 cm). After `holster.enter` is raised past the file's `leave` (say `reach 30 26`), the game uses 32 and the
  app shows 26; a step on `leave` then seems to do nothing until it passes 32.
- Smallest fix: in `set_value` for the reach key, after the clamp, `n[1] = max(n[1], n[0] + HOLSTER_LEAVE_GAP_CM)`
  before writing (both numbers are already in `n`).

### 6. Three things now happen for every player, app or no app (none changes play)

- `evplink.cpp:47-54` `data_dir`: a folder `evp` is made beside the game's program at every start.
- `evplink.cpp:123-136`: a thread looks for evp.json 20 times a second for the whole session (one failed file lookup
  each time with no app); `gamevalues.cpp:150`: the bridge's pipe thread waits on its pipe.
- `holsterfile.cpp:27-30`: once a second, on the game thread, one "is the file there" lookup (with a Windows
  known-folder lookup inside, `common.cpp:17-23`).
- Why it is listed: the rule was "nothing of b162 changes by default". None of this touches the game's state, and the
  cost is microseconds, but it is new by default and belongs in the build's note. The folder has to exist for the app
  to write at all (`Link.cs:203` writes only into an existing folder), so it cannot simply go.
- Smallest change if wanted: sleep 500 ms instead of 50 while no app has been seen (`evplink.cpp:127`); cache the
  profile folder in `keyfile::profile_path`.

### Small, not defects

- `gamevalues.cpp:41`: `#define HEADANCHOR "headanchor",` is never used.
- `keyfile.cpp:37-43`: when the move fails (the reader has the file open), the `.bridge-new` side file stays behind in
  the profile until the next successful set. The set correctly reports failure.
- A rewritten line loses a note typed after its numbers (`headanchor 22 8 0.2  # proven` becomes
  `headanchor 22 8 0.2`). Other lines are kept as they are.
- `evplink.cpp:134`: `g_text` is written by the file thread while the pipe thread may print it: at worst one garbled
  status sentence, never an overrun (the buffer always holds an end mark).
- The left hand's ammo pouch (`reload.cpp:270`, `settings.h:758-759` `HIP_*`) does NOT move with `holster.left_hip_*`
  and does not use the live reach; the map spot and the flashlight spot (`holsters.cpp:333`, `:383`) use the live
  reach but their places stay fixed. Not wrong, but Tefa will meet it: "left hip" moved, the magazines still come
  from the old place. Worth one line in the list for him.

## The five points asked, each answered

**(1) Does anything change for a player with no app and no files? Clean, apart from finding 6.**
- `evplink::tick` returns before asking the game anything when no app is there (`evplink.cpp:192`).
- No arms file: nothing writes one (getters only read; a file appears only on a set).
- No holsters file: `holsterfile` starts as an exact copy of the table (`holsterfile.cpp:20-21`), `read_file` returns
  at once (`:28-29`), so every spot, the reach, the map and the flashlight compare against the same numbers as b162.
  Nothing in holsters.cpp compares a spot by its address in the old table (checked: only by row text and index).
- A deleted holsters file puts the table back within a second (`holsterfile.cpp:28-30`). Clean.

**(2) Threads. Clean, apart from findings 1 and 2.**
- bridge.c calls a `BRIDGE_FN` getter and setter straight on its pipe thread (`bridge.c:195`, `:211`), with a
  2048-byte buffer (`bridge.c:13`, `:220-221`, `:274`) and forces an end mark after (`:197`). Our getters use
  `snprintf(out, room, ...)`: no overrun.
- Every getter and setter touches only a file, or one atomic float (`holsterfile.cpp:22`, `:66`). No game object, no
  UEVR call, no log line from the pipe thread.
- The `BRIDGE_I32` values (`evplink.cpp:39`) are plain ints written on the game thread and read through a volatile
  read on the pipe thread (`bridge.c:189`); all are registered read-only (`evplink.cpp:176-180`), so the pipe never
  writes them. Fine.
- The file thread never calls the game or UEVR; the snapshot and the tabs text are under one lock
  (`evplink.cpp:104-106`, `:166-168`, `:213-214`).
- 39 values registered against the library's limit of 256 (`bridge.c:10`); names and sentences are kept by pointer and
  all of ours live for the whole run (static tables, `g_spot_text`).
- `mem` and `in` commands of the library stay refused: the host never allows memory or gives an input function.

**(3) The file text against arms.cpp. Clean, apart from finding 4.**
- `#headanchor 22 8 0.2`: arms.cpp reads the first word as `#headanchor`, which matches no key (`arms.cpp:50-60`): the
  line is ignored, the anchor is off. Correct.
- Every end matches the reader's: probe 0..600 (`arms.cpp:52`), stretch 0..60 (`:53`), elbow -1..1 (`:54`),
  headanchor down 0..60, back -20..30, follow above 0 up to 1 (`:58`), jacket 0..1, 0..1, 0..8 (`:64`).
- The follow's low end is 0.01, and `number` rounds to two decimals AFTER the clamp, so the smallest text is `0.01`,
  which passes `follow > 0`. Clean. A metre value of 0.6 divided by 0.01 may be a hair off 60; the clamp and the
  rounding bring it to `60`. Clean.
- First set with no line in the file: jacket writes `jacket <x> 0 0`, elbow `elbow <x>`, stretch, probe likewise; all
  accepted. A head anchor number set with no line writes it OFF (`#headanchor ...`), as designed.
- Wide-stream parsing of what `number` writes (`22`, `-20`, `0.2`, `0.01`): plain digits, a minus, a point; no
  exponent, never `-0`. Clean. Not checked: a process whose C locale uses a decimal comma; then `snprintf` would write
  `0,2` and arms.cpp would read 0. Nothing in the source sets a locale `[inferred]`.

**(4) holsterfile against holsters. Clean, apart from finding 5.**
- Order in `holsters::tick` (`holsters.cpp:440-447`): early returns for "holsters off" and "no pawn" come before
  `holsterfile::tick`, so the file is not read at the main menu (the bridge still reads and writes it; only the
  `_dist` numbers stay at -1). `left_tick` runs one line BEFORE `holsterfile::tick`, so the map and flashlight use
  a reach that is at most one tick old. Harmless.
- The clamp ends hold every number of the table (right -20..22 in -60..60; up -35..-10 in -120..20; forward -30..10 in
  -60..60; reach 18 / 26 in 5..40 and 20..42), so an untouched key never moves by being clamped.
- The spots keep their weapon rows and names (only three numbers are copied, `holsterfile.cpp:40-42`).
- App side: the Holsters tab finds a spot by a settable `holster.<spot>_right` (`TabHolsters.cs:99`) and names it by
  the sentence up to the colon: ours read "right hip (the pistol)" and so on. The read-only `_dist` values are not
  taken for spots.

**(5) evp_state.json. Clean, apart from finding 3.**
- No head pose, no hands: the three place blocks are simply left out; the text still ends `"zone":"","zones":[]}`.
  Valid.
- The gun index: `gun_number` can only return 0..3 (`evplink.cpp:152-158`), `EVP_GUN_NAMES` has four entries. Clean.
- Buffers: the head line is about 200 characters in a 500 buffer (`evplink.cpp:107-111`); the tabs text can only grow
  by the two `add_tab` calls. `seven` needs at most about 110 characters in 200 for finite numbers. `g_text` 160 for
  about 90. The spot names (48) and sentences (200, longest about 150) fit; a cut would only shorten a sentence, and
  the `[kept]` tag at its end would then be lost, so keep new spot names short.
- The side file plus move (`evplink.cpp:56-63`) means the app never reads half a state file.

## Not checked

- Nothing was compiled or run by me. CMakeLists.txt: bridge.c is added by name while `src/*.cpp` is globbed, so the
  library is built once; `psapi` is linked for its module list. Read only.
- tests/keyfile_test.cpp was not read.
