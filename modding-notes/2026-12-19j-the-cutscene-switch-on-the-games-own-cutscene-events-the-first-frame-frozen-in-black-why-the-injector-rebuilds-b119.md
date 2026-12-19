# 2026-12-19, /pd (Opus; Tefa: "i know this is fable work, but please see if you can work on it with opus without starting the game"): the cutscene switch on the game's own cutscene events, the first frame frozen in black, why the injector rebuilds; full reflections by default; the wire test piece (b119)

[ID SH2-078], [ID SH2-065]. After note 2026-12-19i (sections 7, 8, 11) and the reader
`engine-research/readers/2026-12-19-lm-reader-cutscene-end-switch.md`. **The game was not launched; nothing here has
run.** b119 is built, compile-verified and installed in the profile (the game closed), sha256 `5535191a...`, build
library `cutscenes/v0.1.0-b119`.

Tefa during the session, word for word: *"maybe there is a way to just hold the 1st and the last frame of a cutscene,
like freeze it. it is ok to have like a up to 5 second gap of fade to black going in and coming out of a cutscene if it
makes it nice and smoothe experience"*. That is what b119 does at the start (section 2).

## 1. The game's own cutscene events, read off the exe `[inferred-static 2026-12-19, the exe's strings]`

The exe holds the names UE's `AddDynamic` leaves behind: `&ACutscenePlayer::OnLevelSequenceCameraCut`,
`...OnLevelSequencePlay`, `...Pause`, `...Stop`, `...Finished`, `...PlayReverse`, and
`&UCutsceneSkipWidget::OnSkipedFadeOutAnim` (sic). So the cutscene player binds its own native handlers to its
sequence player's events. A dynamic delegate calls its handlers through `ProcessEvent`, so UEVR's function hook
(`hook_ptr`, the one `fire.cpp` uses) sees each one on the game thread, in the tick where it happens, before that frame
is drawn. Also in the exe: `OnCutscenePreStart`, `OnCutscenePlay`, `OnCutscenePreFinished`, `OnCutsceneFinished`,
`K2_OnSkip` / `K2_OnSkipStart` / `BP_OnSkip`, `ClientSetCinematicMode`, `AudioState_In_Cutscene`.
`[hypothesis]` that the camera cut fires on the cutscene's first frame and Finished / Stop on its last (or the skip):
the new `cutevent` log lines say it at the first run.

## 2. b119: the start, frame 1 `[compile-verified 2026-12-19; not run]`

- Hooks on those six functions (`cutscreen.cpp`, `hook_events`). Each firing logs a `cutevent` line: the time, which
  event, the game's flag, ours.
- **The camera cut to a camera that is not James's** (its first parameter read from the hook's frame, checked against
  the function and the object it was handed): `SetManualCameraFade(1)` at once: that very frame is black. The next tick
  (not 0.1 s later) switches the flat screen on with no fade-out before it.
- **The sequence frozen** (Tefa's freeze): at that tick the cutscene's `LevelSequenceActor.SequencePlayer` gets `Pause`;
  it gets `Play` only when the fade back in begins, so the cutscene is seen from its first frame. On by default (his
  ask); `sh2vr_nocutpause.txt` in the profile turns it off. Guarded: a sequence stopped or skipped while frozen is never
  played on (`IsPaused` checked; a Stop / Finished event drops it). Not known `[hypothesis]`: what the game's own pause
  handler does, and whether sound the sequence started runs on while frozen (lips out of step). The log says.
- **The black is held 1.5 s** after our switch when nothing is lost by it (frozen, or at the end):
  `CUTSCENE_SETTLE_HOLD_S`, inside Tefa's 5 s, so the injector's settling happens in the dark (section 4). Without the
  freeze the start keeps b118's 0.6 s.
- **James's head** (Tefa: "James is without a head"): the fade back in now waits for `shadows::head_shown()` (at most
  3 s). Why the head waits 1 s at all: section 3.
- If the flat screen has not come on 1.5 s after a camera cut's black (the flag late, or the screen already flat by
  someone else), it fades back in and the sequence plays on.
- A camera cut to James's own camera (the opening's last 25 s, vaults) does nothing.

## 3. "Why it crashed": the 1 s head wait is a leftover guard `[read in our notes]`

`shadows.cpp` brings James's head back 1 s into a cutscene (`CUTSCENE_BODY_DELAY_S`), put in on 2026-11-12 against a
crash at the cutscene's first frame whose cause was then unknown. The cause was found the next night (note 2026-11-12c,
section "2026-11-13"): at a cutscene's start the game builds an animated copy of the material in James's **eyeball**
slot; with our invisible material in that slot it animated that (black eyes) and crashed, 2 runs of 3; 4 of 4 clean
with the eyeballs left alone. b012 cured it: the eyeball slot is never touched, the eyes are hidden by bone. So the 1 s
wait guards a cause that is gone. It stays, because whether the game also builds such copies for the other head slots
(face, hair) is not known, and from b119 it is not seen: the start is black and frozen 1.5 s and the fade back in waits
for the head. Shortening it would only shorten the black; a live A/B can do that later if the black feels long.

## 4. The flicker: what makes the injector rebuild `[read: PureDark/UEVR branch AFW, fc8de10, the build in the game folder]`

Shallow clone in the /pd root's `_external/UEVR-PureDark` (not ours, not committed). The reader of 2026-11-12 read the
same source for the 2D mode's angle; this is the rebuild:

1. `VR.cpp:2840-2870`: in 2D mode `get_hmd_width/height` return **the game window's size times the OpenXR resolution
   scale**; in VR, the headset's eye size (`OpenXR.cpp:388-395`: recommended size x scale x eye adjustment). Every
   2D change therefore changes the eye size (our log: 1920 x 1080 <-> 3072 x 3264).
