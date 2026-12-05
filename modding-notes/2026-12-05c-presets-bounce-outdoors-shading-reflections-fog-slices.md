# 2026-12-05c: Virtual Desktop presets, the bounce light outdoors, the corner shading, puddle reflections, the fog's slices

Tefa in the headset (Quest 3, Virtual Desktop), b060 installed, three starts (Ultra, High, Medium + Snapdragon
upscaling), the town street in the fog. Logs kept in the profile's `logs-kept/`: `2026-12-05-1458-ultra-bounce-off-test.txt`,
`2026-12-05-1513-high-shading-reflections-test.txt`, `2026-12-05-1546-medium-fog96-test.txt`. Values below are the
plugin's `alive:` 5-second averages; 13.9 ms is the 72 Hz ceiling, so a run AT 13.9 shows no margin.

## The bounce light off outdoors: dropped

`sh2vr_bounce.txt` = 2 (always off), worn: *"without the bounce light there is no fog and the world is bright and looks
off"* `[reported, Tefa, n=1]`. The bounce light is what lights the fog. Put back to 1 (by the fog) live at 15:03.
Outdoors keeps it.

## Virtual Desktop presets (the same street, not the same spot to the metre)

| preset | eye size | ms | Tefa |
| --- | --- | --- | --- |
| Ultra | 2688 x 2880 | 16.0-16.5 | not smooth |
| High | 2496 x 2688 | 15.6-15.9 (18 at a heavier spot) | "performs the same i think", "the sharpness with High is ok" |
| Medium + Snapdragon | 2112 x 2304 | 14.1-14.5 | "still less than 72fps" |
| Medium + fog slices 96 | 2112 x 2304 | 13.9 (the ceiling) | "feels smoother, fog looks the same, maybe lines a bit more noticable" |

Ultra -> High buys about 0.5 ms (13 % fewer pixels, a large fixed part of the frame). `[measured, n=1 each]`
The preset cannot be changed with the game running: one start per preset.

## The corner shading: ON for good (Tefa)

