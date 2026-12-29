"""snapscan.py <clip> <a:b> [<a:b> ...] [--at t1,t2,...]   can our snapshots be SEEN?   [ID SH2-184, F-762]
For each stretch of a clip (seconds a to b): how many game frames, how long the longest frame stood (a frame held up shows as a gap),
how much the whole picture's brightness and each of 32 x 18 tiles step from one game frame to the next. --at: the moments (seconds into
the clip) of the snapshots; the frames within 0.12 s after each are compared with all the others of the same stretch."""
import sys
import numpy as np
from flashscan import tiles
clip = sys.argv[1]; at_s = [float(x) for x in sys.argv[sys.argv.index("--at") + 1].split(",")] if "--at" in sys.argv else []
a, fps = tiles(clip, "", "", ""); t = np.arange(len(a)) / fps
new = np.r_[True, np.abs(np.diff(a, axis=0)).mean((1, 2)) > 0.004]; a, t = a[new], t[new]
gap = np.r_[0, np.diff(t)] * 1000; whole = a.mean((1, 2)); step = np.r_[0, np.abs(np.diff(whole)) / np.maximum(whole[1:], 1)] * 100
tile = np.r_[0, np.abs(np.diff(a, axis=0)).max((1, 2))]
print(clip.replace("\\", "/").split("/")[-1], "%.0f recorder frames a second" % fps)
for r in [x for x in sys.argv[2:] if ":" in x and not x[1:3] == ":/"]:
    lo, hi = map(float, r.split(":")); m = (t >= lo) & (t < hi)
    line = lambda k, name: print("  %-22s %4d frames; frame stood ms: middle %.0f, 99 %% %.0f, longest %.0f; whole picture steps %%: 99 %% %.2f, most %.2f; one tile: 99 %% %.2f, most %.2f of 255" % (
        name, k.sum(), np.median(gap[k]), np.percentile(gap[k], 99), gap[k].max(), np.percentile(step[k], 99), step[k].max(), np.percentile(tile[k], 99), tile[k].max())) if k.sum() > 3 else None
    line(m, r)
    if at_s:
        near = np.zeros(len(t), bool)
        for s in at_s: near |= (t >= s - 0.02) & (t < s + 0.12)
        if (m & near).any(): line(m & near, r + " by a shot"); line(m & ~near, r + " the rest")
