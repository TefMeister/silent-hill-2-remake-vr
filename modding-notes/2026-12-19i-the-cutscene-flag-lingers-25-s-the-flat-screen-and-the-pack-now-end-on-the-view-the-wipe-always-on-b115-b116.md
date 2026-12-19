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

## 8. Left as found

Saves: New Game run twice and the town-start swap; all put back, the save folder identical to the copy taken before.
Profile: still in test dress (reflprobe 1, the empty lumenrefl file, placelog, the # in devcvars, eyeshot), no
`sh2vr_reflwipe.txt` (level 2 by default now).