The test speed-ups `r.ContactShadows 0` and `r.AmbientOcclusionLevels 0` (in this PC's `sh2vr_devcvars.txt`) made the
buildings *"too bright, like they are missing some layer"*. On live: *"yeah that has to stay on"*. A/B/A/B standing
still, 20 s each: off 18.0 / on 18.2-18.4 ms: about 0.3 ms, near the noise `[measured, n=2 pairs]`. Both lines
commented out of `sh2vr_devcvars.txt` (backup `.bak-2026-12-05-before-ao-back-on`). The plugin never forced them.

## Puddle reflections

The game reads `r.ReflectionMethod 2`, `r.SSR.Quality 3`. Tried live, one at a time, each put back:
- `r.ReflectionMethod 0`: "puddle reflections are still on".
- `r.ReflectionEnvironment 0`: "still dark blobs, nothing changed".
- `r.Lumen.Reflections.Allow 0`: "now the reflections are right in puddles, but the whole road reflection dissapears in
  front of me the more i look down"; "the whole road looks like it's missing something". So the dark blobs ARE Lumen's
  reflections (with `ScreenTraces 0`, the surface cache only), and they also carry the whole road's wet sheen; without
  them only the screen-space ones remain and fade as the view tilts down. Back on.
Tefa wants the accurate ones that do not change with the head: only hardware ray-traced reflections do that (+2.05 ms
measured 2026-12-04, ray tracing off by his rule of 2026-11-22). Not now; first in line if Medium leaves headroom.

## The fog's slices in depth

`r.VolumetricFog.GridSizeZ` 148 -> 96 live on Medium: 14.4 -> 13.9 ms (the ceiling), worn: smoother, lines "a bit more
noticable". 96 -> 29 (his ask, "70% down"): 14.0, no gain; back to 96 on his word. **96 added to `sh2vr_devcvars.txt`**
(this PC). Belongs in the plugin's own values (`tuning.cpp`) once it has held a few runs.

The fog-lines pass (`deband.cpp`) ran in all three starts (`deband: without the warp: ... smoothed`); it logs only its
first 5 reports, so whether it kept running in play is not in the log. Next: its strength (the profile file's numbers)
up a step for the extra lines at 96.

## The eye fix (SH2-035) too slow

Worn: the difference comes back while walking and fixes itself after a wait, *"takes up to 10 seconds"*; *"the eye fix
really does need to be instant, otherwise it's no use just normally playing"*. `lightfresh.cpp` refreshes both eyes'
stores after a load, a jump or a part of the world loading, at most once per `LIGHTFRESH_STREAM_QUIET_S` (20 s), each
refresh one ~10 ms frame. Refreshing more often trades the difference for hitches; the real fix is keeping the two
eyes' stores from drifting apart at all (one shared store, or the right eye's copied from the left each frame).
MODEL: FABLE.

## The native stereo fix

At the end Tefa switched `VR_NativeStereoFix` off in the injector's menu: *"the perfomance is great!!"*. It is on
because it cured the double picture (a faint second copy and a hard edge, seen on Godlike in the main menu restroom,
2026-12-04; Medium hid it then). The launcher writes it back to true at every start (`launcher/src/settings.h`
START_SAFE, the plugin's start-safe list too), so his switch lasts one run. Its cost was not measured: the log sat at
13.9 ms (the ceiling) both ways. Next: is the double picture visible on Medium with it off, and its cost at a spot
that is under 72.

## My mistakes

- Started the launcher from its build folder without `--uevr`: it stopped on "UEVR file missing" in a minimized console
  and the game ran flat for 4 minutes while Tefa waited (FAULTS row of 2026-12-04, seen again).

## b061 (16:31, installed, unworn): the stereo fix starts OFF

Tefa: *"switch off the native stereo fix to start automatically"*. The launcher's and the plugin's start-safe lists now
write `VR_NativeStereoFix=false` every start (b058 wrote true); the profile's config.txt set false too. Everything else
is b060. Watch on Ultra/Godlike: the double picture (SH2-017/042) may come back there; on Medium it was not seen.
Undo: `bash dev-archive/native/tools/build.sh --undo "/d/SH2 builds/_backup-2026-12-05-1631-before-sh2vr-deploy"`.

## What the native stereo fix does (read in the injector's own source, keton/UEVR at c40eaab = UEVR_AFW_v1.0-beta.5+7)

`FFakeStereoRenderingHook.cpp`, the render module's BeginRenderingViewFamily hook (around line 3340-3460)
`[inferred-static 2026-12-05]`:
- Off (normal): both eyes are two views of ONE scene render into one double-wide picture; the engine shares one
  frame's work between them.
- On: the family is cut to one view and rendered for the left eye; then the two views are swapped, the target swapped
  for a separate picture of its own ("scene capture"), the scene's frame counter stepped back one ("fixes motion vectors
  in the right eye") and the WHOLE scene render is called a second time for the right eye. Its sub-option
  `NativeStereoFixSamePass` (default on) marks both as the primary pass and hides the view count from the view's
  constructor (UE5 crashed without it, per its comment).
- So it is one switch with one idea, each eye a complete render of its own; there are no separable parts to keep or
  drop. Its cost is everything done once a frame for the scene (render-thread setup, shadows, Lumen's scene updates,
  the fog volume, culling, the upscaler) done twice.
- Why it cures the double picture `[inferred]`: with it, each eye gets its own upscaler run with its own history and
  motion vectors; without it DLSS works on the double-wide picture, where the fault showed as a faint copy and a hard
  edge about seven-eighths across, and only at a cut inner size (`r.ScreenPercentage 100` also cured it, 2026-12-04).
- Ideas that would aim at that one effect without rendering twice, not tried: DLSS per eye on the shared render; or
  live with Medium (where the double picture was not seen) with the fix off, as b061 does.
- Ties to SH2-035: each eye already has its own light stores either way (2026-12-05 night: "on or off: the same",
  checked live). Worth checking once from a start with the fix off (b061), since the eye fix may be simpler in one mode.
