# 2026-12-18 evening to 2026-12-19 00:40, /ms then driven by the session (b102 -> b108): the right eye's mess seen by the mod itself; it needs a MENU SCREEN and the FIRST MINUTES after the start; the pause was a red herring

Build PC, Fable. 21:40 to 22:30 Tefa wore the real headset (Virtual Desktop, Godlike, DLSS Balanced = an inner picture of
58 %); from 22:40 the headset lay still on the desk, connected and awake, and the session started, drove and closed the
game itself (Tefa: "carry on with the pretend headset and tell me when i need to wear the headset again", then "do you
want me to connect the real headset?"). The profile stayed in the test dress of note 2026-12-18f the whole time (full
Lumen reflections ON). Row [ID SH2-045].

## 1. What is known now (each line says how)

1. **The mess needs a menu screen up.** The pause menu (the menu button or Escape) brings it within 3 s and it is gone
   within 3 s of going back to play `[verified-live 2026-12-18, n=about 20 pauses over 5 starts, pictures by eyeshot]`.
   The engine's own pause with NO menu on screen (`SetGamePaused` through the connector) stays clean
   `[verified-live, n=4]`. Tefa's tab-out pauses put a menu-layer up as well (the log's `watch: the menu layer changed`
   line at 22:28:21, the same line as for the pause menu); a tab-out was not pictured by the session `[inferred]`.
2. **Only in the first minutes after the game's START, not after a load.** In four starts the last mess came 87 to
   140 s after James first stood in play and the first clean menu at 154 to 183 s `[measured from the eyeshot lines of
   the logs]`; in a start with nothing else touched: menu at 64 s and 124 s mess, at 183 s and four later ones clean
   `[verified-live, n=1 start, 6 pauses]`. A start that waited 240 s at the main menu before loading: clean from the
   first pause 45 s after the load `[verified-live, n=1 start, 4 pauses]`. So the clock runs from the start or from the
   main menu's change to the DLSS size (about 105 s after the start), and stops about 165 to 185 s after that change.
   This fits Tefa's own: "loaded in too quick" = mess, "waited a bit longer" = clean; the main menu's double picture
   "cleared in about 2 - 3 minutes".
3. **Right eye only; inside the Lumen reflections.** `r.Lumen.Reflections.Allow` truly 0 (the keep-on switch file out):
   clean; back: mess `[verified-live, n=2 each way]`. Note: with `sh2vr_lumenrefl.txt` in the profile the mod holds
   Allow at 1, so a console "Allow 0" does nothing; several of 2026-12-18's switch results by eye may have been such
   switches that never took (the game also writes some of its own values back every few seconds).
4. **The loud colours are other pictures' leftovers.** `r.RDG.TransientAllocator` 0 (each one-frame picture its own
   graphics memory): the colour junk is gone, 1: back, three switches in a row with the mess showing
   `[verified-live, n=3]`. But with it 0 a FAINT ZOOMED SECOND PICTURE of the same room stays in the right eye, in the
   same conditions (menu up, early): 5.4 of 255 mean difference against the in-play picture, 33 % of the eye changed;
   past the window 0.2 of 255 `[measured]`. Its zoom and its hard edge fit "the right eye's own finished full-size
   picture of the frame before, read pixel for pixel as if it were the inner-size one" (edge where that picture ends,
   column 3072) `[hypothesis from one picture]`. So the wrong read is still made; the switch only changes what it
   picks up.
5. **Which steps make the junk LOUD** (memory sharing on): `ScreenSpaceReconstruction` 0 or `BilateralFilter` 0 =
   clean, back = mess `[verified-live, n=2 each]`; their kernel radius 0 = still mess; `Temporal` 0, `RadianceCache`
   0 = still mess. With memory sharing off the ghost stays whatever these four are, so they amplify, they are not the
   source.
6. **Not the source either** `[verified-live, n=1 each, mess showing]`: the reflections' `ScreenTraces`,
   `HierarchicalScreenTraces`, `TraceMeshSDFs`, `SurfaceCacheFeedback`, `MaxRayIntensity` 1 (a cap on a traced ray:
   the junk does not come from what is traced), the game makers' own `r.Lumen.Reflections.HeightFog` and
   `FogBrightnessAdjustment`, `r.SeparateTranslucencyProxy`, `r.Lumen.ScreenProbeGather.ScreenTraces` (it changes the
   mess to about half, it does not remove it), `r.Lumen.ScreenProbeGather.FixedJitterIndex` in play (a frozen noise
   pattern does not bring the mess).
7. **The lighting settings read the same in play and with the menu up** (the first 3000 console variables, which hold
   the Lumen ones) `[measured, n=1]`: the menu does not work through a setting.

## 2. What was disproved on the way

- "A pause makes the renderer treat the camera as still" as the cause `[disproved]`: the engine's pause without a menu
  is clean. On the real headset both eyes' view records did stand still through a menu pause while Tefa moved his head
  (pausediff, b103/b104: about 11,400 of 0xA600 bytes still, the same in both eyes; on the pretend headset they
  move) `[verified-live, n=3 pauses]`; why the real headset differs is not known, and it is the same in both eyes, so
  it does not explain a right-eye fault.
