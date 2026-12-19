# 2026-12-19 midday, /lm (Opus, real headset on the desk, 2 starts): the screen traces are two-thirds of the right eye's mess

[ID SH2-045]. b111 ran on the real headset (Quest 3 through Virtual Desktop, lying still). Its three new stand-ins went
in at the first ask and nothing crashed `[verified-live 2026-12-19, n=2 starts]`.

## 1. The picture lists (round 1, `r.RDG.TransientAllocator 0`)

Lists: `dev-archive/recon/2026-12-19-sh2-045-picture-lists/b111/r1-play.tsv`, `r1-paused.tsv` (the paused frame showed
the faint second picture). Read with `kept.py` (one frame's handed-in and side-door pictures) and `histeye.py` (which
kept picture each eye gets, frame after frame).

1. **Paused and in play, the eyes are handed the SAME kept pictures** `[measured, 9 and 10 frames]`: the reflections'
   and the bounce light's histories rotate through three pictures between the two eyes in exactly the same way, the
   depth history stays with its eye, the kept scene picture (`SceneColor`, 3568 x 1896, both eyes in one) alternates
   between two pictures. The only play / paused differences are the sky light's capture and shadow-map sizes (both
   time-sliced), none tied to one eye. **So no wrong picture is handed in; the fault is in how a picture is read.**
2. The DLSS output sheet (3568 x 3264) is made once an eye each frame (a T line alone, the plugin's own making) and its
   two kept copies are handed in four times a frame, after the scene, in play and paused alike.

## 2. The reader's map of "the picture of the frame before" (static; its report is folded into the dossier)

`SetupHZBScreenTraceParameters` at exe + 0x355B560, called by the Lumen reflections (0x3562A73) and the bounce light's
screen-probe traces (0x3583F6C): View + 0xAE28 (TSR's custom input; empty with DLSS), else View + 0xAC78 (the kept
small scene picture) with the rectangle at View + 0xA4A0, else this frame's scene picture `[inferred-static]`. A second
reader, exe + 0x3932520 (screen reflections on see-through surfaces), prefers View + 0xAC98 = the anti-aliasing history
= the DLSS sheet, rectangle View + 0xACB0 `[inferred-static]`.

## 3. Live switches (round 2, memory sharing ON, the full mess at the pause: 75 of 255, 80 % of the eye)

Written in memory through the connector (`uevr_patch_bytes`), gone with the game.

| switch | paused right eye against in play |
| --- | --- |
| none | MESS, 75.2 / 75.9 of 255, 80 % |
| A: both screen-trace choices to "this frame's picture" (0x355B5F6 `74 66`->`EB 66`, 0x355B669 `74 64`->`EB 64`) | 24.1 / 23.9, 52 % (steady for 10 s) |
| A off again | MESS 75.9, 80 % |
| B alone: the see-through reader skips the DLSS sheet (0x3932725 `74 27`->`EB 27`) | MESS 86.3, 99 % (worse) |
| A + B | 23.9, 52 % |
| A + B on BEFORE the pause (play, pause twice) | 23.9 / 23.9, 50 % |

`[verified-live 2026-12-19, A/B/A, one start]`. **Switch A takes away about two-thirds of the mess and holds when on
before the pause: the screen traces' kept-picture read is ONE of the unfilled reads.** What is left
(`b111/r2-paused-both.jpg`) is a rectangle over the right eye, about 72 % wide and 90 % high from its top left, of
zoomed scene in magenta and green noise: a third reader. B changes the picture, so the see-through reader is live in
this frame, but taking the kept small picture instead of the sheet makes it worse.

## 4. Not established

- Which pass draws the leftover rectangle. Candidates `[hypothesis]`: the other users of View + 0xAC78 / + 0xAC98 (the
  see-through reflections with a third route, the plain screen-space reflections' `GetPrevSceneColorMip`, the
  distortion / refraction steps), or a history read with the same small-picture rectangle.
- Whether the bad read is the rectangle (View + 0xA4A0 / + 0xACB0 not renewed for the right eye while paused) or the
  picture's memory: one start, memory sharing on; the TransientAllocator 0 form was not tried with the switches.
- Switch A is not a cure: it trades the kept picture for this frame's (before lighting is complete), not judged by eye.

## 5. Videos

The whole run, both views, in Tefa's clips folder: `sh2-b111-whole-run-part-1/2/3` (11:58 to 12:13; the only gap is the
game's restart at 12:08).
