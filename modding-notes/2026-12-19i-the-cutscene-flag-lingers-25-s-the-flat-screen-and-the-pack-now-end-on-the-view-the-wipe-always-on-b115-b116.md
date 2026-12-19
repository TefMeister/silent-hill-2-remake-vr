# 2026-12-19, /lm (Opus, the real headset lying on the desk, then the pretend headset): the cutscene flag lingers 25 s; the flat screen and the pack now end on the view; the wipe always on (b115, b116)

[ID SH2-078], [ID SH2-045], [ID SH2-065]. After note 2026-12-19h. Tefa's answers to it, word for word:
*"7 yes, full Lumen reflections with the wipe always on, but full reflections only if looking up and down doesn't
change the reflection in the puddles to the black blocky ones - otjerwise we HAVE to figure out a way to make power
lines visible with the blocky reflections 6 please carry on with the cutscene fix 8 i think i already answered it"*;
and *"you can skip the cutscene and the glitch and 2d screen still happens"*.

## 1. b115: the wipe always on, and a trace around every cutscene

- `reflwipe`: no switch file = level 2 (`REFLWIPE_DEFAULT_LEVEL`); a file with `0` = off, `1` / `3` = that level. Seen
  live: with no file the log says "reflwipe: ON, level 2" at the start `[verified-live 2026-12-19, n=3 starts]`.
- `cutscreen.cpp` "cuttrace" lines: from a cutscene's start until 10 s after the game's flag drops, a line on every change
  of the game's flag (`IsCharacterInCutscene`), who holds the view, James's `GetGameplayInputMode`, the injector's flat
  screen and ours.
- The flat screen ends once James has held the view 0.3 s while the flag still says cutscene.
- The pack's main.lua: at the flag's drop it keeps James's real input mode instead of 0.

## 2. What the trace showed: the flag outlives the cutscene by 25 s `[verified-live 2026-12-19, real headset, the opening cutscene's natural end, n=2]`

| time after James got the view | b115 | b116 |
| --- | --- | --- |
| the pack told "over" (its cutscene state ends: its screen setting changes at once) | (no signal) | 0.2 s |
| our flat screen off | 2.3 s (the settle wait ran out: the game's camera stood still 140 cm behind James, never "near") | 0.5 s |
| the game's own flag drops, James's input mode 1 -> 0 | 25 s | 25 s |

Through the whole cutscene the input mode is 1, the view a `SHCineCameraActor`; at the end the view goes to James
(`SHCharacterPlay_BP_C`) at once while the flag and the input mode stay for 25 s with nobody touching anything. Before
b115 both our flat screen and the pack's cutscene state (the flat game's arms, no VR hands) waited for that flag:
that is Tefa's "playing in 2d for a few seconds, with default weapon holding like in flat game".

## 3. b116: both halves end on the view

- `camera_at_rest`: with James holding the view a still camera is at rest wherever it stands.
- `sh2vr_cutover` (plugin -> Lua, on a change and once a second): 1 = the flag still on, a real cutscene camera held
  the view during this flag's time (so never a vault), James has held the view 0.3 s. `sh2vr_bridge.lua` keeps it in
  `SH2VR_CUT_OVER`; main.lua treats the flag as off while it is 1 and does not let input mode 1 switch its cutscene
  state back on.
- Not touched: the injector rebuilding its view and swapchains when the 2D mode goes on and off (the "messy switch",
  reader note `engine-research/readers/2026-12-19-lm-reader-cutscene-end-switch.md`). A fade to black around it is
  the planned cover (middle-sized).
- After the end: in play, both eyes in VR (`after-cutscene` picture, the hands odd only because the controllers lie on
  the desk). How the hands and the switch look worn: Tefa's to judge.

## 4. A crash, once (fault F-487) `[n=1]`

