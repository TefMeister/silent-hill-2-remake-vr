# 2026-12-19, reader for [ID SH2-045]: what ends at about 170 s, and what a menu screen changes that we do

Read-only work: the kept run logs (the profile's `logs-kept` folder, 21 starts from 2026-12-18 21:40 to 2026-12-19 00:29),
`dev-archive/native/src`, and the profile's Lua scripts and `data/ui_parameters.json`. Nothing was run or changed.
"SP" below = the first log line holding `r.ScreenPercentage 58`. The log's first line is the injector's entry, NOT the
process start: the process start is not in the log, so clock (a) is "log start".

## Q1. What ends at about 170 s

### Timelines `[measured]` (seconds; eyeshot's mean green about 63 = mess, about 23 = clean)

| start (log file) | SP after log start | in play | mess pictures | first clean after | menu then? |
| --- | --- | --- | --- | --- | --- |
| 22:53 (`log-2026-12-18-230142`) | +67 | SP+19 | SP+46 to SP+146 | SP+189 | **no: `alive` says paused no, no menu-layer line** |
| 23:05 (`...231152`) | +67 | SP+19 | SP+94 to SP+165; fading SP+170 (green 37), SP+175 (30) | SP+192, menu still up until SP+243 | yes, up from SP+106 |
| 23:12 (`...232200`) | +67 | SP+19 | SP+48 to SP+191 (still full) | menu at SP+293 clean | yes |
| 23:22 (`...233042`, nothing touched) | +68 | SP+19 | menus at SP+75, SP+135 | menus at SP+195, +254, +314 | yes |
| 23:31 (`...234143`, waited at the main menu) | +105 | SP+254 | none | menu at SP+300 | yes |

- The window ends between SP+166 and SP+195, that is 233 to 262 s after log start `[measured]`. It is not one fixed
  second: 23:05 was fading at SP+170, 23:12 was still full at SP+191. Frame counts do not line up either (about 9,000
  to 9,900 frames after SP) `[measured]`.
- In the 23:05 start the mess faded out WITH THE MENU STILL UP: the end is not tied to a menu closing `[measured]`.

### What happens once, or starts or stops, at SP+135 to SP+210 in every start: NOTHING `[measured]`

Every line of eight starts (three worn, five driven) was reduced to its pattern and its first and last time. No line of
ours or of the injector begins or ends in that window in every start. Also steady across it: the per-second `place`
line (Allow, DownsampleFactor, Temporal, ScreenTraces, ScreenPercentage, post-process volumes), and the reflections
probe: from SP+1 on both eyes read "stored rectangle AS DRAWN, stored picture 3568 x 1896 = the buffer's size, history
USED", unchanged to the end. Our last timed actions are far earlier: lightfresh's three refreshes (SP+23, +31, +36),
tuning's puts (SP+16 to +31), dlssprobe's stand-in (SP+33).

### Source: durations of 60 to 400 s and report caps `[inferred-static]`

| constant | what stops | rendering? |
| --- | --- | --- |
| `LIGHTFRESH_SCREEN_MAX_HOLD_S` 300 | a load screen held over 300 s is let go | a light refresh, but only if a load screen stays up 5 minutes: not these runs (it went after 5 s) |
| `SCREEN_FX_LOOKS` 30 x 2 s | the search for missing screen-effect settings, first minute after OUR start | ends before SP; no |
| `MELEE_SOUND_REPORT_S` 30, log caps (`tuning` 30 lines, `bounce` 60, `cutscreen` 40 / 400, buttons 40 / 80 / 600, `lightfresh` 400) | log lines only | no |
| `TUNING_MAX_TRIES` 3 x 5 s | a value that does not take is left alone (MaxRoughnessToTrace, at SP+31) | 15 s, too early |
| `GHOSTFIX_AFTER_S` 20, `WARP_AFTER_S` 10 | one-off switches after the headset draws | too early |

Nothing of ours runs out at 150 to 200 s after SP.

### Most suspicious for Q1 `[hypothesis]`

Not a timer of ours or the injector's: the engine's own stock of spare pictures. The main menu draws at full size
(6144 x 3264) until SP; the note's ghost has its hard edge at column 3072, half of that width. A full-size picture
from before SP that stays in the engine's reuse stock for a few minutes and is then dropped fits: the clock starts at
SP, runs in menus and in play, is not exact to the second, and the waited start is clean. The 22:53 start supports
it: mess-coloured pictures with the same mean colours came IN PLAY, no menu, in the same window (if that start was
b105, its right half was the left call's undrawn half, i.e. pure leftovers; the build is not named in the log).
Cheap test: inside the window, with the mess showing, nudge the inner size (57 and back to 58) and see whether the
clock starts again; and past the window, nudge it and see whether the mess comes back.

## Q2. What a menu screen changes that we do

`[inferred-static]` unless said.

| where | what changes with a menu | right eye's picture? |
| --- | --- | --- |
| `buttons.cpp:351-361` | the pause / gameplay / save menu or the map = MENU button table | input only |
| `ammocounter.cpp:123`, `holsters.cpp:610` | wrist counter and holster ammo hidden | two small things not drawn, both eyes |
| `rhbolt.cpp:128`, `twohand.cpp:199` | rifle bolt and two-hand hold off | poses only |
| `ik.cpp:729` | our arms hidden when the pack says "hands hidden" | not drawn, both eyes; follows the pack's PAUSED state, so an engine pause does it too |
| `cutscreen.cpp:99-104` | only WRITES the "menu layer changed" line; changes nothing | no |
| `pausediff.cpp:115`, `plugin.cpp:161` | read the pause state | no (reads) |
| `lightfresh.cpp:218`, `bounce.cpp:80`, `tuning.cpp`, `decalhide.cpp:577`, `lightshare.cpp:214` | react to "no player" (main menu, a load), NOT to the pause menu | not menu-linked |
| `lightshare`, `lightfresh`, `dlssprobe`, `eyeshot`, `reflprobe`, `warpscale`, `deband`, `ownmask`, `cornermask`, `ghostfix`, `handpaste` | no menu or pause check at all | unchanged by a menu |

The pack's Lua (`scripts/libs/ui.lua`, settings in `data/ui_parameters.json`): its "paused" state (the engine's
IsGamePaused, `uevr_utils.lua:1509`) un-follows the menu layer from the head, recentres, hides hands, stops the
remap. The pause-menu widget (`InGameMenuWidget_BP_C`) and the gameplay menu have every setting at "no change". So
all the pack does on a menu it also does on an engine pause with no menu, which is clean `[inferred-static]`.
No Lua under `dev-archive/`; `mod/` holds the same pack.

### Most suspicious for Q2

Nothing of ours is menu-specific on the rendering side. The only right-eye-only helper is **lightshare**: it joins
the eyes about 11 s after log start, at the main menu's FULL size, before SP, and never starts over in any of the 21
starts (one "not sharing" line each, no "eye records changed") `[measured]`. Test it first in step 1. What is left as
menu-only is the game's own menu drawing (its widgets, the mouse pointer at view + 0x2D0) `[hypothesis]`.

## Open

- The 22:53 start contradicts "needs a menu" unless it was b105: worth settling from the build times.
- The process start is not in the log; SP is +67 after log start in driven starts, +96 with Tefa at the menu.
