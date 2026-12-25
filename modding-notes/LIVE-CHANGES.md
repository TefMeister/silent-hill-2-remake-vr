# Changed live and not put back

Every live change during a headset session goes here the moment it is made, and comes off when it is put back
(Tefa 2026-12-21: "keep tabs on what you turn off without turning back on, so if something looks off, we know what
it can be"). The reply carries the same list.

| Since | What | Was | Now | Put back how |
| --- | --- | --- | --- | --- |
| 2026-12-25 19:4x (game closed) | three measuring switches of the solved SH2-045: `sh2vr_cmdcount.txt`, `sh2vr_reflprobe.txt`, `sh2vr_rdglist.txt` | on since 12-18 / 12-19 | off | they lie in `sh2vr_switched-off-2026-12-25/` in the profile: move them back up |
| 2026-12-22 03:0x | b146: the power lines painted into the reflection (`sh2vr_wirepaint.txt`: radius 1.2, dark 0.9, fog 60; `sh2vr_wirespans.txt`) and the old hidden bars off (`sh2vr_nowires.txt`) | the b139 bars | the painted wires, left ON for Tefa's wear | take `sh2vr_wirepaint.txt` and `sh2vr_nowires.txt` out of the profile (live, no restart) |

Put back already: the installed b139 power-line table, 22:4x (the 3-piece 0.6 cm table looked worse: long bars turned into a chain of big black blocks); power-line table restored from its backup (thick 1.5, fade_from 2; 0.6 / 1.0 / no thinning all showed dashed ovals) 2026-12-21 22:3x; `r.AllowOcclusionQueries` 0 -> 1 (2026-12-21 22:2x; did not cure SH2-091).