b116, the second New Game run: the game died 2.5 min into the opening cutscene at a camera cut, an access violation
reading 0xA0 in the game thread at exe + 0x2AE8984 (UEVR logged a null dereference there), right after a realcam
projection line. The run before (b115) and the run after (b116) played the same cutscene through. Crash record:
`dev-archive/recon/2026-12-19h-cutscene-end/crash-b116-opening-cutscene.txt`. Not explained.

## 5. Skipping by script: not yet

The connector's key "press" is sent as a tap, so no key can be held; held taps of Space, Escape, E, Enter, Backspace, F
did not skip (an Escape tap moved James's input mode to 4 for a moment). The skip widget (`BaseSkipWidget_BP`, class
`CutsceneSkipWidget`) has a keyboard face, so a real held key exists. Tool idea: a hold through PostMessage (key down,
wait, key up), as newgame.py does for taps.

## 6. The puddles at different head tilts, full reflections (Tefa's condition) `[measured 2026-12-19, pretend headset, n=1 spot]`

Town start, the road by the hydrant, the head at 0 / -15 / -30 / -45 / -60 degrees, full Lumen reflections (the screen
traces off, as in every build since b060): the wet road keeps the same reflection (grey sky, dark smudges) at every
tilt; nothing swaps. The simple reflections at 0 and -45 for reference: the road much duller. NOT tested: the small
puddles close to the feet (James was moved the wrong way, into a fence). On 2026-12-17 Tefa saw "the smudged black
ones" come when lowering his view with this same setup, so his eyes on his own puddles decide it. Pictures:
`dev-archive/recon/2026-12-19i-puddle-tilts/` (two sheets; the full-size originals kept off the repo).

## 7. b117: a fade to black around the switch (Tefa: "10 yes, add the fade to black around the switch, then i'll check everything in one go")

The switch between the flat screen and VR, both ways, now happens in black: the game's own camera fade
(`PlayerCameraManager.StartCameraFade`, as the pack's fadeCamera does) to black over 0.25 s, the switch, a 0.3 s hold
after our switch thread has finished, then 0.4 s back. `sh2vr_nofade.txt` in the profile = no fade (to compare).
Live, the opening cutscene on the real headset `[verified-live 2026-12-19, n=1, the log]`: start: black at 36.38,
switch 36.64, back in from 37.04; end: black at 49.95, switch 50.29, back in from 50.63; no crash this run. Whether
the black covers the injector's rebuild in the headset: Tefa's eyes.

## 8. b118: the black comes 1.5 s before the cutscene's last frame (Tefa watching the monitor)

Tefa on b117 (the monitor): *"judging by what i saw on the monitor, the 2d view to VR starts more than 5 seconds too
early"*. Pictures every second after the view went to James (the mod's own eyeshot, no connector): the opening's
last 25 s are James's own over-the-shoulder camera playing the end of the scene (he leans on the rail, straightens,
turns; about 17 s), then he stands. So "James holds the view" is NOT the end. Everything the game says ends together,
in one tick, 25.6 s after the view change: the cutscene flag, James's input mode, the cutscene player's IsPlaying,
the controller's IsMoveInputIgnored; James's montage 2 s later `[verified-live 2026-12-19, n=1, the cuttrace line]`.
And that tick is the sequence's last frame: the opening's LevelSequencePlayer is 6561 frames at 30 = 218.7 s, the flag
dropped at 218.7 s. Tefa on the flag-timed run: *"the camera got handed back about a second or less before the fade"*,
*"on the monitor"*, *"it is ok to extend the fade"*.

b118 (the build library's number; its title wrongly says b119; the in-between test build with the cutscene player in
the trace was not saved on its own):
- the trace line also says whether a cutscene player plays, whether movement is blocked, and whether James plays a
  scripted move;
- James holding the view counts toward the early end only once no cutscene player plays (so in practice the flag);
- **the sequence's clock** (the playing `SHCutscenePlayer` -> `LevelSequenceActor` -> `SequencePlayer`,
  `GetEndTime` minus `GetCurrentTime`, each an `FQualifiedFrameTime` of 16 bytes; `ue.cpp` taught that size): **black
  1.5 s before the last frame** (`CUTSCENE_FADE_LEAD_S`), held until the game lets go (at most 5 s, then back in
  anyway), the switch in black, 0.6 s hold (was 0.3), 0.4 s back. A skip still gets the quick 0.25 s fade.
