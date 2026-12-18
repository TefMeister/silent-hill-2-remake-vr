# 2026-12-19 00:40 to 02:10, /lm (b108 -> b110): our four helpers are innocent; the pause IS the trigger (the menu is not); the bent-normal switch looked like the cure and is not; a list of every picture the renderer makes

Build PC, Fable, the real headset connected through Virtual Desktop and lying still on the desk, nobody wearing it.
The session started, drove and closed the game itself, 12 starts. The profile stayed in the test dress of note
2026-12-18f (full Lumen reflections ON). Row [ID SH2-045]. One background reader (six static questions, its reports
are the six `inbox/2026-12-19-reader-*.md` files, read and used here).

## 1. What is known now

1. **Our own right-eye helpers are innocent** `[verified-live 2026-12-19, n=1 round trip each, mess showing, the mod's
   log confirming each switch]`: `sh2vr_lightshare.txt` 0 and back, `sh2vr_lightfresh.txt` 0 and back, the deband pass
   off and back: the mess did not move (63 to 64 of 255 throughout). `sh2vr_bounce.txt` 2 takes the colours away only
   because it switches the bounce light off, which the reflections sit on; it is 0 (the game's own) by default and does
   nothing. The injector's `VR_GhostingFix` on and off: no change (it does nothing in rendering method 0, which is ours:
   reader report 3).
2. **CORRECTION to note 2026-12-19, section 1.1: the PAUSE is the trigger, not the menu screen.** In the window the
   engine's own pause with no menu (`SetGamePaused` through the connector) brings the mess, and lifting it clears it;
   lifting the pause with the menu widget still up clears it too; hiding or collapsing the menu's widget while paused
   changes nothing `[verified-live, n=3 engine pauses, n=2 lifts under the menu, n=2 widget hides, two starts]`. Last
   night's four clean engine pauses were most likely past that start's window. Tefa said it first: "the double picture
   comes when the game is paused".
3. **Not even the pause is needed.** One start of the twelve showed the full mess in plain play from the first
   picture, no pause (as Tefa's "the picture is all colourful straight away now"). The window is not a clock either:
   87 to 190 s in most starts, 600 s in one (two size changes and a memory-sharing switch had been made in it); redoing
   the size change (r.ScreenPercentage 100 and back to 58) past the window did NOT reopen it `[n=1]`.
4. **So the root is a picture read without having been filled that frame**, and what shows is whatever lay in that
   memory: a pause, a start, a setting each only move which leftovers the read picks up `[inferred from 1 to 3 and 5]`.
5. **The shape of what is read, from pictures** `[measured on three pictures, memory sharing off]`: with
   `r.RDG.TransientAllocator 0` the paused right eye shows the LEFT eye's finished full-size picture, pixel for pixel,
   starting at column 1784 of it: the gap in the wall sits where 1927 - 1784 = 145 small-picture pixels says, the hard
   edge at 1290 of 1782 (72 %) is where a 3072-wide picture ends. The mod's read of the DLSS calls (dlssprobe, in play
   and paused, identical): each eye's output is a **3568 x 3264 sheet with that eye's 3072 x 3264 picture at 0,0**
   (format 10), not a double-wide one as note 2026-12-19 assumed; the input is the shared 3568 x 1896 scene picture
   with the right eye at 1784. So the misread picture has that sheet's shape and is read with the right eye's
   small-picture coordinates.
6. **The bent-normal switch moves it strongly and is NOT a cure.** `r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal`
   0 with the mess showing: perfectly clean (0.4 of 255 against the in-play picture), 1: mess again, 7 round trips
   over 3 starts, with memory sharing on and off, paused and (in the start of 3) in plain play `[verified-live]`. In
   play the step itself changes both eyes equally and by 0.1 to 0.2 of 255 (inside the noise) `[measured, n=3 pairs]`.
   **b109** held it at 0 from the first frame: start 1 clean at 5 of 5 pauses in the window (and a control with the
   step back on brought the fault, as the faint second picture), **start 2 the faint second picture at 7 of 7 pauses
   with the step at 0** (the picture is the same zoomed left-eye picture as in 5). So switching it only moves the
   leftovers. `[disproved as a cure, n=2 starts]`
7. **With the bounce light's own memory off** (`r.Lumen.ScreenProbeGather.Temporal 0`, memory sharing on) the whole
   paused right eye is other pictures' leftovers, not only the reflections `[one picture]`: the unfilled read feeds the
   bounce light too. `r.Lumen.Reflections.DownsampleFactor 1` turns the mess into the faint picture `[n=1]`.
8. **Still no change with the mess showing** `[n=1 each]`: `r.TemporalAAPauseCorrect` 0, `r.RDG.TransientExtractedResources`
   0, `r.Lumen.TranslucencyReflections.FrontLayer.Enable` / `.Allow` 0, `r.Lumen.Reflections.MaxRoughnessToTrace` 0 and
   1, `r.Lumen.ScreenProbeGather.RadianceCache` 0, the bent normal's `ApplyDuringIntegration` 1; in the start that was
   messy in play: `ShowFlag.Translucency` 0, `r.DisableDistortion` 1, `ShowFlag.Particles` 0, `r.Lumen.Reflections.Temporal`
   0. James's body mesh hidden or shown: no change (the "hair bit" of note 2026-12-19 is a dead lead; the mask is
   `View.ShadingModelMaskInView` and no pass is keyed on that bit: reader report 2).