- The two numbers that jumped in a pause (view + 0x2D0, + 0x19A0) are the mouse pointer's place; view + 0xA494 is a
  16-bit mask ORed in from the drawn meshes (written at exe + 0x386D625, sixteen single-bit reads at 0x3756A0F...):
  bit 7 goes off with the menu up `[inferred-static + measured]`. Not chased.
- "The loading screen's small picture (1116 x 628) wipes it" `[disproved]`: a reload without that small picture cleaned
  the eye too; what mattered was the time.
- "A stuck state that a switch clears" `[disproved]`: each time the run had simply passed the window.
- The place alone, stillness alone, a pause alone, the headset's menu taking focus: all clean on the pretend headset,
  also with its Quest 3 lens shape. The pretend headset has not shown the fault once.
- b105's first picture (a wild tiled junk over the whole right half) was the tool's own mistake, see 3.

## 3. Tools made (all in the repo)

- **eyeshot** (`native/src/eyeshot.cpp`, b105, fixed b106): on a saved `sh2vr_eyeshot.txt` in the profile the mod
  saves `sh2vr_eyeshot.bmp`, both eyes side by side at half the inner size, from the pictures the game hands to DLSS.
  It rides in dlssprobe's stand-in in the DLSS call. The game calls DLSS ONCE PER EYE, each call with its OWN
  double-wide picture of which only that eye's half is drawn (the other half holds leftovers): b106 takes each call's
  own part. The picture is before the upscale and before the menu's own drawing. The connector's screenshot only reads
  the flat window, which shows nothing of use in VR.
- `tools/eyeshot.py`: one line of numbers per picture (each eye's mean colour and "loud" share; MESS / clean), a small
  JPG on ask, and a difference against another picture of the same view (for the faint ghost).
- `tools/repro045.py`: closes a running game, starts on the real headset, loads the newest save a few seconds after
  the menu's size change (`--menuwait S` to wait longer), puts James on the spot (-8404, 30819: a metre before the gap
  in the wall of the first room), then steps. `tools/pause045.py`: pause / play / a console variable / a switch file
  out and back, a picture after each, judged against the last in-play picture (GHOST when over 5 % of the eye changed).
- `tools/cvardiff.py`: every console variable saved and compared between two moments. The connector's listing answers
  500 when asked for more rows than it has: it steps the limit down.
- pausediff (b103, b104): each pause counted afresh, a second report of bytes moving in play and still through one
  pause, both eyes.

## 4. Builds

b103 pausediff's second report; b104 both eyes; b105 eyeshot; b106 eyeshot per call; **b107** `r.RDG.TransientAllocator`
0 in tuning.cpp: colour junk gone (5 menu pauses in the window, all without colours), the ghost stays, frame time the
same (18.6 against 18.7 ms, 2 switches each way), about 0.9 GB more graphics memory (12.65 against 11.8 GB),
**2 crashes in 6 starts** about 40 s into play at the same address (the injector's line "Encountered attempted
dereference of null pointer at ...8984"), against none in about 10 starts before it tonight `[measured, small n]`;
**b108 = b107 without that row** (installed): behaves as b106.

## 5. What to do next (the next session's prompt is in claude-memory/next/)

The wrong read is in the Lumen reflections, after the tracing, in the right eye, only while a menu screen is up and
only early. Not yet named: which picture the step reads, and what the menu and the first minutes have to do with it.
Leads, cheapest first:
1. A picture of the fault with memory sharing off and each finishing step off in turn, LOOKED at (not only numbers),
   to see where in the chain the zoomed copy first appears.
2. What a menu screen changes for the renderer that an engine pause does not: with the menu up the drawn-mesh mask
   loses bit 7, so something is not drawn (James's hair or head?); the pack's Lua and our own modules react to menus
   (`buttons: MENU buttons`, the menu layer). Switch OUR OWN right-eye helpers off one at a time with the mess showing
   (`sh2vr_lightshare.txt` 0, `sh2vr_lightfresh.txt` 0, `sh2vr_bounce.txt`, deband): none was tested tonight.
3. What ends about 170 s after the size change: read the start of the log of several starts for anything of ours or
   the injector's on a timer; try the main menu at the DLSS size from the first frame.
4. The reflections' code after the tracing in the exe (RenderLumenReflections 0x3504590: the resolve, the blend step
   at 0x350C3D0 called from 0x3505B95, and whatever follows it): which textures the step after the blend reads.

## 6. Tefa's words tonight

"the picture is all colourful straight away now" (21:43, 21 s into play after a quick load); "there was a quick flash of
colours, then the double picture in main menu"; "it's not fading so far in play"; "pausing the game stops the mess for
just a little flicker, then it's back to colourful mess"; "only in right eye"; after a reload and a wait: "the mess was
gone and only came back now when pausing and alt tabbing"; "the colours went off on their own just now wile i'm typing
here" (about 3 minutes in); "i did load in too quick and had to load the game again and wait a bit longer, then the
gameplay was cealr"; the spot: "right there in front of you like a meter before the gap in the wall ... the colours don't
come on everywhere, but there they do every time"; "but what about the alt tab? that didn't bring up the pause menu?".
New wish, [ID SH2-073]: "world behind the loading screen spins super fast while loading, so is there any way to just make
it completely black or stay put - job for another time".
A video kept for him on ask ("please save this video"): the game window and the headset view from 23:05, in his folder
of videos to edit, names starting `sh2-pause-brings-the-mess-`.