2. `FFakeStereoRenderingHook.cpp:6300-6310`: a size change = "Reallocating view target", the depth target too, the
   scene capture destroyed.
3. `D3D12Component.cpp:1282-1290`: a size change = **every OpenXR swapchain made again** (`create_swapchains`). The
   frames around that are what the headset shows as the flicker `[inferred]`: they are outside the game's picture, so
   the game's camera fade cannot cover them (Tefa's report agrees).
4. The DLSS feature is made again (our log of 2026-12-18) because the render size changed `[inferred]`.
5. `VR.cpp:2777-2780`: on the frame-warp method any 2D change also sets **90 frames of the fallback (synchronized)
   method**, and `D3D12Component.cpp:1394-1402` re-initialises PureDark's frame warp when the size changed.

**No setting avoids it**: the resolution scale multiplies both sides, nothing else enters the 2D size. Three ways out,
for Tefa to choose (a design decision, `MODEL: FABLE` for the build):

- **A. The same size both ways, no code:** a game window whose size times the scale equals the eye size (about
  3072 x 3264 at scale 1). No rebuild, but every menu and the HUD would be laid out on a near-square canvas, the flat
  screen would be near-square, and the desktop window bigger than the monitor. Not recommended.
- **B. Our own build of the injector's backend** (`UEVRBackend.dll` from PureDark's public AFW source, MIT; the frame
  warp stays PureDark's own `PDAFWPlugin.dll`, the source links a dummy): one change, the 2D mode keeps the headset's
  eye size. Gone: the view, swapchain and DLSS rebuild. Left: the 90-frame fallback (no rebuild, a short change of
  how the eyes are drawn, in our black hold). Medium job: build the injector, keep it beside PureDark's updates, credit.
- **C. Our own cutscene screen in 3D mode:** never switch the injector's mode; the eyes black (the manual camera
  fade), the cutscene camera's view drawn by a scene capture into a picture shown on the injector's UI layer as a room
  screen (UI layer pictures are not in the camera fade). No rebuild at all, but a second full scene drawing during
  cutscenes, a capture's look differs (no DLSS), several sessions.

First, b119 worn: with the freeze and the 1.5 s black, the rebuild happens frozen and in the dark. If Tefa still sees a
flicker, B is the smallest real cure.

## 5. The end `[compile-verified; not run]`

- **No camera-settle wait once James holds the view**, and none in black (Tefa's wear of b118: the wait held the flat
  screen 1.0 s, "i could see the game already in 2d and move my head").
- **Black at once** on Stop, Finished and the skip widget's `OnSkipedFadeOutAnim` while the flat screen is on; the
  switch then happens in it, 1.5 s hold, 0.4 s back. b118's black 1.5 s before the last frame stays.
- A cutscene camera cut or a Play while black-before-an-end (a cutscene made of several sequences) lifts the black.
- The last frame is not frozen: the black comes on it, and the game is past the cutscene after it.

## 6. Full reflections by default (SH2-065, Tefa's "1 the blocky ones and figure out power lines")

`tuning.cpp`'s `r.Lumen.Reflections.Allow` row is 1. The file switch is turned round: `sh2vr_simplerefl.txt` = the
simple reflections for a run; a `sh2vr_lumenrefl.txt` left in a profile does nothing (this PC's profile still has one:
harmless). The wipe stays always on (b115).

## 7. The wire test piece (SH2-065, try 1 of the stand-in design, note 2026-12-18c section 3)

`wiretest.cpp`: `sh2vr_wiretest.txt` in the profile puts ONE piece where the view looks, placed from James at the
moment the file appears or changes: `thickness_cm forward_m up_m length_m [hidden]`, empty = 30 6 8 20. The engine's
own cylinder (else its cube), lying across the view, no collision, no shadow, distance-field lighting on;
`r.Lumen.TraceMeshSDFs.TraceDistance` 3000 while it stands, the game's value back after. `hidden` = not drawn for the
eyes (try 3). The file gone = the piece gone. `[hypothesis]` that the cylinder is loaded (the cube is the fallback)
and that an unattached component stands where it is put.

The live try (`GATE: FLAT`, the pretend headset will do, nobody needed): the town start, James at the hydrant looking
at the puddle, an empty `sh2vr_wiretest.txt`; a picture. In the dull reflection = go on (20, 15, 10, 5 cm, then
`hidden`); not there = the stand-in road is closed (say so, and why).

## 8. Worth knowing: the F-487 crash spot is old

F-487 (exe + 0x2AE8984, read of 0xA0, game thread, in the opening cutscene) is the same spot as a crash on
**2026-11-12** with b008, 29 s into the opening cutscene (note 2026-11-12c, the correction). Whether the connector was
questioning the game in that run is not written down, so the connector theory of 2026-12-19 is neither helped nor
hurt; the crash is at least a month old (twice this week, once on 2026-11-12) `[read]`.

## 9. To check live (one New Game, the opening; read the `cutevent` and `cuttrace` lines; no connector questions in the cutscene, F-487)

1. The `cutevent: hook on ...` lines: all six set?
2. At the start: "camera cut ... BLACK NOW", then "the sequence frozen", the flat screen on, "fading back in after
   ~1.5 s ... James's head shown", "the sequence plays on". Does the cutscene then start on its first frame?
3. At the end (and on a skip): "finished" / "stop" / "the skip's fade-out ended" with "BLACK NOW", then the switch,
   1.5 s, back in. No settle wait line.
4. Tefa's eyes: any flicker left at either end; sound in step after the freeze; the black's length.
5. Wire test as in section 7.