9. **What a pause changes in the frame** (reader reports 3 and 4, static plus last night's pausediff lines): the 22 at
   view + 0x261C / 0x2650 / 0x2654 is the count of see-through and light-bending mesh pieces gathered per frame; a
   pause drops it to 0 in both eyes. The bent-normal pass is the stock engine's, per view, takes no old picture and has
   no pause branch (reports 4 and 5).
10. **The list of every picture made in a frame** (b110, see 3): 241 a frame; a clean frame in play and a messy paused
    frame are IDENTICAL in names, sizes, order and descriptions; **no 3568 x 3264 picture is made through that
    function** `[measured, one start]`. So the misread sheet is one kept from an earlier frame and handed to the
    frame from outside (the upscaler's output or its kept copy are the only pictures of that shape known). The three
    "RayTracingReflections" pictures made once a frame are made for the whole frame and never used when both eyes are
    on Lumen reflections (reader report 6): dead lead.

## 2. Disproved tonight

- "It needs a menu screen" (note 2026-12-19): it needs the world paused, and sometimes nothing at all.
- "About 170 s after the size change, a clock": no clock; a size change does not reopen it.
- "Something of James not drawn while paused" (hair, body): hiding the body changes nothing.
- "The ghosting fix being off": no effect in our rendering method.
- "The bent-normal step off is the cure" (b109): start 2.
- The "RayTracingReflections" pictures as the unfilled read.

## 3. Tools made or grown (all in the repo)

- `tools/pause045.py`, new steps: `set:FILE=VALUE` / `unset:FILE` (a number into a switch file and the file as it
  was), `enginepause` / `engineplay` (the engine's own pause, no menu), `menuvis=0/1/2` (the pause menu's widget),
  `mesh:PART=0/1` (one of James's mesh parts), `vr:KEY=VALUE` (an injector setting), `nudge` (the size change redone),
  `rdg=PATH` (the picture list below). ⚠️ its verdict compares against the last CLEAN in-play picture kept in a temp
  file: in a start that is messy in play the "in play" line still says MESS correctly, but the numbers are against an
  older picture.
- **rdglist** (`native/src/rdglist.cpp`, b110), a tool, off unless asked: on a saved `sh2vr_rdglist.txt` the mod notes
  the name, size and description of every picture the renderer makes (FRDGBuilder::CreateTexture, exe + 0x1071CA0, the
  size at description + 0x20; its first five bytes replaced by a jump with every other thread stopped) and saves
  `sh2vr_rdglist.tsv`. One clean and one messy frame: `dev-archive/recon/2026-12-19-sh2-045-picture-lists/`, with
  `rdgcmp.py` (two lists compared), `bncmp.py` (how much a setting changes each eye against plain noise), `xd.py`
  (a few instructions of the exe at an address).
- dlssprobe's full description of the DLSS calls (`sh2vr_dlssprobe.txt` with a number) was used as it is: section 1.5.

## 4. Builds

**b109** = b108 + `r.Lumen.ScreenProbeGather.ScreenSpaceBentNormal` held at 0 by tuning.cpp from the first frame
(`sh2vr_bentnormal.txt` in the profile = the game's own): not a cure, see 1.6. **b110** (installed) = b109 with that
hold switched OFF in the build (`BENTNORMAL_OFF = false`; the code stays) + rdglist. b110 behaves as b108 unless
`sh2vr_rdglist.txt` is saved. No crash in play in 12 starts tonight; the game writes a crash dump on its way out at
most quits, after its window is gone (known).

## 5. What to do next (the prompt is in claude-memory/next/)

The misread sheet is not made in the frame: it is registered from outside. Name it by listing those:
1. Desk work: find the engine's "register a picture from outside" function in the exe
   (FRDGBuilder::RegisterExternalTexture; the kept pictures carry their own names) and give rdglist a second list:
   name, size, the picture's address, in frame order, beside the made ones. `[GATE: PD]`
2. Live, real headset on the desk: a clean and a messy frame; every registered 3568 x 3264 sheet, and which step of
   the right eye's frame sits right after it. Then the cure is aimed at that one read (its rectangle, or the sheet
   handed to it), and held to: 10 pauses in the window over 2 starts and no in-play mess in 6 starts, BEFORE Tefa
   wears it. b109's lesson: one clean start proves nothing here.

## 6. Notes for whoever drives next

- A round is about 4 minutes; `repro045.py` then `pause045.py ...`; each step about 5 s; plan 150 s of steps.
- A start can be messy in play, or clean at every pause: look at the first two lines before reading anything into a
  switch, and always end a round with a plain `pause play` as the control.
- The live checker's watch ends with each game process: arm it again after every restart.
