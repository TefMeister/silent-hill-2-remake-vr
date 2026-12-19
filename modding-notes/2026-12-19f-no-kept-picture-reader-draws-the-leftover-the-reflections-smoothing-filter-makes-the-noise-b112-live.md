# 2026-12-19 afternoon, /lm (Opus, real headset on the desk, 2 starts): no kept-picture reader draws the leftover; the reflections' smoothing filter makes the noise (b112 live)

[ID SH2-045]. b112 on the real headset (Quest 3 through Virtual Desktop, lying still, nobody wearing it). Profile in
test dress (full Lumen reflections ON). Driven with `repro045.py` + `pause045.py`; switches through `uevr_patch_bytes`
(gone with the game). Pictures: `dev-archive/recon/2026-12-19-sh2-045-picture-lists/b112/`; both starts' logs kept
there (`start1-messy-log.txt`, `start2-log.txt`). Numbers are the paused right eye against its in-play picture (of 255).

## 1. The switch table of note 2026-12-19e: no reader changes the leftover `[verified-live 2026-12-19, n=1 start, one paused frame each]`

| step | paused right eye |
| --- | --- |
| none | MESS 75.9, 82 % |
| A1 + A2 | 24.3, 54 % (as note 2026-12-19d) |
| + C | 24.3 |
| + E (C off) | 24.4 |
| + F | 24.4 |
| + G | 24.5 |
| + H | 24.3 |
| + I | 24.2 |
| A off again | MESS 74.9 |

Every pattern matched exactly once; nothing crashed. **None of C, E, F, G, H, I draws the leftover** (and D, switch B,
already did not change it with A on: note 2026-12-19d). The eight static readers of View + 0xAC78 / + 0xAC98 are not
where the leftover comes from.

## 2. The view-compare lines (b112's pausediff to View + 0xB100) `[measured]`

- "Steady in each and different between" (play against paused): 60 bytes, the same in both eyes, **none between
  View + 0xA400 and + 0xB100**. Nothing about the kept pictures or their rectangles is one steady value in play and
  another while paused.
- "Moving in play and still through the pause": about 1,080 bytes in 470 runs, but **the log line is cut off after
  about 60 runs (highest offset printed 0x1890)**, so it cannot answer whether AC18 / AC78 stand still while paused.
  A tool fault (board row), not a finding.
- The "clean pause past the window" half could not be done: **this session's two starts were messy at every pause,
  the first one for 9 minutes** (12:34 to 12:43, a pause every minute). The 1.5 to 3 minute window of earlier notes
  did not show today `[measured, n=2 starts]`.

## 3. Console settings at a paused frame (A/B/A each)

With switch A on (leftover 24.5):

| setting | paused right eye |
| --- | --- |
| `r.Lumen.Reflections.Allow 0` | clean 1.7, back to 24.6 at 1 |
| `r.Lumen.Reflections.Temporal 0` | 25.2 (no change) |
| `r.Lumen.DiffuseIndirect.Allow 0` | the lighting changes (47.6), no cure |
| `r.SSR.Quality 0`, `r.Distortion 0` | no change |
| `r.Lumen.Reflections.ScreenTraces 0`, `.RadianceCache 0`, `.MaxRoughnessToTrace 0`, `.DownsampleFactor 1` | no change |
| `r.Lumen.Reflections.BilateralFilter 0` | **4.3 to 4.6, noise gone, a faint ghost left** (n=3) |
| `r.Lumen.TranslucencyReflections.FrontLayer.Allow 0` | clean 1.6 once, and the next pause; **then the leftover came back at the 2nd and 3rd pause with it still off, and toggling it no longer did anything** (not a cure; why it cleaned once is not known) |

With switch A OFF (the full mess, 77):

| setting | paused right eye |
| --- | --- |
| `r.Lumen.TranslucencyReflections.FrontLayer.Allow 0` | no change (76) |
| `r.Lumen.Reflections.BilateralFilter 0` | **4.8, 27 %: the whole noise gone, a faint ghost left** (`bilateral-off-a-off.jpg`) |
| `r.Lumen.Reflections.Allow 0` | clean 1.5 |

`[verified-live 2026-12-19, one start, A/B/A]`. ⚠️ One oddity: with the front-layer setting left at 0, a later
`Reflections.Allow 0` did NOT clean the frame (24.4); with it back at 1 it did (1.5). Not understood.

## 4. What it means `[inferred from the above]`

- **The magenta and green noise, the whole 75 of 255 and not only the leftover, is made by the Lumen reflections'
  smoothing (bilateral) filter**: off, the paused eye drops to 5 of 255 with or without switch A. Switch A only
  lowered the noise by feeding the traces something cleaner; the filter is where bad values are spread.
- **Under the noise is a faint zoomed second picture of the room** in the right eye's top-left rectangle (about 72 %
  wide, 90 % high; `bilateral-off.jpg`): the right eye's reflections sample a scene picture with the wrong size or
  rectangle while paused, the same family as note 2026-12-18d ("a size fault in the right eye's reflections").
- So the cure is in the Lumen reflections themselves, not in the kept-picture readers. What the bilateral filter reads
  that is wrong for the right eye while paused (most likely candidates: the depth or normal it weighs with, or the
  reflection's own downsampled buffers sized for one eye) is a desk question.

## 5. Candidate cures, none in yet

1. `r.Lumen.Reflections.BilateralFilter 0` in the test dress: the noise goes; a faint ghost stays while paused. Its
   cost in play (noisier reflections?) needs Tefa's eyes in the headset.
2. Find what the filter (and the ghost) read with the right eye's wrong size, and hand it the right one: desk, Fable.
3. Unchanged: the default dress (simple reflections, b098) has none of this.

## 6. Not established

- Why the front-layer setting cleaned the frame once (and the following pause), and why reflections-off failed while
  it was at 0.
- Whether the window of earlier notes still exists (two starts messy throughout today).
- Whether the bilateral filter is off-able without a visible loss in play.

## 8. The reader's names for C, E to I (static, the same session) `[inferred-static]`

Report kept whole: `engine-research/readers/2026-12-19-lm-reader-names-e-to-i.md`. It agrees with section 1:
C is the screen-space GI colour reduction and runs only with screen-space GI (this game uses Lumen GI), H is the
indirect-light dispatcher, I the screen-space GI yes/no, E/F the classic screen reflections (only on water set to them),
G the FSR3 upscaler (not run under DLSS). **The 19e "best suspect" C is withdrawn.**
Its measure of the rectangle: right edge 0.720 = (3072 - 1784) / 1784, i.e. **the right eye's render rectangle
(1784,0 - 3568,1896) read one to one from a 3568-wide picture whose content stops at column 3072: the DLSS sheet**; the
same pairing gives the 1.72 enlargement. The bottom edge (0.906) is not explained. Together with section 4: a Lumen
reflections step reads, by pixel position with the eye's render rectangle, a picture that holds the sheet's contents
while paused.

## 7. The profile

Left in the test dress on purpose: the next step is a desk job, then a live round that needs the same dress. Tefa
playing Silent Hill 2 before then would see the full Lumen reflections (and their faults).
