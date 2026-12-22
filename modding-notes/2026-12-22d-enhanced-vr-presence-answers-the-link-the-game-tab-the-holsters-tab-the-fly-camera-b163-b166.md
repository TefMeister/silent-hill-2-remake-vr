# Enhanced VR Presence answers: the link, the Game tab, the Holsters tab, the fly camera (2026-12-22d, Build PC, /lm, Fable, the pretend headset with VR Bench, b163 to b166)

Tefa, 2026-12-22: *"get EVP working in SH2 as a next job"*. Row SH2-105. Nobody wore anything: every result is from the
OpenXR Simulator with VR Bench, the save `prison-armory-all-weapons`, the app driven by posted clicks.
**Installed at the end: b166.** With the app closed and no new file in the profile, the game plays as b162.

## 1. What is new, part by part

| Part | File | What it does | Proof `[verified-live 2026-12-22, simulator, n=1 unless said]` |
| --- | --- | --- | --- |
| The link | `evplink.cpp` | the folder `evp` beside the game's program; the app's `evp.json` looked at every 50 ms on a thread of its own; `evp_state.json` written four times a second ONLY while the app is there: game, tabs, gun 0-3, head and both hands in the room | b163: the app's status line "Silent Hill 2, in play, the shotgun", then "the pistol" after the robot drew it (n=2 guns); 0 state files before the app opened |
| The bridge | `gamevalues.cpp`, `gamebridge/bridge.c` (mcp-game-bridge-cubed d2bc988, unchanged), `keyfile.h` | a named pipe; ten `arms.*` values that read and rewrite `sh2vr_arms.txt` one line at a time | b163: the app's Game tab lists them; + on the shoulders' height wrote `#headanchor 32 8 0.2`, the switch made it `headanchor 32 8 0.2`, the log said "ON (32 cm below ...)"; back to 22; off put the `#` back |
| The body spots from a file | `holsterfile.cpp`, `holsters.cpp` | `sh2vr_holsters.txt` (a line per spot in cm, `reach <in> <out>`); no file = the table in settings.h; 15 place values, reach in / out, and the right hand's distance to each spot on the bridge | b164: the app's Holsters tab "5 body spots"; right hip + five steps up: the file `right_hip 20 -30 10`, the log, the hand's distance 0.304 -> 0.300 m; file removed: the table again; the robot drew the pistol there |
| The fly camera's hold | `flyhold.cpp`, `roomscale.cpp`, `armanchor.cpp`, the pack's `main.lua`, `libs/input.lua`, `sh2vr_bridge.lua` | while the app's FLY is on: the body spots and the shoulders use the head kept from when it began, UEVR's walk-after-the-head is switched off, the pack does not re-centre the view nor turn James's body after the head | b166: camera 78 cm aside, turned 90 degrees: James 0.0 cm, 0.0 degrees; the pistol drawn at the held right hip while flying; picture `dev-archive/recon/2026-12-22d-evp/fly-held-pistol.jpg` (James from the side) |

Off switch for all of it: a file `sh2vr_noevp.txt` in the profile (no folder, no thread, no pipe) `[compile-verified]`, not run.

## 2. The switch files, as the bridge writes them

- `sh2vr_arms.txt`: unchanged format. New: a line starting `#headanchor` is the head anchor OFF with its numbers kept
  (arms.cpp skips a first word it does not know `[read from code, and seen: the log said off]`). With no line at all
  the bridge shows 22 / 8 / 0.2, the numbers proven on the robot (note 2026-12-22c section 3). A slider moved while the
  switch is off leaves it off.
- `sh2vr_holsters.txt`: new. Keys `right_hip`, `right_shoulder`, `left_shoulder`, `left_hip`, `right_back` (right / up
  / forward of the headset, cm) and `reach` (in, out). Only places and reach: what sits in a spot stays the table's.
  The pistol's ammo spot at the left hip is `reload.cpp`'s own and does NOT move with `left_hip`; the map and
  flashlight spots keep their places but share the reach.
- The text rules are proven without the game: `dev-archive/native/tests/keyfile_test.cpp`, 15 checks.

## 3. The fly camera: what was found on the way

- b165 held the head for the spots and stopped the pack's re-centre, and James still turned 90 degrees with the
  camera `[measured, b165]`: his body follows `currentHeadRotator` in `libs/input.lua`, refreshed from every view.
  b166 does not refresh it while flying: 0.0 degrees `[measured, b166]`.
- James never walked after the flown head, held or not (0.0 cm with the head 78 cm away) `[measured]`: UEVR's
  roomscale was not on in this pretend-headset start (the roomscale switch wrote no line). So the "roomscale off while
  flying" reason is `[compile-verified]` only; on the real headset, where roomscale is on, it is the part to watch.
- The shoulders' hold (`headanchor` on while flying) is built, not run.
- On the simulator the hands ride with the flown head unless the robot pins them: the "right hand to right hip"
  number went 30.4 -> 55.9 cm when flying began with the hold on, which is the hand moving, not the spot.
- The measuring is built in: `fly.hold 0` on the bridge flies without holding; `fly.drift`, `fly.turn`, one log line a
  second while flying and one at its end.

## 4. A cold read of the new code (the reader), and what was done

No fault that changes play for a player with no app and no files. Five edge faults, all fixed in b165: a 50 ms "fly
off" when the app's file is caught empty mid-rewrite; a switch file that could not be opened would have been replaced
by one line; a pose that is not a number would have made the state file unreadable; a short or out-of-range
`headanchor` line read as on; reach out could fall under reach in in the file. Its notes:
`engine-research/inbox/2026-12-22-reader-evp-code-read.md`, `-fly-camera.md`, `-grip-zones.md`.

New for every player even with the app closed (not play-affecting): the empty folder `evp` in the game's folder, one
small file look 20 times a second on a thread of its own, the idle pipe thread.

## 5. Not done

- **Grip zones** (the second half of step 4). The reader's plan: the app shows rows only for its six fixed zone ids
  (pump and bolt would go out as `part`, the loading port as `well`, `Holder_L` as `grip`); a zone's place must be in
  the room like `cam_w`, and the plugin's world-to-room map is private to `ghosthand.cpp` today; only the pistol's
  slide (22 cm) and magazine seat (18 cm) are the plugin's own rules, the long guns' live in the pack's Lua.
- `ik.cpp` was not touched (826 lines; its split is still due). `settings.h` is at 829: the new numbers went into
  `settings_evp.h`.
- The picture tool's left eye came out as coloured noise in both pictures, flying or not: not looked into.

## 6. Builds

b163 the link + the bridge with the arms values · b164 + the body spots from a file · b165 + the fly hold and the five
fixes · **b166** + the pack's body turn held (installed). None hung or crashed in play; each closed by the console
quit (the simulator's usual fault on the way out).
