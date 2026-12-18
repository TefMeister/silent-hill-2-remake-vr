# 2026-12-18 evening, /ms with Tefa on the real headset (b100 -> b101): the probe says the reflections' blend step is innocent; the mess fades out like a dimmer; a place logger

Session 18:37 to 19:3x, Build PC, Opus (then Fable for the hunt, below). Virtual Desktop on Godlike, DLSS Balanced (inner
picture 58 %). In the profile for both runs: `sh2vr_reflprobe.txt` = 1, an empty `sh2vr_lumenrefl.txt`, `#` in front of
`r.Lumen.Reflections.Allow 0` in `sh2vr_devcvars.txt` (backup `sh2vr_devcvars.txt.bak-2026-12-18-before-reflprobe`).
Logs: run 1 (b100) kept as `logs-kept/log-2026-12-18-190526.txt`; run 2 (b101) the live `log.txt` from 19:11.
Sifter: `dev-archive/tools/logsift/reflprobe_changes.py <log>` prints only the moments the probe's state changed.

## 1. The probe's answer [ID SH2-045]

Run 1, in play from 19:00: **every** reading of both eye records, 18:59 to 19:05, the fourth row of note 2026-12-18e's
table `[verified-live 2026-12-18, n=1 run, thousands of calls]`:

- left: drawn 0,0 to 1782,1894 in a 3568 x 1896 buffer; right: 1784,0 to 3566,1894; each stored rectangle AS DRAWN,
  scale numbers as expected, stored picture the buffer's size, camera cut 0, transforms reset 0, read-only 0, history
  USED, 100 % of columns and rows inside the stored bounds.
- The counts are kept per call (not per printed line): not-as-drawn 0, corrected 0 for the whole run; "rectangle changed
  between calls" 2, both at the menu-to-play size change.
- **Tefa's screenshot of the mess** (`Pictures\Screenshots\VirtualDesktop.Android-20261218-190412.jpg`) was taken at
  19:04:12; the probe's lines of 19:04:11 and 19:04:13 read exactly as above. A clean picture of the same alley 4 s
  later (`...190416.jpg`). The mess in that picture: a strong green glow over most of the view with sparkling
  speckles and a hard vertical edge about 7/8 across, clean wall to its right.

So **the blend step (UpdateHistoryReflections) is handed correct rectangles and sizes while the fault shows: it is
innocent** `[verified-live 2026-12-18, n=1]`. The fault is in the picture it is handed, or after it, or not in the
reflections at all. Hypotheses (a), (b), (c) of note 2026-12-18e are `[disproved]` for this run.

Tefa (19:1x): the fault "only shows up sometimes and as far as i can tell, in certain places in the game"; it came
after moving around ("moved around and it popped up in this spot"); in run 2 it could not be brought back. And (19:3x):
**"the mess comes instantly but when it's colourful it fades out when it goes, like a bright room lit with green light
gets a lightbulb turned off with a dimmer not a switch."** `[reported]` An instant start and a slow fade is the shape of
one bad frame written into something that blends with its own past (a history that decays over many frames), not of a
wrong rectangle used every frame.

## 2. The menu

Run 2 started 19:11:29. The menu was drawn at full size (6144 x 3264, both eyes 3072 wide) until 19:12:36, then at the
58 % size (3568 x 1896), with "transforms reset" 1 on that one call. Nothing else changed in the probe's flags until
play at 19:16:58. Tefa: the menu's mess "cleared in about 2 - 3 minutes again, not sure if it's always exactly that
time". So none of the three flags (camera cut, transforms reset, read-only) changes when the menu clears
`[verified-live 2026-12-18, n=1]`; the only change near it is the picture's size, at about 1 min, and a mess that clears
when the picture DROPS to 58 % is the opposite of play. Likely another fault; not chased.

## 3. Settings in play, both runs

`r.Lumen.Reflections.DownsampleFactor` 2 (tuning.cpp's, it held), `MaxRoughnessToTrace` 0.38 to 0.40 (the game's own; 0.05
for a few seconds at each 1116 x 628 render, which is a small render of its own at 19:16:59 and 19:19:58), `Temporal` 1,
`Allow` 1. Run 1 (the mess) had DownsampleFactor 2 from 19:00:51 as well. So the per-area DownsampleFactor is NOT the
difference between the run with the mess and the run without `[measured]`.

## 4. b101: the place logger

`placelog.cpp`: while `sh2vr_placelog.txt` is in the profile, one line a second: James's place, the camera's place, yaw
and pitch, `Allow / DownsampleFactor / MaxRoughnessToTrace / Temporal`, and how many post-process volumes hold the
camera (names when that set changes). Tefa's Virtual Desktop screenshots carry the second in their file name, so each
screenshot marks a place. Works `[verified-live 2026-12-18, n=1]`; the volume count read 0 of 5 to 13 everywhere (the
game's volumes are likely unbounded or its per-area settings live elsewhere; the count is not informative yet).
Saved as `reflections/v0.1.0-b101`, installed (backup `D:\SH2 builds\_backup-2026-12-18-1910-before-sh2vr-deploy`).
No file: nothing.

## 5. What the screenshots are

- `...191827.jpg` to `...191830.jpg` (run 2): Tefa: "the only screenshots there are of a pole that had a bit of glitchy
  texture on it, so not about the double picture". Not chased.
- The flat black rectangle in several shots is NOT a fault: Tefa, "it's quest 3 notification being cencored in
  screenshots" (the headset hides its own notifications in captures). Fault F-484, filed for it, marked gone.