- Live, the opening `[verified-live 2026-12-19, real headset on the desk, n=1, the log]`: black 1.50 s before; the
  flag dropped 1.57 s later; the switch 0.22 s after that; back in from 0.9 s after the flag. About 3 s of black.

## 9. The crash again, and a likely cause (F-487)

A second crash at the same spot (exe + 0x2AE8984, read of 0xA0, game thread), again in the opening cutscene, this time
while a script of mine questioned the game through the connector every 0.25 s. The first crash came while I searched
the game's objects through the connector, too; the four runs with no connector questions during the cutscene went
through. `[hypothesis, n=2 each way]`: the connector (our UEVR MCP plugin) walking or calling objects during a cutscene's
camera cuts, not sh2vr. Measuring scripts in cutscenes now read the plugin's own log instead.

## 10. Left as found

Saves: New Game run twice and the town-start swap; all put back, the save folder identical to the copy taken before.
Profile: still in test dress (reflprobe 1, the empty lumenrefl file, placelog, the # in devcvars, eyeshot), no
`sh2vr_reflwipe.txt` (level 2 by default now). New Game was run 5 more times for b117 to b118 (saves unchanged after,
checked against the copy).

## 11. Tefa's wear of b118 (the same evening), word for word

*"5 clean, this is amazing 6 they are still the blocky reflections all the way with no power lines showing 7 cutscenes
start by showing the beginning of a cutscene for a second or less where James is without a head, then fade to black and
into the cutscene - we have to figure out how to change camera from frame 1 on start and end when exactly when it ends,
as it's the same thing with cutscene end, i could see the game already in 2d and move my head. the beginning of a
cutscene still starts with a short flicker and ends with one as well."*

- **[ID SH2-045] closed on Tefa's word** ("5 clean, this is amazing"): the paused right eye is clean with the full Lumen
  reflections and the wipe always on `[verified-live 2026-12-19, Tefa worn, n=1 wear]`.
- **The puddles** with the full reflections: blocky all the way, no power lines. By Tefa's rule of the same day
  (*"otjerwise we HAVE to figure out a way to make power lines visible with the blocky reflections"*): the power-line
  stand-in (SH2-065) is the job.
- **[ID SH2-078] not done.** Start: about a second of the cutscene's first frames in VR with James headless (our
  first-person head hiding; shadows.cpp brings the head back only 1 s into a cutscene because a change on the first
  frames once crashed the game), then our 0.25 s fade, then the cutscene. End: the flat 2D picture was still up while
  Tefa could move his head (why the black did not cover it in his cutscene, a skip or a clock not read, is not known:
  the log of his wear is to be read). Both switches still flicker: the injector's view and swapchain rebuild is outside
  the game's picture, so the game's camera fade cannot hide it `[inferred from Tefa's report]`.
- What it needs (desk): the switch on the cutscene's own first frame (an event, not our 0.1 s look: the cutscene
  player's `OnLevelSequencePlay`, the controller's `ClientSetCinematicMode`, or a hook on the sequence player's play),
  the head shown on that same frame without the old crash, the switch back on the exact end, and a switch that does
  not make the injector rebuild (the 2D mode's picture size equal to the VR one, or our own screen in 3D mode).
- **His wear's log** (the profile's log.txt, 16:35 on): in his cutscenes the flag dropped while a cine camera still held
  the view and James had it 0.1 s later (16:47:13.42 / 13.53); our camera-settle wait then held the flat screen
  **1.0 s** before the fade began (14.42), the switch at 14.76: that second is "the game already in 2d and move my head".
  No "s left" line: the early black did not fire (the cutscene of 16:47:01 lasted 12 s, likely skipped). So for the end:
  no settle wait once James holds the view at the flag's drop, and the black on the skip itself.
