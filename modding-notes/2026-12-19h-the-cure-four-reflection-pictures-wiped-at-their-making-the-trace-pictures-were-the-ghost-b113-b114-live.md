# 2026-12-19, /lm (Opus, the real headset lying on the desk): THE CURE. Four reflection pictures wiped at their making; the trace pictures were the ghost (b113, b114 live)

[ID SH2-045], [ID SH2-077]. After note 2026-12-19g. Profile in the test dress throughout (reflprobe 1, the empty
lumenrefl file = full Lumen reflections ON, placelog, the # in devcvars, eyeshot). Each start: `repro045.py`, then
`pause045.py`. Numbers are eyeshot's: the paused right eye against its own in-play picture, of 255.

## 1. b113 (level 1: ResolvedSpecularIndirect and ResolveVariance wiped): the noise goes, a ghost stays

| step | paused right eye |
| --- | --- |
| no switch file | MESS 76.8, 82 % of the eye |
| `sh2vr_reflwipe.txt` created while paused ("reflwipe: ON" in the log, no crash) | 4.7, 27 % of the eye: noise gone, the faint zoomed second picture left in the upper left (`wipe-on-paused.jpg`) |
| file deleted ("OFF", 6004 pictures wiped) | MESS 75.9 again |
| on again, 4 play/pause rounds | 4.7 to 4.8 every time |
| start 2, the file there from the start, 5 pauses | 4.6 to 4.7 every time; started fine |

`[verified-live 2026-12-19, n=10 pauses over 2 starts]`. The same as `r.Lumen.Reflections.BilateralFilter 0` of note 19f
(noise gone, ghost left). Cost in play: 0.05 ms a frame (3 A/B/A rounds).

**Levers that do nothing in this dress** (so their "no change" says nothing): `r.Lumen.Reflections.Allow 0` (the mod's
tuning puts it back within seconds while `sh2vr_lumenrefl.txt` is in the profile; the mess did not move either);
`r.Lumen.Reflections.Temporal 0`, `BilateralFilter 0` (with the wipe on) and `DownsampleFactor 1` left the ghost at
4.6 to the decimal. The frame time stays at 19.7 ms whatever is changed, so it cannot show small costs.
Switching the reflections the mod's way (`off:sh2vr_lumenrefl.txt`): clean, 0.7, with or without the wipe; back on,
the ghost (with the wipe) or the mess (without). So the ghost, too, comes with the Lumen reflections.

## 2. b114 (built and installed this session): the wipe reaches two more pictures, and that is the cure

The reader (`engine-research/readers/2026-12-19-lm-reader-reflection-tiles-and-composite.md`) named two more pictures
the reflections function makes and never wipes: `Lumen.Reflections.TraceRadiance` (exe 0x14350528E, three floats) and
`...TraceHit` (0x143505368, a half float), half size, read by the resolve's neighbour step. Both are made through the
same `CreateTexture` (exe + 0x1071CA0) after the same kind of description, so b114 points them at the same stand-in.
The number in the switch file now says how far the wipe reaches: 1 = b113's two; 2 = also the trace pictures; 3 = also
the time blend's `NumHistoryFramesAccumulated` (0x14350C4B0, one byte 0..1). Known bytes checked for all five calls
first; every write undone if any one fails. `dev-archive/native/src/reflwipe.cpp/.h`, settings.h.

| while paused, one start | paused right eye |
| --- | --- |
| no file | MESS 76.6 |
| level 1 | GHOST 4.6, 27 % |
| **level 2** | **clean 0.5, 2 %** (the same as the simple reflections) |
| level 3 | clean 0.5 to 0.6 (no further change) |
| level 2, then level 1 | clean 0.5, then GHOST 4.6 again |

Paused picture at level 2 (`lvl2-paused.jpg`): both eyes alike, nothing missing that can be seen in this dark room.
Cost in play at level 2: 0.08 ms a frame (2 A/B/A rounds; the 19.7 ms ceiling applies).

## 3. The standing bar (10 pauses over 2 starts AND no in-play mess in 6 starts), level 2 in the file from the start

Six starts on b114 (the first with the file set while in play, the other five with `2` in the file from the start),
each: James at the spot in play, then pauses.

| start | in play | paused right eye |
| --- | --- | --- |
| 1 | clean | 5 pauses at level 2: 0.5 to 0.6 |
| 2 | clean (and 0.3 after 20 s) | 5 pauses: 0.5 to 0.7 |
| 3 to 6 | clean (0.2 after 20 s) | 1 pause each: 0.5 |

**14 of 14 pauses clean over 6 starts, no in-play mess in 6 starts: the bar is met** `[verified-live 2026-12-19, real
headset lying still, n=14 pauses / 6 starts]`. Caveat: the in-play mess was rare before as well (1 start in 12 on
2026-12-19), so the in-play half is the weaker half. Log kept as `logs-kept/log-2026-12-19-b114-reflwipe-cure.txt` in
the profile. **`sh2vr_reflwipe.txt` with `2` is left in the profile** (test dress), so the next wear has the cure on.

## 4. SH2-077 / fault F-485: checked, fixed

In this run's log pausediff's "moving in play and still through this pause" report went over 109 lines (right eye)
and 128 (left), the last reaching view + 0xB0BF, past + 0xAC98. `faults.py fixed F-485`. View + 0xAC18 and + 0xAC78 are
on neither eye's still list: the kept pictures there keep changing while paused (or never moved) `[measured, n=1 run]`.

## 5. The reader's second job: why cutscenes end flat (SH2-078), read only

`engine-research/readers/2026-12-19-lm-reader-cutscene-end-switch.md`. In short
`[inferred-static]` unless said:
- Two switches end a cutscene. **Ours** (`cutscreen.cpp`) keeps the flat screen after the game's
  `IsCharacterInCutscene` flag drops until the camera looks at rest near James, or 2 s; measured 0.4 to 0.5 s on
  2026-12-18 `[verified-live, n=3]`. **The pack's** cutscene state (main.lua 3695-3736) shows the flat game's arms and
  hides the VR hands; at 3708 it sets the input mode to 0 when the flag drops and may switch itself straight back on if
  the game still says 1 for a moment `[hypothesis]`.
- The messy switch is the injector rebuilding its view and swapchains when the 2D screen mode goes off (and on, with
  DLSS recreated) `[verified-live 2026-12-18, the injector's log]`.
- Smallest changes: ours ends the wait when the game's view target is James again (`firstperson::real_cutscene_camera()`),
  cap 0.5 s; the pack's line 3708 keeps the real input mode instead of 0. Neither removes the injector's rebuild: a fade
  to black around it would hide it.
- To measure first, on one live cutscene: the flag, the view target, the input mode and the first stick-moved frame,
  every 0.05 s. The flat seconds of 2026-12-19 are not measured (no kept log has one).

## 6. Not established

- Why the right eye only, and why a pause: still not known. The cure does not need it (unwritten memory is now noughts
  in every eye and frame).
- Whether the wipes cost GPU time beyond 0.1 ms: the frame time is held at 19.7 ms here.
- Real play with level 2 (puddle streets, water, the front layer): not looked at.
